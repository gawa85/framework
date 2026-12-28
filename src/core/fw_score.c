/* fw_score.c - Musica adaptativa en capas (fw_score.h).
 * El backend arranca las capas juntas (layers_play) y dice por donde va; el
 * nucleo hace los fundidos, la intensidad y el pulso. Sin audio (o al grabar
 * o repetir una partida) el pulso sale del reloj del juego. */
#include "fw_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define A (fw__ctx.audio)
#define SELF (fw__ctx.backend->self)
#define MAX_PENDING 16
#define MAX_STINGERS 4

float fw__audio_group(int32_t group);    /* fw_audio.c */

typedef struct {
    char  name[32];
    void *audio;
    bool  owned;                         /* la cargo fw_score: la libera */
    float level, target, speed;
    float from, to;                      /* rango de intensidad (to <= from: no sigue la intensidad) */
} Layer;

typedef struct { int32_t layer; float volume, seconds; } Pending;

static struct {
    Layer   L[FW_SCORE_LAYERS];
    int32_t n;
    bool    playing, paused, stopping;
    float   master, master_target, master_speed;
    double  pos;
    float   bpm;
    int32_t per_bar;
    int64_t last_beat, beats;
    bool    on_beat, on_bar;
    float   intensity;
    Pending pending[MAX_PENDING];
    int32_t npending;
    FwSound stingers[MAX_STINGERS];
    int32_t nstingers;
} SC;

static void free_layers(void)
{
    for (int32_t i = 0; i < SC.n; i++)
        if (SC.L[i].owned && SC.L[i].audio && A) A->music_free(SELF, SC.L[i].audio);
    SC.n = 0;
}

static bool sc_init(void) { memset(&SC, 0, sizeof SC); SC.per_bar = 4; SC.last_beat = -1; return true; }

static void sc_shutdown(void)
{
    if (SC.playing && A && A->layers_stop) A->layers_stop(SELF);
    free_layers();
    memset(&SC, 0, sizeof SC);
}

static void approach(float *level, float target, float speed, float dt)
{
    if (*level == target) return;
    float step = speed > 0 ? speed * dt : 1.0f;
    if (*level < target) *level = *level + step > target ? target : *level + step;
    else *level = *level - step < target ? target : *level - step;
}

static void start_fade(Layer *l, float volume, float seconds)
{
    l->target = volume < 0 ? 0 : volume > 1 ? 1 : volume;
    l->speed = seconds > 0 ? fabsf(l->target - l->level) / seconds : 0;
    if (seconds <= 0) l->level = l->target;
}

static void apply_volumes(void)
{
    if (!A || !A->layer_volume || !SC.playing) return;
    float g = SC.master * fw__audio_group(FW_AUDIO_MUSIC);
    for (int32_t i = 0; i < SC.n; i++) A->layer_volume(SELF, i, SC.L[i].level * g);
}

static void on_bar_now(void)
{
    for (int32_t k = 0; k < SC.npending; k++) start_fade(&SC.L[SC.pending[k].layer], SC.pending[k].volume, SC.pending[k].seconds);
    SC.npending = 0;
    for (int32_t k = 0; k < SC.nstingers; k++) fw_sound_play(SC.stingers[k]);
    SC.nstingers = 0;
}

static void sc_begin_frame(void)
{
    SC.on_beat = SC.on_bar = false;
    if (!SC.playing || SC.paused) return;
    float dt = fw_delta_unscaled();
    bool own_clock = fw_replay_is_active() || fw_record_is_active() || !A || !A->layers_position;
    double p = own_clock ? -1 : A->layers_position(SELF);
    SC.pos = p >= 0 ? p : SC.pos + dt;
    if (SC.bpm > 0) {
        int64_t beat = (int64_t)floor(SC.pos * SC.bpm / 60.0);
        if (beat != SC.last_beat) {                       /* tambien al dar la vuelta */
            SC.last_beat = beat;
            SC.beats++;
            SC.on_beat = true;
            SC.on_bar = beat % SC.per_bar == 0;
            if (SC.on_bar) on_bar_now();
        }
    }
    for (int32_t i = 0; i < SC.n; i++) approach(&SC.L[i].level, SC.L[i].target, SC.L[i].speed, dt);
    approach(&SC.master, SC.master_target, SC.master_speed, dt);
    if (SC.stopping && SC.master <= 0) {
        if (A && A->layers_stop) A->layers_stop(SELF);
        SC.playing = SC.stopping = false;
        return;
    }
    apply_volumes();
}

