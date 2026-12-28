/* fw_audio_live.c - Sonido que cambia en vivo (fw_audio.h):
 *   - aturdido (fw_audio_stun): un filtro sobre TODO lo que suena (tambien
 *     la musica): pasabajos, mas bajo y un pitido agudo que se va apagando;
 *   - musica que baja sola mientras suena otro grupo (fw_audio_set_ducking);
 *   - velocidad de todo el audio, o siguiendo a fw_set_time_scale;
 *   - filtros de una sola voz: apagado (detras de una pared) y radio.
 * Los filtros corren en el hilo de audio; el hilo principal solo escribe
 * los valores pedidos y alla se acercan de a poco (sin clics).          */
#include "fw_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define A (fw__ctx.audio)
#define SELF (fw__ctx.backend->self)
#define MAX_VFX 32

void fw__audio_reapply_group(int32_t group);       /* fw_audio.c */
bool fw__audio_group_playing(int32_t group);
bool fw__audio_voice_known(FwVoice voice);

static float clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

static float approach(float cur, float target, float step)
{
    if (cur < target) return cur + step > target ? target : cur + step;
    return cur - step < target ? target : cur - step;
}

static float pole(float hz, int32_t rate) { return 1.0f - expf(-6.2831853f * hz / (float)rate); }

/* ---- Aturdido: filtro sobre todo ---------------------------------------------------- */
static volatile float g_stun;                     /* pedido (0..1) */
static struct { float cur, lp1[2], lp2[2], phase; } ST;

static void stun_process(void *ud, float *pcm, int32_t samples, int32_t channels, int32_t rate)
{
    (void)ud;
    if (!pcm || channels < 1 || rate < 8000) return;
    int32_t frames = samples / channels;
    if (frames <= 0) return;
    float c0 = ST.cur;
    ST.cur = approach(ST.cur, g_stun, frames / (rate * 0.03f));
    if (c0 <= 0 && ST.cur <= 0) {
        for (int c = 0; c < 2 && c < channels; c++) ST.lp1[c] = ST.lp2[c] = 0;
        return;
    }
    int stereo = channels >= 2;
    float whistle = 6.2831853f * 3700.0f / (float)rate;
    for (int32_t f = 0; f < frames; f++) {
        float s = c0 + (ST.cur - c0) * ((float)f / frames);
        float k = pole(20000.0f * powf(250.0f / 20000.0f, s), rate);
        float gain = 1.0f - 0.75f * s;
        float tone = s > 0.02f ? sinf(ST.phase) * 0.05f * s : 0;
        ST.phase += whistle;
        if (ST.phase > 6.2831853f) ST.phase -= 6.2831853f;
        float *p = pcm + (size_t)f * channels;
        for (int c = 0; c <= stereo; c++) {
            ST.lp1[c] += k * (p[c] - ST.lp1[c]);
            ST.lp2[c] += k * (ST.lp1[c] - ST.lp2[c]);
            p[c] = ST.lp2[c] * gain + tone;
        }
    }
}

/* ---- Filtros de una voz ------------------------------------------------------------- */
typedef struct {
    bool    used;
    FwVoice voice;
    volatile float muffle, radio;                 /* pedidos */
    float   m, r;
    float   lp1[2], lp2[2], hp[2], prev[2], hp2[2], prev2[2], rl1[2], rl2[2];
} VoiceFx;

static VoiceFx g_vfx[MAX_VFX];

