/* fw_math.c - Ayudas de movimiento (funciones puras). */
#include "fw_internal.h"
#include <math.h>

#define DEG (3.14159265358979f / 180.0f)

FW_API float FW_CALL fw_lerp(float a, float b, float t) { return a + (b - a) * t; }
FW_API float FW_CALL fw_clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

FW_API float FW_CALL fw_distance(float x1, float y1, float x2, float y2)
{
    return hypotf(x2 - x1, y2 - y1);
}

FW_API float FW_CALL fw_angle_to(float x1, float y1, float x2, float y2)
{
    float a = atan2f(y2 - y1, x2 - x1) / DEG;
    return a < 0 ? a + 360.0f : a;
}

FW_API float FW_CALL fw_dir_x(float angle_deg) { return cosf(angle_deg * DEG); }

FW_API float FW_CALL fw_angle_difference(float from, float to)
{
    float d = fmodf(to - from, 360.0f);
    if (d > 180.0f) d -= 360.0f;
    if (d < -180.0f) d += 360.0f;
    return d;
}

FW_API float FW_CALL fw_rotate_towards(float angle, float target, float max_step)
{
    float d = fw_angle_difference(angle, target);
    if (max_step < 0) max_step = 0;
    if (d > max_step) d = max_step;
    if (d < -max_step) d = -max_step;
    float a = fmodf(angle + d, 360.0f);
    return a < 0 ? a + 360.0f : a;
}
FW_API float FW_CALL fw_dir_y(float angle_deg) { return sinf(angle_deg * DEG); }

FW_API float FW_CALL fw_move_towards(float current, float target, float max_step)
{
    float d = target - current;
    if (fabsf(d) <= max_step) return target;
    return current + (d > 0 ? max_step : -max_step);
}

FW_API float FW_CALL fw_move_towards_x(float x, float y, float tx, float ty, float max_step)
{
    float d = hypotf(tx - x, ty - y);
    return (d <= max_step || d == 0.0f) ? tx : x + (tx - x) / d * max_step;
}

FW_API float FW_CALL fw_move_towards_y(float x, float y, float tx, float ty, float max_step)
{
    float d = hypotf(tx - x, ty - y);
    return (d <= max_step || d == 0.0f) ? ty : y + (ty - y) / d * max_step;
}
