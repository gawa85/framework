/* fw_video.c - Videos MPEG-1 (fw_video.h), con pl_mpeg (third_party, MIT).
 *
 * El archivo entero queda en memoria (sirve desde un paquete). Un
 * decodificador para el video: cada update avanza el reloj del video y
 * decodifica los cuadros que tocan; el ultimo se pasa a RGBA y a la
 * textura. El audio se decodifica entero al cargar (otro decodificador
 * sobre los mismos bytes) y se hace sonido desde el segundo en que esta
 * el video cada vez que arranca, asi pausar o saltar no lo desfasa. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#define PL_MPEG_IMPLEMENTATION
#include "pl_mpeg.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

typedef struct {
    plm_t     *plm;
    void      *bytes;
    size_t     size;
    FwTexture  tex;
    uint8_t   *rgba;
    int32_t    w, h;
    double     fps, duration, time;
    int32_t    frame;                    /* cuadros decodificados desde el principio */
    bool       playing, loop, ended;
    float      volume;
    float     *pcm;                      /* audio entero, intercalado */
    int32_t    pcm_frames, channels, rate;
    FwSound    sound;
    FwVoice    voice;
} Video;

static FwPool g_pool;

static void stop_audio(Video *v)
{
    if (v->voice) fw_voice_stop(v->voice);
    v->voice = FW_NONE;
    if (v->sound) fw_sound_free(v->sound);
    v->sound = FW_NONE;
}

static void destroy(void *item)
{
    Video *v = item;
    stop_audio(v);
    if (v->plm) plm_destroy(v->plm);
    if (v->tex) fw_texture_free(v->tex);
    fw__file_free(v->bytes);
    free(v->rgba);
    free(v->pcm);
    free(v);
}

static bool vi_init(void)     { fw__pool_init(&g_pool); return true; }
static void vi_shutdown(void) { fw__pool_clear(&g_pool, destroy); }
static void vi_debug_text(char *out, size_t size)
{
    snprintf(out, size, "videos: %u", (unsigned)fw__pool_live_count(&g_pool));
}

const FwSubsystem fw__video_subsystem = {
    .name = "video",
    .init = vi_init,
    .shutdown = vi_shutdown,
    .debug_text = vi_debug_text,
};

static Video *get(FwVideo h, const char *fn)
{
    FW_CHECK_INIT(NULL);
    Video *v = fw__pool_get(&g_pool, h);
    if (!v) fw__set_error("%s: video invalido (%u)", fn, (unsigned)h);
    return v;
}

static void show(Video *v, plm_frame_t *f)
{
    plm_frame_to_abgr(f, v->rgba, v->w * 4);           /* bytes A B G R = 0xRRGGBBAA */
    fw_texture_update(v->tex, v->rgba);
}

/* Audio desde el segundo t (el sonido se hace de nuevo cada vez) */
static void start_audio(Video *v)
{
    stop_audio(v);
    if (!v->pcm || !v->playing) return;
    int32_t from = (int32_t)(v->time * v->rate);
    if (from >= v->pcm_frames) return;
    v->sound = fw__sound_from_pcm(v->pcm + (size_t)from * (size_t)v->channels, v->pcm_frames - from,
                                  v->rate, v->channels);
    if (!v->sound) return;
    fw_sound_set_group(v->sound, FW_AUDIO_MUSIC);
    v->voice = fw_sound_play_ex(v->sound, v->volume, 0, 1, FW_FALSE);
}

static void decode_audio(Video *v)
{
    plm_t *a = plm_create_with_memory(v->bytes, v->size, FALSE);
    if (!a) return;
    if (plm_get_num_audio_streams(a) > 0) {
        plm_set_video_enabled(a, FALSE);
        plm_set_audio_enabled(a, TRUE);
        v->rate = plm_get_samplerate(a);
        v->channels = 2;                                /* pl_mpeg siempre da estereo intercalado */
        size_t cap = 0;
        plm_samples_t *s;
        while ((s = plm_decode_audio(a)) != NULL) {
            if ((size_t)(v->pcm_frames + (int32_t)s->count) > cap) {
                cap = cap ? cap * 2 : 65536;
                float *n = realloc(v->pcm, cap * 2 * sizeof *n);
                if (!n) break;
                v->pcm = n;
            }
            memcpy(v->pcm + (size_t)v->pcm_frames * 2, s->interleaved, s->count * 2 * sizeof(float));
            v->pcm_frames += (int32_t)s->count;
        }
        if (!v->pcm_frames) { free(v->pcm); v->pcm = NULL; }
    }
    plm_destroy(a);
}

