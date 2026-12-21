/* fw_util.c - Utilidades puras: azar reproducible y colisiones.
 * (No requieren fw_init: se pueden usar en cualquier momento.) */
#include "fw_internal.h"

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
