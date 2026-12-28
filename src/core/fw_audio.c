/* fw_audio.c - Efectos: handles de sonidos, grupos de volumen, variacion,
 * limite de voces y sonido en el espacio. La musica esta en fw_music.c.
 *
 * Sin dispositivo de audio (o con FW_INIT_NO_AUDIO / backend null) todo sigue
 * funcionando EN SILENCIO: las cargas devuelven handles validos y reproducir
 * no hace nada. Asi el juego no necesita "if hay_audio" por todos lados.
 *
 * El nucleo recuerda las voces que lanzo (volumen base, grupo, posicion) y
 * recalcula su volumen final = base * grupo * distancia cuando algo cambia.
 * El backend solo sabe reproducir: no conoce grupos ni oyentes.          */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_TRACKED 64

typedef struct Sound {
    void   *data;                    /* del backend (o SILENT) */
    int32_t group, max_voices;
    float   pitch_var, vol_var;
} Sound;

typedef struct Track {
    FwVoice voice;
    FwSound sound;
    int32_t group;
    float   base, pan, x, y;
    bool    positional;
} Track;

static FwPool  g_sounds;
static float   g_master = 1.0f;
static float   g_group[FW_AUDIO_GROUPS];
static Track   g_tracks[MAX_TRACKED];
static int32_t g_ntracks;
static struct { bool fixed; float x, y, range; } L;
static struct { float reverb, room, muffle; bool hooked; } FX;
/* Azar propio: el sonido no debe cambiar el azar del juego (las partidas
 * grabadas se repiten igual con o sin parlantes). */
static uint32_t g_rng = 0x2545F491u;

static float audio_random(float min, float max)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return min + (max - min) * ((g_rng >> 8) * (1.0f / 16777216.0f));
}

float fw__audio_random(float min, float max) { return audio_random(min, max); }
static char    g_silent;
#define SILENT ((void *)&g_silent)

#define A (fw__ctx.audio)
#define SELF (fw__ctx.backend->self)

void fw__music_group_changed(void);     /* fw_music.c */

static void free_sound(void *item)
{
    Sound *s = item;
    if (s->data != SILENT && A) A->sound_free(SELF, s->data);
    free(s);
}

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

/* ---- Espacio ---------------------------------------------------------------- */
static void listener(float *x, float *y)
{
    if (L.fixed) { *x = L.x; *y = L.y; }
    else { *x = fw_camera_x(); *y = fw_camera_y(); }
}

void  fw__audio_listener(float *x, float *y) { listener(x, y); }
float fw__audio_range(void) { return L.range; }

static float distance_gain(const Track *t)
{
    if (!t->positional) return 1.0f;
    float lx, ly;
    listener(&lx, &ly);
    float d = sqrtf((t->x - lx) * (t->x - lx) + (t->y - ly) * (t->y - ly));
    float g = clamp01(1.0f - d / L.range);
    return g * g;                                    /* cae mas natural que lineal */
}

static float space_pan(const Track *t)
{
    if (!t->positional) return t->pan;
    float lx, ly;
    listener(&lx, &ly);
    float p = (t->x - lx) / (L.range * 0.5f);
    return (p < -1 ? -1 : p > 1 ? 1 : p) * 0.8f;     /* nunca en un solo oido */
}

float fw__audio_duck_gain(int32_t group);          /* fw_audio_live.c */

static float final_gain(const Track *t)
{
    return t->base * g_group[t->group] * fw__audio_duck_gain(t->group) * distance_gain(t);
}

static void apply(const Track *t)
{
    if (!A) return;
    A->voice_volume(SELF, (int32_t)t->voice, final_gain(t));
    if (t->positional && A->voice_pan) A->voice_pan(SELF, (int32_t)t->voice, space_pan(t));
}

static Track *track_of(FwVoice v)
{
    for (int32_t i = 0; i < g_ntracks; i++) if (g_tracks[i].voice == v) return &g_tracks[i];
    return NULL;
}

/* Saca las voces que ya terminaron; actualiza las que estan en el espacio. */
static void audio_begin_frame(void)
{
    if (!A) return;
    for (int32_t i = 0; i < g_ntracks;) {
        Track *t = &g_tracks[i];
        if (!A->voice_playing(SELF, (int32_t)t->voice)) { *t = g_tracks[--g_ntracks]; continue; }
        if (t->positional) apply(t);
        i++;
    }
}

