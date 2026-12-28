/*
 * fw_jobs.h - Trabajos en segundo plano: caminos calculados en otros hilos.
 *
 * Mandar 500 unidades al otro lado del mapa son 500 busquedas A*: en un solo
 * frame congelan el juego. Pedidas como trabajos, las hacen los otros
 * nucleos del procesador mientras el juego sigue; cada unidad arranca cuando
 * su camino esta listo.
 *
 *   FwJob t = fw_path_request(mapa, col, fila, destino_col, destino_fila, ".", true);
 *   ...en cada frame:
 *   if (fw_job_done(t)) {
 *       int pasos = fw_job_path_length(t);              // 0 = no hay camino
 *       for (i = 0; i < pasos; i++) ir_a(fw_job_path_col(t, i), fw_job_path_row(t, i));
 *       fw_job_free(t);
 *   }
 *
 * El trabajo usa una copia del mapa del momento del pedido: cambiar el mapa
 * despues no lo afecta. El juego nunca es llamado desde otro hilo, asi que no
 * hace falta cuidar nada en C, Python ni Pascal.
 *
 * Mientras se graba o repite una partida (fw_replay.h), o con
 * fw_jobs_set_threads(0), los trabajos se hacen en el momento del pedido:
 * asi la repeticion da exactamente lo mismo. fw_job_free sobre un trabajo que
 * todavia corre lo cancela (se descarta al terminar).
 */
#ifndef FW_JOBS_H
#define FW_JOBS_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Camino de (fc, fr) a (tc, tr) por las casillas de walkable (como fw_grid_find_path) */
FW_API FwJob   FW_CALL fw_path_request(FwGrid grid, int32_t fc, int32_t fr, int32_t tc, int32_t tr,
                                       const char *walkable, FwBool diagonal);
FW_API FwBool  FW_CALL fw_job_done(FwJob job);
FW_API void    FW_CALL fw_job_wait(FwJob job);                     /* espera (o lo hace ahora) */
FW_API int32_t FW_CALL fw_job_path_length(FwJob job);              /* -1 si no termino; 0 sin camino */
FW_API int32_t FW_CALL fw_job_path_col(FwJob job, int32_t step);   /* -1 fuera de rango */
FW_API int32_t FW_CALL fw_job_path_row(FwJob job, int32_t step);
FW_API float   FW_CALL fw_job_path_cost(FwJob job);
FW_API void    FW_CALL fw_job_free(FwJob job);

FW_API int32_t FW_CALL fw_jobs_pending(void);                      /* en cola o corriendo */
FW_API void    FW_CALL fw_jobs_wait_all(void);
/* Hilos de trabajo: -1 = automatico (nucleos - 1, hasta 8), 0 = ninguno (todo al pedir) */
FW_API void    FW_CALL fw_jobs_set_threads(int32_t count);
FW_API int32_t FW_CALL fw_jobs_threads(void);                      /* los que hay ahora */

FW_EXTERN_C_END
#endif /* FW_JOBS_H */
