/* fw_music.c - Musica: una a la vez, con fundidos y cruces.
 *
 * El backend da FW_MUSIC_CHANNELS pistas que solo saben reproducir; los
 * fundidos los hace el nucleo moviendo el volumen de cada pista frame a frame
 * (con tiempo real: la pausa del juego no congela la musica). Cruzar = la
 * actual baja en una pista mientras la nueva sube en la otra.          */
#include "fw_internal.h"
#include "fw_handles.h"
#include <stdio.h>

typedef struct { FwMusic music; float level, target, speed; bool on; } Channel;

static FwPool  g_music;
static Channel C[FW_MUSIC_CHANNELS];
static int32_t g_cur;
static bool    g_paused;
static char    g_silent;
#define SILENT ((void *)&g_silent)

#define A (fw__ctx.audio)
#define SELF (fw__ctx.backend->self)

float fw__audio_group(int32_t group);   /* fw_audio.c */

static void apply(int32_t ch)
{
    if (A && C[ch].on) A->music_volume(SELF, ch, C[ch].level * fw__audio_group(FW_AUDIO_MUSIC));
}

void fw__music_group_changed(void) { for (int32_t i = 0; i < FW_MUSIC_CHANNELS; i++) apply(i); }

static void stop_channel(int32_t ch)
{
    if (C[ch].on && A) A->music_stop(SELF, ch);
    C[ch] = (Channel){ 0 };
}

static void free_music(void *item) { if (item != SILENT && A) A->music_free(SELF, item); }

static void music_begin_frame(void)
{
    if (g_paused) return;
    float dt = fw_delta_unscaled();
    for (int32_t i = 0; i < FW_MUSIC_CHANNELS; i++) {
        Channel *c = &C[i];
        if (!c->on) continue;
        if (A && !A->music_playing(SELF, i)) { stop_channel(i); continue; }   /* termino sola */
        if (c->level != c->target) {
            float step = c->speed > 0 ? c->speed * dt : 1.0f;
            c->level = c->level < c->target ? (c->level + step > c->target ? c->target : c->level + step)
                                            : (c->level - step < c->target ? c->target : c->level - step);
            apply(i);
            if (c->level == 0 && c->target == 0) stop_channel(i);
        }
    }
}

static bool music_init(void)
{
    fw__pool_init(&g_music);
    for (int32_t i = 0; i < FW_MUSIC_CHANNELS; i++) C[i] = (Channel){ 0 };
    g_cur = 0; g_paused = false;
    return true;
}

static void music_shutdown(void)
{
    for (int32_t i = 0; i < FW_MUSIC_CHANNELS; i++) stop_channel(i);
    fw__pool_clear(&g_music, free_music);
}

static void music_debug_text(char *out, size_t size)
{
    snprintf(out, size, "musica: %s (%.0f%% / %.0f%%)", g_paused ? "pausa" : C[g_cur].on ? "sonando" : "nada",
             (double)(C[0].level * 100), (double)(C[1].level * 100));
}

const FwSubsystem fw__music_subsystem = {
    .name = "music",
    .init = music_init,
    .shutdown = music_shutdown,
    .begin_frame = music_begin_frame,
    .debug_text = music_debug_text,
};

FW_API FwMusic FW_CALL fw_music_load(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path) { fw__set_error("fw_music_load: ruta vacia"); return FW_NONE; }
    void *m = A ? fw__audio_open(path, true) : SILENT;
    if (!m) return FW_NONE;
    FwMusic h = fw__pool_add(&g_music, m);
    if (!h) { free_music(m); fw__set_error("fw_music_load: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_music_free(FwMusic music)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; i < FW_MUSIC_CHANNELS; i++) if (C[i].on && C[i].music == music) stop_channel(i);
    void *m = fw__pool_remove(&g_music, music);
    if (m) free_music(m);
}

/* Arranca 'music' en el canal ch subiendo de 'from' a 1 en 'seconds' */
static void start(int32_t ch, FwMusic music, void *m, FwBool loop, float seconds)
{
    stop_channel(ch);
    C[ch] = (Channel){ .music = music, .level = seconds > 0 ? 0.0f : 1.0f, .target = 1, .speed = seconds > 0 ? 1.0f / seconds : 0, .on = true };
    A->music_play(SELF, ch, m, loop);
    if (g_paused) A->music_pause(SELF, ch, FW_TRUE);
    apply(ch);
}

static void *get_music(FwMusic music, const char *fn)
{
    void *m = fw__pool_get(&g_music, music);
    if (!m) fw__set_error("%s: musica invalida (%u)", fn, (unsigned)music);
    return m;
}

FW_API void FW_CALL fw_music_play(FwMusic music, FwBool loop, float fade_in_seconds)
{
    FW_CHECK_INIT_VOID();
    void *m = get_music(music, "fw_music_play");
    if (!m || m == SILENT || !A) return;
    for (int32_t i = 0; i < FW_MUSIC_CHANNELS; i++) stop_channel(i);
    start(g_cur, music, m, loop, fade_in_seconds);
}

FW_API void FW_CALL fw_music_crossfade(FwMusic music, FwBool loop, float seconds)
{
    FW_CHECK_INIT_VOID();
    void *m = get_music(music, "fw_music_crossfade");
    if (!m || m == SILENT || !A) return;
    if (C[g_cur].on && C[g_cur].music == music && C[g_cur].target > 0) return;   /* ya suena */
    if (seconds <= 0 || !C[g_cur].on) { fw_music_play(music, loop, seconds); return; }
    C[g_cur].target = 0;
    C[g_cur].speed = 1.0f / seconds;
    g_cur = (g_cur + 1) % FW_MUSIC_CHANNELS;
    start(g_cur, music, m, loop, seconds);
}

FW_API void FW_CALL fw_music_stop(float fade_out_seconds)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; i < FW_MUSIC_CHANNELS; i++) {
        if (!C[i].on) continue;
        if (fade_out_seconds > 0) { C[i].target = 0; C[i].speed = 1.0f / fade_out_seconds; }
        else stop_channel(i);
    }
}

static void pause_all(bool p)
{
    g_paused = p;
    for (int32_t i = 0; i < FW_MUSIC_CHANNELS; i++) if (C[i].on && A) A->music_pause(SELF, i, p);
}
FW_API void FW_CALL fw_music_pause(void)  { FW_CHECK_INIT_VOID(); pause_all(true); }
FW_API void FW_CALL fw_music_resume(void) { FW_CHECK_INIT_VOID(); pause_all(false); }
FW_API void FW_CALL fw_music_set_volume(float volume) { fw_audio_set_group_volume(FW_AUDIO_MUSIC, volume); }

FW_API FwBool FW_CALL fw_music_is_playing(void)
{
    FW_CHECK_INIT(FW_FALSE);
    return C[g_cur].on && C[g_cur].target > 0 && !g_paused;
}

FW_API FwMusic FW_CALL fw_music_current(void)
{
    FW_CHECK_INIT(FW_NONE);
    return C[g_cur].on && C[g_cur].target > 0 ? C[g_cur].music : FW_NONE;
}
