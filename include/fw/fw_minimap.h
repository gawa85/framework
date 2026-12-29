/*
 * fw_minimap.h - Minimapa: el mapa entero en chiquito, con la niebla y lo
 * que muestra la camara. Click en el minimapa para ir a ese lugar.
 *
 *   fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 170));   // color de cada casilla
 *   fw_grid_set_color(mapa, ".", fw_rgb(110, 160, 80));
 *
 *   fw_minimap_draw(mapa, niebla, 380, 180, 96, 80);    // niebla puede ser FW_NONE
 *   if (fw_minimap_is_hovered() && fw_is_mouse_down(FW_MOUSE_LEFT))
 *       ir_a(fw_minimap_mouse_x(), fw_minimap_mouse_y());   // punto del mundo
 *
 * Se dibuja en coordenadas de pantalla (no le afecta la camara) y marca lo
 * que mostraba la ultima camara, aunque antes se haya llamado fw_camera_reset.
 *
 * MAPA ENCIMA (como en Diablo): fw_minimap_draw_overlay dibuja lo explorado
 * sobre el juego, sin fondo, con el punto del mundo (center_x, center_y) en el
 * medio de la pantalla y a escala (0.25: una casilla de 32 pixeles mide 8).
 * De las paredes (walls) solo se ven los bordes que dan a lo explorado, como
 * rayitas; las casillas con color (fw_grid_set_color) se rellenan con ese
 * color (con alfa queda traslucido: el agua azul, el barro marron). Lo que
 * nunca se vio no aparece, asi el mapa se va descubriendo solo.
 *
 *   fw_fog_reveal(niebla, col, fila, 6);                 // al caminar
 *   if (mapa_abierto)                                    // Tab
 *       fw_minimap_draw_overlay(mapa, niebla, heroe_x, heroe_y, 0.25f, "#",
 *                               fw_rgba(200, 180, 140, 150));
 *
 * Con casillas que no son cuadradas, de las paredes se ve un punto.
 */
#ifndef FW_MINIMAP_H
#define FW_MINIMAP_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void   FW_CALL fw_minimap_draw(FwGrid grid, FwFog fog, float x, float y, float width, float height);
FW_API FwBool FW_CALL fw_minimap_is_hovered(void);        /* el mouse esta sobre el ultimo minimapa */
FW_API float  FW_CALL fw_minimap_mouse_x(void);           /* punto del mundo bajo el mouse */
FW_API float  FW_CALL fw_minimap_mouse_y(void);
FW_API void   FW_CALL fw_minimap_set_colors(FwColor background, FwColor border, FwColor view);
FW_API void   FW_CALL fw_minimap_draw_overlay(FwGrid grid, FwFog fog, float center_x, float center_y,
                                              float scale, const char *walls, FwColor color);

FW_EXTERN_C_END
#endif /* FW_MINIMAP_H */
