/*
 * fw_select.h - Seleccion de unidades al estilo estrategia en tiempo real.
 *
 * Trabaja sobre ENTIDADES (fw_entity.h): las elegidas llevan una etiqueta
 * ("seleccionada" por defecto) y se recorren con fw_entity_next.
 *
 *   while (fw_frame()) {
 *       fw_select_update("unidad");        // mouse y teclas: ver abajo
 *       for (FwEntity e = fw_entity_next(0, "seleccionada"); e; e = fw_entity_next(e, "seleccionada"))
 *           ...dar ordenes...
 *       ...dibujar con la camara...
 *       fw_select_draw(FW_GREEN);          // el recuadro mientras se arrastra
 *   }
 *
 * fw_select_update hace:
 *   - click izquierdo: elige la unidad bajo el mouse (o ninguna)
 *   - arrastrar: elige todas las del recuadro
 *   - con Shift: suma al grupo (en un click: agrega o saca esa unidad)
 *   - Ctrl+1..9: guarda la seleccion como grupo; 1..9: lo vuelve a elegir
 * No reacciona si el mouse esta sobre el minimapa. Usa la busqueda de
 * entidades: pisa el resultado del ultimo fw_entity_query_*.
 */
#ifndef FW_SELECT_H
#define FW_SELECT_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBool  FW_CALL fw_select_update(const char *selectable_tag);   /* true si cambio */
FW_API void    FW_CALL fw_select_draw(FwColor color);
FW_API FwBool  FW_CALL fw_select_is_dragging(void);
FW_API int32_t FW_CALL fw_select_count(void);
FW_API void    FW_CALL fw_select_clear(void);
FW_API void    FW_CALL fw_select_add(FwEntity entity);
FW_API void    FW_CALL fw_select_set_tag(const char *tag);          /* "seleccionada" */
FW_API void    FW_CALL fw_select_set_group_keys(FwBool enabled);   /* Ctrl+1..9 / 1..9 (si) */
FW_API void    FW_CALL fw_select_group_save(int32_t group);        /* 1..9 */
FW_API int32_t FW_CALL fw_select_group_load(int32_t group);        /* cuantas eligio */

/* Formacion: lugar numero index (0..count-1) en un cuadrado alrededor de
 * (x, y), separado spacing. Para repartir destinos al dar una orden.     */
FW_API float FW_CALL fw_formation_x(int32_t index, int32_t count, float x, float spacing);
FW_API float FW_CALL fw_formation_y(int32_t index, int32_t count, float y, float spacing);

FW_EXTERN_C_END
#endif /* FW_SELECT_H */
