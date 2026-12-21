/*
 * fw_fog.h - Niebla de guerra: que casillas del mapa ve el jugador.
 *
 * Cada casilla esta OCULTA (nunca vista), EXPLORADA (se vio alguna vez: se
 * conoce el terreno pero no lo que pasa) o VISIBLE (alguien la ve ahora).
 *
 *   FwFog niebla = fw_fog_create(mapa);         // mismo tamano y forma que el mapa
 *   fw_fog_set_blockers(niebla, "#^");          // montanas y paredes tapan la vista
 *
 *   // cada frame (o cada turno):
 *   fw_fog_begin(niebla);                       // lo visible pasa a explorado
 *   fw_fog_reveal(niebla, col, fila, 4);        // por cada unidad: lo que ve
 *   ...dibujar el mapa y las unidades...
 *   if (fw_fog_is_visible(niebla, c, f)) dibujar_enemigo();
 *   fw_fog_draw(niebla);                        // tapa lo oculto y oscurece lo explorado
 *
 * Funciona con casillas cuadradas y hexagonales (fw_grid_set_shape).
 */
#ifndef FW_FOG_H
#define FW_FOG_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_FOG_HIDDEN  0
#define FW_FOG_SEEN    1
#define FW_FOG_VISIBLE 2

FW_API FwFog FW_CALL fw_fog_create(FwGrid grid);
FW_API void  FW_CALL fw_fog_free(FwFog fog);
FW_API void  FW_CALL fw_fog_set_blockers(FwFog fog, const char *chars);   /* "" = nada tapa */

FW_API void  FW_CALL fw_fog_begin(FwFog fog);
/* Hace visible lo que hay a radius casillas (redondo) con linea de vista:
 * una casilla que tapa se ve, pero no lo que esta detras.                 */
FW_API void  FW_CALL fw_fog_reveal(FwFog fog, int32_t col, int32_t row, int32_t radius);
FW_API void  FW_CALL fw_fog_reveal_all(FwFog fog);
FW_API void  FW_CALL fw_fog_reset(FwFog fog);                             /* todo oculto */

FW_API int32_t FW_CALL fw_fog_state(FwFog fog, int32_t col, int32_t row);  /* fuera del mapa: oculto */
FW_API void    FW_CALL fw_fog_set_state(FwFog fog, int32_t col, int32_t row, int32_t state);
FW_API FwBool  FW_CALL fw_fog_is_visible(FwFog fog, int32_t col, int32_t row);
FW_API FwBool  FW_CALL fw_fog_is_visible_at(FwFog fog, float x, float y);   /* punto del mundo */
FW_API int32_t FW_CALL fw_fog_count(FwFog fog, int32_t state);

/* Partidas: lo descubierto (lo visible se guarda como "ya visto": se vuelve
 * a calcular con fw_fog_reveal). from_data carga en una niebla del mismo tamano. */
FW_API FwBool FW_CALL fw_fog_to_data(FwFog fog, FwData data, const char *path);
FW_API FwBool FW_CALL fw_fog_from_data(FwFog fog, FwData data, const char *path);

FW_API void FW_CALL fw_fog_set_colors(FwFog fog, FwColor hidden, FwColor seen);
FW_API void FW_CALL fw_fog_draw(FwFog fog);

FW_EXTERN_C_END
#endif /* FW_FOG_H */
