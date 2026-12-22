/* fw_stats.h - Estadisticas con modificadores (equipo, mejoras, maldiciones).
 *
 * Cada estadistica tiene un valor base. Los MODIFICADORES suman y/o
 * multiplican, y vienen de una FUENTE con nombre (la espada, la pocion de
 * fuerza): al sacarse el objeto se saca la fuente entera. Pueden durar
 * unos segundos (mejoras) o para siempre (equipo, seconds = 0).
 *
 *   valor = (base + suma de 'add') * (1 + suma de 'percent')
 *
 *   FwStats st = fw_stats_create();
 *   fw_stats_set_base(st, "fuerza", 10);
 *   fw_stats_add(st, "espada", "fuerza", 5, 0, 0);       // +5 mientras la tenga
 *   fw_stats_add(st, "furia", "fuerza", 0, 0.5f, 8);     // +50 % por 8 segundos
 *   float fuerza = fw_stats_get(st, "fuerza");           // (10 + 5) * 1.5 = 22.5
 *   fw_stats_remove(st, "espada");                       // se la saco
 *
 * Volver a agregar la misma fuente y estadistica la reemplaza (renueva el
 * tiempo). Los tiempos corren con fw_delta (respetan pausa y camara lenta). */
#ifndef FW_STATS_H
#define FW_STATS_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwStats FW_CALL fw_stats_create(void);
FW_API void    FW_CALL fw_stats_free(FwStats stats);

FW_API void  FW_CALL fw_stats_set_base(FwStats stats, const char *stat, float value);
FW_API float FW_CALL fw_stats_base(FwStats stats, const char *stat);   /* 0 si no tiene */
FW_API float FW_CALL fw_stats_get(FwStats stats, const char *stat);    /* con los modificadores */

FW_API void   FW_CALL fw_stats_add(FwStats stats, const char *source, const char *stat,
                                   float add, float percent, float seconds);
FW_API void   FW_CALL fw_stats_remove(FwStats stats, const char *source);   /* todo lo de esa fuente */
FW_API FwBool FW_CALL fw_stats_has(FwStats stats, const char *source);
FW_API float  FW_CALL fw_stats_time_left(FwStats stats, const char *source);  /* 0: para siempre o no esta */

/* Las fuentes que tiene ahora (para mostrar iconos de mejoras) */
FW_API int32_t     FW_CALL fw_stats_source_count(FwStats stats);
FW_API const char *FW_CALL fw_stats_source_name(FwStats stats, int32_t index);   /* "" fuera de rango */

/* Partidas: bases y modificadores (con el tiempo que les queda) */
FW_API FwBool FW_CALL fw_stats_to_data(FwStats stats, FwData data, const char *path);
FW_API FwBool FW_CALL fw_stats_from_data(FwStats stats, FwData data, const char *path);

FW_EXTERN_C_END
#endif /* FW_STATS_H */
