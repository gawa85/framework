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
 *
 * Relieve (mapas de normales): ademas de los colores, el juego dibuja las
 * normales de lo mismo y en el mismo lugar. Cada luz ilumina el lado de los
 * ladrillos, piedras y personajes que la mira y deja en sombra el otro:
 *
 *   FwTexture piedra_n = fw_texture_normal_map(piedra, 2);  // o una hecha en otro programa
 *   ...dibujar el mundo...
 *   fw_light_normals_begin();
 *   ...dibujar lo mismo con las normales (piedra_n en vez de piedra)...
 *   fw_light_normals_end();
 *   fw_light_add(...); fw_light_draw();
 *
 * Normales como en OpenGL: rojo = derecha, verde = arriba, azul = hacia la
 * camara (lo que no se dibuja queda plano). Con el tinte blanco y sin girar.
 * fw_light_set_height: a que altura del piso estan las luces (bajas = el
 * relieve se marca mas). Hace falta FW_INIT_SHADERS; sin shaders se ve como
 * antes, sin relieve (fw_light_relief_supported).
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

FW_API void      FW_CALL fw_light_normals_begin(void);        /* lo que se dibuje son normales */
FW_API void      FW_CALL fw_light_normals_end(void);
FW_API void      FW_CALL fw_light_set_height(float pixels);   /* altura de las luces (48) */
FW_API void      FW_CALL fw_light_set_relief(float strength); /* 0 sin relieve .. 1 (1) */
FW_API FwBool    FW_CALL fw_light_relief_supported(void);
FW_API FwTexture FW_CALL fw_texture_normal_map(FwTexture tex, float strength);  /* relieve del brillo */

FW_EXTERN_C_END
#endif /* FW_LIGHT_H */