FW_API FwVideo FW_CALL fw_video_load(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path || !*path) { fw__set_error("fw_video_load: ruta vacia"); return FW_NONE; }
    Video *v = calloc(1, sizeof *v);
    if (!v) { fw__set_error("fw_video_load: sin memoria"); return FW_NONE; }
    v->volume = 1;
    v->bytes = fw__file_load(path, &v->size);
    if (!v->bytes) { free(v); fw__set_error("fw_video_load: no se pudo leer '%s'", path); return FW_NONE; }
    v->plm = plm_create_with_memory(v->bytes, v->size, FALSE);
    if (!v->plm || !plm_has_headers(v->plm) || plm_get_num_video_streams(v->plm) < 1) {
        destroy(v);
        fw__set_error("fw_video_load: '%s' no es un video MPEG-1 (.mpg)", path);
        return FW_NONE;
    }
    plm_set_audio_enabled(v->plm, FALSE);
    v->w = plm_get_width(v->plm);
    v->h = plm_get_height(v->plm);
    v->fps = plm_get_framerate(v->plm);
    v->duration = plm_get_duration(v->plm) + (v->fps > 0 ? 1 / v->fps : 0);   /* hasta el fin del ultimo */
    v->rgba = malloc((size_t)v->w * (size_t)v->h * 4);
    if (v->rgba) {
        memset(v->rgba, 0xFF, (size_t)v->w * (size_t)v->h * 4);   /* pl_mpeg no toca el alfa */
        v->tex = fw_texture_from_pixels(v->w, v->h, v->rgba);
    }
    if (!v->tex) { destroy(v); fw__set_error("fw_video_load: sin memoria para '%s'", path); return FW_NONE; }
    plm_frame_t *f = plm_decode_video(v->plm);           /* el primer cuadro, para que se vea algo */
    if (f) { show(v, f); v->frame = 1; }
    decode_audio(v);
    FwVideo h = fw__pool_add(&g_pool, v);
    if (!h) { destroy(v); fw__set_error("fw_video_load: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_video_free(FwVideo h)
{
    Video *v = fw__pool_remove(&g_pool, h);
    if (v) destroy(v);
}

static void rewind_video(Video *v)
{
    plm_rewind(v->plm);
    v->time = 0;
    v->frame = 0;
    v->ended = false;
    plm_frame_t *f = plm_decode_video(v->plm);
    if (f) { show(v, f); v->frame = 1; }
}

FW_API void FW_CALL fw_video_play(FwVideo h)
{
    Video *v = get(h, __func__);
    if (!v || v->playing) return;
    if (v->ended) rewind_video(v);
    v->playing = true;
    start_audio(v);
}

FW_API void FW_CALL fw_video_pause(FwVideo h)
{
    Video *v = get(h, __func__);
    if (!v) return;
    v->playing = false;
    stop_audio(v);
}

FW_API void FW_CALL fw_video_stop(FwVideo h)
{
    Video *v = get(h, __func__);
    if (!v) return;
    v->playing = false;
    stop_audio(v);
    rewind_video(v);
}

FW_API void FW_CALL fw_video_seek(FwVideo h, float seconds)
{
    Video *v = get(h, __func__);
    if (!v) return;
    if (seconds < 0) seconds = 0;
    if (v->duration > 0 && seconds > v->duration) seconds = (float)v->duration;
    rewind_video(v);                                      /* desde el principio: queda exacto */
    int32_t target = (int32_t)(seconds * v->fps);
    plm_frame_t *last = NULL, *f;
    while (v->frame <= target && (f = plm_decode_video(v->plm)) != NULL) { last = f; v->frame++; }
    if (last) show(v, last);
    v->time = seconds;
    start_audio(v);
}

FW_API void FW_CALL fw_video_set_loop(FwVideo h, FwBool loop)
{
    Video *v = get(h, __func__);
    if (v) v->loop = loop != 0;
}

FW_API void FW_CALL fw_video_set_volume(FwVideo h, float volume)
{
    Video *v = get(h, __func__);
    if (!v) return;
    v->volume = volume < 0 ? 0 : volume > 1 ? 1 : volume;
    if (v->voice) fw_voice_set_volume(v->voice, v->volume);
}

/* El cuadro n se muestra desde el segundo n / fps */
FW_API void FW_CALL fw_video_update(FwVideo h, float dt)
{
    Video *v = get(h, __func__);
    if (!v || !v->playing || dt <= 0) return;
    v->time += dt;
    plm_frame_t *last = NULL;
    while (v->frame <= (int32_t)(v->time * v->fps)) {
        plm_frame_t *f = plm_decode_video(v->plm);
        if (!f) {
            if (v->loop && v->frame > 0) {
                double over = v->time - v->frame / v->fps;
                rewind_video(v);
                v->time = over > 0 ? over : 0;
                last = NULL;
                start_audio(v);
                continue;
            }
            v->playing = false;
            v->ended = true;
            v->time = v->frame / v->fps;
            if (v->time > v->duration) v->duration = v->time;
            stop_audio(v);
            break;
        }
        last = f;
        v->frame++;
    }
    if (last) show(v, last);
}

FW_API void FW_CALL fw_video_draw(FwVideo h, float x, float y, float w, float hh)
{
    Video *v = get(h, __func__);
    if (!v) return;
    if (w <= 0 || hh <= 0) { w = (float)v->w; hh = (float)v->h; }
    fw_draw_texture_ex(v->tex, 0, 0, 0, 0, x, y, w, hh, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

FW_API void FW_CALL fw_video_draw_fit(FwVideo h, float x, float y, float w, float hh)
{
    Video *v = get(h, __func__);
    if (!v || w <= 0 || hh <= 0) return;
    float sx = w / (float)v->w, sy = hh / (float)v->h;
    float s = sx < sy ? sx : sy;
    float dw = v->w * s, dh = v->h * s;
    float dx = x + (w - dw) / 2, dy = y + (hh - dh) / 2;
    FwColor black = fw_rgb(0, 0, 0);
    if (dy > y) { fw_fill_rect(x, y, w, dy - y, black); fw_fill_rect(x, dy + dh, w, y + hh - dy - dh, black); }
    if (dx > x) { fw_fill_rect(x, y, dx - x, hh, black); fw_fill_rect(dx + dw, y, x + w - dx - dw, hh, black); }
    fw_draw_texture_ex(v->tex, 0, 0, 0, 0, dx, dy, dw, dh, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

FW_API FwTexture FW_CALL fw_video_texture(FwVideo h)
{
    Video *v = get(h, __func__);
    return v ? v->tex : FW_NONE;
}

FW_API FwBool FW_CALL fw_video_playing(FwVideo h)  { Video *v = get(h, __func__); return v && v->playing; }
FW_API FwBool FW_CALL fw_video_finished(FwVideo h) { Video *v = get(h, __func__); return v && v->ended; }
FW_API float  FW_CALL fw_video_time(FwVideo h)     { Video *v = get(h, __func__); return v ? (float)v->time : 0; }
FW_API float  FW_CALL fw_video_duration(FwVideo h) { Video *v = get(h, __func__); return v ? (float)v->duration : 0; }
FW_API float  FW_CALL fw_video_fps(FwVideo h)      { Video *v = get(h, __func__); return v ? (float)v->fps : 0; }
FW_API int32_t FW_CALL fw_video_width(FwVideo h)   { Video *v = get(h, __func__); return v ? v->w : 0; }
FW_API int32_t FW_CALL fw_video_height(FwVideo h)  { Video *v = get(h, __func__); return v ? v->h : 0; }
FW_API int32_t FW_CALL fw_video_frame(FwVideo h)   { Video *v = get(h, __func__); return v ? v->frame : 0; }
FW_API FwBool FW_CALL fw_video_has_audio(FwVideo h) { Video *v = get(h, __func__); return v && v->pcm; }
