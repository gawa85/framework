/* fw_rewind.c - Rebobinar (fw_rewind.h).
 * Un anillo de filas de numeros: cap filas de n valores, mas el estado del
 * azar de cada una. pos es la fila que se esta mirando; grabar despues de
 * volver borra las de adelante. */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FPS 60

static struct {
    bool      on;
    int32_t   cap, n;
    double   *rows;                 /* cap * n */
    uint32_t *seeds;
    double   *live;                 /* la fila de ahora (set/get) */
    int32_t   head, count, pos;
} W;

static int32_t slot(int32_t i) { return (W.head + i) % W.cap; }

static void load(void)
{
    if (W.pos < 0) return;
    int32_t s = slot(W.pos);
    memcpy(W.live, W.rows + (size_t)s * (size_t)W.n, sizeof(double) * (size_t)W.n);
    fw_random_seed(W.seeds[s]);
}

static void release(void)
{
    free(W.rows); free(W.seeds); free(W.live);
    memset(&W, 0, sizeof W);
    W.pos = -1;
}

static bool rw_init(void) { release(); return true; }
static void rw_shutdown(void) { release(); }

static void rw_debug_text(char *out, size_t size)
{
    if (!W.on) return;
    snprintf(out, size, "rebobinar: %d/%d frames, en %d", (int)W.count, (int)W.cap, (int)W.pos);
}

const FwSubsystem fw__rewind_subsystem = {
    .name = "rewind",
    .init = rw_init,
    .shutdown = rw_shutdown,
    .debug_text = rw_debug_text,
};

FW_API FwBool FW_CALL fw_rewind_start(float seconds, int32_t values)
{
    FW_CHECK_INIT(FW_FALSE);
    if (seconds <= 0 || seconds > 600 || values <= 0 || values > 100000) {
        fw__set_error("fw_rewind_start: entre 0 y 600 segundos, y al menos un numero");
        return FW_FALSE;
    }
    int32_t cap = (int32_t)(seconds * FPS + 0.5f);
    if (cap < 2) cap = 2;
    if ((double)cap * values > 64.0 * 1024 * 1024 / sizeof(double)) {
        fw__set_error("fw_rewind_start: muy grande (%d frames x %d numeros)", (int)cap, (int)values);
        return FW_FALSE;
    }
    release();
    W.rows = calloc((size_t)cap * (size_t)values, sizeof(double));
    W.seeds = calloc((size_t)cap, sizeof(uint32_t));
    W.live = calloc((size_t)values, sizeof(double));
    if (!W.rows || !W.seeds || !W.live) { release(); fw__set_error("fw_rewind_start: sin memoria"); return FW_FALSE; }
    W.cap = cap;
    W.n = values;
    W.on = true;
    return FW_TRUE;
}

FW_API void   FW_CALL fw_rewind_stop(void)    { FW_CHECK_INIT_VOID(); release(); }
FW_API FwBool FW_CALL fw_rewind_running(void) { FW_CHECK_INIT(FW_FALSE); return W.on; }
FW_API void   FW_CALL fw_rewind_clear(void)   { FW_CHECK_INIT_VOID(); W.head = W.count = 0; W.pos = -1; }

FW_API void FW_CALL fw_rewind_set(int32_t index, double value)
{
    FW_CHECK_INIT_VOID();
    if (!W.on || index < 0 || index >= W.n) { fw__set_error("fw_rewind_set: indice %d fuera de 0..%d", (int)index, (int)W.n - 1); return; }
    W.live[index] = value;
}

FW_API double FW_CALL fw_rewind_get(int32_t index)
{
    FW_CHECK_INIT(0);
    if (!W.on || index < 0 || index >= W.n) return 0;
    return W.live[index];
}

FW_API void FW_CALL fw_rewind_record(void)
{
    FW_CHECK_INIT_VOID();
    if (!W.on) { fw__set_error("fw_rewind_record: falta fw_rewind_start"); return; }
    if (W.pos < W.count - 1) W.count = W.pos + 1;             /* se habia vuelto: el futuro se borra */
    if (W.count == W.cap) { W.head = (W.head + 1) % W.cap; W.count--; }
    int32_t s = slot(W.count);
    memcpy(W.rows + (size_t)s * (size_t)W.n, W.live, sizeof(double) * (size_t)W.n);
    W.seeds[s] = fw_random_state();
    W.count++;
    W.pos = W.count - 1;
}

FW_API int32_t FW_CALL fw_rewind_back(int32_t frames)
{
    FW_CHECK_INIT(0);
    if (!W.on || W.pos <= 0 || frames <= 0) return 0;
    int32_t m = frames < W.pos ? frames : W.pos;
    W.pos -= m;
    load();
    return m;
}

FW_API int32_t FW_CALL fw_rewind_forward(int32_t frames)
{
    FW_CHECK_INIT(0);
    if (!W.on || W.pos < 0 || frames <= 0) return 0;
    int32_t left = W.count - 1 - W.pos;
    int32_t m = frames < left ? frames : left;
    W.pos += m;
    if (m) load();
    return m;
}

FW_API FwBool FW_CALL fw_rewind_at_end(void) { FW_CHECK_INIT(FW_TRUE); return W.pos == W.count - 1; }

FW_API double FW_CALL fw_rewind_peek(int32_t frames_ago, int32_t index)
{
    FW_CHECK_INIT(0);
    if (!W.on || W.pos < 0 || index < 0 || index >= W.n || frames_ago < 0) return 0;
    int32_t i = W.pos - frames_ago;
    if (i < 0) i = 0;                                          /* mas atras no hay: el mas viejo */
    return W.rows[(size_t)slot(i) * (size_t)W.n + (size_t)index];
}

FW_API int32_t FW_CALL fw_rewind_count(void)    { FW_CHECK_INIT(0); return W.count; }
FW_API int32_t FW_CALL fw_rewind_position(void) { FW_CHECK_INIT(-1); return W.on ? W.pos : -1; }
FW_API float   FW_CALL fw_rewind_seconds(void)  { FW_CHECK_INIT(0); return W.pos > 0 ? (float)W.pos / FPS : 0; }
