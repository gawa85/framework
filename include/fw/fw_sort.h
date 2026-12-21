/*
 * fw_sort.h - Orden de dibujo por profundidad: lo de "mas adelante" tapa a lo de atras.
 *
 * En una vista de arriba (rol, estrategia) un personaje tiene que pasar por
 * delante o por detras de un arbol segun donde tiene los pies. Sin esto,
 * gana el que se dibujo ultimo.
 *
 *   fw_sort_begin();
 *   for (cada cosa) {
 *       fw_sort_depth(y_de_los_pies);      // mas grande = mas adelante
 *       dibujar(cosa);                     // cualquier dibujo: figuras, texturas, texto
 *   }
 *   fw_sort_end();                          // aca se dibuja todo, ordenado
 *
 * Con la misma profundidad se respeta el orden en que se dibujo. Si falta
 * fw_sort_end, el motor lo cierra al terminar el frame.
 */
#ifndef FW_SORT_H
#define FW_SORT_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void   FW_CALL fw_sort_begin(void);
FW_API void   FW_CALL fw_sort_depth(float depth);
FW_API void   FW_CALL fw_sort_end(void);
FW_API FwBool FW_CALL fw_sort_is_active(void);

FW_EXTERN_C_END
#endif /* FW_SORT_H */
