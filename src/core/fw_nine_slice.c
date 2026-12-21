/* fw_nine_slice.c - Dibujar un marco estirable (9 partes) con la API publica. */
#include "fw_internal.h"

FW_API void FW_CALL fw_draw_nine_slice(FwTexture tex, float sx, float sy, float sw, float sh,
                                       float border, float x, float y, float w, float h, FwColor tint)
{
    FW_CHECK_INIT_VOID();
    if (w <= 0 || h <= 0) return;
    if (sw <= 0 || sh <= 0) { sx = sy = 0; sw = (float)fw_texture_width(tex); sh = (float)fw_texture_height(tex); }
    if (sw <= 0 || sh <= 0) return;                                 /* textura invalida: ya hay error */
    float b = border < 0 ? 0 : border;
    if (b * 2 > sw) b = sw / 2;
    if (b * 2 > sh) b = sh / 2;
    float d = b;                                                    /* marco en pantalla */
    if (d * 2 > w) d = w / 2;
    if (d * 2 > h) d = h / 2;
    const float s_x[4] = { sx, sx + b, sx + sw - b, sx + sw }, s_y[4] = { sy, sy + b, sy + sh - b, sy + sh };
    const float d_x[4] = { x, x + d, x + w - d, x + w }, d_y[4] = { y, y + d, y + h - d, y + h };
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++) {
            float dw = d_x[i + 1] - d_x[i], dh = d_y[j + 1] - d_y[j];
            float ssw = s_x[i + 1] - s_x[i], ssh = s_y[j + 1] - s_y[j];
            if (dw <= 0 || dh <= 0 || ssw <= 0 || ssh <= 0) continue;
            fw_draw_texture_ex(tex, s_x[i], s_y[j], ssw, ssh, d_x[i], d_y[j], dw, dh, 0, 0, 0, FW_FLIP_NONE, tint);
        }
}
