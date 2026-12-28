/* fw_audio_fx.c - INTERNO. El efecto que el backend aplica a la mezcla de
 * los efectos de sonido (no a la musica), en el hilo de audio:
 *
 *   - reverberacion: 4 filtros peine + 2 pasatodo por canal (el esquema
 *     clasico "freeverb", achicado). amount = cuanto se oye, room = tamano;
 *   - "apagado" (muffle): un pasabajos de 2 polos que baja de 20 kHz a
 *     ~350 Hz. Se oye como detras de una pared o bajo el agua.
 *
 * El hilo principal solo escribe los valores pedidos; aca se acercan de a
 * poco (en ~50 ms) para que cambiar de sala no haga "clics".             */
#include "fw_internal.h"
#include <math.h>
#include <string.h>

#define COMBS   4
#define APASS   2
#define MAXLEN  8192            /* alcanza para 96 kHz */

typedef struct { float buf[MAXLEN]; int len, pos; float store; } Comb;
typedef struct { float buf[MAXLEN / 2]; int len, pos; } Allpass;

static const int k_comb[COMBS] = { 1116, 1188, 1277, 1356 };   /* a 44.1 kHz */
static const int k_apass[APASS] = { 556, 441 };
#define SPREAD 23                                                   /* estereo */

static struct {
    Comb    comb[2][COMBS];
    Allpass apass[2][APASS];
    float   lp1[2], lp2[2];
    int     rate;
    float   amount, room, muffle;               /* los que suenan ahora */
} F;

static volatile float g_amount, g_room = 0.5f, g_muffle;   /* los pedidos */

void fw__fx_set(float amount, float room, float muffle)
{
    g_amount = amount;
    g_room = room;
    g_muffle = muffle;
}

static void setup(int rate)
{
    memset(&F.comb, 0, sizeof F.comb);
    memset(&F.apass, 0, sizeof F.apass);
    F.lp1[0] = F.lp1[1] = F.lp2[0] = F.lp2[1] = 0;
    float k = rate / 44100.0f;
    for (int c = 0; c < 2; c++) {
        for (int i = 0; i < COMBS; i++) {
            int n = (int)((k_comb[i] + c * SPREAD) * k);
            F.comb[c][i].len = n < 1 ? 1 : n >= MAXLEN ? MAXLEN - 1 : n;
        }
        for (int i = 0; i < APASS; i++) {
            int n = (int)((k_apass[i] + c * SPREAD) * k);
            F.apass[c][i].len = n < 1 ? 1 : n >= MAXLEN / 2 ? MAXLEN / 2 - 1 : n;
        }
    }
    F.rate = rate;
}

static float comb(Comb *c, float in, float feedback, float damp)
{
    float out = c->buf[c->pos];
    c->store = out * (1.0f - damp) + c->store * damp;
    c->buf[c->pos] = in + c->store * feedback;
    if (++c->pos >= c->len) c->pos = 0;
    return out;
}

static float allpass(Allpass *a, float in)
{
    float held = a->buf[a->pos];
    a->buf[a->pos] = in + held * 0.5f;
    if (++a->pos >= a->len) a->pos = 0;
    return held - in;
}

static float approach(float cur, float target, float step)
{
    if (cur < target) return cur + step > target ? target : cur + step;
    return cur - step < target ? target : cur - step;
}

void fw__fx_process(void *userdata, float *pcm, int32_t samples, int32_t channels, int32_t rate)
{
    (void)userdata;
    if (channels < 1 || rate < 8000 || !pcm) return;
    if (rate != F.rate) setup(rate);
    int32_t frames = samples / channels;
    if (frames <= 0) return;

    /* Valores al principio y al final del bloque; se interpolan cuadro a cuadro. */
    float step = frames / (rate * 0.05f);
    float a0 = F.amount, r0 = F.room, m0 = F.muffle;
    F.amount = approach(F.amount, g_amount, step);
    F.room = approach(F.room, g_room, step);
    F.muffle = approach(F.muffle, g_muffle, step);
    if (a0 <= 0 && F.amount <= 0 && m0 <= 0 && F.muffle <= 0) return;   /* nada que hacer */

    float cut0 = 20000.0f * powf(350.0f / 20000.0f, m0);
    float cut1 = 20000.0f * powf(350.0f / 20000.0f, F.muffle);
    float k0 = 1.0f - expf(-6.2831853f * cut0 / rate);
    float k1 = 1.0f - expf(-6.2831853f * cut1 / rate);
    int stereo = channels >= 2;

    for (int32_t f = 0; f < frames; f++) {
        float t = (float)f / frames;
        float amount = a0 + (F.amount - a0) * t;
        float room = r0 + (F.room - r0) * t;
        float muffle = m0 + (F.muffle - m0) * t;
        float k = k0 + (k1 - k0) * t;
        float *s = pcm + (size_t)f * channels;
        float in = (stereo ? (s[0] + s[1]) * 0.5f : s[0]) * 0.03f;

        if (amount > 0) {
            float feedback = 0.70f + room * 0.27f;
            float damp = 0.15f + (1.0f - room) * 0.35f;
            for (int c = 0; c <= stereo; c++) {
                float wet = 0;
                for (int i = 0; i < COMBS; i++) wet += comb(&F.comb[c][i], in, feedback, damp);
                for (int i = 0; i < APASS; i++) wet = allpass(&F.apass[c][i], wet);
                s[c] += wet * amount * 3.0f;
            }
        }
        if (muffle > 0) {
            for (int c = 0; c <= stereo; c++) {
                F.lp1[c] += k * (s[c] - F.lp1[c]);
                F.lp2[c] += k * (F.lp1[c] - F.lp2[c]);
                s[c] = F.lp2[c];
            }
        } else {
            for (int c = 0; c <= stereo; c++) F.lp1[c] = F.lp2[c] = s[c];
        }
    }
}
