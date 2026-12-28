/* fw_synth.c - Sonidos hechos con una receta de texto (sin archivos):
 *
 *   "wave=noise lowpass=2500 highpass=500 crackle=40 duration=2 loop"
 *
 * Varias capas se suman con "|". Cada capa:
 *   wave      sine | square | saw | triangle | noise | brown   (sine)
 *   freq      Hz (440); freq_end: termina en esta (barrido lineal)
 *   duration  segundos (0.3, max 10); delay: empieza mas tarde
 *   attack    sube en estos segundos (0.005); release: baja al final (0.05)
 *   volume    0..1 (0.5)
 *   lowpass   Hz: corta los agudos (0 = no); highpass: corta los graves
 *   wobble    Hz: el volumen y el filtro ondulan al azar (viento, oleaje)
 *   crackle   chasquidos por segundo encima (lluvia, fuego, grava)
 *   vibrato   Hz (vibrato_depth: fraccion del tono, 0.02)
 *   seed      para que dos sonidos iguales no suenen identicos
 *   loop      el final se funde con el principio: se puede repetir sin corte
 *
 * Todo es deterministico: la misma receta da el mismo sonido.            */
#include "fw_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RATE 44100
#define MAX_SECONDS 10.0f
#define MAX_LAYERS 8

enum { W_SINE, W_SQUARE, W_SAW, W_TRIANGLE, W_NOISE, W_BROWN };
static const char *k_waves[] = { "sine", "square", "saw", "triangle", "noise", "brown" };

typedef struct Layer {
    int      wave;
    float    freq, freq_end, duration, delay, attack, release, volume;
    float    lowpass, highpass, wobble, crackle, vibrato, vibrato_depth;
    bool     loop;
    bool     has_duration;    /* la receta dice cuanto dura (percusion): no sigue a la nota */
    uint32_t seed;
} Layer;

static uint32_t next_rand(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *s = x;
}
static float rand01(uint32_t *s) { return (next_rand(s) >> 8) * (1.0f / 16777216.0f); }

static bool parse_layer(const char *text, size_t len, Layer *L)
{
    *L = (Layer){ .wave = W_SINE, .freq = 440, .duration = 0.3f, .attack = 0.005f,
                  .release = 0.05f, .volume = 0.5f, .vibrato_depth = 0.02f, .seed = 1 };
    char word[64];
    size_t i = 0;
    while (i < len) {
        while (i < len && (text[i] == ' ' || text[i] == '\t' || text[i] == ',')) i++;
        size_t n = 0;
        while (i < len && text[i] != ' ' && text[i] != '\t' && text[i] != ',' && n < sizeof word - 1)
            word[n++] = text[i++];
        word[n] = 0;
        if (!n) continue;
        char *eq = strchr(word, '=');
        if (!eq) {
            if (strcmp(word, "loop") == 0) { L->loop = true; continue; }
            fw__set_error("fw_sound_synth: palabra desconocida '%s'", word);
            return false;
        }
        *eq = 0;
        const char *key = word, *val = eq + 1;
        float v = (float)atof(val);
        if (strcmp(key, "wave") == 0) {
            int w = -1;
            for (int k = 0; k < (int)(sizeof k_waves / sizeof *k_waves); k++)
                if (strcmp(val, k_waves[k]) == 0) w = k;
            if (w < 0) { fw__set_error("fw_sound_synth: onda desconocida '%s'", val); return false; }
            L->wave = w;
        }
        else if (strcmp(key, "freq") == 0) L->freq = v;
        else if (strcmp(key, "freq_end") == 0) L->freq_end = v;
        else if (strcmp(key, "duration") == 0) { L->duration = v; L->has_duration = true; }
        else if (strcmp(key, "delay") == 0) L->delay = v;
        else if (strcmp(key, "attack") == 0) L->attack = v;
        else if (strcmp(key, "release") == 0) L->release = v;
        else if (strcmp(key, "volume") == 0) L->volume = v;
        else if (strcmp(key, "lowpass") == 0) L->lowpass = v;
        else if (strcmp(key, "highpass") == 0) L->highpass = v;
        else if (strcmp(key, "wobble") == 0) L->wobble = v;
        else if (strcmp(key, "crackle") == 0) L->crackle = v;
        else if (strcmp(key, "vibrato") == 0) L->vibrato = v;
        else if (strcmp(key, "vibrato_depth") == 0) L->vibrato_depth = v;
        else if (strcmp(key, "seed") == 0) L->seed = (uint32_t)strtoul(val, NULL, 10) * 2654435761u + 1;
        else { fw__set_error("fw_sound_synth: clave desconocida '%s'", key); return false; }
    }
    if (L->duration <= 0 || L->duration > MAX_SECONDS || L->delay < 0 || L->delay + L->duration > MAX_SECONDS) {
        fw__set_error("fw_sound_synth: duracion fuera de rango (0..%g s)", MAX_SECONDS);
        return false;
    }
    if (L->attack < 0) L->attack = 0;
    if (L->release < 0) L->release = 0;
    return true;
}

