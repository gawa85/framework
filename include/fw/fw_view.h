/*
 * fw_view.h - Varias camaras: pantalla dividida, retrovisor, vista del mapa.
 *
 * Una vista es un rectangulo de la pantalla con su propia camara. Entre
 * fw_view_begin y fw_view_end todo lo que se dibuja con camara cae adentro
 * de ese rectangulo (recortado), y fw_camera_follow / set / zoom / bounds
 * mueven la camara de esa vista, no la de las otras.
 *
 *   fw_view_split(2, FW_FALSE);              // dos mitades, una al lado de la otra
 *   ...cada frame...
 *   for (int i = 0; i < 2; i++) {
 *       fw_view_begin(i);
 *       fw_camera_follow(jugador_x[i], jugador_y[i], 6);
 *       dibujar_mundo();
 *       fw_view_end();
 *   }
 *   dibujar_hud();                           // pantalla entera, como siempre
 *
 * Una vista nueva arranca con la camara principal (posicion, zoom y
 * limites) y sigue sola desde ahi. fw_view_at dice que vista hay debajo de
 * un punto de la pantalla (para el mouse); adentro de una vista,
 * fw_screen_to_world_x/y ya usan su camara.
 * El temblor (fw_camera_shake) vale para todas. Los efectos de pantalla
 * entera (luces, clima, post) se dibujan una vez, afuera de las vistas.
 */
#ifndef FW_VIEW_H
#define FW_VIEW_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_MAX_VIEWS 4

FW_API void    FW_CALL fw_view_set(int32_t view, float x, float y, float w, float h);
FW_API void    FW_CALL fw_view_split(int32_t count, FwBool stacked);  /* 1..4; stacked: 2 una arriba de otra */
FW_API void    FW_CALL fw_view_clear(void);                            /* sin vistas */
FW_API int32_t FW_CALL fw_view_count(void);
FW_API void    FW_CALL fw_view_begin(int32_t view);
FW_API void    FW_CALL fw_view_end(void);
FW_API int32_t FW_CALL fw_view_current(void);                          /* -1: ninguna */
FW_API int32_t FW_CALL fw_view_at(float screen_x, float screen_y);     /* -1: ninguna */
FW_API float   FW_CALL fw_view_x(int32_t view);
FW_API float   FW_CALL fw_view_y(int32_t view);
FW_API float   FW_CALL fw_view_width(int32_t view);
FW_API float   FW_CALL fw_view_height(int32_t view);

FW_EXTERN_C_END
#endif /* FW_VIEW_H */
