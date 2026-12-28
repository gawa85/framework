/*
 * fw_layout.h - Acomodar la interfaz sin sacar cuentas de pixeles.
 *
 * Dos formas, que se pueden mezclar:
 *
 * 1. Anclas: una caja de cierto tamano pegada a un borde o al centro de la
 *    pantalla (o del area actual), con un margen.
 *      fw_layout_screen();
 *      fw_layout_anchor(FW_ANCHOR_BOTTOM_RIGHT, 120, 40, 8);
 *      dibujar_minimapa(fw_layout_x(), fw_layout_y(), fw_layout_w(), fw_layout_h());
 *
 * 2. Recortes: se parte de un area y se le van cortando tiras. Cada corte
 *    deja el pedazo cortado como resultado (fw_layout_x/y/w/h) y achica el
 *    area que queda.
 *      fw_layout_screen();
 *      fw_layout_cut_top(24);      barra_de_arriba(fw_layout_x(), ...);
 *      fw_layout_cut_right(160);   panel_lateral(...);
 *      fw_layout_cut_bottom(48);   barra_rapida(...);
 *      fw_layout_rest();           el_mapa(...);            // lo que sobro
 *      fw_layout_grid(4, 2, 5);    // casilla 5 de una grilla de 4x2 en el area
 *
 * Como todo sale del tamano de la pantalla (fw_screen_width/height), al
 * cambiar la ventana la interfaz se reacomoda sola. fw_layout_push/pop
 * guardan y recuperan el area (para cortar adentro de un panel).
 */
#ifndef FW_LAYOUT_H
#define FW_LAYOUT_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_ANCHOR_TOP_LEFT     0
#define FW_ANCHOR_TOP          1
#define FW_ANCHOR_TOP_RIGHT    2
#define FW_ANCHOR_LEFT         3
#define FW_ANCHOR_CENTER       4
#define FW_ANCHOR_RIGHT        5
#define FW_ANCHOR_BOTTOM_LEFT  6
#define FW_ANCHOR_BOTTOM       7
#define FW_ANCHOR_BOTTOM_RIGHT 8

FW_API void  FW_CALL fw_layout_screen(void);                        /* area = la pantalla */
FW_API void  FW_CALL fw_layout_set(float x, float y, float w, float h);
FW_API void  FW_CALL fw_layout_anchor(int32_t anchor, float w, float h, float margin);
FW_API void  FW_CALL fw_layout_cut_top(float h);
FW_API void  FW_CALL fw_layout_cut_bottom(float h);
FW_API void  FW_CALL fw_layout_cut_left(float w);
FW_API void  FW_CALL fw_layout_cut_right(float w);
FW_API void  FW_CALL fw_layout_inset(float pixels);                 /* achica el area por los 4 lados */
FW_API void  FW_CALL fw_layout_rest(void);                          /* resultado = el area que queda */
FW_API void  FW_CALL fw_layout_grid(int32_t cols, int32_t rows, int32_t index);
FW_API void  FW_CALL fw_layout_use(void);                           /* area = el ultimo resultado */
FW_API void  FW_CALL fw_layout_push(void);
FW_API void  FW_CALL fw_layout_pop(void);
FW_API float FW_CALL fw_layout_x(void);                             /* el ultimo resultado */
FW_API float FW_CALL fw_layout_y(void);
FW_API float FW_CALL fw_layout_w(void);
FW_API float FW_CALL fw_layout_h(void);
FW_API FwBool FW_CALL fw_layout_hovered(void);                      /* el mouse esta en el resultado */

FW_EXTERN_C_END
#endif /* FW_LAYOUT_H */