static float one_pole(float cutoff) { return 1.0f - expf(-6.2831853f * cutoff / RATE); }

static void render_layer_at(const Layer *L, float *out, int32_t start);
static void render_layer(const Layer *L, float *out) { render_layer_at(L, out, (int32_t)(L->delay * RATE)); }

static void render_layer_at(const Layer *L, float *out, int32_t start)
{
    int32_t n = (int32_t)(L->duration * RATE);
    uint32_t rnd = L->seed;
    float phase = 0, brown = 0, lp1 = 0, lp2 = 0, hp_in = 0, crack = 0;
    float wob_from = 0.6f + 0.4f * rand01(&rnd), wob_to = 0.6f + 0.4f * rand01(&rnd), wob_t = 0;
    float hp_k = L->highpass > 0 ? one_pole(L->highpass) : 0;
    for (int32_t i = 0; i < n; i++) {
        float t = (float)i / RATE, u = (float)i / n;
        float freq = L->freq_end > 0 ? L->freq + (L->freq_end - L->freq) * u : L->freq;
        if (L->vibrato > 0) freq *= 1.0f + L->vibrato_depth * sinf(6.2831853f * L->vibrato * t);
        phase += freq / RATE;
        phase -= floorf(phase);
        float white = rand01(&rnd) * 2.0f - 1.0f, s;
        switch (L->wave) {
        case W_SQUARE:   s = phase < 0.5f ? 1.0f : -1.0f; break;
        case W_SAW:      s = phase * 2.0f - 1.0f; break;
        case W_TRIANGLE: s = 4.0f * fabsf(phase - 0.5f) - 1.0f; break;
        case W_NOISE:    s = white; break;
        case W_BROWN:    brown = (brown + 0.02f * white) / 1.02f; s = brown * 3.5f; break;
        default:         s = sinf(6.2831853f * phase); break;
        }
        float wob = 1.0f;
        if (L->wobble > 0) {                                 /* azar suave */
            wob_t += L->wobble / RATE;
            if (wob_t >= 1) { wob_t -= 1; wob_from = wob_to; wob_to = 0.25f + 0.75f * rand01(&rnd); }
            float e = wob_t * wob_t * (3 - 2 * wob_t);
            wob = wob_from + (wob_to - wob_from) * e;
        }
        if (L->crackle > 0) {
            if (rand01(&rnd) < L->crackle / RATE) crack += (0.3f + 0.7f * rand01(&rnd)) * (rand01(&rnd) < 0.5f ? -1 : 1);
            s += crack * (0.5f + 0.5f * white);
            crack *= 0.985f;                                  /* ~1.5 ms */
        }
        if (L->lowpass > 0) {
            float k = one_pole(L->lowpass * (L->wobble > 0 ? 0.4f + 0.6f * wob : 1.0f));
            lp1 += k * (s - lp1);
            lp2 += k * (lp1 - lp2);
            s = lp2;
        }
        if (L->highpass > 0) {
            hp_in += hp_k * (s - hp_in);
            s -= hp_in;
        }
        float env = 1.0f;
        if (L->attack > 0 && t < L->attack) env = t / L->attack;
        float left = L->duration - t;
        if (L->release > 0 && left < L->release) { float r = left / L->release; if (r < env) env = r; }
        out[start + i] += s * env * wob * L->volume;
    }
}

