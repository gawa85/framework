/* fw_blackbox.c - Caja negra (fw_blackbox.h).
 * La grabacion es la de fw_replay (en memoria hasta que hace falta). Las
 * caidas y los cuelgues los atrapa el backend (FwCrashApi) y llaman a
 * write_report; el texto se arma en un buffer fijo, sin pedir memoria, por
 * si la caida fue por memoria rota. */
#include "fw_internal.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define B (fw__ctx.backend)
#define CR (B ? B->crash : NULL)
#define MAX_NOTES 16

static struct {
    bool    running, own_rec, watching;
    char    folder[512];
    float   hang;
    char    notes[MAX_NOTES][2][96];
    int32_t nnotes;
    char   *pending;
    char    report[64 * 1024];
    char    stack[8192];
    char    path[640];
} BX;

static void path_of(const char *file, char *out, size_t cap) { snprintf(out, cap, "%s%s", BX.folder, file); }

static void load_pending(void)
{
    free(BX.pending);
    BX.pending = NULL;
    if (fw_replay_is_active()) return;                    /* la repeticion no depende de la vez anterior */
    char p[640];
    path_of("informe.txt", p, sizeof p);
    size_t size = 0;
    if (!B->platform->file_exists(B->self, p)) return;
    void *data = B->platform->load_file(B->self, p, &size);
    if (!data) return;
    BX.pending = malloc(size + 1);
    if (BX.pending) { memcpy(BX.pending, data, size); BX.pending[size] = 0; }
    B->platform->free_file(B->self, data);
}

/* En la carpeta de trabajo: junto al ejecutable si se abre con doble clic,
 * y junto al .py (no la carpeta de Python) si se corre desde ahi. */
static void default_folder(void) { snprintf(BX.folder, sizeof BX.folder, "cajanegra/"); }

static int add(int at, const char *fmt, ...)
{
    if (at >= (int)sizeof BX.report - 1) return at;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(BX.report + at, sizeof BX.report - (size_t)at, fmt, ap);
    va_end(ap);
    if (n < 0) return at;
    return at + n >= (int)sizeof BX.report ? (int)sizeof BX.report - 1 : at + n;
}

static void make_folder(void)
{
    if (B->platform->make_dir) B->platform->make_dir(B->self, BX.folder);
}

static bool write_report(const char *reason, const char *stack)
{
    int at = 0;
    int32_t t[6] = { 0 };
    if (B->platform->wall_clock) B->platform->wall_clock(B->self, t);
    at = add(at, "Caja negra de fw %s\n", fw_version());
    at = add(at, "Fecha: %04d-%02d-%02d %02d:%02d:%02d\n", t[0], t[1], t[2], t[3], t[4], t[5]);
    at = add(at, "Motivo: %s\n", reason && *reason ? reason : "(sin motivo)");
    at = add(at, "Frame: %lld (%.1f s de juego)\n", (long long)fw_frame_count(), fw_time());
    at = add(at, "Ultimo error: %s\n", fw_last_error()[0] ? fw_last_error() : "(ninguno)");
    for (int32_t i = 0; i < BX.nnotes; i++) at = add(at, "%s: %s\n", BX.notes[i][0], BX.notes[i][1]);
    at = add(at, "\nPila de llamadas (la de arriba es donde paso):\n%s", stack && *stack ? stack : "  (no disponible)\n");
    at = add(at, "\nUltimos mensajes:\n");
    int32_t n = fw__log_tail_count();
    if (!n) at = add(at, "  (ninguno)\n");
    for (int32_t i = 0; i < n; i++) at = add(at, "  %s\n", fw__log_tail(i));
    make_folder();
    char rec[640] = "";
    if (BX.own_rec) path_of("partida.rec", rec, sizeof rec);
    else snprintf(rec, sizeof rec, "%s", fw__record_path());
    if (*rec && fw__record_dump(rec))
        at = add(at, "\nPartida: %s\nPara repetirla hasta este momento: FW_REPLAY=\"%s\" y correr el juego.\n", rec, rec);
    else
        at = add(at, "\nPartida: no se grabo (fw_init con FW_INIT_BLACKBOX la graba desde el principio).\n");
    path_of("informe.txt", BX.path, sizeof BX.path);
    bool ok = B->platform->save_file(B->self, BX.path, BX.report, (size_t)at) != 0;
    fprintf(stderr, "[fw caja negra] %s: informe en %s\n", reason ? reason : "", BX.path);
    return ok;
}

static void on_crash(void *ud, const char *reason, const char *stack)
{
    (void)ud;
    write_report(reason, stack);
}

static void stop(void)
{
    if (!BX.running) return;
    if (CR) {
        if (BX.watching) CR->watch_stop(B->self);
        CR->uninstall(B->self);
    }
    if (BX.own_rec) fw__record_discard();                 /* termino bien: la grabacion no hace falta */
    BX.running = BX.own_rec = BX.watching = false;
}

