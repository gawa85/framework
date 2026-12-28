/*
 * fw_replica.h - Objetos que el servidor manda y los clientes ven (con fw_link).
 *
 * El servidor manda: simula todo y, unas 20 veces por segundo, manda la
 * foto de cada objeto (posicion, angulo y un numero de estado libre). Los
 * clientes no simulan a los demas: los dibujan un poco en el pasado (100 ms)
 * mezclando dos fotos, asi se mueven suave aunque las fotos lleguen a saltos.
 *
 * Lo propio se predice: el cliente no espera al servidor para moverse. Manda
 * lo que aprieta en cada paso (fw_replica_send_input) y lo aplica ya. Cuando
 * llega una foto, parte de la posicion que dice el servidor y vuelve a
 * aplicar lo que el servidor todavia no proceso; si el servidor no estaba
 * de acuerdo (un choque, un empujon) se corrige solo.
 *
 * Servidor, en cada paso fijo:
 *   for (cada par conectado)
 *       while (fw_replica_next_input(par))
 *           mover(jugador_de(par), fw_replica_input_buttons(),
 *                 fw_replica_input_x(), fw_replica_input_y());   // un paso por entrada
 *   fw_replica_set(id, x, y, angulo, estado);                    // cada objeto
 *   fw_replica_remove(id);                                       // los que ya no estan
 *
 * Cliente, en cada paso fijo (los dos con el mismo paso):
 *   fw_replica_send_input(botones, mouse_x, mouse_y);
 *   x = fw_replica_latest_x(mio); y = fw_replica_latest_y(mio);
 *   for (i = 0; i < fw_replica_pending_count(); i++)
 *       mover(&x, &y, fw_replica_pending_buttons(i), ...);       // la prediccion
 *
 * Dibujar a los demas (los dos): fw_replica_count / fw_replica_id y
 * fw_replica_x / _y / _angle / _state (en el cliente, interpolados).
 */
#ifndef FW_REPLICA_H
#define FW_REPLICA_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void    FW_CALL fw_replica_set_rate(int32_t per_second);   /* fotos por segundo (20) */
FW_API void    FW_CALL fw_replica_set_delay(float ms);            /* cliente: cuanto atras dibujar (100) */

/* Servidor */
FW_API void    FW_CALL fw_replica_set(int32_t id, float x, float y, float angle, int32_t state);
FW_API void    FW_CALL fw_replica_remove(int32_t id);
FW_API FwBool  FW_CALL fw_replica_next_input(int32_t peer);       /* la proxima entrada de ese par */
FW_API int32_t FW_CALL fw_replica_input_buttons(void);
FW_API float   FW_CALL fw_replica_input_x(void);
FW_API float   FW_CALL fw_replica_input_y(void);

/* Cliente */
FW_API void    FW_CALL fw_replica_send_input(int32_t buttons, float x, float y);
FW_API int32_t FW_CALL fw_replica_pending_count(void);            /* entradas que el servidor no confirmo */
FW_API int32_t FW_CALL fw_replica_pending_buttons(int32_t index);
FW_API float   FW_CALL fw_replica_pending_x(int32_t index);
FW_API float   FW_CALL fw_replica_pending_y(int32_t index);

/* Los dos */
FW_API int32_t FW_CALL fw_replica_count(void);
FW_API int32_t FW_CALL fw_replica_id(int32_t index);
FW_API FwBool  FW_CALL fw_replica_exists(int32_t id);
FW_API float   FW_CALL fw_replica_x(int32_t id);                  /* cliente: interpolado */
FW_API float   FW_CALL fw_replica_y(int32_t id);
FW_API float   FW_CALL fw_replica_angle(int32_t id);
FW_API int32_t FW_CALL fw_replica_state(int32_t id);
FW_API float   FW_CALL fw_replica_latest_x(int32_t id);           /* la ultima foto, sin interpolar */
FW_API float   FW_CALL fw_replica_latest_y(int32_t id);
FW_API float   FW_CALL fw_replica_latest_angle(int32_t id);

FW_EXTERN_C_END
#endif /* FW_REPLICA_H */
