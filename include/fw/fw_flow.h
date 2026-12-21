/*
 * fw_flow.h - Campos de flujo: muchas unidades yendo al mismo lugar.
 *
 * Un camino A* por unidad sale caro cuando son cien. Un campo de flujo se
 * calcula UNA vez por destino y le dice a cualquier punto del mapa hacia
 * donde ir (respetando paredes y costos del mapa, fw_grid_set_cost):
 *
 *   FwFlow flujo = fw_flow_create(mapa);
 *   fw_flow_build(flujo, col_destino, fila_destino, ".", FW_TRUE);
 *   // por cada unidad, cada frame:
 *   x += fw_flow_dir_x(flujo, x, y) * velocidad * dt;
 *   y += fw_flow_dir_y(flujo, x, y) * velocidad * dt;
 *
 * La direccion apunta al centro de la proxima casilla (largo 1; 0 si no hay
 * forma de llegar). Si el mapa cambia (un edificio nuevo), volver a llamar
 * fw_flow_build. Sirve en cuadradas y hexagonos.
 */
#ifndef FW_FLOW_H
#define FW_FLOW_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwFlow  FW_CALL fw_flow_create(FwGrid grid);
FW_API void    FW_CALL fw_flow_free(FwFlow flow);
FW_API FwBool  FW_CALL fw_flow_build(FwFlow flow, int32_t target_col, int32_t target_row,
                                     const char *walkable, FwBool diagonal);   /* false: destino no pisable */
FW_API FwBool  FW_CALL fw_flow_rebuild(FwFlow flow);       /* mismo destino, con el mapa actual */
FW_API float   FW_CALL fw_flow_dir_x(FwFlow flow, float x, float y);
FW_API float   FW_CALL fw_flow_dir_y(FwFlow flow, float x, float y);
FW_API float   FW_CALL fw_flow_distance(FwFlow flow, float x, float y);   /* costo hasta el destino; -1 = no llega */
FW_API int32_t FW_CALL fw_flow_target_col(FwFlow flow);
FW_API int32_t FW_CALL fw_flow_target_row(FwFlow flow);
FW_API void    FW_CALL fw_flow_draw(FwFlow flow, FwColor color);          /* flechas (para depurar) */

FW_EXTERN_C_END
#endif /* FW_FLOW_H */
