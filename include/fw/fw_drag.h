/*
 * fw_drag.h - Arrastrar y soltar cualquier cosa (hechizos a la barra, cartas,
 * unidades a un grupo). Para objetos que ocupan casillas ya esta fw_inventory.
 *
 * Lo que se arrastra es un par de numeros: un tipo (que es) y un valor (cual).
 * Modo inmediato, con rectangulos de pantalla:
 *
 *   // cada frame, por cada cosa que se puede agarrar:
 *   if (fw_drag_source(x, y, w, h, TIPO_HECHIZO, hechizo)) ... (fue un click, no un arrastre)
 *   // por cada lugar donde se puede soltar:
 *   if (fw_drag_over(x, y, w, h)) resaltar();
 *   if (fw_drag_drop(x, y, w, h)) poner(fw_drag_kind(), fw_drag_value());
 *   // lo que se lleva, arriba de todo:
 *   if (fw_drag_active()) dibujar(fw_drag_value(), fw_drag_x(), fw_drag_y());
 *   if (fw_drag_missed()) ... (se solto en ningun lado: tirarlo, devolverlo...)
 *
 * El arrastre empieza cuando el mouse se mueve 4 pixeles con el boton
 * apretado; si se suelta antes, fw_drag_source devuelve true (un click).
 * fw_drag_from_* dicen de donde salio (para cambiar dos casillas de lugar).
 */
#ifndef FW_DRAG_H
#define FW_DRAG_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBool  FW_CALL fw_drag_source(float x, float y, float w, float h, int32_t kind, int32_t value);
FW_API FwBool  FW_CALL fw_drag_over(float x, float y, float w, float h);
FW_API FwBool  FW_CALL fw_drag_drop(float x, float y, float w, float h);
FW_API FwBool  FW_CALL fw_drag_missed(void);        /* se solto y nadie lo tomo (un frame) */
FW_API FwBool  FW_CALL fw_drag_active(void);
FW_API int32_t FW_CALL fw_drag_kind(void);
FW_API int32_t FW_CALL fw_drag_value(void);
FW_API float   FW_CALL fw_drag_x(void);             /* donde dibujarlo (el mouse, con el agarre) */
FW_API float   FW_CALL fw_drag_y(void);
FW_API float   FW_CALL fw_drag_from_x(void);        /* el rectangulo de donde salio */
FW_API float   FW_CALL fw_drag_from_y(void);
FW_API void    FW_CALL fw_drag_cancel(void);

FW_EXTERN_C_END
#endif /* FW_DRAG_H */