static bool audio_init(void)
{
    fw__pool_init(&g_sounds);
    g_master = 1.0f;
    for (int i = 0; i < FW_AUDIO_GROUPS; i++) g_group[i] = 1.0f;
    g_ntracks = 0;
    L.fixed = false; L.range = 400;
    FX.reverb = 0; FX.room = 0.5f; FX.muffle = 0; FX.hooked = false;
    g_rng = 0x2545F491u;
    fw__fx_set(0, 0.5f, 0);
    return true;
}

static void audio_shutdown(void)
{
    if (A && FX.hooked && A->set_sfx_filter) A->set_sfx_filter(SELF, NULL, NULL);
    FX.hooked = false;
    fw__pool_clear(&g_sounds, free_sound);
    g_ntracks = 0;
}

static void audio_debug_text(char *out, size_t size)
{
    snprintf(out, size, "audio: %s, %d voces, %u sonidos, eco %.2f, apagado %.2f", A ? "si" : "silencio",
             (int)g_ntracks, (unsigned)fw__pool_live_count(&g_sounds), FX.reverb, FX.muffle);
}

const FwSubsystem fw__audio_subsystem = {
    .name = "audio",
    .init = audio_init,
    .shutdown = audio_shutdown,
    .begin_frame = audio_begin_frame,
    .debug_text = audio_debug_text,
};

/* ==== Volumen general y grupos ============================================= */
FW_API void FW_CALL fw_audio_set_master_volume(float volume)
{
    FW_CHECK_INIT_VOID();
    g_master = clamp01(volume);
    if (A) A->master_volume(SELF, g_master);
}

FW_API float FW_CALL fw_audio_master_volume(void) { FW_CHECK_INIT(0.0f); return g_master; }

static bool valid_group(int32_t g, const char *fn)
{
    if (g >= 0 && g < FW_AUDIO_GROUPS) return true;
    fw__set_error("%s: grupo invalido %d (0..%d)", fn, (int)g, FW_AUDIO_GROUPS - 1);
    return false;
}

FW_API void FW_CALL fw_audio_set_group_volume(int32_t group, float volume)
{
    FW_CHECK_INIT_VOID();
    if (!valid_group(group, "fw_audio_set_group_volume")) return;
    g_group[group] = volume < 0 ? 0 : volume;
    for (int32_t i = 0; i < g_ntracks; i++) if (g_tracks[i].group == group) apply(&g_tracks[i]);
    if (group == FW_AUDIO_MUSIC) fw__music_group_changed();
}

FW_API float FW_CALL fw_audio_group_volume(int32_t group)
{
    FW_CHECK_INIT(0.0f);
    return group >= 0 && group < FW_AUDIO_GROUPS ? g_group[group] : 0.0f;
}

float fw__audio_group(int32_t group)
{
    return group >= 0 && group < FW_AUDIO_GROUPS ? g_group[group] * fw__audio_duck_gain(group) : 1.0f;
}

/* fw_audio_live.c: la musica que baja sola y los filtros de cada voz */
void fw__audio_reapply_group(int32_t group)
{
    for (int32_t i = 0; i < g_ntracks; i++) if (g_tracks[i].group == group) apply(&g_tracks[i]);
    if (group == FW_AUDIO_MUSIC) fw__music_group_changed();
}

bool fw__audio_group_playing(int32_t group)
{
    for (int32_t i = 0; i < g_ntracks; i++) if (g_tracks[i].group == group) return true;
    return false;
}

bool fw__audio_voice_known(FwVoice voice) { return track_of(voice) != NULL; }

/* ==== Oyente ================================================================ */
FW_API void FW_CALL fw_audio_set_listener(float x, float y) { FW_CHECK_INIT_VOID(); L.fixed = true; L.x = x; L.y = y; }
FW_API void FW_CALL fw_audio_listener_auto(void) { FW_CHECK_INIT_VOID(); L.fixed = false; }
FW_API void FW_CALL fw_audio_set_hearing_range(float px) { FW_CHECK_INIT_VOID(); L.range = px > 1 ? px : 1; }

/* ==== Sala: eco y sonido apagado ============================================ */
static void update_fx(void)
{
    fw__fx_set(FX.reverb, FX.room, FX.muffle);
    /* El filtro se engancha recien cuando hace falta: sin eco no cuesta nada. */
    if (!FX.hooked && (FX.reverb > 0 || FX.muffle > 0) && A && A->set_sfx_filter) {
        A->set_sfx_filter(SELF, fw__fx_process, NULL);
        FX.hooked = true;
    }
}

FW_API void FW_CALL fw_audio_set_reverb(float amount, float room)
{
    FW_CHECK_INIT_VOID();
    FX.reverb = clamp01(amount);
    FX.room = clamp01(room);
    update_fx();
}

