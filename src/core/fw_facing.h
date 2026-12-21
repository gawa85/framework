/* fw_facing.h - (interno) Direcciones de una hoja de sprites.
 * Responsabilidad unica: pasar de un angulo a una de 8 (o 4) direcciones,
 * sin titilar en los bordes, y decir que fila de la hoja usar (o su espejo).
 * Direcciones: 0 este, 1 sureste, 2 sur, 3 suroeste, 4 oeste, 5 noroeste,
 * 6 norte, 7 noreste (el angulo crece en sentido horario: y para abajo). */
#ifndef FW_FACING_H
#define FW_FACING_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int8_t  row[8];       /* fila de la hoja para cada direccion; -1 = no esta */
    int32_t count;        /* 8 si la hoja tiene diagonales, si no 4 */
} FwFacing;

/* "E,SE,S,SW,W,NW,N,NE" (tambien O/SO/NO en castellano). false si hay error. */
bool    fw__facing_parse(const char *order, FwFacing *out);
/* Angulo en grados -> direccion 0..7; con current >= 0 no cambia hasta
 * pasarse un poco del limite (histeresis). */
int32_t fw__facing_quantize(const FwFacing *f, float angle_deg, int32_t current);
/* Fila a usar y si hay que espejarla (FW_FLIP_H) para esa direccion. */
void    fw__facing_resolve(const FwFacing *f, int32_t dir, int32_t *row, int32_t *flip);

#endif
