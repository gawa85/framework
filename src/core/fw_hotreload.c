/* fw_hotreload.c - Recarga en caliente (fw_hotreload.h).
 * Una lista de archivos con su "firma" (fecha de modificacion y tamano). Los
 * modulos que cargan de un archivo (texturas) se anotan con
 * fw__hotreload_track; el juego anota los suyos con fw_watch_file. Cuando la
 * firma cambia y se queda quieta un intervalo, se recarga (o se avisa). */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define PATH_LEN 260

typedef struct {
    char      path[PATH_LEN];
    int32_t   kind;            /* FW__WATCH_FILE o FW__WATCH_TEXTURE */
    uint32_t  handle;
    long long sig_time, sig_size;
    long long new_time, new_size;
    bool      pending;         /* cambio: se espera a que se quede quieto */
    bool      changed;         /* (archivos del juego) para fw_watch_changed */
} Watch;

static struct {
    Watch  *items;
    int32_t count, cap;
    bool    on;
    float   interval, wait;
    int32_t reloads;
    char    last[PATH_LEN];
} HR;

static bool hr_init(void)
{
    memset(&HR, 0, sizeof HR);
    HR.interval = 0.5f;
    return true;
}

static void hr_shutdown(void)
{
    free(HR.items);
    memset(&HR, 0, sizeof HR);
}

static int32_t scan(bool wait_stable);

static void hr_begin_frame(void)
{
    if (!HR.on) return;
    HR.wait -= fw_delta_unscaled();
    if (HR.wait > 0) return;
    HR.wait = HR.interval;
    scan(true);
}

static void hr_debug_text(char *out, size_t size)
{
    snprintf(out, size, "recarga: %s, %d archivos, %d recargas%s%s", HR.on ? "si" : "no",
             (int)HR.count, (int)HR.reloads, HR.last[0] ? ", ultima " : "", HR.last);
}

const FwSubsystem fw__hotreload_subsystem = {
    .name = "hotreload",
    .init = hr_init,
    .shutdown = hr_shutdown,
    .begin_frame = hr_begin_frame,
    .debug_text = hr_debug_text,
};

static bool signature(const char *path, long long *time, long long *size)
{
    struct stat st;
    if (stat(path, &st) != 0) return false;
    *time = (long long)st.st_mtime;
    *size = (long long)st.st_size;
    return true;
}

static Watch *find(int32_t kind, uint32_t handle, const char *path)
{
    for (int32_t i = 0; i < HR.count; i++) {
        Watch *w = &HR.items[i];
        if (w->kind != kind) continue;
        if (kind == FW__WATCH_FILE ? strcmp(w->path, path) == 0 : w->handle == handle) return w;
    }
    return NULL;
}

static Watch *add(const char *path, int32_t kind, uint32_t handle)
{
    if (!path || !*path || strlen(path) >= PATH_LEN) return NULL;
    Watch *w = find(kind, handle, path);
    if (!w) {
        if (HR.count == HR.cap) {
            int32_t cap = HR.cap ? HR.cap * 2 : 32;
            Watch *grown = realloc(HR.items, (size_t)cap * sizeof *grown);
            if (!grown) return NULL;
            HR.items = grown;
            HR.cap = cap;
        }
        w = &HR.items[HR.count++];
    }
    memset(w, 0, sizeof *w);
    snprintf(w->path, sizeof w->path, "%s", path);
    w->kind = kind;
    w->handle = handle;
    if (!signature(path, &w->sig_time, &w->sig_size)) w->sig_time = w->sig_size = -1;
    return w;
}

static void remove_at(int32_t i)
{
    HR.items[i] = HR.items[--HR.count];
}

void fw__hotreload_track(const char *path, int32_t kind, uint32_t handle) { add(path, kind, handle); }

void fw__hotreload_untrack(int32_t kind, uint32_t handle)
{
    for (int32_t i = 0; i < HR.count; i++)
        if (HR.items[i].kind == kind && HR.items[i].handle == handle) { remove_at(i); return; }
}

/* Aplica un cambio: recarga la textura o marca el archivo del juego */
static bool apply(Watch *w)
{
    bool ok = true;
    if (w->kind == FW__WATCH_TEXTURE) ok = fw__texture_reload(w->handle, w->path);
    else w->changed = true;
    if (!ok) return false;                     /* se reintenta en la proxima vuelta */
    w->sig_time = w->new_time;
    w->sig_size = w->new_size;
    w->pending = false;
    HR.reloads++;
    snprintf(HR.last, sizeof HR.last, "%s", w->path);
    fw__logf(FW_LOG_INFO, "recargado: %s", w->path);
    return true;
}

static int32_t scan(bool wait_stable)
{
    int32_t applied = 0;
    for (int32_t i = 0; i < HR.count; i++) {
        Watch *w = &HR.items[i];
        long long t, s;
        if (!signature(w->path, &t, &s)) continue;         /* borrado o renombrandose */
        if (t == w->sig_time && s == w->sig_size) { w->pending = false; continue; }
        bool same_as_seen = w->pending && t == w->new_time && s == w->new_size;
        w->new_time = t;
        w->new_size = s;
        if (wait_stable && !same_as_seen) { w->pending = true; continue; }
        if (apply(w)) applied++;
    }
    return applied;
}

FW_API void FW_CALL fw_hotreload_enable(FwBool on)
{
    FW_CHECK_INIT_VOID();
    HR.on = on;
    HR.wait = HR.interval;
}

FW_API FwBool FW_CALL fw_hotreload_enabled(void) { FW_CHECK_INIT(FW_FALSE); return HR.on; }

FW_API void FW_CALL fw_hotreload_set_interval(float seconds)
{
    FW_CHECK_INIT_VOID();
    HR.interval = seconds > 0.05f ? seconds : 0.05f;
    if (HR.wait > HR.interval) HR.wait = HR.interval;
}

FW_API int32_t FW_CALL fw_hotreload_check(void) { FW_CHECK_INIT(0); return scan(false); }
FW_API int32_t FW_CALL fw_hotreload_count(void) { FW_CHECK_INIT(0); return HR.reloads; }
FW_API const char *FW_CALL fw_hotreload_last(void) { FW_CHECK_INIT(""); return HR.last; }

FW_API FwBool FW_CALL fw_watch_file(const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    if (find(FW__WATCH_FILE, 0, path)) return FW_TRUE;      /* ya estaba: no se pierde un cambio */
    if (!add(path, FW__WATCH_FILE, 0)) { fw__set_error("fw_watch_file: ruta invalida"); return FW_FALSE; }
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_watch_changed(const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    Watch *w = path ? find(FW__WATCH_FILE, 0, path) : NULL;
    if (!w || !w->changed) return FW_FALSE;
    w->changed = false;
    return FW_TRUE;
}

FW_API void FW_CALL fw_watch_forget(const char *path)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; path && i < HR.count; i++)
        if (HR.items[i].kind == FW__WATCH_FILE && strcmp(HR.items[i].path, path) == 0) { remove_at(i); return; }
}
