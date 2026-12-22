/* fw_territory.h - Territorio: de quien es cada casilla y que rinde.
 *
 * Ciudades (o castillos, bases) que reclaman las casillas de alrededor, con
 * fronteras que crecen, y lo que produce cada casilla segun su terreno. Lo
 * comun de Civilization, de los juegos de colonias y de los de mapa grande.
 *
 *   FwTerritory tierra = fw_territory_create(mapa);
 *   fw_territory_set_yield(tierra, ".", "comida:2");
 *   fw_territory_set_yield(tierra, "b", "comida:1,produccion:2");
 *   int roma = fw_territory_add_source(tierra, 0, col, fila, 2);   // dueno 0, radio 2
 *   fw_territory_work_best(tierra, roma, 3, "comida:2,produccion:1");  // 3 casillas trabajadas
 *   float comida = fw_territory_source_yield(tierra, roma, "comida");
 *   fw_territory_set_source_radius(tierra, roma, 3);              // la frontera crece
 *   fw_territory_draw(tierra);                                    // relleno y fronteras
 *
 * Cada casilla es de la fuente mas cercana que la alcanza (con la distancia
 * "redonda" de la forma del mapa: cuadrado, hexagono o isometrico); si dos
 * estan a la misma distancia, se la queda la mas vieja. Se recalcula solo
 * cuando cambia una fuente o el mapa. La casilla de la fuente siempre se
 * trabaja; las demas, las que elija el juego (set_worked) o work_best.
 * Si una casilla trabajada deja de ser de esa fuente, se deja de trabajar.
 *
 * Los rendimientos se escriben como los costos de fw_production
 * ("comida:2,oro:1"): el juego suma lo que rinde cada ciudad a sus recursos.
 */
#ifndef FW_TERRITORY_H
#define FW_TERRITORY_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwTerritory FW_CALL fw_territory_create(FwGrid grid);
FW_API void        FW_CALL fw_territory_free(FwTerritory territory);
FW_API void        FW_CALL fw_territory_set_claimable(FwTerritory territory, const char *chars);  /* NULL = todas */

/* Fuentes (ciudades) */
FW_API int32_t FW_CALL fw_territory_add_source(FwTerritory territory, int32_t owner, int32_t col, int32_t row, float radius);
FW_API void    FW_CALL fw_territory_remove_source(FwTerritory territory, int32_t source);
FW_API int32_t FW_CALL fw_territory_source_count(FwTerritory territory);
FW_API int32_t FW_CALL fw_territory_source(FwTerritory territory, int32_t index);   /* para recorrerlas */
FW_API int32_t FW_CALL fw_territory_source_owner(FwTerritory territory, int32_t source);  /* -1 si no existe */
FW_API void    FW_CALL fw_territory_set_source_owner(FwTerritory territory, int32_t source, int32_t owner);
FW_API int32_t FW_CALL fw_territory_source_col(FwTerritory territory, int32_t source);
FW_API int32_t FW_CALL fw_territory_source_row(FwTerritory territory, int32_t source);
FW_API float   FW_CALL fw_territory_source_radius(FwTerritory territory, int32_t source);
FW_API void    FW_CALL fw_territory_set_source_radius(FwTerritory territory, int32_t source, float radius);
FW_API int32_t FW_CALL fw_territory_source_at(FwTerritory territory, int32_t col, int32_t row);  /* la que esta ahi */

/* De quien es */
FW_API int32_t FW_CALL fw_territory_owner(FwTerritory territory, int32_t col, int32_t row);    /* -1 = de nadie */
FW_API int32_t FW_CALL fw_territory_claimed_by(FwTerritory territory, int32_t col, int32_t row);  /* fuente, 0 = ninguna */
FW_API int32_t FW_CALL fw_territory_count(FwTerritory territory, int32_t owner);             /* casillas */
FW_API int32_t FW_CALL fw_territory_source_cells(FwTerritory territory, int32_t source);

/* Rendimientos y casillas trabajadas */
FW_API void   FW_CALL fw_territory_set_yield(FwTerritory territory, const char *chars, const char *yield);
FW_API float  FW_CALL fw_territory_cell_yield(FwTerritory territory, int32_t col, int32_t row, const char *name);
FW_API FwBool FW_CALL fw_territory_set_worked(FwTerritory territory, int32_t source, int32_t col, int32_t row, FwBool worked);
FW_API FwBool FW_CALL fw_territory_worked(FwTerritory territory, int32_t col, int32_t row);
FW_API int32_t FW_CALL fw_territory_worked_count(FwTerritory territory, int32_t source);     /* sin contar el centro */
/* Elige las "count" casillas que mas rinden con esos pesos ("comida:2,produccion:1") */
FW_API void   FW_CALL fw_territory_work_best(FwTerritory territory, int32_t source, int32_t count, const char *weights);
FW_API float  FW_CALL fw_territory_source_yield(FwTerritory territory, int32_t source, const char *name);

/* Dibujo: relleno con el color del dueno (con su transparencia) y la frontera opaca */
FW_API void FW_CALL fw_territory_set_color(FwTerritory territory, int32_t owner, FwColor color);
FW_API void FW_CALL fw_territory_draw(FwTerritory territory);
FW_API void FW_CALL fw_territory_draw_worked(FwTerritory territory, int32_t source, FwColor color);

/* Partidas */
FW_API FwBool FW_CALL fw_territory_to_data(FwTerritory territory, FwData data, const char *path);
FW_API FwBool FW_CALL fw_territory_from_data(FwTerritory territory, FwData data, const char *path);

FW_EXTERN_C_END
#endif