FW_API void FW_CALL fw_audio_set_muffle(float amount)
{
    FW_CHECK_INIT_VOID();
    FX.muffle = clamp01(amount);
    update_fx();
}

FW_API float FW_CALL fw_audio_reverb(void) { FW_CHECK_INIT(0.0f); return FX.reverb; }
FW_API float FW_CALL fw_audio_reverb_room(void) { FW_CHECK_INIT(0.0f); return FX.room; }
FW_API float FW_CALL fw_audio_muffle(void) { FW_CHECK_INIT(0.0f); return FX.muffle; }

/* ==== Efectos =============================================================== */
static Sound *get_sound(FwSound h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Sound *s = fw__pool_get(&g_sounds, h);
    if (!s) fw__set_error("%s: sonido invalido (%u)", fn, (unsigned)h);
    return s;
}

static FwSound add_sound(void *data, const char *fn)
{
    Sound *s = calloc(1, sizeof *s);
    if (!s) { if (data != SILENT) A->sound_free(SELF, data); fw__set_error("%s: sin memoria", fn); return FW_NONE; }
    s->data = data; s->group = FW_AUDIO_SFX;
    FwSound h = fw__pool_add(&g_sounds, s);
    if (!h) { free_sound(s); fw__set_error("%s: sin memoria", fn); }
    return h;
}

/* Del paquete (si esta ahi y el backend sabe leer de memoria) o del disco */
void *fw__audio_open(const char *path, bool stream)
{
    if (fw__file_in_pack(path)) {
        if (!A->load_memory) { fw__set_error("'%s': este backend no lee audio de un paquete", path); return NULL; }
        size_t size = 0;
        void *bytes = fw__file_load(path, &size);
        return bytes ? A->load_memory(SELF, bytes, size, stream) : NULL;   /* se queda con bytes */
    }
    return stream ? A->music_load(SELF, path) : A->sound_load(SELF, path);
}

FW_API FwSound FW_CALL fw_sound_load(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path) { fw__set_error("fw_sound_load: ruta vacia"); return FW_NONE; }
    void *data = A ? fw__audio_open(path, false) : SILENT;
    if (!data) return FW_NONE;
    return add_sound(data, "fw_sound_load");
}

FW_API FwSound FW_CALL fw_sound_synth(const char *recipe)
{
    FW_CHECK_INIT(FW_NONE);
    float *pcm;
    int32_t rate, frames = fw__synth_render(recipe, &pcm, &rate);
    if (!frames) return FW_NONE;
    void *data = A && A->sound_from_pcm ? A->sound_from_pcm(SELF, pcm, frames, rate) : SILENT;
    free(pcm);
    if (!data) return FW_NONE;
    return add_sound(data, "fw_sound_synth");
}

FW_API FwSound FW_CALL fw_sound_sequence(const char *instrument, const char *notes, float bpm,
                                         int32_t steps_per_beat)
{
    FW_CHECK_INIT(FW_NONE);
    float *pcm;
    int32_t rate, frames = fw__synth_sequence(instrument, notes, bpm, steps_per_beat, &pcm, &rate);
    if (!frames) return FW_NONE;
    void *data = A && A->sound_from_pcm ? A->sound_from_pcm(SELF, pcm, frames, rate) : SILENT;
    free(pcm);
    if (!data) return FW_NONE;
    return add_sound(data, "fw_sound_sequence");
}

void *fw__sound_native(FwSound h)
{
    Sound *s = fw__pool_get(&g_sounds, h);
    return s && s->data != SILENT ? s->data : NULL;
}

FwSound fw__sound_from_pcm(const float *pcm, int32_t frames, int32_t rate, int32_t channels)
{
    if (frames <= 0 || rate <= 0 || channels < 1 || channels > 2) return FW_NONE;
    void *data = SILENT;
    if (A && A->sound_from_pcm_channels) data = A->sound_from_pcm_channels(SELF, pcm, frames, rate, channels);
    else if (A && A->sound_from_pcm && channels == 1) data = A->sound_from_pcm(SELF, pcm, frames, rate);
    if (!data) return FW_NONE;
    return add_sound(data, "fw__sound_from_pcm");
}

FW_API void FW_CALL fw_sound_free(FwSound sound)
{
    FW_CHECK_INIT_VOID();
    Sound *s = fw__pool_remove(&g_sounds, sound);
    if (!s) return;
    for (int32_t i = 0; i < g_ntracks;)                    /* sus voces dejan de contarse */
        if (g_tracks[i].sound == sound) g_tracks[i] = g_tracks[--g_ntracks]; else i++;
    free_sound(s);
}

