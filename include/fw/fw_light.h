/*
 * fw_light.h - Luces y sombras 2D: oscuridad, antorchas, linternas.
 *
 * Modo inmediato, como el dibujo: cada frame se dicen las luces y lo que
 * tapa, y fw_light_draw oscurece lo ya dibujado dejando ver solo lo iluminado.
 *
 *   fw_light_set_ambient(fw_rgb(25, 25, 45));             // la noche
 *   while (fw_frame()) {
 *       ...dibujar el mundo (con camara)...
 *       fw_light_add(jugador_x, jugador_y, 160, fw_rgb(255, 200, 140));
 *       fw_light_add_cone(x, y, 260, FW_WHITE, angulo, 25); // linterna
 *       fw_light_add_occluder_grid(mapa, "#");             // paredes que tapan
 *       fw_light_draw();                                   // oscurece y aplica
 *       fw_camera_reset(); ...interfaz (no se oscurece)...
 *   }
 *
 * Posiciones en el mundo (siguen a la camara). El alfa del color es la
 * intensidad. Las paredes se ven iluminadas de frente y tiran sombra detras.
 * fw_light_level dice cuanta luz hay en un punto (sigilo, enemigos que ven).
 */
#ifndef FW_LIGHT_H
#define FW_LIGHT_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void  FW_CALL fw_light_set_ambient(FwColor color);    /* FW_WHITE = sin oscuridad */
FW_API void  FW_CALL fw_light_set_shadows(FwBool enabled);   /* si */
FW_API void  FW_CALL fw_light_add(float x, float y, float radius, FwColor color);
FW_API void  FW_CALL fw_light_add_cone(float x, float y, float radius, FwColor color,
                                       float angle_deg, float spread_deg);   /* spread: a cada lado */
FW_API void  FW_CALL fw_light_add_occluder(float x, float y, float w, float h);
FW_API void  FW_CALL fw_light_add_occluder_grid(FwGrid grid, const char *chars);
FW_API void  FW_CALL fw_light_draw(void);
FW_API float FW_CALL fw_light_level(float x, float y);       /* 0 oscuro .. 1 pleno; luces de este frame */

FW_EXTERN_C_END
#endif /* FW_LIGHT_H */
