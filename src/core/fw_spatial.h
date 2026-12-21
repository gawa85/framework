/*
 * fw_spatial.h - INTERNO. Grilla hash para preguntar "que hay en esta zona".
 * Generica: guarda ids con su caja; no sabe que son (entidades, cuerpos...).
 * Responsabilidad unica: indexar y consultar. Quien la usa decide cuando
 * reconstruirla y que hacer con cada resultado.
 */
#ifndef FW_SPATIAL_H
#define FW_SPATIAL_H
#include <stdbool.h>
#include <stdint.h>

typedef struct FwSpatial FwSpatial;

FwSpatial *fw__spatial_create(float cell_size);
void       fw__spatial_destroy(FwSpatial *s);
void       fw__spatial_clear(FwSpatial *s, float cell_size);       /* vacia (y cambia la celda si > 0) */
bool       fw__spatial_insert(FwSpatial *s, uint32_t id, float x, float y, float w, float h);
/* Llama a fn por cada id cuya caja toque alguna celda del rectangulo (puede repetir ids:
 * un objeto grande ocupa varias celdas; quien consulta filtra). */
void       fw__spatial_query(const FwSpatial *s, float x0, float y0, float x1, float y1,
                             void (*fn)(uint32_t id, void *ud), void *ud);
int32_t    fw__spatial_cells_used(const FwSpatial *s);

#endif /* FW_SPATIAL_H */
