/*
 * fw_lockstep.h - Lockstep: la misma partida en todas las maquinas (estrategia).
 *
 * En un juego de estrategia con cientos de unidades no se manda el estado
 * por la red: cada maquina simula la partida entera y solo viajan las
 * ordenes de los jugadores ("mover 3 a 120,40"). La simulacion avanza en
 * pasos fijos (ticks); las ordenes de un paso se ejecutan unos pasos
 * despues (delay), cuando ya llegaron las de todos. Si falta alguien, se
 * espera. Con la misma semilla y las mismas ordenes en el mismo orden,
 * todas las maquinas llegan al mismo estado.
 *
 *   // servidor, con los clientes ya conectados (fw_net_host):
 *   fw_lockstep_start(20, 3, semilla);       // 20 pasos por segundo, 3 de demora
 *   // cliente: nada; arranca solo cuando llega el aviso del servidor
 *   // sin red: fw_lockstep_start arranca una partida de un jugador
 *
 *   while (fw_frame()) {
 *       if (click) fw_lockstep_send("mover 120 40");      // nunca cambiar el estado aca
 *       while (fw_lockstep_next_tick()) {                 // 0, 1 o varios por cuadro
 *           for (int i = 0; i < fw_lockstep_command_count(); i++)
 *               ejecutar(fw_lockstep_command_player(i), fw_lockstep_command_text(i));
 *           simular(fw_lockstep_tick_seconds());
 *           fw_lockstep_checksum(resumen_del_estado());   // para detectar diferencias
 *       }
 *       dibujar(fw_lockstep_alpha());                     // entre el paso anterior y el actual
 *   }
 *
 * Para que todos lleguen a lo mismo la simulacion tiene que ser exacta:
 * numeros enteros (o siempre las mismas cuentas en el mismo orden), el
 * azar con fw_random_seed(fw_lockstep_seed()) y solo dentro de los pasos.
 * Ojo con f(fw_random_int(..), fw_random_int(..)): C y Pascal evaluan los
 * argumentos en otro orden que Python; sacar cada numero en su linea.
 * Si los resumenes no coinciden, fw_lockstep_desync_tick dice desde cuando.
 * Las ordenes son texto de una linea. Los mensajes del lockstep viajan por
 * fw_net pero el juego no los ve en fw_net_poll.
 */
#ifndef FW_LOCKSTEP_H
#define FW_LOCKSTEP_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_LOCKSTEP_MAX_PLAYERS 16

FW_API FwBool      FW_CALL fw_lockstep_start(int32_t tick_rate, int32_t delay, uint32_t seed);
FW_API void        FW_CALL fw_lockstep_stop(void);
FW_API FwBool      FW_CALL fw_lockstep_running(void);
FW_API int32_t     FW_CALL fw_lockstep_players(void);
FW_API int32_t     FW_CALL fw_lockstep_me(void);               /* mi numero de jugador (servidor = 0) */
FW_API uint32_t    FW_CALL fw_lockstep_seed(void);
FW_API FwBool      FW_CALL fw_lockstep_player_left(int32_t player);

/* Ordenes: se mandan cuando sea; se ejecutan en un paso futuro, en todos igual */
FW_API void        FW_CALL fw_lockstep_send(const char *command);
FW_API FwBool      FW_CALL fw_lockstep_next_tick(void);
FW_API int32_t     FW_CALL fw_lockstep_tick(void);              /* el paso que se esta simulando */
FW_API float       FW_CALL fw_lockstep_tick_seconds(void);
FW_API int32_t     FW_CALL fw_lockstep_command_count(void);
FW_API int32_t     FW_CALL fw_lockstep_command_player(int32_t index);
FW_API const char *FW_CALL fw_lockstep_command_text(int32_t index);

/* Control: resumen del estado al final de cada paso, y esperas */
FW_API void        FW_CALL fw_lockstep_checksum(uint32_t value);
FW_API uint32_t    FW_CALL fw_lockstep_mix(uint32_t hash, int32_t value);   /* armar el resumen */
FW_API int32_t     FW_CALL fw_lockstep_desync_tick(void);       /* -1 si van iguales */
FW_API FwBool      FW_CALL fw_lockstep_waiting(void);           /* toca un paso y falta alguien */
FW_API int32_t     FW_CALL fw_lockstep_waiting_for(void);       /* a quien (-1 nadie) */
FW_API float       FW_CALL fw_lockstep_alpha(void);             /* 0..1 hacia el proximo paso */

FW_EXTERN_C_END
#endif /* FW_LOCKSTEP_H */
