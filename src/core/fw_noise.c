/* fw_noise.c - Ruido de Perlin 2D con semilla: valores suaves para generar
 * terreno, nubes, temblores de camara, etc. */
#include "fw_internal.h"
#include <math.h>

static uint8_t g_perm[512];
static bool    g_ready;

static uint32_t next(uint32_t *s) { *s = *s * 1664525u + 1013904223u; return *s >> 8; }

FW_API void FW_CALL fw_noise_seed(uint32_t seed)
{
    uint32_t s = seed ^ 0x9E3779B9u;
    for (int i = 0; i < 256; i++) g_perm[i] = (uint8_t)i;
    for (int i = 255; i > 0; i--) {
        int j = (int)(next(&s) % (uint32_t)(i + 1));
        uint8_t t = g_perm[i]; g_perm[i] = g_perm[j]; g_perm[j] = t;
    }
    for (int i = 0; i < 256; i++) g_perm[256 + i] = g_perm[i];
    g_ready = true;
}

static float fade(float t) { return t * t * t * (t * (t * 6 - 15) + 10); }
static float grad(int h, float x, float y)
{
    switch (h & 7) {
    case 0: return x + y;  case 1: return x - y;  case 2: return -x + y; case 3: return -x - y;
    case 4: return x;      case 5: return -x;     case 6: return y;      default: return -y;
    }
}

static float perlin(float x, float y)
{
    if (!g_ready) fw_noise_seed(0);
    float fx = floorf(x), fy = floorf(y);
    int xi = (int)fx & 255, yi = (int)fy & 255;
    x -= fx; y -= fy;
    float u = fade(x), v = fade(y);
    int aa = g_perm[g_perm[xi] + yi], ab = g_perm[g_perm[xi] + yi + 1];
    int ba = g_perm[g_perm[xi + 1] + yi], bb = g_perm[g_perm[xi + 1] + yi + 1];
    float a = grad(aa, x, y) + u * (grad(ba, x - 1, y) - grad(aa, x, y));
    float b = grad(ab, x, y - 1) + u * (grad(bb, x - 1, y - 1) - grad(ab, x, y - 1));
    return a + v * (b - a);                              /* aprox. -1..1 */
}

FW_API float FW_CALL fw_noise(float x, float y)
{
    float n = perlin(x, y) * 0.5f + 0.5f;
    return n < 0 ? 0 : n > 1 ? 1 : n;
}

FW_API float FW_CALL fw_noise_fractal(float x, float y, int32_t octaves)
{
    if (octaves < 1) octaves = 1;
    if (octaves > 10) octaves = 10;
    float sum = 0, amp = 1, norm = 0;
    for (int32_t i = 0; i < octaves; i++) {
        sum += perlin(x, y) * amp;
        norm += amp;
        amp *= 0.5f; x *= 2; y *= 2;
    }
    float n = sum / norm * 0.5f + 0.5f;
    return n < 0 ? 0 : n > 1 ? 1 : n;
}
