/*
 * fw_wake.h - Que piensen los que estan cerca: con 300 enemigos en un mapa
 * grande, solo los que estan cerca del jugador hacen todo cada frame.
 *
 * Cada cosa es un numero propio (id >= 0) con un lugar. Segun la distancia
 * al jugador queda en uno de tres estados:
 *   FW_WAKE_AWAKE   (mas cerca que near): piensa en todos los frames;
 *   FW_WAKE_DROWSY  (entre near y far): piensa de a ratos, un frame de cada
 *                   'interval' (4 por defecto), repartidos para que no
 *                   piensen todos en el mismo frame;
 *   FW_WAKE_ASLEEP  (mas lejos que far): no piensa; queda quieto donde esta.
 *
 *   FwWake despertar = fw_wake_create(400, 900);      // en pixeles
 *   fw_wake_set_always(despertar, jefe, FW_TRUE);     // un cazador: siempre piensa
 *   ...en cada frame:
 *   fw_wake_update(despertar, heroe_x, heroe_y, fw_delta());
 *   for (i = 0; i < n; i++) {
 *       if (!fw_wake_thinks(despertar, i)) continue;
 *       pensar(i, fw_wake_dt(despertar, i));           // el tiempo desde la ultima vez
 *       fw_wake_set(despertar, i, x[i], y[i]);
 *   }
 *
 * fw_wake_dt junta el tiempo de los frames en que no penso: el que piensa
 * de a ratos camina lo mismo, en pasos mas largos. Para salirse cerca de los
 * limites hay un margen (10 %): no cambia de estado en cada frame.
 * fw_wake_alert lo despierta del todo unos segundos aunque este lejos (lo
 * llamaron, oyo un grito, viene persiguiendo). fw_wake_add_focus suma otro
 * punto que despierta (otro jugador, un ruido) solo para el proximo update.
 */
#ifndef FW_WAKE_H
#define FW_WAKE_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_WAKE_ASLEEP 0
#define FW_WAKE_DROWSY 1
#define FW_WAKE_AWAKE  2

FW_API FwWake  FW_CALL fw_wake_create(float near_distance, float far_distance);
FW_API void    FW_CALL fw_wake_free(FwWake wake);
FW_API void    FW_CALL fw_wake_set_distances(FwWake wake, float near_distance, float far_distance);
FW_API void    FW_CALL fw_wake_set_interval(FwWake wake, int32_t frames);    /* 1..60, 4 por defecto */

FW_API void    FW_CALL fw_wake_set(FwWake wake, int32_t id, float x, float y); /* agrega o mueve */
FW_API void    FW_CALL fw_wake_remove(FwWake wake, int32_t id);
FW_API void    FW_CALL fw_wake_clear(FwWake wake);
FW_API void    FW_CALL fw_wake_set_always(FwWake wake, int32_t id, FwBool always);
FW_API void    FW_CALL fw_wake_alert(FwWake wake, int32_t id, float seconds);

FW_API void    FW_CALL fw_wake_add_focus(FwWake wake, float x, float y);   /* solo el proximo update */
FW_API void    FW_CALL fw_wake_update(FwWake wake, float x, float y, float dt);

FW_API FwBool  FW_CALL fw_wake_thinks(FwWake wake, int32_t id);   /* en este frame */
FW_API float   FW_CALL fw_wake_dt(FwWake wake, int32_t id);       /* tiempo a simular si piensa */
FW_API int32_t FW_CALL fw_wake_level(FwWake wake, int32_t id);    /* FW_WAKE_*; -1 si no esta */
FW_API FwBool  FW_CALL fw_wake_changed(FwWake wake, int32_t id);  /* cambio en el ultimo update */
FW_API int32_t FW_CALL fw_wake_count(FwWake wake, int32_t level); /* cuantos hay en ese estado */
FW_API void    FW_CALL fw_wake_draw_debug(FwWake wake);           /* circulos y puntos, con camara */

FW_EXTERN_C_END
#endif /* FW_WAKE_H */
