/*
 * fw_iso.h - Mundo isometrico: el juego piensa en CASILLAS, fw hace la matematica.
 *
 *   fw_iso_setup(32, 16);                     // rombo de 32x16 px
 *   fw_iso_draw_floor(pasto, col, row);       // piso: siempre detras
 *   fw_iso_draw_block(cubo, col, row, 0);     // bloques: se ordenan solos
 *   fw_iso_draw_sprite(heroe, x, y, 0, flip); // por los pies, en el centro de la casilla
 *   fw_iso_mouse_col() / fw_iso_mouse_row()   // casilla bajo el mouse (con camara y zoom)
 *
 * Coordenadas: col crece hacia abajo-derecha, row hacia abajo-izquierda.
 * Se aceptan decimales (col = 3.5) para moverse suave entre casillas.
 * z = altura en pixeles (sube en pantalla).
 *
 * Orden de dibujo AUTOMATICO: lo isometrico se acumula y se dibuja ordenado
 * (atras -> adelante) apenas se dibuja otra cosa (HUD, texto...) o al final
 * del frame. No hace falta ordenar nada a mano.
 */
#ifndef FW_ISO_H
#define FW_ISO_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Configuracion ---------------------------------------------------------- */
FW_API void  FW_CALL fw_iso_setup(int32_t tile_w, int32_t tile_h);   /* default 32x16 */
FW_API void  FW_CALL fw_iso_set_origin(float x, float y);            /* donde cae la casilla (0,0) */
/* Paredes que no tapan al heroe (como en Diablo): los bloques y tiles altos
 * que estan DELANTE de (col, row) y cubren el punto a altura z (pixeles) dentro
 * de radius se dibujan con esa opacidad (0..1). radius 0 = apagado. */
FW_API void  FW_CALL fw_iso_set_reveal(float col, float row, float z, float radius, float alpha);

/* Conversion casilla <-> mundo (coords de dibujo, las que usa la camara) -- */
FW_API float FW_CALL fw_iso_to_world_x(float col, float row, float z);
FW_API float FW_CALL fw_iso_to_world_y(float col, float row, float z);
FW_API float FW_CALL fw_iso_col_at(float world_x, float world_y);    /* con decimales */
FW_API float FW_CALL fw_iso_row_at(float world_x, float world_y);

/* Casilla bajo el mouse (entera; tiene en cuenta camara, zoom y rotacion) */
FW_API int32_t FW_CALL fw_iso_mouse_col(void);
FW_API int32_t FW_CALL fw_iso_mouse_row(void);

/* Dibujo ------------------------------------------------------------------ *
 * floor  : imagen del rombo (ej. 32x16), su borde superior en el vertice
 *          de arriba de la casilla. Siempre detras de todo lo demas.
 * block  : igual que floor pero se ordena con los sprites (cubos, paredes;
 *          ej. 32x32 = rombo arriba + costados abajo). z lo eleva.
 * sprite : centro-abajo de la imagen (los pies) en el centro de la casilla.
 * diamond: rombo de color sobre el piso (seleccion, cursor, rango...).
 * Para un mapa con niebla y caminos: FwGrid con forma FW_GRID_ISO (fw_grid.h). */
FW_API void FW_CALL fw_iso_draw_floor(FwTexture tex, float col, float row);
FW_API void FW_CALL fw_iso_draw_block(FwTexture tex, float col, float row, float z);
FW_API void FW_CALL fw_iso_draw_sprite(FwTexture tex, float col, float row, float z, int32_t flip);
FW_API void FW_CALL fw_iso_draw_frame(FwTexture sheet, int32_t frame_w, int32_t frame_h, int32_t frame,
                                      float col, float row, float z, int32_t flip);
/* Un animador parado en la casilla: su origen (o los pies) en el centro */
FW_API void FW_CALL fw_iso_draw_anim(FwAnimator anim, float col, float row, float z, int32_t flip);
FW_API void FW_CALL fw_iso_draw_diamond(float col, float row, float z, FwColor color, FwBool filled);
/* box: caja de color, sin imagenes (prototipos: paredes, cofres, personajes).
 *   size: lado en casillas (1 = la casilla entera, 0.4 = un pilar fino),
 *   centrada en la casilla como un sprite; height: alto en pixeles.
 * Arriba va el color y los costados mas oscuros. Se ordena con lo demas. */
FW_API void FW_CALL fw_iso_draw_box(float col, float row, float z, float size, float height, FwColor color);

/* Dibuja ya lo acumulado (normalmente no hace falta: es automatico). */
FW_API void FW_CALL fw_iso_flush(void);

FW_EXTERN_C_END
#endif /* FW_ISO_H */