const FwSubsystem fw__score_subsystem = {
    .name = "score",
    .init = sc_init,
    .shutdown = sc_shutdown,
    .begin_frame = sc_begin_frame,
};

static int32_t find(const char *name, const char *fn)
{
    for (int32_t i = 0; i < SC.n; i++) if (name && !strcmp(SC.L[i].name, name)) return i;
    fw__set_error("%s: no hay una capa '%s'", fn, name ? name : "");
    return -1;
}

static int32_t add(const char *name, void *audio, bool owned, const char *fn)
{
    if (!name || !*name) { fw__set_error("%s: falta el nombre", fn); return -1; }
    if (SC.playing) { fw__set_error("%s: primero fw_score_stop", fn); return -1; }
    if (SC.n == FW_SCORE_LAYERS) { fw__set_error("%s: hasta %d capas", fn, FW_SCORE_LAYERS); return -1; }
    Layer *l = &SC.L[SC.n];
    memset(l, 0, sizeof *l);
    snprintf(l->name, sizeof l->name, "%s", name);
    l->audio = audio;
    l->owned = owned;
    l->level = l->target = SC.n == 0 ? 1.0f : 0.0f;    /* la primera se oye; el resto, cuando se pida */
    return SC.n++;
}

FW_API int32_t FW_CALL fw_score_add_layer(const char *name, const char *path)
{
    FW_CHECK_INIT(-1);
    if (!path) { fw__set_error("fw_score_add_layer: falta la ruta"); return -1; }
    void *audio = A ? A->music_load(SELF, path) : NULL;
    if (A && !audio) return -1;
    int32_t i = add(name, audio, true, __func__);
    if (i < 0 && audio) A->music_free(SELF, audio);
    return i;
}

FW_API int32_t FW_CALL fw_score_add_sound(const char *name, FwSound sound)
{
    FW_CHECK_INIT(-1);
    if (!sound) { fw__set_error("fw_score_add_sound: sonido invalido"); return -1; }
    return add(name, fw__sound_native(sound), false, __func__);
}

FW_API void FW_CALL fw_score_clear(void)
{
    FW_CHECK_INIT_VOID();
    if (SC.playing && A && A->layers_stop) A->layers_stop(SELF);
    free_layers();
    SC.playing = SC.stopping = SC.paused = false;
    SC.npending = SC.nstingers = 0;
}

FW_API int32_t FW_CALL fw_score_layer_count(void) { FW_CHECK_INIT(0); return SC.n; }

FW_API void FW_CALL fw_score_play(float fade_in)
{
    FW_CHECK_INIT_VOID();
    if (!SC.n) { fw__set_error("fw_score_play: no hay capas"); return; }
    void *audio[FW_SCORE_LAYERS];
    int32_t real = 0;
    for (int32_t i = 0; i < SC.n; i++) { audio[i] = SC.L[i].audio; real += audio[i] != NULL; }
    if (A && A->layers_play && real == SC.n) A->layers_play(SELF, audio, SC.n, FW_TRUE);
    SC.playing = true;
    SC.paused = SC.stopping = false;
    SC.pos = 0;
    SC.last_beat = -1;
    SC.beats = 0;
    SC.master = fade_in > 0 ? 0 : 1;
    SC.master_target = 1;
    SC.master_speed = fade_in > 0 ? 1 / fade_in : 0;
    apply_volumes();
}

FW_API void FW_CALL fw_score_stop(float fade_out)
{
    FW_CHECK_INIT_VOID();
    if (!SC.playing) return;
    if (fade_out <= 0) {
        if (A && A->layers_stop) A->layers_stop(SELF);
        SC.playing = SC.stopping = false;
        return;
    }
    SC.stopping = true;
    SC.master_target = 0;
    SC.master_speed = SC.master / fade_out;
}

