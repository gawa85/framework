/* fw_tween.c - Curvas de easing y tweens (handles avanzados por fw). */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define PI_F 3.14159265358979f

static float bounce_out(float t)
{
    const float n = 7.5625f, d = 2.75f;
    if (t < 1 / d) return n * t * t;
    if (t < 2 / d) { t -= 1.5f / d; return n * t * t + 0.75f; }
    if (t < 2.5f / d) { t -= 2.25f / d; return n * t * t + 0.9375f; }
    t -= 2.625f / d;
    return n * t * t + 0.984375f;
}

FW_API float FW_CALL fw_ease(int32_t ease, float t)
{
    if (t <= 0) return 0;
    if (t >= 1) return 1;
    switch (ease) {
    case FW_EASE_IN_QUAD:      return t * t;
    case FW_EASE_OUT_QUAD:     return 1 - (1 - t) * (1 - t);
    case FW_EASE_IN_OUT_QUAD:  return t < 0.5f ? 2 * t * t : 1 - powf(-2 * t + 2, 2) / 2;
    case FW_EASE_IN_CUBIC:     return t * t * t;
    case FW_EASE_OUT_CUBIC:    return 1 - powf(1 - t, 3);
    case FW_EASE_IN_OUT_CUBIC: return t < 0.5f ? 4 * t * t * t : 1 - powf(-2 * t + 2, 3) / 2;
    case FW_EASE_IN_OUT_SINE:  return -(cosf(PI_F * t) - 1) / 2;
    case FW_EASE_OUT_BACK: {
        const float c1 = 1.70158f, c3 = c1 + 1;
        return 1 + c3 * powf(t - 1, 3) + c1 * powf(t - 1, 2);
    }
    case FW_EASE_OUT_ELASTIC:  return powf(2, -10 * t) * sinf((t * 10 - 0.75f) * (2 * PI_F / 3)) + 1;
    case FW_EASE_OUT_BOUNCE:   return bounce_out(t);
    default:                   return t;
    }
}

typedef struct Tween {
    float   from, to, dur, elapsed, delay, wait;
    int32_t ease, repeat;
} Tween;

static FwPool g_pool;

static void advance(void *item, void *ud)
{
    (void)ud;
    Tween *tw = item;
    float dt = fw_delta();
    if (tw->wait > 0) {                       /* demora inicial */
        tw->wait -= dt;
        if (tw->wait > 0) return;
        dt = -tw->wait;
        tw->wait = 0;
    }
    tw->elapsed += dt;
    float span = tw->repeat == FW_TWEEN_PINGPONG ? 2 * tw->dur : tw->dur;
    if (tw->repeat == FW_TWEEN_ONCE) { if (tw->elapsed > tw->dur) tw->elapsed = tw->dur; }
    else if (span > 0) tw->elapsed = fmodf(tw->elapsed, span);
}

static void tw_debug_text(char *out, size_t size) { snprintf(out, size, "tweens: %u", (unsigned)fw__pool_live_count(&g_pool)); }
static bool tw_init(void) { fw__pool_init(&g_pool); return true; }
static void tw_shutdown(void) { fw__pool_clear(&g_pool, free); }
static void tw_begin_frame(void) { fw__pool_each(&g_pool, advance, NULL); }

const FwSubsystem fw__tween_subsystem = {
    .name = "tween",
    .init = tw_init,
    .shutdown = tw_shutdown,
    .begin_frame = tw_begin_frame,
    .debug_text = tw_debug_text,
};

static Tween *get(FwTween h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Tween *t = fw__pool_get(&g_pool, h);
    if (!t) fw__set_error("%s: tween invalido (%u)", fn, (unsigned)h);
    return t;
}

FW_API FwTween FW_CALL fw_tween_create(float from, float to, float seconds, int32_t ease, int32_t repeat)
{
    FW_CHECK_INIT(FW_NONE);
    Tween *t = calloc(1, sizeof *t);
    if (!t) { fw__set_error("fw_tween_create: sin memoria"); return FW_NONE; }
    t->from = from; t->to = to; t->dur = seconds > 0 ? seconds : 0;
    t->ease = ease; t->repeat = repeat;
    FwTween h = fw__pool_add(&g_pool, t);
    if (!h) { free(t); fw__set_error("fw_tween_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_tween_free(FwTween h) { FW_CHECK_INIT_VOID(); free(fw__pool_remove(&g_pool, h)); }

FW_API float FW_CALL fw_tween_progress(FwTween h)
{
    Tween *t = get(h, "fw_tween_progress");
    if (!t) return 0;
    if (t->dur <= 0) return 1;
    float p = t->elapsed / t->dur;
    if (t->repeat == FW_TWEEN_PINGPONG && p > 1) p = 2 - p;    /* de vuelta */
    return p < 0 ? 0 : p > 1 ? 1 : p;
}

FW_API float FW_CALL fw_tween_value(FwTween h)
{
    Tween *t = get(h, "fw_tween_value");
    if (!t) return 0;
    return t->from + (t->to - t->from) * fw_ease(t->ease, fw_tween_progress(h));
}

FW_API FwBool FW_CALL fw_tween_done(FwTween h)
{
    Tween *t = get(h, "fw_tween_done");
    return t && t->repeat == FW_TWEEN_ONCE && t->wait <= 0 && t->elapsed >= t->dur;
}

FW_API void FW_CALL fw_tween_restart(FwTween h)
{
    Tween *t = get(h, "fw_tween_restart");
    if (t) { t->elapsed = 0; t->wait = t->delay; }
}

FW_API void FW_CALL fw_tween_set_delay(FwTween h, float seconds)
{
    Tween *t = get(h, "fw_tween_set_delay");
    if (t) { t->delay = seconds > 0 ? seconds : 0; t->wait = t->delay; t->elapsed = 0; }
}

FW_API void FW_CALL fw_tween_set_range(FwTween h, float from, float to)
{
    Tween *t = get(h, "fw_tween_set_range");
    if (t) { t->from = from; t->to = to; t->elapsed = 0; t->wait = t->delay; }
}