static bool start(void)
{
    if (BX.running) return true;
    if (!BX.folder[0]) default_folder();
    if (!fw_replay_is_active()) make_folder();            /* ahora: despues de una caida puede no andar */
    BX.own_rec = false;
    if (!fw_replay_is_active() && !fw_record_is_active()) {
        char rec[640];
        path_of("partida.rec", rec, sizeof rec);
        BX.own_rec = fw_record_start(rec) != 0;
    }
    if (CR) {
        CR->install(B->self, on_crash, NULL);
        if (BX.hang > 0) BX.watching = CR->watch_start(B->self, BX.hang, on_crash, NULL) != 0;
    }
    BX.running = true;
    return true;
}

static bool bx_init(void)
{
    free(BX.pending);
    memset(&BX, 0, sizeof BX);
    BX.hang = 10;
    default_folder();
    load_pending();
    if (fw__ctx.flags & FW_INIT_BLACKBOX) start();
    return true;
}

static void bx_shutdown(void)
{
    stop();
    free(BX.pending);
    memset(&BX, 0, sizeof BX);
}

static void bx_begin_frame(void) { if (BX.watching) CR->watch_kick(B->self); }

const FwSubsystem fw__blackbox_subsystem = {
    .name = "blackbox",
    .init = bx_init,
    .shutdown = bx_shutdown,
    .begin_frame = bx_begin_frame,
};

/* ---- API ---------------------------------------------------------------------------- */
FW_API FwBool FW_CALL fw_blackbox_start(void) { FW_CHECK_INIT(FW_FALSE); return start(); }
FW_API void   FW_CALL fw_blackbox_stop(void)  { FW_CHECK_INIT_VOID(); stop(); }
FW_API FwBool FW_CALL fw_blackbox_running(void) { FW_CHECK_INIT(FW_FALSE); return BX.running; }

FW_API void FW_CALL fw_blackbox_set_folder(const char *folder)
{
    FW_CHECK_INIT_VOID();
    if (!folder || !*folder) { default_folder(); load_pending(); return; }
    size_t n = strlen(folder);
    bool slash = folder[n - 1] == '/' || folder[n - 1] == '\\';
    snprintf(BX.folder, sizeof BX.folder, "%s%s", folder, slash ? "" : "/");
    load_pending();
}

FW_API const char *FW_CALL fw_blackbox_folder(void) { FW_CHECK_INIT(""); return BX.folder; }

FW_API void FW_CALL fw_blackbox_set_hang_seconds(float seconds)
{
    FW_CHECK_INIT_VOID();
    BX.hang = seconds < 0 ? 0 : seconds;
    if (!BX.running || !CR) return;
    if (BX.watching) { CR->watch_stop(B->self); BX.watching = false; }
    if (BX.hang > 0) BX.watching = CR->watch_start(B->self, BX.hang, on_crash, NULL) != 0;
}

FW_API void FW_CALL fw_blackbox_note(const char *key, const char *value)
{
    FW_CHECK_INIT_VOID();
    if (!key || !*key) return;
    int32_t i = 0;
    while (i < BX.nnotes && strcmp(BX.notes[i][0], key)) i++;
    if (i == BX.nnotes) {
        if (BX.nnotes == MAX_NOTES) { fw__set_error("fw_blackbox_note: hasta %d notas", MAX_NOTES); return; }
        BX.nnotes++;
    }
    snprintf(BX.notes[i][0], sizeof BX.notes[i][0], "%s", key);
    snprintf(BX.notes[i][1], sizeof BX.notes[i][1], "%s", value ? value : "");
}

FW_API FwBool FW_CALL fw_blackbox_report(const char *reason)
{
    FW_CHECK_INIT(FW_FALSE);
    BX.stack[0] = 0;
    if (CR) CR->stack_here(B->self, BX.stack, (int32_t)sizeof BX.stack);
    make_folder();
    return write_report(reason, BX.stack);
}

FW_API FwBool      FW_CALL fw_blackbox_pending(void)      { FW_CHECK_INIT(FW_FALSE); return BX.pending != NULL; }
FW_API const char *FW_CALL fw_blackbox_pending_text(void) { FW_CHECK_INIT(""); return BX.pending ? BX.pending : ""; }

FW_API void FW_CALL fw_blackbox_dismiss(void)
{
    FW_CHECK_INIT_VOID();
    if (!BX.pending) return;
    char from[640], to[640];
    path_of("informe.txt", from, sizeof from);
    path_of("informe_visto.txt", to, sizeof to);
    B->platform->save_file(B->self, to, BX.pending, strlen(BX.pending));
    if (B->platform->remove_file) B->platform->remove_file(B->self, from);
    free(BX.pending);
    BX.pending = NULL;
}
