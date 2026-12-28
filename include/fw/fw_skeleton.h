/* fw_skeleton.h - Animacion por huesos (esqueletos 2D).
 *
 * Un personaje armado con piezas (imagenes) pegadas a huesos. Cada hueso
 * cuelga de otro: mover el brazo mueve la mano y la espada. Las
 * animaciones guardan, en el tiempo, cuanto se corre, gira o estira cada
 * hueso respecto de su pose de reposo; el motor interpola entre llaves,
 * mezcla una animacion con la siguiente y dibuja las piezas en orden.
 *
 * Se arma de dos formas:
 *   - fw_skeleton_load_dragonbones: lo exportado por DragonBones (formato
 *     JSON 5.x: archivo _ske.json + atlas _tex.json y su png).
 *   - en codigo: add_bone, add_part, key_* (tiempos en segundos).
 *
 *   FwSkeleton s = fw_skeleton_load_dragonbones("caballero_ske.json", "");
 *   fw_skeleton_play(s, "caminar", FW_TRUE);
 *   ... cada cuadro:
 *   fw_skeleton_update(s, fw_delta());
 *   fw_skeleton_draw(s, x, y, 1, mirando_izquierda);
 *   if (strcmp(fw_skeleton_poll_event(s), "golpe") == 0) ...
 *
 * Angulos en grados, en el sentido del reloj (y crece hacia abajo).
 */
#ifndef FW_SKELETON_H
#define FW_SKELETON_H
#include "fw_types.h"

#ifdef __cplusplus
extern "C" {
#endif

FW_API FwSkeleton FW_CALL fw_skeleton_create(void);
/* atlas = "" -> el mismo nombre con _tex.json en vez de _ske.json */
FW_API FwSkeleton FW_CALL fw_skeleton_load_dragonbones(const char *ske_path, const char *atlas_path);
FW_API void       FW_CALL fw_skeleton_free(FwSkeleton skeleton);

/* --- Armar en codigo -------------------------------------------------
 * parent = "" para la raiz. x, y, rotation: pose de reposo respecto del
 * padre. Devuelven el indice (o -1).                                   */
FW_API int32_t FW_CALL fw_skeleton_add_bone(FwSkeleton skeleton, const char *name, const char *parent,
                                            float x, float y, float rotation, float length);
/* Una pieza: la region de la textura, centrada en (x, y) del hueso y
 * girada. Se dibujan en el orden en que se agregan.                    */
FW_API int32_t FW_CALL fw_skeleton_add_part(FwSkeleton skeleton, const char *name, const char *bone,
                                            FwTexture texture, float src_x, float src_y, float src_w,
                                            float src_h, float x, float y, float rotation);
/* Otra imagen para la misma pieza (otra arma, otra cara); 0 es la primera */
FW_API int32_t FW_CALL fw_skeleton_add_display(FwSkeleton skeleton, const char *part, FwTexture texture,
                                               float src_x, float src_y, float src_w, float src_h,
                                               float x, float y, float rotation);

/* Llaves de animacion (se crea la animacion al nombrarla). Son cambios
 * sobre la pose de reposo: mover suma, girar suma, estirar multiplica.  */
FW_API void FW_CALL fw_skeleton_key_move(FwSkeleton skeleton, const char *animation, const char *bone,
                                         float time, float x, float y);
FW_API void FW_CALL fw_skeleton_key_turn(FwSkeleton skeleton, const char *animation, const char *bone,
                                         float time, float degrees);
FW_API void FW_CALL fw_skeleton_key_scale(FwSkeleton skeleton, const char *animation, const char *bone,
                                          float time, float scale_x, float scale_y);
/* Que imagen muestra una pieza desde ese momento (-1 = ninguna) */
FW_API void FW_CALL fw_skeleton_key_display(FwSkeleton skeleton, const char *animation, const char *part,
                                            float time, int32_t display);
/* Un aviso con nombre al pasar por ese momento (paso, golpe...) */
FW_API void FW_CALL fw_skeleton_add_event(FwSkeleton skeleton, const char *animation, float time,
                                          const char *name);
/* Largo (si no, la ultima llave). */
FW_API void FW_CALL fw_skeleton_set_length(FwSkeleton skeleton, const char *animation, float seconds);

/* --- Reproducir ---------------------------------------------------------
 * play: si ya es la que suena no la reinicia. loop = FW_FALSE: se queda
 * en el ultimo cuadro y fw_skeleton_finished da FW_TRUE.               */
FW_API void        FW_CALL fw_skeleton_play(FwSkeleton skeleton, const char *animation, FwBool loop);
FW_API void        FW_CALL fw_skeleton_set_mix(FwSkeleton skeleton, float seconds);    /* 0.15 */
FW_API void        FW_CALL fw_skeleton_set_speed(FwSkeleton skeleton, float speed);    /* 1 */
FW_API void        FW_CALL fw_skeleton_update(FwSkeleton skeleton, float dt);
FW_API const char *FW_CALL fw_skeleton_animation(FwSkeleton skeleton);                 /* la actual */
FW_API float       FW_CALL fw_skeleton_time(FwSkeleton skeleton);
FW_API FwBool      FW_CALL fw_skeleton_finished(FwSkeleton skeleton);
/* Los avisos que pasaron, de a uno ("" = no hay mas) */
FW_API const char *FW_CALL fw_skeleton_poll_event(FwSkeleton skeleton);
FW_API int32_t     FW_CALL fw_skeleton_animation_count(FwSkeleton skeleton);
FW_API const char *FW_CALL fw_skeleton_animation_name(FwSkeleton skeleton, int32_t index);
FW_API float       FW_CALL fw_skeleton_animation_length(FwSkeleton skeleton, const char *animation);

/* --- Dibujar ---------------------------------------------------------
 * (x, y) es donde cae el origen del esqueleto (los pies, en general).  */
FW_API void FW_CALL fw_skeleton_draw(FwSkeleton skeleton, float x, float y, float scale, FwBool flip);
FW_API void FW_CALL fw_skeleton_set_color(FwSkeleton skeleton, FwColor tint);
FW_API void FW_CALL fw_skeleton_draw_bones(FwSkeleton skeleton, FwColor color);       /* para depurar */

/* --- Tocar desde el juego -------------------------------------------------
 * offset: se suma a la animacion (apuntar un brazo, mirar al jugador).
 * set_display: la imagen de una pieza cuando la animacion no la cambia.
 * bone_x/y/rotation: donde quedo el hueso en el ultimo draw (la punta de
 * la espada para un golpe o unas chispas; along = cuanto sobre el hueso,
 * 0 = la base, 1 = la punta segun su largo).                           */
FW_API void    FW_CALL fw_skeleton_bone_offset(FwSkeleton skeleton, const char *bone,
                                               float x, float y, float rotation);
FW_API void    FW_CALL fw_skeleton_set_display(FwSkeleton skeleton, const char *part, int32_t display);
FW_API float   FW_CALL fw_skeleton_bone_x(FwSkeleton skeleton, const char *bone, float along);
FW_API float   FW_CALL fw_skeleton_bone_y(FwSkeleton skeleton, const char *bone, float along);
FW_API float   FW_CALL fw_skeleton_bone_rotation(FwSkeleton skeleton, const char *bone);
FW_API int32_t FW_CALL fw_skeleton_bone_count(FwSkeleton skeleton);
FW_API int32_t FW_CALL fw_skeleton_part_count(FwSkeleton skeleton);

#ifdef __cplusplus
}
#endif
#endif
