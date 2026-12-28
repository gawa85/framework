/* fw_mods.c - Mods (fw_mods.h) sobre los paquetes y carpetas de fw_pack.
 *
 * Cada mod se monta con prioridad MOD_BASE + su lugar en la lista, asi
 * tapan al juego (y a sus paquetes, prioridad 0) y el de mas abajo gana. */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MODS 48
#define MOD_BASE 1000
#define PATH_LEN 512

typedef struct {
    char    id[64];
    char    path[PATH_LEN];      /* la carpeta o el .pak */
    bool    pack, enabled;
    int32_t priority;            /* la del mod.json: solo para el primer orden */
    FwData  info;
} Mod;

static struct {
    Mod     mods[MAX_MODS];
    int32_t count;
    char    mounted[MAX_MODS][PATH_LEN];
    int32_t nmounted;
    char    folder[PATH_LEN];
} M;

#define B (fw__ctx.backend)

static void clear_mods(void)
{
    for (int32_t i = 0; i < M.count; i++) if (M.mods[i].info) fw_data_free(M.mods[i].info);
    M.count = 0;
}

static bool mo_init(void) { memset(&M, 0, sizeof M); return true; }
static void mo_shutdown(void) { clear_mods(); M.nmounted = 0; }

const FwSubsystem fw__mods_subsystem = {
    .name = "mods",
    .init = mo_init,
    .shutdown = mo_shutdown,
};

static Mod *at(int32_t i, const char *fn)
{
    FW_CHECK_INIT(NULL);
    if (i < 0 || i >= M.count) { fw__set_error("%s: no hay mod %d", fn, (int)i); return NULL; }
    return &M.mods[i];
}

static bool ends_with(const char *s, const char *end)
{
    size_t a = strlen(s), b = strlen(end);
    return a >= b && strcmp(s + a - b, end) == 0;
}

static void on_mod(void *ud, const char *name, FwBool is_dir)
{
    (void)ud;
    if (M.count == MAX_MODS || name[0] == '.') return;
    bool pack = !is_dir && ends_with(name, ".pak");
    if (!is_dir && !pack) return;
    Mod *m = &M.mods[M.count];
    memset(m, 0, sizeof *m);
    m->pack = pack;
    m->enabled = true;
    snprintf(m->id, sizeof m->id, "%s", name);
    if (pack) m->id[strlen(m->id) - 4] = '\0';
    if (snprintf(m->path, sizeof m->path, "%s/%s", M.folder, name) >= (int)sizeof m->path) return;
    char *json = NULL;
    size_t size = 0;
    if (pack) json = fw__pack_read(m->path, "mod.json", &size);
    else {
        char p[PATH_LEN + 16];
        snprintf(p, sizeof p, "%s/mod.json", m->path);
        if (B->platform->file_exists(B->self, p)) json = fw__file_load(p, &size);
    }
    if (json) {
        char *text = realloc(json, size + 1);
        if (text) {
            text[size] = '\0';
            m->info = fw_data_parse(text);
            free(text);
        } else free(json);
    }
    if (!m->info) m->info = fw_data_create();
    m->priority = (int32_t)fw_data_get_number(m->info, "prioridad", 0);
    M.count++;
}

static int compare_mods(const void *a, const void *b)
{
    const Mod *x = a, *y = b;
    if (x->priority != y->priority) return x->priority < y->priority ? -1 : 1;
    return strcmp(x->id, y->id);
}

FW_API int32_t FW_CALL fw_mods_scan(const char *folder)
{
    FW_CHECK_INIT(0);
    clear_mods();
    if (!folder || !*folder) { fw__set_error("fw_mods_scan: carpeta vacia"); return 0; }
    snprintf(M.folder, sizeof M.folder, "%s", folder);
    size_t n = strlen(M.folder);
    while (n > 1 && (M.folder[n - 1] == '/' || M.folder[n - 1] == '\\')) M.folder[--n] = '\0';
    if (!B->platform->list_dir || !B->platform->list_dir(B->self, M.folder, on_mod, NULL)) return 0;
    qsort(M.mods, (size_t)M.count, sizeof M.mods[0], compare_mods);
    return M.count;
}

FW_API int32_t FW_CALL fw_mod_count(void) { FW_CHECK_INIT(0); return M.count; }

FW_API const char *FW_CALL fw_mod_id(int32_t i) { Mod *m = at(i, __func__); return m ? m->id : ""; }

