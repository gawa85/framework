/* fw_audio.c - Subsistema de audio: handles de sonidos/musica y volumenes.
 *
 * Sin dispositivo de audio (o con FW_INIT_NO_AUDIO / backend null) todo sigue
 * funcionando EN SILENCIO: las cargas devuelven handles validos y reproducir
 * no hace nada. Asi el juego no necesita "if hay_audio" por todos lados.  */
#include "fw_internal.h"
#include "fw_handles.h"

static FwPool  g_sounds, g_music;
static float   g_master = 1.0f;
static char    g_silent;                     /* item ficticio del modo silencioso */
#define SILENT ((void *)&g_silent)

#define A (fw__ctx.audio)
#define SELF (fw__ctx.backend->self)

static void free_sound(void *item) { if (item != SILENT && A) A->sound_free(SELF, item); }
static void free_music(void *item) { if (item != SILENT && A) A->music_free(SELF, item); }

static bool audio_init(void)
{
    fw__pool_init(&g_sounds);
    fw__pool_init(&g_music);
    g_master = 1.0f;
    return true;
}

static void audio_shutdown(void)
{
    if (A) A->music_stop(SELF, 0);
    fw__pool_clear(&g_sounds, free_sound);
    fw__pool_clear(&g_music, free_music);
}

const FwSubsystem fw__audio_subsystem = {
    .name = "audio",
    .init = audio_init,
    .shutdown = audio_shutdown,
};

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

/* ==== Volumen general ===================================================== */
FW_API void FW_CALL fw_audio_set_master_volume(float volume)
{
    FW_CHECK_INIT_VOID();
    g_master = clamp01(volume);
    if (A) A->master_volume(SELF, g_master);
}

FW_API float FW_CALL fw_audio_master_volume(void) { FW_CHECK_INIT(0.0f); return g_master; }

/* ==== Efectos ============================================================= */
FW_API FwSound FW_CALL fw_sound_load(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path) { fw__set_error("fw_sound_load: ruta vacia"); return FW_NONE; }
    void *s = A ? A->sound_load(SELF, path) : SILENT;
    if (!s) return FW_NONE;
    FwSound h = fw__pool_add(&g_sounds, s);
    if (!h) { free_sound(s); fw__set_error("fw_sound_load: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_sound_free(FwSound sound)
{
    FW_CHECK_INIT_VOID();
    void *s = fw__pool_remove(&g_sounds, sound);
    if (s) free_sound(s);
}

FW_API FwVoice FW_CALL fw_sound_play_ex(FwSound sound, float volume, float pan, float pitch, FwBool loop)
{
    FW_CHECK_INIT(FW_NONE);
    void *s = fw__pool_get(&g_sounds, sound);
    if (!s) { fw__set_error("fw_sound_play: sonido invalido (%u)", (unsigned)sound); return FW_NONE; }
    if (s == SILENT) return FW_NONE;
    return (FwVoice)A->sound_play(SELF, s, volume, pan, pitch, loop);
}

FW_API FwVoice FW_CALL fw_sound_play(FwSound sound) { return fw_sound_play_ex(sound, 1.0f, 0.0f, 1.0f, FW_FALSE); }

FW_API void FW_CALL fw_voice_stop(FwVoice voice)
{
    FW_CHECK_INIT_VOID();
    if (A && voice) A->voice_stop(SELF, (int32_t)voice);
}

FW_API void FW_CALL fw_voice_set_volume(FwVoice voice, float volume)
{
    FW_CHECK_INIT_VOID();
    if (A && voice) A->voice_volume(SELF, (int32_t)voice, volume < 0 ? 0 : volume);
}

FW_API FwBool FW_CALL fw_voice_is_playing(FwVoice voice)
{
    FW_CHECK_INIT(FW_FALSE);
    return A && voice && A->voice_playing(SELF, (int32_t)voice);
}

FW_API void FW_CALL fw_sound_stop_all(void)
{
    FW_CHECK_INIT_VOID();
    if (A) A->stop_all_sounds(SELF);
}

/* ==== Musica ============================================================== */
FW_API FwMusic FW_CALL fw_music_load(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path) { fw__set_error("fw_music_load: ruta vacia"); return FW_NONE; }
    void *m = A ? A->music_load(SELF, path) : SILENT;
    if (!m) return FW_NONE;
    FwMusic h = fw__pool_add(&g_music, m);
    if (!h) { free_music(m); fw__set_error("fw_music_load: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_music_free(FwMusic music)
{
    FW_CHECK_INIT_VOID();
    void *m = fw__pool_remove(&g_music, music);
    if (m) free_music(m);
}

FW_API void FW_CALL fw_music_play(FwMusic music, FwBool loop, float fade_in_seconds)
{
    FW_CHECK_INIT_VOID();
    void *m = fw__pool_get(&g_music, music);
    if (!m) { fw__set_error("fw_music_play: musica invalida (%u)", (unsigned)music); return; }
    if (m != SILENT) A->music_play(SELF, m, loop, fade_in_seconds);
}

FW_API void   FW_CALL fw_music_stop(float fade_out_seconds) { FW_CHECK_INIT_VOID(); if (A) A->music_stop(SELF, fade_out_seconds); }
FW_API void   FW_CALL fw_music_pause(void)  { FW_CHECK_INIT_VOID(); if (A) A->music_pause(SELF, FW_TRUE); }
FW_API void   FW_CALL fw_music_resume(void) { FW_CHECK_INIT_VOID(); if (A) A->music_pause(SELF, FW_FALSE); }
FW_API void   FW_CALL fw_music_set_volume(float volume) { FW_CHECK_INIT_VOID(); if (A) A->music_volume(SELF, volume < 0 ? 0 : volume); }
FW_API FwBool FW_CALL fw_music_is_playing(void) { FW_CHECK_INIT(FW_FALSE); return A && A->music_playing(SELF); }
