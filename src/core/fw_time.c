/* fw_time.c - Subsistema de tiempo: ritmo de frames, delta, FPS. */
#include "fw_internal.h"
#include <math.h>
#include <string.h>

#define NS_PER_SEC 1000000000ull
#define MAX_DELTA  0.25f            /* evita saltos enormes tras un breakpoint */

static struct {
    uint64_t start_ns, last_ns, fps_window_ns;
    int32_t  fps_frames, fps, target_fps;
    int64_t  frame_count;
    float    delta, scale, raw;
    float    freeze;                /* segundos reales que el juego queda quieto (impacto) */
    bool     first;
} T;

/* Tiempo fijo: la simulacion avanza en pasos iguales aunque los frames no lo sean */
#define MAX_STEPS 8                 /* por frame: si la PC no da abasto, se pierde tiempo (no se cuelga) */
static struct {
    float   step, acc, alpha;
    bool    used, open, once;       /* used: el juego llamo a fw_fixed_update este frame */
    int32_t steps;
    int64_t ticks;
} F;

bool fw__fixed_on(void) { return F.step > 0; }

static void run_fixed_hooks(void)
{
    int n;
    const FwSubsystem *const *subs = fw__subsystems(&n);
    for (int i = 0; i < n; i++) if (subs[i]->fixed_step) { fw__prof_push(i); subs[i]->fixed_step(F.step); fw__prof_pop(); }
}

/* Abre el proximo paso si hay tiempo acumulado */
static bool open_step(void)
{
    if (F.acc >= F.step && F.steps < MAX_STEPS) {
        F.acc -= F.step; F.steps++; F.ticks++; F.open = true;
        return true;
    }
    if (F.steps >= MAX_STEPS && F.acc >= F.step) F.acc = fmodf(F.acc, F.step);
    F.alpha = F.acc / F.step;
    return false;
}

static uint64_t now_ns(void)
{
    const FwBackend *b = fw__ctx.backend;
    return b->platform->ticks_ns(b->self);
}

static bool time_init(void)
{
    memset(&F, 0, sizeof F);
    F.alpha = 1;
    T.start_ns = T.last_ns = T.fps_window_ns = now_ns();
    T.fps_frames = T.fps = 0;
    T.frame_count = 0;
    T.delta = T.raw = 0.0f;
    T.scale = 1.0f;
    T.freeze = 0.0f;
    T.target_fps = 0;
    T.first = true;
    return true;
}

static void time_begin_frame(void)
{
    const FwBackend *b = fw__ctx.backend;
    uint64_t now = now_ns();

    if (T.target_fps > 0 && !T.first) {
        uint64_t frame_ns = NS_PER_SEC / (uint64_t)T.target_fps;
        uint64_t elapsed  = now - T.last_ns;
        if (elapsed < frame_ns) {
            b->platform->delay_ns(b->self, frame_ns - elapsed);
            now = now_ns();
        }
    }

    float raw = T.first ? 0.0f : (float)((double)(now - T.last_ns) / (double)NS_PER_SEC);
    if (raw > MAX_DELTA) raw = MAX_DELTA;
    raw = fw__replay_delta(raw);               /* grabando: se anota; repitiendo: el grabado */
    T.delta = raw * T.scale;
    if (T.freeze > 0.0f) {                     /* congelado: el juego no avanza, el reloj real si */
        T.freeze -= raw;
        T.delta = 0.0f;
    }
    T.raw = raw;
    T.last_ns = now;
    T.first = false;
    T.frame_count++;

    T.fps_frames++;
    if (now - T.fps_window_ns >= NS_PER_SEC) {
        T.fps = (int32_t)((double)T.fps_frames * NS_PER_SEC / (double)(now - T.fps_window_ns) + 0.5);
        T.fps_frames = 0;
        T.fps_window_ns = now;
    }

    F.once = false;
    if (F.step > 0) {
        if (F.open) { run_fixed_hooks(); F.open = false; }      /* paso que el juego dejo abierto */
        bool auto_mode = !F.used;                                /* el juego no usa fw_fixed_update: el motor avanza solo */
        F.used = false;
        F.steps = 0;
        F.acc += T.delta;
        if (auto_mode) { while (open_step()) { run_fixed_hooks(); F.open = false; } }
    }
}

const FwSubsystem fw__time_subsystem = {
    .name = "time",
    .init = time_init,
    .begin_frame = time_begin_frame,
};

FW_API float FW_CALL fw_delta(void) { FW_CHECK_INIT(0.0f); return T.delta; }
FW_API float FW_CALL fw_delta_unscaled(void) { FW_CHECK_INIT(0.0f); return T.raw; }

FW_API double FW_CALL fw_time(void)
{
    FW_CHECK_INIT(0.0);
    double game;
    if (fw__replay_clock(&game)) return game;   /* grabando o repitiendo: tiempo del juego */
    return (double)(now_ns() - T.start_ns) / (double)NS_PER_SEC;
}

FW_API int32_t FW_CALL fw_fps(void)         { FW_CHECK_INIT(0); return T.fps; }
FW_API int64_t FW_CALL fw_frame_count(void) { FW_CHECK_INIT(0); return T.frame_count; }

FW_API void FW_CALL fw_set_target_fps(int32_t fps)
{
    FW_CHECK_INIT_VOID();
    T.target_fps = fps > 0 ? fps : 0;
}

FW_API void FW_CALL fw_set_time_scale(float scale)
{
    FW_CHECK_INIT_VOID();
    T.scale = scale > 0.0f ? scale : 0.0f;
}

FW_API float FW_CALL fw_time_scale(void) { FW_CHECK_INIT(1.0f); return T.scale; }

FW_API void FW_CALL fw_time_freeze(float seconds)
{
    FW_CHECK_INIT_VOID();
    if (seconds > T.freeze) T.freeze = seconds;   /* dos impactos juntos: el mas largo */
}

FW_API FwBool FW_CALL fw_time_is_frozen(void) { FW_CHECK_INIT(FW_FALSE); return T.freeze > 0.0f; }

FW_API void FW_CALL fw_set_fixed_step(int32_t steps_per_second)
{
    FW_CHECK_INIT_VOID();
    F.step = steps_per_second > 0 ? 1.0f / (float)steps_per_second : 0.0f;
    F.acc = 0; F.open = false; F.alpha = 1; F.used = false;
}

FW_API FwBool FW_CALL fw_fixed_update(void)
{
    FW_CHECK_INIT(FW_FALSE);
    if (F.step <= 0) {                           /* sin tiempo fijo: una vez por frame */
        if (F.once) return FW_FALSE;
        F.once = true;
        F.ticks++;
        return FW_TRUE;
    }
    F.used = true;
    if (F.open) { run_fixed_hooks(); F.open = false; }   /* cierra el paso anterior: fisica, etc. */
    return open_step();
}

FW_API float   FW_CALL fw_fixed_delta(void) { FW_CHECK_INIT(0.0f); return F.step > 0 ? F.step : T.delta; }
FW_API float   FW_CALL fw_fixed_alpha(void) { FW_CHECK_INIT(1.0f); return F.step > 0 ? F.alpha : 1.0f; }
FW_API int64_t FW_CALL fw_fixed_tick(void)  { FW_CHECK_INIT(0); return F.ticks; }

FW_API void FW_CALL fw_sleep_ms(int32_t ms)
{
    FW_CHECK_INIT_VOID();
    if (ms <= 0) return;
    const FwBackend *b = fw__ctx.backend;
    b->platform->delay_ns(b->self, (uint64_t)ms * 1000000ull);
}