FW_API void FW_CALL fw_sound_set_group(FwSound h, int32_t group)
{
    Sound *s = get_sound(h, "fw_sound_set_group");
    if (s && valid_group(group, "fw_sound_set_group")) s->group = group;
}

FW_API void FW_CALL fw_sound_set_variation(FwSound h, float pitch_range, float volume_range)
{
    Sound *s = get_sound(h, "fw_sound_set_variation");
    if (s) { s->pitch_var = clamp01(pitch_range); s->vol_var = clamp01(volume_range); }
}

FW_API void FW_CALL fw_sound_set_max_voices(FwSound h, int32_t count)
{
    Sound *s = get_sound(h, "fw_sound_set_max_voices");
    if (s) s->max_voices = count < 0 ? 0 : count;
}

static FwVoice play(FwSound h, float volume, float pan, float pitch, FwBool loop, bool positional, float x, float y)
{
    Sound *s = get_sound(h, "fw_sound_play");
    if (s) {                                              /* carteles para quien no oye (fw_subtitles) */
        Track probe = { .pan = pan, .positional = positional, .x = x, .y = y };
        fw__subtitles_sound_played(h, space_pan(&probe));
    }
    if (!s || s->data == SILENT || !A) return FW_NONE;
    if (s->max_voices > 0) {                       /* limite: corta la mas vieja */
        int32_t n = 0, oldest = -1;
        for (int32_t i = 0; i < g_ntracks; i++)
            if (g_tracks[i].sound == h && A->voice_playing(SELF, (int32_t)g_tracks[i].voice)) { n++; if (oldest < 0) oldest = i; }
        if (n >= s->max_voices && oldest >= 0) {
            A->voice_stop(SELF, (int32_t)g_tracks[oldest].voice);
            for (int32_t i = oldest; i < g_ntracks - 1; i++) g_tracks[i] = g_tracks[i + 1];   /* mantiene el orden */
            g_ntracks--;
        }
    }
    if (s->pitch_var > 0) pitch *= 1.0f + audio_random(-s->pitch_var, s->pitch_var);
    if (s->vol_var > 0) volume *= 1.0f + audio_random(-s->vol_var, s->vol_var);
    Track t = { .sound = h, .group = s->group, .base = volume < 0 ? 0 : volume, .pan = pan,
                .positional = positional, .x = x, .y = y };
    if (positional) pan = space_pan(&t);
    t.voice = (FwVoice)A->sound_play(SELF, s->data, final_gain(&t), pan, pitch, loop);
    if (t.voice) {
        if (g_ntracks == MAX_TRACKED) { for (int32_t i = 0; i < g_ntracks - 1; i++) g_tracks[i] = g_tracks[i + 1]; g_ntracks--; }
        g_tracks[g_ntracks++] = t;
    }
    return t.voice;
}

FwVoice fw__sound_play_full(FwSound sound, float volume, bool positional, float x, float y, FwBool loop)
{
    return play(sound, volume, 0.0f, 1.0f, loop, positional, x, y);
}

FW_API FwVoice FW_CALL fw_sound_play_ex(FwSound sound, float volume, float pan, float pitch, FwBool loop)
{
    FW_CHECK_INIT(FW_NONE);
    return play(sound, volume, pan, pitch, loop, false, 0, 0);
}

FW_API FwVoice FW_CALL fw_sound_play(FwSound sound) { return fw_sound_play_ex(sound, 1.0f, 0.0f, 1.0f, FW_FALSE); }

FW_API FwVoice FW_CALL fw_sound_play_at(FwSound sound, float x, float y)
{
    FW_CHECK_INIT(FW_NONE);
    return play(sound, 1.0f, 0.0f, 1.0f, FW_FALSE, true, x, y);
}

FW_API void FW_CALL fw_voice_stop(FwVoice voice)
{
    FW_CHECK_INIT_VOID();
    if (A && voice) A->voice_stop(SELF, (int32_t)voice);
}

FW_API void FW_CALL fw_voice_set_volume(FwVoice voice, float volume)
{
    FW_CHECK_INIT_VOID();
    if (!A || !voice) return;
    Track *t = track_of(voice);
    if (t) { t->base = volume < 0 ? 0 : volume; apply(t); }
    else A->voice_volume(SELF, (int32_t)voice, volume < 0 ? 0 : volume);
}

FW_API void FW_CALL fw_voice_set_position(FwVoice voice, float x, float y)
{
    FW_CHECK_INIT_VOID();
    Track *t = A && voice ? track_of(voice) : NULL;
    if (t) { t->positional = true; t->x = x; t->y = y; apply(t); }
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
    g_ntracks = 0;
}
