/*
 * fw_rollback.h - Red con rollback (al estilo GGPO): juegos de accion y de
 * pelea en red sin esperar al otro.
 *
 * Cada maquina simula la partida entera con los botones de todos. Lo mio se
 * usa ya; lo del otro todavia no llego, asi que se adivina (los mismos
 * botones que la ultima vez). Cuando llega y era otra cosa, el motor vuelve
 * al frame equivocado y lo simula de nuevo hasta el presente, en el mismo
 * cuadro: el jugador no ve la espera, a lo sumo un salto chico.
 *
 * Para poder volver, el estado de la simulacion vive en el motor: una lista
 * de enteros (fw_rollback_set / fw_rollback_get). Posiciones, vidas, golpes
 * y el azar (fw_rollback_random) van ahi, y el juego dibuja leyendo de ahi.
 *
 *   fw_rollback_start(2, 2, 64);                // 2 jugadores, 2 frames de demora, 64 enteros
 *   while (fw_frame()) {
 *       fw_rollback_set_input(fw_rollback_me(), mis_botones());
 *       while (fw_rollback_next_frame()) {      // 0, 1 o varios (al corregir)
 *           for (int j = 0; j < 2; j++) mover(j, fw_rollback_input(j));
 *           ...fw_rollback_get / fw_rollback_set...
 *           if (!fw_rollback_resimulating()) sonar_golpes();   // sonidos una sola vez
 *       }
 *       dibujar();                               // con fw_rollback_get
 *   }
 *
 * En red, como fw_lockstep: el servidor llama a fw_rollback_start con los
 * clientes ya conectados y cada cliente arranca solo al recibir el aviso.
 * Sin red, todos los jugadores son de esta maquina, y fw_rollback_set_lag
 * hace como si los botones de uno llegaran tarde (para probar y mostrar).
 * Botones: un entero por jugador y frame (bits). Corre a 60 frames por
 * segundo (fw_rollback_set_rate). Si el otro se atrasa mas de 8 frames, se
 * espera (fw_rollback_waiting). Cada tanto se comparan resumenes del estado
 * y fw_rollback_desync_frame avisa si dos maquinas no dan lo mismo.
 */
#ifndef FW_ROLLBACK_H
#define FW_ROLLBACK_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_ROLLBACK_MAX_PLAYERS 4
#define FW_ROLLBACK_MAX_AHEAD   8

FW_API FwBool  FW_CALL fw_rollback_start(int32_t players, int32_t input_delay, int32_t state_size);
FW_API void    FW_CALL fw_rollback_stop(void);
FW_API FwBool  FW_CALL fw_rollback_running(void);
FW_API int32_t FW_CALL fw_rollback_players(void);
FW_API int32_t FW_CALL fw_rollback_me(void);                 /* mi jugador (servidor y sin red: 0) */
FW_API void    FW_CALL fw_rollback_set_rate(int32_t fps);    /* 60; 0 = uno por cada fw_frame */
FW_API void    FW_CALL fw_rollback_set_lag(int32_t player, int32_t frames);   /* sin red: simular demora */

FW_API void    FW_CALL fw_rollback_set_input(int32_t player, int32_t buttons);
FW_API FwBool  FW_CALL fw_rollback_next_frame(void);
FW_API int32_t FW_CALL fw_rollback_frame(void);              /* el frame que se esta simulando */
FW_API int32_t FW_CALL fw_rollback_input(int32_t player);    /* sus botones en ese frame */
FW_API FwBool  FW_CALL fw_rollback_input_guessed(int32_t player);
FW_API FwBool  FW_CALL fw_rollback_resimulating(void);       /* se esta corrigiendo el pasado */

/* El estado: enteros que el motor guarda y restaura solo */
FW_API void    FW_CALL fw_rollback_set(int32_t index, int32_t value);
FW_API int32_t FW_CALL fw_rollback_get(int32_t index);
FW_API int32_t FW_CALL fw_rollback_random(int32_t max);      /* 0..max-1, igual en todas las maquinas */

/* Como va */
FW_API int32_t FW_CALL fw_rollback_rollbacks(void);          /* correcciones desde que arranco */
FW_API int32_t FW_CALL fw_rollback_last_depth(void);         /* frames rehechos en la ultima */
FW_API int32_t FW_CALL fw_rollback_confirmed_frame(void);    /* hasta aca no hay nada adivinado */
FW_API FwBool  FW_CALL fw_rollback_waiting(void);
FW_API int32_t FW_CALL fw_rollback_desync_frame(void);       /* -1 si van iguales */
FW_API FwBool  FW_CALL fw_rollback_player_left(int32_t player);

FW_EXTERN_C_END
#endif /* FW_ROLLBACK_H */