static void voice_process(void *ud, float *pcm, int32_t samples, int32_t channels, int32_t rate)
{
    VoiceFx *v = ud;
    if (!v || !pcm || channels < 1 || rate < 8000) return;
    int32_t frames = samples / channels;
    if (frames <= 0) return;
    float step = frames / (rate * 0.05f);
    v->m = approach(v->m, v->muffle, step);
    v->r = approach(v->r, v->radio, step);
    float km = pole(20000.0f * powf(300.0f / 20000.0f, v->m), rate);
    float hp_a = 1.0f / (1.0f + 6.2831853f * 450.0f / (float)rate);   /* pasaaltos de 450 Hz */
    float kr = pole(2800.0f, rate);
    float drive = 1.0f + 6.0f * v->r;
    int stereo = channels >= 2;
    for (int32_t f = 0; f < frames; f++) {
        float *p = pcm + (size_t)f * channels;
        for (int c = 0; c <= stereo; c++) {
            float x = p[c];
            if (v->r > 0) {                                           /* radio: banda angosta y saturada */
                v->hp[c] = hp_a * (v->hp[c] + x - v->prev[c]);    /* dos veces: sin graves */
                v->prev[c] = x;
                v->hp2[c] = hp_a * (v->hp2[c] + v->hp[c] - v->prev2[c]);
                v->prev2[c] = v->hp[c];
                v->rl1[c] += kr * (v->hp2[c] - v->rl1[c]);
                v->rl2[c] += kr * (v->rl1[c] - v->rl2[c]);
                float y = tanhf(v->rl2[c] * drive) * 0.7f;
                x = x * (1.0f - v->r) + y * v->r;
            } else {
                v->prev[c] = x;
            }
            if (v->m > 0) {                                           /* apagado: detras de algo */
                v->lp1[c] += km * (x - v->lp1[c]);
                v->lp2[c] += km * (v->lp1[c] - v->lp2[c]);
                x = v->lp2[c] * (1.0f - 0.35f * v->m);
            } else {
                v->lp1[c] = v->lp2[c] = x;
            }
            p[c] = x;
        }
    }
}

/* ---- Estado del hilo principal ------------------------------------------------------ */
static struct {
    float   stun_total, stun_left, stun_strength, stun_level;
    bool    stun_hooked;
    int32_t duck_trigger, duck_group;
    float   duck_amount, duck_level;
    float   speed;
    bool    follow;
} LV;

float fw__audio_duck_gain(int32_t group)
{
    return LV.duck_amount > 0 && group == LV.duck_group ? 1.0f - LV.duck_level : 1.0f;
}

static float stun_now(void)
{
    if (LV.stun_left <= 0 || LV.stun_total <= 0) return 0;
    float f = LV.stun_left / LV.stun_total;                    /* lleno un rato y despues se va */
    return LV.stun_strength * clamp(f * 1.6f, 0, 1);
}

static void set_speed(float ratio)
{
    ratio = clamp(ratio, 0.25f, 4.0f);
    if (ratio == LV.speed) return;
    LV.speed = ratio;
    if (A && A->set_speed) A->set_speed(SELF, ratio);
}

static bool live_init(void)
{
    memset(&LV, 0, sizeof LV);
    memset(g_vfx, 0, sizeof g_vfx);
    memset(&ST, 0, sizeof ST);
    g_stun = 0;
    LV.speed = 1;
    LV.duck_trigger = FW_AUDIO_VOICE;
    LV.duck_group = FW_AUDIO_MUSIC;
    return true;
}

static void live_shutdown(void)
{
    if (A && LV.stun_hooked && A->set_master_filter) A->set_master_filter(SELF, NULL, NULL);
    if (A && LV.speed != 1 && A->set_speed) A->set_speed(SELF, 1);
    live_init();
}

static void live_begin_frame(void)
{
    float dt = fw_delta_unscaled();
    if (LV.stun_left > 0) LV.stun_left = LV.stun_left - dt > 0 ? LV.stun_left - dt : 0;
    LV.stun_level = stun_now();
    g_stun = LV.stun_level;
    if (LV.duck_amount > 0) {
        float target = fw__audio_group_playing(LV.duck_trigger) ? LV.duck_amount : 0;
        float rate = target > LV.duck_level ? 8.0f : 2.5f;         /* baja rapido, vuelve despacio */
        float before = LV.duck_level;
        LV.duck_level = approach(LV.duck_level, target, rate * dt);
        if (LV.duck_level != before) fw__audio_reapply_group(LV.duck_group);
    }
    if (LV.follow) set_speed(fw_time_scale());
    for (int i = 0; i < MAX_VFX; i++)                             /* las voces que terminaron */
        if (g_vfx[i].used && !fw__audio_voice_known(g_vfx[i].voice)) g_vfx[i].used = false;
}

static void live_debug_text(char *out, size_t size)
{
    if (LV.stun_level <= 0 && LV.duck_level <= 0 && LV.speed == 1) return;
    snprintf(out, size, "audio en vivo: aturdido %.2f, musica baja %.2f, velocidad %.2f",
             LV.stun_level, LV.duck_level, LV.speed);
}

