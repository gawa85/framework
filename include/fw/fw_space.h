/*
 * fw_space.h - Grilla espacial propia: "que hay cerca de aca" para miles
 * de cosas, sin compararlas todas contra todas.
 *
 * Las entidades (fw_entity.h) ya la usan por dentro. Esta es para lo que el
 * juego guarda en sus propias listas: las unidades de un RTS, las balas, los
 * arboles. Cada cosa es un circulo con un numero propio (id >= 0):
 *
 *   FwSpace espacio = fw_space_create(32);              // celdas de 32 px
 *   ...en cada frame, para las que se movieron:
 *   fw_space_set(espacio, i, x[i], y[i], 4);           // id, centro, radio
 *   int n = fw_space_query_radius(espacio, x[i], y[i], 20);
 *   for (k = 0; k < n; k++) empujar(i, fw_space_result(k));  // de la mas cerca a la mas lejos
 *
 * Con 1000 unidades, comparar todas contra todas son un millon de cuentas
 * por frame; con la grilla son unas pocas por unidad. fw_space_query_rect
 * sirve para seleccionar con un rectangulo y fw_space_nearest para "el
 * enemigo mas cercano". Los resultados quedan hasta la proxima consulta.
 */
#ifndef FW_SPACE_H
#define FW_SPACE_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwSpace FW_CALL fw_space_create(float cell_size);
FW_API void    FW_CALL fw_space_free(FwSpace space);
FW_API void    FW_CALL fw_space_clear(FwSpace space);
FW_API void    FW_CALL fw_space_set(FwSpace space, int32_t id, float x, float y, float radius); /* agrega o mueve */
FW_API void    FW_CALL fw_space_remove(FwSpace space, int32_t id);
FW_API FwBool  FW_CALL fw_space_has(FwSpace space, int32_t id);
FW_API int32_t FW_CALL fw_space_count(FwSpace space);

/* Los que tocan el circulo / rectangulo. Radio: de la mas cerca a la mas lejos;
 * rectangulo: por id. */
FW_API int32_t FW_CALL fw_space_query_radius(FwSpace space, float x, float y, float radius);
FW_API int32_t FW_CALL fw_space_query_rect(FwSpace space, float x, float y, float w, float h);
FW_API int32_t FW_CALL fw_space_result(int32_t index);                        /* id, -1 fuera de rango */
/* El mas cercano (por centro) sin pasar max_distance (0 = sin limite); -1 si no hay */
FW_API int32_t FW_CALL fw_space_nearest(FwSpace space, float x, float y, float max_distance, int32_t except_id);

FW_EXTERN_C_END
#endif /* FW_SPACE_H */
