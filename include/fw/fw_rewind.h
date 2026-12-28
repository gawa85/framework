/*
 * fw_rewind.h - Rebobinar el tiempo: volver unos segundos atras y ver de
 * nuevo la jugada.
 *
 * El juego guarda su estado en una fila de numeros por frame; el motor
 * guarda los ultimos segundos (y el azar de fw_random, para que lo que
 * pase despues de volver sea igual o distinto segun lo que haga el
 * jugador, nunca al azar). Para volver, se piden los numeros de antes.
 *
 *   fw_rewind_start(5, 3);                       // 5 segundos, 3 numeros
 *   while (fw_frame()) {
 *       if (fw_is_key_down(FW_KEY_R)) {
 *           if (fw_rewind_back(2))              // el doble de rapido
 *               x = fw_rewind_get(0), y = fw_rewind_get(1), vida = fw_rewind_get(2);
 *       } else {
 *           mover();
 *           fw_rewind_set(0, x); fw_rewind_set(1, y); fw_rewind_set(2, vida);
 *           fw_rewind_record();                  // despues de volver, el futuro se borra
 *       }
 *   }
 *
 * Ver de nuevo: fw_rewind_back(180) y despues fw_rewind_forward(1) cada
 * frame hasta fw_rewind_at_end. Para rastros y fantasmas, fw_rewind_peek
 * lee un frame de antes sin moverse. Lo que no este en los numeros
 * (particulas, sonidos) no vuelve: el juego decide que guardar.
 */
#ifndef FW_REWIND_H
#define FW_REWIND_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBool  FW_CALL fw_rewind_start(float seconds, int32_t values);   /* a 60 frames por segundo */
FW_API void    FW_CALL fw_rewind_stop(void);
FW_API FwBool  FW_CALL fw_rewind_running(void);
FW_API void    FW_CALL fw_rewind_clear(void);                 /* olvida lo guardado */

FW_API void    FW_CALL fw_rewind_set(int32_t index, double value);
FW_API double  FW_CALL fw_rewind_get(int32_t index);
FW_API void    FW_CALL fw_rewind_record(void);                /* guarda la fila (y el azar) */

FW_API int32_t FW_CALL fw_rewind_back(int32_t frames);        /* cuantos volvio (0 = no hay mas) */
FW_API int32_t FW_CALL fw_rewind_forward(int32_t frames);     /* hacia el presente */
FW_API FwBool  FW_CALL fw_rewind_at_end(void);                /* en el ultimo guardado */
FW_API double  FW_CALL fw_rewind_peek(int32_t frames_ago, int32_t index);

FW_API int32_t FW_CALL fw_rewind_count(void);                 /* frames guardados */
FW_API int32_t FW_CALL fw_rewind_position(void);              /* 0 = el mas viejo; -1 = ninguno */
FW_API float   FW_CALL fw_rewind_seconds(void);               /* cuanto se puede volver desde aca */

FW_EXTERN_C_END
#endif /* FW_REWIND_H */