FW_API const char *FW_CALL fw_mod_title(int32_t i)
{
    Mod *m = at(i, __func__);
    if (!m) return "";
    const char *t = fw_data_get_text(m->info, "nombre", "");
    return t[0] ? t : m->id;
}

FW_API const char *FW_CALL fw_mod_info(int32_t i, const char *key)
{
    static char out[256];
    Mod *m = at(i, __func__);
    if (!m || !key) return "";
    switch (fw_data_type(m->info, key)) {
    case FW_DATA_TEXT:   return fw_data_get_text(m->info, key, "");
    case FW_DATA_NUMBER: snprintf(out, sizeof out, "%g", fw_data_get_number(m->info, key, 0)); return out;
    case FW_DATA_BOOL:   return fw_data_get_bool(m->info, key, FW_FALSE) ? "true" : "false";
    default:             return "";
    }
}

FW_API FwBool FW_CALL fw_mod_is_pack(int32_t i) { Mod *m = at(i, __func__); return m && m->pack; }
FW_API FwBool FW_CALL fw_mod_enabled(int32_t i) { Mod *m = at(i, __func__); return m && m->enabled; }

FW_API void FW_CALL fw_mod_set_enabled(int32_t i, FwBool enabled)
{
    Mod *m = at(i, __func__);
    if (m) m->enabled = enabled != 0;
}

FW_API int32_t FW_CALL fw_mod_move(int32_t i, int32_t delta)
{
    if (!at(i, __func__)) return -1;
    int32_t to = i + delta;
    if (to < 0) to = 0;
    if (to >= M.count) to = M.count - 1;
    Mod moving = M.mods[i];
    if (to > i) memmove(&M.mods[i], &M.mods[i + 1], (size_t)(to - i) * sizeof moving);
    else if (to < i) memmove(&M.mods[to + 1], &M.mods[to], (size_t)(i - to) * sizeof moving);
    M.mods[to] = moving;
    return to;
}

FW_API int32_t FW_CALL fw_mod_find(const char *id)
{
    FW_CHECK_INIT(-1);
    for (int32_t i = 0; id && i < M.count; i++) if (!strcmp(M.mods[i].id, id)) return i;
    return -1;
}

FW_API int32_t FW_CALL fw_mods_apply(void)
{
    FW_CHECK_INIT(0);
    for (int32_t i = 0; i < M.nmounted; i++) fw_pack_unmount(M.mounted[i]);
    M.nmounted = 0;
    for (int32_t i = 0; i < M.count; i++) {
        const Mod *m = &M.mods[i];
        if (!m->enabled) continue;
        FwBool ok = m->pack ? fw_pack_mount_priority(m->path, MOD_BASE + i)
                            : fw_pack_mount_folder(m->path, MOD_BASE + i);
        if (ok) snprintf(M.mounted[M.nmounted++], PATH_LEN, "%s", m->path);
        else {
            char msg[PATH_LEN + 64];
            snprintf(msg, sizeof msg, "mods: no se pudo montar '%s'", m->path);
            fw_log(FW_LOG_WARN, msg);
        }
    }
    return M.nmounted;
}

/* Un renglon por mod, en orden: "1 rojo" (activo) o "0 cueva" */
FW_API FwBool FW_CALL fw_mods_save_order(const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    size_t cap = (size_t)M.count * 72 + 1, n = 0;
    char *text = malloc(cap);
    if (!text) return FW_FALSE;
    text[0] = '\0';
    for (int32_t i = 0; i < M.count; i++)
        n += (size_t)snprintf(text + n, cap - n, "%d %s\n", M.mods[i].enabled ? 1 : 0, M.mods[i].id);
    FwBool ok = fw_file_write_text(path, text);
    free(text);
    return ok;
}

/* Los que estan en el archivo van primero y en ese orden; los nuevos
 * (que el archivo no conoce) quedan despues, activos. */
FW_API FwBool FW_CALL fw_mods_load_order(const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!path || !fw_file_exists(path)) return FW_FALSE;
    const char *text = fw_file_read_text(path);
    if (!text) return FW_FALSE;
    int32_t placed = 0;
    const char *p = text;
    while (*p) {
        int on = 0;
        char id[64];
        int used = 0;
        if (sscanf(p, "%d %63s%n", &on, id, &used) == 2) {
            int32_t i = fw_mod_find(id);
            if (i >= placed) {
                M.mods[i].enabled = on != 0;
                fw_mod_move(i, placed - i);
                placed++;
            }
        }
        const char *nl = strchr(p, '\n');
        if (!nl) break;
        p = nl + 1;
    }
    return FW_TRUE;
}