const FwSubsystem fw__audio_live_subsystem = {
    .name = "audio_live",
    .init = live_init,
    .shutdown = live_shutdown,
    .begin_frame = live_begin_frame,
    .debug_text = live_debug_text,
};

/* ---- API ---------------------------------------------------------------------------- */
FW_API void FW_CALL fw_audio_stun(float seconds, float strength)
{
    FW_CHECK_INIT_VOID();
    if (seconds <= 0 || strength <= 0) { LV.stun_left = 0; LV.stun_level = 0; g_stun = 0; return; }
    strength = clamp(strength, 0, 1);
    if (stun_now() > strength) return;                            /* ya estaba peor */
    LV.stun_total = seconds;
    LV.stun_left = seconds;
    LV.stun_strength = strength;
    LV.stun_level = stun_now();
    g_stun = LV.stun_level;
    if (!LV.stun_hooked && A && A->set_master_filter) {
        A->set_master_filter(SELF, stun_process, NULL);
        LV.stun_hooked = true;
    }
}

FW_API float FW_CALL fw_audio_stun_level(void) { FW_CHECK_INIT(0); return LV.stun_level; }

FW_API void FW_CALL fw_audio_set_ducking(int32_t trigger_group, int32_t lowered_group, float amount)
{
    FW_CHECK_INIT_VOID();
    if (trigger_group < 0 || trigger_group >= FW_AUDIO_GROUPS || lowered_group < 0 ||
        lowered_group >= FW_AUDIO_GROUPS || trigger_group == lowered_group) {
        fw__set_error("fw_audio_set_ducking: grupos invalidos (%d, %d)", (int)trigger_group, (int)lowered_group);
        return;
    }
    int32_t old = LV.duck_group;
    LV.duck_trigger = trigger_group;
    LV.duck_group = lowered_group;
    LV.duck_amount = clamp(amount, 0, 1);
    if (LV.duck_amount <= 0) LV.duck_level = 0;
    fw__audio_reapply_group(old);
    fw__audio_reapply_group(lowered_group);
}

FW_API float FW_CALL fw_audio_duck_level(void) { FW_CHECK_INIT(0); return LV.duck_level; }

FW_API void FW_CALL fw_audio_set_speed(float ratio)
{
    FW_CHECK_INIT_VOID();
    LV.follow = false;
    set_speed(ratio);
}

FW_API float FW_CALL fw_audio_speed(void) { FW_CHECK_INIT(1); return LV.speed; }

FW_API void FW_CALL fw_audio_follow_time_scale(FwBool on)
{
    FW_CHECK_INIT_VOID();
    LV.follow = on != 0;
    set_speed(LV.follow ? fw_time_scale() : 1.0f);
}

static VoiceFx *voice_fx(FwVoice voice, const char *fn)
{
    if (!A || !voice || !A->voice_filter) return NULL;           /* sin audio: en silencio */
    if (!fw__audio_voice_known(voice)) { fw__set_error("%s: la voz ya no suena", fn); return NULL; }
    for (int i = 0; i < MAX_VFX; i++) if (g_vfx[i].used && g_vfx[i].voice == voice) return &g_vfx[i];
    for (int i = 0; i < MAX_VFX; i++) {
        if (g_vfx[i].used) continue;
        VoiceFx *v = &g_vfx[i];
        memset(v, 0, sizeof *v);
        v->used = true;
        v->voice = voice;
        A->voice_filter(SELF, (int32_t)voice, voice_process, v);
        return v;
    }
    fw__set_error("%s: hasta %d voces con filtro", fn, MAX_VFX);
    return NULL;
}

FW_API void FW_CALL fw_voice_set_muffle(FwVoice voice, float amount)
{
    FW_CHECK_INIT_VOID();
    VoiceFx *v = voice_fx(voice, "fw_voice_set_muffle");
    if (v) v->muffle = clamp(amount, 0, 1);
}

FW_API void FW_CALL fw_voice_set_radio(FwVoice voice, float amount)
{
    FW_CHECK_INIT_VOID();
    VoiceFx *v = voice_fx(voice, "fw_voice_set_radio");
    if (v) v->radio = clamp(amount, 0, 1);
}
