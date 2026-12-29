/*
 * fw_water.h - Agua en el piso: reflejos que ondulan, ondas y brillos.
 *
 * El agua son las casillas de un mapa (FwGrid cuadrado) con ciertos valores.
 * Lo que se dibuja entre fw_water_begin y fw_water_end va a una capa de
 * reflejos: al cerrar se recorta a las casillas de agua, se ondula por filas
 * y se tine con el color del agua. El piso de agua lo dibuja el juego (con
 * su tileset) antes; los personajes, despues.
 *
 *   fw_water_setup(mapa, "~");                         // casillas de agua
 *   fw_water_set_color(fw_rgba(40, 60, 80, 170));      // tinte y fuerza del reflejo
 *   ...cada frame, despues del piso:
 *   fw_water_begin();
 *   fw_water_reflect(hoja, sx, sy, 16, 28, x, y, 16, 28, flip, FW_WHITE);  // como se dibuja normal
 *   fw_water_end();
 *   ...al pisar agua:
 *   if (fw_water_is_at(x, pies)) fw_water_ripple(x, pies);
 *
 * fw_water_reflect espeja hacia abajo desde el borde de abajo del dibujo (los
 * pies). Un personaje con animador: fw_water_reflect_anim(anim, x, y), con el
 * mismo (x, y) de fw_anim_draw; espeja desde el origen (los pies) con su
 * tinte y su escala, aunque los cuadros vengan recortados (Aseprite).
 * Entre begin y end tambien se puede dibujar cualquier cosa (luces, fuego) y
 * queda como reflejo. Usa la camara como todo lo demas.
 */
#ifndef FW_WATER_H
#define FW_WATER_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBool FW_CALL fw_water_setup(FwGrid grid, const char *chars);    /* 0 = sin agua */
FW_API void   FW_CALL fw_water_set_color(FwColor color);                 /* alfa = fuerza del reflejo */
FW_API void   FW_CALL fw_water_set_waves(float amplitude, float wavelength, float speed);   /* pixeles */
FW_API void   FW_CALL fw_water_set_shimmer(float amount);                /* brillos sueltos 0..1 */
FW_API FwBool FW_CALL fw_water_is_at(float x, float y);
FW_API void   FW_CALL fw_water_ripple(float x, float y);                 /* onda que se abre */
FW_API void   FW_CALL fw_water_begin(void);
FW_API void   FW_CALL fw_water_reflect(FwTexture tex, float src_x, float src_y, float src_w, float src_h,
                                       float x, float y, float w, float h, int32_t flip, FwColor tint);
FW_API void   FW_CALL fw_water_reflect_anim(FwAnimator anim, float x, float y);   /* x, y: su origen */
FW_API void   FW_CALL fw_water_end(void);

FW_EXTERN_C_END
#endif /* FW_WATER_H */