int32_t fw__synth_render(const char *recipe, float **out_pcm, int32_t *out_rate)
{
    *out_pcm = NULL;
    if (!recipe || !*recipe) { fw__set_error("fw_sound_synth: receta vacia"); return 0; }
    Layer layers[MAX_LAYERS];
    int nl = 0;
    bool loop = false;
    float total = 0;
    for (const char *p = recipe; ; ) {
        const char *bar = strchr(p, '|');
        size_t len = bar ? (size_t)(bar - p) : strlen(p);
        if (nl == MAX_LAYERS) { fw__set_error("fw_sound_synth: mas de %d capas", MAX_LAYERS); return 0; }
        if (!parse_layer(p, len, &layers[nl])) return 0;
        loop = loop || layers[nl].loop;
        float end = layers[nl].delay + layers[nl].duration;
        if (end > total) total = end;
        nl++;
        if (!bar) break;
        p = bar + 1;
    }
    int32_t n = (int32_t)(total * RATE);
    float *pcm = calloc((size_t)n + 1, sizeof *pcm);
    if (!pcm) { fw__set_error("fw_sound_synth: sin memoria"); return 0; }
    for (int i = 0; i < nl; i++) render_layer(&layers[i], pcm);
    if (loop) {                         /* el final se funde sobre el principio */
        int32_t xf = (int32_t)(fminf(0.25f, total * 0.2f) * RATE);
        for (int32_t i = 0; i < xf; i++) {
            float a = (float)i / xf;
            pcm[i] = pcm[i] * a + pcm[n - xf + i] * (1.0f - a);
        }
        n -= xf;
    }
    for (int32_t i = 0; i < n; i++) {   /* nunca pasarse de -1..1 */
        float s = pcm[i];
        pcm[i] = s > 1 ? 1 : s < -1 ? -1 : s;
    }
    *out_pcm = pcm;
    *out_rate = RATE;
    return n;
}

/* ==== Secuencias: una melodia o un ritmo con un instrumento ================ *
 * notes: un paso por palabra. "C4", "F#3", "Bb2" = nota; "C3+E3+G3" = acorde;
 * "-" = la nota anterior sigue un paso mas; "." = silencio; "|" se ignora
 * (sirve para separar compases). El instrumento es una receta de fw_synth:
 * su freq es la del La 440 (las notas la transportan) y, si dice duration,
 * cada golpe dura eso (percusion); si no, lo que dura la nota. El final se
 * pega al principio: la secuencia se repite sin corte.                     */
#define SEQ_MAX_SECONDS 60.0f
#define SEQ_MAX_CHORD   6

static bool note_freq(const char *s, size_t len, float *freq)
{
    static const int SEMI[7] = { 9, 11, 0, 2, 4, 5, 7 };      /* A B C D E F G */
    if (len < 2) return false;
    char c = s[0];
    if (c >= 'a' && c <= 'g') c = (char)(c - 32);
    if (c < 'A' || c > 'G') return false;
    int semi = SEMI[c - 'A'];
    size_t i = 1;
    if (s[i] == '#') { semi++; i++; }
    else if (s[i] == 'b') { semi--; i++; }
    if (i >= len) return false;
    int octave = 0;
    bool neg = false;
    if (s[i] == '-') { neg = true; i++; }
    if (i >= len) return false;
    for (; i < len; i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        octave = octave * 10 + (s[i] - '0');
    }
    if (neg) octave = -octave;
    int midi = (octave + 1) * 12 + semi;
    *freq = 440.0f * powf(2.0f, (float)(midi - 69) / 12.0f);
    return true;
}

typedef struct { float freq[SEQ_MAX_CHORD]; int32_t nfreq, step, steps; } SeqNote;

