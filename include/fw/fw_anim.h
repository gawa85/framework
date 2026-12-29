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
 *
 * ASEPRITE (Archivo > Exportar hoja de sprites, con datos JSON y etiquetas):
 *
 *   FwAnimator heroe = fw_anim_load_aseprite("assets/heroe.json");  // y su .png al lado
 *   fw_anim_play(heroe, "caminar");     // una etiqueta de Aseprite
 *   fw_anim_draw(heroe, x, y, FW_FLIP_NONE);
 *
 * - Cada etiqueta es una animacion, con la duracion de cada cuadro y su
 *   sentido (adelante, al reves, ida y vuelta). Con "repeat" no se repite.
 * - Etiquetas con sufijo de direccion (caminar_S, caminar_SW, ... o _O, _SO)
 *   forman la animacion "caminar" de varias direcciones: fw_anim_face elige
 *   y las que faltan del lado derecho se espejan.
 * - Cuadros recortados y empaquetados: se dibujan en su lugar, sin saltar.
 * - Slices: la primera con pivote es el origen (los pies). Las demas son
 *   rectangulos por cuadro, por ejemplo "golpe" solo en los cuadros que
 *   lastiman: fw_anim_slice_has(heroe, "golpe") y su rectangulo relativo
 *   al origen (espejado si la direccion se espeja).
 * Muchos personajes iguales: fw_anim_copy comparte la imagen y los cuadros.
 *
 * OTRO RELOJ: un golpe con preparacion, impacto y vuelta (fw_fighter) dura lo
 * que dice el combate, no lo que dice la hoja. Cada frame, antes de dibujar:
 *   fw_anim_play(heroe, "golpe");
 *   fw_anim_set_progress(heroe, avance);     // 0..1 de todo el golpe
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
/* Personajes por capas (cuerpo, armadura, arma): cada frame, despues de
 * mover al que manda, las demas capas copian su animacion, momento y direccion */
FW_API void        FW_CALL fw_anim_sync(FwAnimator follower, FwAnimator leader);
FW_API void        FW_CALL fw_anim_set_speed(FwAnimator anim, float multiplier);
/* Progreso 0..1 de la animacion actual (en las de direccion, la de la direccion
 * que toca). Con set_progress manda otro reloj: las fases de un golpe, una
 * palanca a medio tirar. En la 1, una sin repetir queda terminada en el ultimo
 * cuadro. fw igual la avanza solo: ponerla cada frame, antes de dibujar. */
FW_API void        FW_CALL fw_anim_set_progress(FwAnimator anim, float progress);
FW_API float       FW_CALL fw_anim_progress(FwAnimator anim);
FW_API float       FW_CALL fw_anim_length(FwAnimator anim);        /* segundos, a velocidad 1 */
FW_API const char *FW_CALL fw_anim_current(FwAnimator anim);
FW_API FwBool      FW_CALL fw_anim_finished(FwAnimator anim);   /* animacion sin loop que termino */
FW_API int32_t     FW_CALL fw_anim_frame(FwAnimator anim);      /* cuadro de la hoja que toca */

/* Dibuja con el origen en (x, y); sin origen, (x, y) es la esquina de arriba a la izquierda */
FW_API void FW_CALL fw_anim_draw(FwAnimator anim, float x, float y, int32_t flip);
/* Capas pegadas: armadura, casco, arma o capa que se dibujan con el cuerpo.
 *   FwAnimator cuerpo = fw_anim_load_aseprite("heroe.json");
 *   FwAnimator casco = fw_anim_load_aseprite("yelmo.json");   // mismas animaciones
 *   fw_anim_attach(cuerpo, casco, 10);      // depth >= 0: delante del cuerpo
 *   fw_anim_attach(cuerpo, capa_atras, -5); //        < 0: detras
 *   fw_anim_draw(cuerpo, x, y, 0);          // dibuja las tres, en orden
 * Al dibujar, cada capa copia la animacion, el momento, la direccion y la
 * escala del cuerpo (como fw_anim_sync); su tinte se multiplica por el del
 * cuerpo (un golpe que destella tine todo; una pieza gastada, solo ella).
 * Una capa sin la animacion actual (un arma sin "muerte") no se dibuja.
 * Hasta 16 capas; pegar otra vez la misma le cambia la profundidad. Sacar
 * el equipo es fw_anim_detach. Valen para fw_anim_draw y los reflejos del
 * agua; las capas no se borran con el cuerpo (son tuyas). */
FW_API FwBool  FW_CALL fw_anim_attach(FwAnimator base, FwAnimator part, int32_t depth);
FW_API void    FW_CALL fw_anim_detach(FwAnimator base, FwAnimator part);
FW_API void    FW_CALL fw_anim_detach_all(FwAnimator base);
FW_API int32_t FW_CALL fw_anim_attached_count(FwAnimator base);
/* Tinte (se multiplica: FW_WHITE = sin cambio; el alfa hace transparente) y
 * escala, alrededor del ancla. Valen para fw_anim_draw y fw_iso_draw_anim:
 * un golpe que destella, un enemigo que avisa, un jefe mas grande. */
FW_API void    FW_CALL fw_anim_set_tint(FwAnimator anim, FwColor color);
FW_API FwColor FW_CALL fw_anim_tint(FwAnimator anim);
FW_API void    FW_CALL fw_anim_set_scale(FwAnimator anim, float scale);
FW_API float   FW_CALL fw_anim_scale(FwAnimator anim);
FW_API void    FW_CALL fw_anim_set_origin(FwAnimator anim, float x, float y);   /* en pixeles del cuadro */
FW_API float   FW_CALL fw_anim_origin_x(FwAnimator anim);
FW_API float   FW_CALL fw_anim_origin_y(FwAnimator anim);
FW_API int32_t FW_CALL fw_anim_frame_width(FwAnimator anim);
FW_API int32_t FW_CALL fw_anim_frame_height(FwAnimator anim);
FW_API void    FW_CALL fw_anim_set_loop(FwAnimator anim, const char *name, FwBool loop);
/* Cuadro dentro de la animacion (0, 1, 2...) y si empezo uno nuevo en este
 * frame: para sonar un paso o soltar el golpe en el cuadro justo. */
FW_API int32_t FW_CALL fw_anim_frame_index(FwAnimator anim);
FW_API FwBool  FW_CALL fw_anim_frame_changed(FwAnimator anim);

/* Aseprite y otros atlas --------------------------------------------------- */
FW_API FwAnimator FW_CALL fw_anim_load_aseprite(const char *json_path);
FW_API FwAnimator FW_CALL fw_anim_create_from_data(FwTexture sheet, FwData data, const char *path);
FW_API FwAnimator FW_CALL fw_anim_copy(FwAnimator anim);       /* misma hoja y animaciones, su propio tiempo */
FW_API FwBool     FW_CALL fw_anim_slice_has(FwAnimator anim, const char *name);   /* en el cuadro actual */
FW_API float      FW_CALL fw_anim_slice_x(FwAnimator anim, const char *name);     /* relativo al origen */
FW_API float      FW_CALL fw_anim_slice_y(FwAnimator anim, const char *name);
FW_API float      FW_CALL fw_anim_slice_w(FwAnimator anim, const char *name);
FW_API float      FW_CALL fw_anim_slice_h(FwAnimator anim, const char *name);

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
