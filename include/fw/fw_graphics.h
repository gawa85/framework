/*
 * fw_graphics.h - Dibujo 2D inmediato: primitivas, color, camara, recorte.
 * Sin estado de "color actual": cada llamada recibe su color. Esto evita
 * errores tipicos y hace trivial el binding a otros lenguajes.
 */
#ifndef FW_GRAPHICS_H
#define FW_GRAPHICS_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Color ----------------------------------------------------------------- */
#define FW_RGBA(r, g, b, a) ((FwColor)(((uint32_t)(r) << 24) | ((uint32_t)(g) << 16) | ((uint32_t)(b) << 8) | (uint32_t)(a)))
#define FW_RGB(r, g, b)     FW_RGBA(r, g, b, 255)

#define FW_BLACK       0x000000FFu
#define FW_WHITE       0xFFFFFFFFu
#define FW_GRAY        0x808080FFu
#define FW_RED         0xE63946FFu
#define FW_GREEN       0x2A9D8FFFu
#define FW_BLUE        0x457B9DFFu
#define FW_YELLOW      0xF4D35EFFu
#define FW_ORANGE      0xF4A261FFu
#define FW_PURPLE      0x7B2CBFFFu
#define FW_TRANSPARENT 0x00000000u

/* Version funcion de las macros, para lenguajes sin preprocesador */
FW_API FwColor FW_CALL fw_rgba(int32_t r, int32_t g, int32_t b, int32_t a);
FW_API FwColor FW_CALL fw_rgb(int32_t r, int32_t g, int32_t b);
FW_API FwColor FW_CALL fw_hsv(float h, float s, float v, float a);
FW_API FwColor FW_CALL fw_color_lerp(FwColor from, FwColor to, float t);

/* Modos de mezcla */
#define FW_BLEND_NONE  0
#define FW_BLEND_ALPHA 1   /* default */
#define FW_BLEND_ADD   2
#define FW_BLEND_MUL   3

/* Pantalla -------------------------------------------------------------- */
FW_API void FW_CALL fw_set_clear_color(FwColor color);  /* usado por fw_frame */
FW_API void FW_CALL fw_clear(FwColor color);            /* limpia ya mismo    */
FW_API void FW_CALL fw_set_blend_mode(int32_t mode);
FW_API FwBool FW_CALL fw_save_screenshot(const char *bmp_path);  /* frame actual (antes de fw_frame) */

/* Primitivas ------------------------------------------------------------ */
FW_API void FW_CALL fw_draw_pixel(float x, float y, FwColor color);
FW_API void FW_CALL fw_draw_line(float x1, float y1, float x2, float y2, FwColor color);
FW_API void FW_CALL fw_draw_rect(float x, float y, float w, float h, FwColor color);
FW_API void FW_CALL fw_fill_rect(float x, float y, float w, float h, FwColor color);
FW_API void FW_CALL fw_draw_circle(float cx, float cy, float radius, FwColor color);
FW_API void FW_CALL fw_fill_circle(float cx, float cy, float radius, FwColor color);
FW_API void FW_CALL fw_fill_triangle(float x1, float y1, float x2, float y2, float x3, float y3, FwColor color);

/* Camara 2D (afecta todo el dibujo hasta fw_camera_reset) ----------------- *
 * El punto del mundo (x, y) se ve en el centro de la pantalla, con zoom y
 * rotacion alrededor de ese centro. Ideal para seguir al jugador:
 *     fw_camera_set(jugador_x, jugador_y, 1.0f, 0.0f);
 * Sin camara (default) el mundo coincide con la pantalla: (0,0) arriba-izq.
 * El texto de debug no se ve afectado (es para HUD).                      */
FW_API void  FW_CALL fw_camera_set(float x, float y, float zoom, float rotation_deg);
FW_API void  FW_CALL fw_camera_reset(void);
FW_API float FW_CALL fw_screen_to_world_x(float sx, float sy);
FW_API float FW_CALL fw_screen_to_world_y(float sx, float sy);

/* Recorte --------------------------------------------------------------- */
FW_API void FW_CALL fw_clip_set(int32_t x, int32_t y, int32_t w, int32_t h);
FW_API void FW_CALL fw_clip_reset(void);

FW_EXTERN_C_END
#endif /* FW_GRAPHICS_H */