int32_t fw__synth_sequence(const char *instrument, const char *notes, float bpm, int32_t steps_per_beat,
                           float **out_pcm, int32_t *out_rate)
{
    *out_pcm = NULL;
    if (!instrument || !*instrument || !notes) { fw__set_error("fw_sound_sequence: falta el instrumento o las notas"); return 0; }
    if (bpm <= 0 || steps_per_beat <= 0) { fw__set_error("fw_sound_sequence: tempo invalido"); return 0; }
    Layer inst[MAX_LAYERS];
    int ni = 0;
    for (const char *p = instrument; ; ) {
        const char *bar = strchr(p, '|');
        size_t len = bar ? (size_t)(bar - p) : strlen(p);
        if (ni == MAX_LAYERS) { fw__set_error("fw_sound_sequence: mas de %d capas en el instrumento", MAX_LAYERS); return 0; }
        if (!parse_layer(p, len, &inst[ni])) return 0;
        ni++;
        if (!bar) break;
        p = bar + 1;
    }
    /* leer los pasos */
    int32_t cap = 64, count = 0, step = 0;
    SeqNote *ev = malloc((size_t)cap * sizeof *ev);
    if (!ev) return 0;
    SeqNote *last = NULL;
    for (const char *p = notes; *p; ) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '|') p++;
        if (!*p) break;
        const char *w = p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' && *p != '|') p++;
        size_t len = (size_t)(p - w);
        if (len == 1 && *w == '.') { last = NULL; step++; continue; }
        if (len == 1 && *w == '-') { if (last) last->steps++; step++; continue; }
        if (count == cap) {
            cap *= 2;
            SeqNote *g = realloc(ev, (size_t)cap * sizeof *g);
            if (!g) { free(ev); return 0; }
            ev = g;
        }
        SeqNote *e = &ev[count];
        e->nfreq = 0; e->step = step; e->steps = 1;
        for (const char *q = w; q < p; ) {                    /* acorde: C3+E3+G3 */
            const char *plus = memchr(q, '+', (size_t)(p - q));
            size_t nl = plus ? (size_t)(plus - q) : (size_t)(p - q);
            if (e->nfreq == SEQ_MAX_CHORD || !note_freq(q, nl, &e->freq[e->nfreq])) {
                fw__set_error("fw_sound_sequence: nota invalida '%.*s'", (int)len, w);
                free(ev);
                return 0;
            }
            e->nfreq++;
            q += nl + (plus ? 1 : 0);
        }
        count++;
        last = e;
        step++;
    }
    if (step == 0) { free(ev); fw__set_error("fw_sound_sequence: no hay pasos"); return 0; }
    float step_s = 60.0f / bpm / (float)steps_per_beat;
    float total = step * step_s;
    if (total > SEQ_MAX_SECONDS) { free(ev); fw__set_error("fw_sound_sequence: dura mas de %g s", SEQ_MAX_SECONDS); return 0; }
    int32_t n = (int32_t)(total * RATE + 0.5f);
    int32_t tail = (int32_t)(MAX_SECONDS * RATE) + 1;
    float *pcm = calloc((size_t)n + (size_t)tail, sizeof *pcm);
    if (!pcm) { free(ev); fw__set_error("fw_sound_sequence: sin memoria"); return 0; }
    for (int32_t k = 0; k < count; k++) {
        for (int32_t f = 0; f < ev[k].nfreq; f++)
            for (int i = 0; i < ni; i++) {
                Layer L = inst[i];
                float ratio = ev[k].freq[f] / 440.0f;
                L.freq *= ratio;
                if (L.freq_end > 0) L.freq_end *= ratio;
                if (!L.has_duration) L.duration = ev[k].steps * step_s;
                if (L.duration > MAX_SECONDS) L.duration = MAX_SECONDS;
                L.seed += (uint32_t)k * 7919u;
                render_layer_at(&L, pcm, (int32_t)((float)ev[k].step * step_s * RATE + 0.5f) + (int32_t)(L.delay * RATE));
            }
    }
    free(ev);
    for (int32_t i = n; i < n + tail; i++) pcm[(i - n) % n] += pcm[i];   /* la cola vuelve al principio */
    for (int32_t i = 0; i < n; i++) {
        float s = pcm[i];
        pcm[i] = s > 1 ? 1 : s < -1 ? -1 : s;
    }
    *out_pcm = pcm;
    *out_rate = RATE;
    return n;
}
