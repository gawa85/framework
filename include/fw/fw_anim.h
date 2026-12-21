/*
 * fw_anim.h - Animaciones con nombre sobre una hoja de sprites (cuadros iguales).
 *
 *   FwAnimator heroe = fw_anim_create(hoja, 16, 24);         // cuadros de 16x24
 *   fw_anim_add(heroe, "quieto",   0, 1, 1, FW_TRUE);
 *   fw_anim_add(heroe, "caminar",  0, 4, 10, FW_TRUE);         // cuadros 0..3 a 10 fps
 *   fw_anim_add_frames(heroe, "saludo", "4,5,4,5,0", 8, FW_FALSE);  // secuencia libre
 *   ...
 *   fw_anim_play(heroe, moviendose ? "caminar" : "quieto");  // no reinicia si ya esta
 *   fw_anim_draw(heroe, x, y, flip);
 *
 * El animador solo sabe QUE cuadro toca (fw_anim_frame); dibujarlo es aparte:
 *   fw_iso_draw_frame(hoja, 16, 24, fw_anim_frame(heroe), col, fila, 0, flip);
 * fw lo avanza solo cada frame (respeta fw_set_time_scale).
 *
 * DIRECCIONES (rol de accion, estrategia): hoja con UNA FILA POR DIRECCION
 * y los cuadros de cada animacion en columnas.
 *
 *   fw_anim_set_directions(heroe, "S,SW,W,NW,N,NE,E,SE");     // que fila es cada una
 *   fw_anim_add_directional(heroe, "caminar", 0, 0, 4, 10, FW_TRUE); // fila 0.., col 0..3
 *   fw_anim_add_directional(heroe, "atacar",  0, 4, 3, 12, FW_FALSE);
 *   fw_anim_face(heroe, vx, vy);        // mira hacia donde se mueve (quieto: igual)
 *   fw_anim_draw(heroe, x, y, FW_FLIP_NONE);
 *
 * Con 4 direcciones ("S,W,E,N") elige la mas parecida. Si faltan las del
 * lado derecho ("S,SW,W,NW,N") las dibuja espejando las del izquierdo.
 * Con vista isometrica, pasar el movimiento EN PANTALLA (no en casillas).
 */
#ifndef FW_ANIM_H
#define FW_ANIM_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwAnimator FW_CALL fw_anim_create(FwTexture sheet, int32_t frame_w, int32_t frame_h);
FW_API void       FW_CALL fw_anim_free(FwAnimator anim);

FW_API void FW_CALL fw_anim_add(FwAnimator anim, const char *name, int32_t first_frame, int32_t frame_count,
                                float fps, FwBool loop);
FW_API void FW_CALL fw_anim_add_frames(FwAnimator anim, const char *name, const char *frames, float fps, FwBool loop);

FW_API void        FW_CALL fw_anim_play(FwAnimator anim, const char *name);   /* si ya esta, sigue */
FW_API void        FW_CALL fw_anim_restart(FwAnimator anim);
FW_API void        FW_CALL fw_anim_set_speed(FwAnimator anim, float multiplier);
FW_API const char *FW_CALL fw_anim_current(FwAnimator anim);
FW_API FwBool      FW_CALL fw_anim_finished(FwAnimator anim);   /* animacion sin loop que termino */
FW_API int32_t     FW_CALL fw_anim_frame(FwAnimator anim);      /* cuadro de la hoja que toca */

FW_API void FW_CALL fw_anim_draw(FwAnimator anim, float x, float y, int32_t flip);

/* Direcciones -------------------------------------------------------------- */
#define FW_DIR_EAST      0
#define FW_DIR_SOUTHEAST 1
#define FW_DIR_SOUTH     2
#define FW_DIR_SOUTHWEST 3
#define FW_DIR_WEST      4
#define FW_DIR_NORTHWEST 5
#define FW_DIR_NORTH     6
#define FW_DIR_NORTHEAST 7
FW_API void    FW_CALL fw_anim_set_directions(FwAnimator anim, const char *row_order);  /* E SE S SW W NW N NE (O = W) */
FW_API void    FW_CALL fw_anim_add_directional(FwAnimator anim, const char *name, int32_t first_row,
                                               int32_t first_col, int32_t frame_count, float fps, FwBool loop);
FW_API void    FW_CALL fw_anim_face(FwAnimator anim, float dx, float dy);     /* hacia ese lado */
FW_API void    FW_CALL fw_anim_set_angle(FwAnimator anim, float degrees);     /* 0 derecha, 90 abajo */
FW_API void    FW_CALL fw_anim_set_direction(FwAnimator anim, int32_t dir);   /* FW_DIR_* */
FW_API int32_t FW_CALL fw_anim_direction(FwAnimator anim);
/* Espejo que agrega la direccion (FW_FLIP_H cuando usa la fila del otro
 * lado). fw_anim_draw ya lo aplica; sirve para dibujar a mano:
 *   fw_iso_draw_frame(hoja, w, h, fw_anim_frame(a), c, f, 0, fw_anim_flip(a)); */
FW_API int32_t FW_CALL fw_anim_flip(FwAnimator anim);

FW_EXTERN_C_END
#endif /* FW_ANIM_H */
