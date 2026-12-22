/* fw_util.c - Utilidades puras: azar reproducible y colisiones.
 * (No requieren fw_init: se pueden usar en cualquier momento.) */
#include "fw_internal.h"
#include <stdlib.h>
#include <time.h>

/* ==== Azar: xorshift32, reproducible con fw_random_seed ================== */
static uint32_t g_seed = 0x9E3779B9u;

static uint32_t next_u32(void)
{
    uint32_t x = g_seed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return g_seed = x;
}

FW_API void FW_CALL fw_random_seed(uint32_t seed) { g_seed = seed ? seed : 0x9E3779B9u; }

FW_API uint32_t FW_CALL fw_random_state(void) { return g_seed; }

FW_API uint32_t FW_CALL fw_random_randomize(void)
{
    uint64_t t = (uint64_t)time(NULL);
    if (fw__ctx.backend) t ^= fw__ctx.backend->platform->ticks_ns(fw__ctx.backend->self) * 0x9E3779B97F4A7C15ull;
    uint32_t s = (uint32_t)(t ^ (t >> 32));
    s ^= s >> 16; s *= 0x7FEB352Du; s ^= s >> 15;               /* mezclar bien los bits */
    s = fw__replay_seed(s);                                      /* partida grabada: la misma */
    fw_random_seed(s);
    return g_seed;
}

FW_API int32_t FW_CALL fw_random_int(int32_t min, int32_t max)
{
    if (max < min) { int32_t t = min; min = max; max = t; }
    uint64_t range = (uint64_t)((int64_t)max - (int64_t)min) + 1u;
    return (int32_t)((int64_t)min + (int64_t)(next_u32() % range));
}

FW_API float FW_CALL fw_random_float(float min, float max)
{
    float t = (float)(next_u32() >> 8) / 16777216.0f;   /* [0, 1) con 24 bits */
    return min + (max - min) * t;
}

/* Con pesos: "60,30,10" -> 0 seis veces de cada diez, 1 tres, 2 una.
 * Los pesos no tienen que sumar nada en especial. -1 si el texto esta mal. */
FW_API int32_t FW_CALL fw_random_pick(const char *weights)
{
    enum { MAX_PESOS = 64 };
    double peso[MAX_PESOS], total = 0;
    int32_t n = 0;
    const char *p = weights;
    while (p && *p) {
        char *fin;
        double w = strtod(p, &fin);
        if (fin == p || w < 0 || n == MAX_PESOS) { fw__set_error("fw_random_pick: pesos invalidos '%s'", weights); return -1; }
        peso[n++] = w;
        total += w;
        p = fin;
        while (*p == ' ') p++;
        if (*p == ',') p++;
        else if (*p) { fw__set_error("fw_random_pick: pesos invalidos '%s'", weights); return -1; }
    }
    if (total <= 0) { fw__set_error("fw_random_pick: hace falta algun peso mayor que 0"); return -1; }
    double x = (double)(next_u32() >> 8) / 16777216.0 * total;
    for (int32_t i = 0; i < n; i++) {
        if (x < peso[i]) return i;
        x -= peso[i];
    }
    for (int32_t i = n - 1; i >= 0; i--) if (peso[i] > 0) return i;     /* redondeo */
    return -1;
}

/* ==== Colisiones ========================================================== */
FW_API FwBool FW_CALL fw_rects_overlap(float x1, float y1, float w1, float h1,
                                       float x2, float y2, float w2, float h2)
{
    return x1 < x2 + w2 && x2 < x1 + w1 && y1 < y2 + h2 && y2 < y1 + h1;
}

FW_API FwBool FW_CALL fw_circles_overlap(float x1, float y1, float r1, float x2, float y2, float r2)
{
    float dx = x2 - x1, dy = y2 - y1, r = r1 + r2;
    return dx * dx + dy * dy < r * r;
}

FW_API FwBool FW_CALL fw_point_in_rect(float px, float py, float x, float y, float w, float h)
{
    return px >= x && px < x + w && py >= y && py < y + h;
}

FW_API float FW_CALL fw_parse_number(const char *s, float fallback)
{
    if (!s) return fallback;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    double sign = 1, v = 0, scale = 1;
    if (*s == '-' || *s == '+') { if (*s == '-') sign = -1; s++; }
    bool digits = false;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s++ - '0'); digits = true; }
    if (*s == '.' || *s == ',') {
        s++;
        while (*s >= '0' && *s <= '9') { scale /= 10; v += (*s++ - '0') * scale; digits = true; }
    }
    if (!digits) return fallback;
    if (*s == 'e' || *s == 'E') {
        const char *e = s + 1;
        int es = 1, ev = 0;
        if (*e == '-' || *e == '+') { if (*e == '-') es = -1; e++; }
        if (*e >= '0' && *e <= '9') {
            while (*e >= '0' && *e <= '9') ev = ev * 10 + (*e++ - '0');
            for (int i = 0; i < ev && i < 40; i++) v = es > 0 ? v * 10 : v / 10;
            s = e;
        }
    }
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    return *s ? fallback : (float)(sign * v);
}
