/* fw_time.c - Subsistema de tiempo: ritmo de frames, delta, FPS. */
#include "fw_internal.h"

#define NS_PER_SEC 1000000000ull
#define MAX_DELTA  0.25f            /* evita saltos enormes tras un breakpoint */

static struct {
    uint64_t start_ns, last_ns, fps_window_ns;
    int32_t  fps_frames, fps, target_fps;
    int64_t  frame_count;
    float    delta, scale, raw;
    bool     first;
} T;

static uint64_t now_ns(void)
{
    const FwBackend *b = fw__ctx.backend;
    return b->platform->ticks_ns(b->self);
}

static bool time_init(void)
{
    T.start_ns = T.last_ns = T.fps_window_ns = now_ns();
    T.fps_frames = T.fps = 0;
    T.frame_count = 0;
    T.delta = T.raw = 0.0f;
    T.scale = 1.0f;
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
    T.delta = raw * T.scale;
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

FW_API void FW_CALL fw_sleep_ms(int32_t ms)
{
    FW_CHECK_INIT_VOID();
    if (ms <= 0) return;
    const FwBackend *b = fw__ctx.backend;
    b->platform->delay_ns(b->self, (uint64_t)ms * 1000000ull);
}