FW_API void FW_CALL fw_score_pause(FwBool paused)
{
    FW_CHECK_INIT_VOID();
    if (!SC.playing || SC.paused == (paused != 0)) return;
    SC.paused = paused != 0;
    if (A && A->layers_pause) A->layers_pause(SELF, paused);
}

FW_API FwBool FW_CALL fw_score_playing(void) { FW_CHECK_INIT(FW_FALSE); return SC.playing; }

FW_API void FW_CALL fw_score_set_layer(const char *name, float volume, float seconds)
{
    FW_CHECK_INIT_VOID();
    int32_t i = find(name, __func__);
    if (i >= 0) start_fade(&SC.L[i], volume, seconds);
}

FW_API void FW_CALL fw_score_set_layer_on_bar(const char *name, float volume, float seconds)
{
    FW_CHECK_INIT_VOID();
    int32_t i = find(name, __func__);
    if (i < 0) return;
    if (SC.bpm <= 0 || !SC.playing) { start_fade(&SC.L[i], volume, seconds); return; }
    for (int32_t k = 0; k < SC.npending; k++)               /* uno por capa: el ultimo pedido gana */
        if (SC.pending[k].layer == i) { SC.pending[k] = (Pending){ i, volume, seconds }; return; }
    if (SC.npending == MAX_PENDING) { fw__set_error("fw_score_set_layer_on_bar: demasiados cambios pendientes"); return; }
    SC.pending[SC.npending++] = (Pending){ i, volume, seconds };
}

FW_API float FW_CALL fw_score_layer(const char *name)
{
    FW_CHECK_INIT(0);
    int32_t i = find(name, __func__);
    return i >= 0 ? SC.L[i].level : 0;
}

FW_API void FW_CALL fw_score_layer_range(const char *name, float from, float to)
{
    FW_CHECK_INIT_VOID();
    int32_t i = find(name, __func__);
    if (i < 0) return;
    SC.L[i].from = from;
    SC.L[i].to = to;
}

FW_API void FW_CALL fw_score_set_intensity(float intensity, float seconds)
{
    FW_CHECK_INIT_VOID();
    SC.intensity = intensity < 0 ? 0 : intensity > 1 ? 1 : intensity;
    for (int32_t i = 0; i < SC.n; i++) {
        Layer *l = &SC.L[i];
        if (l->to <= l->from) {
            if (l->from < 0) start_fade(l, 1, seconds);      /* rango vacio con from < 0: siempre */
            continue;
        }
        start_fade(l, (SC.intensity - l->from) / (l->to - l->from), seconds);
    }
}

FW_API float FW_CALL fw_score_intensity(void) { FW_CHECK_INIT(0); return SC.intensity; }

FW_API void FW_CALL fw_score_set_tempo(float bpm, int32_t beats_per_bar)
{
    FW_CHECK_INIT_VOID();
    SC.bpm = bpm > 0 ? bpm : 0;
    SC.per_bar = beats_per_bar > 0 ? beats_per_bar : 4;
}

FW_API double  FW_CALL fw_score_position(void) { FW_CHECK_INIT(0); return SC.pos; }
FW_API FwBool  FW_CALL fw_score_on_beat(void) { FW_CHECK_INIT(FW_FALSE); return SC.on_beat; }
FW_API FwBool  FW_CALL fw_score_on_bar(void) { FW_CHECK_INIT(FW_FALSE); return SC.on_bar; }
FW_API int64_t FW_CALL fw_score_beats(void) { FW_CHECK_INIT(0); return SC.beats; }

FW_API int32_t FW_CALL fw_score_beat_in_bar(void)
{
    FW_CHECK_INIT(0);
    if (SC.bpm <= 0 || SC.last_beat < 0) return 0;
    return (int32_t)(SC.last_beat % SC.per_bar);
}

FW_API void FW_CALL fw_score_stinger(FwSound sound)
{
    FW_CHECK_INIT_VOID();
    if (SC.bpm <= 0 || !SC.playing) { fw_sound_play(sound); return; }
    if (SC.nstingers == MAX_STINGERS) return;
    SC.stingers[SC.nstingers++] = sound;
}
