/* fw_turns.h - Turnos, jugadores y puntos de movimiento.
 *
 * Lo que tienen en comun los juegos por turnos (Civilization, tacticos,
 * juegos de mesa): de quien es el turno, que ronda es, y que piezas de ese
 * jugador todavia pueden hacer algo este turno.
 *
 *   FwTurns turnos = fw_turns_create();
 *   int rojo  = fw_turns_add_player(turnos, "Rojo");          // 0
 *   int azul  = fw_turns_add_player(turnos, "Azul");          // 1
 *   int guerrero = fw_turns_add_unit(turnos, rojo, 2);       // 2 puntos por turno
 *
 *   while (fw_frame()) {
 *       if (fw_turns_started(turnos)) ...                      // primer frame de un turno
 *       int pieza = fw_turns_next_unit(turnos);               // la que espera ordenes, 0 = ninguna
 *       if (fw_turns_spend(turnos, pieza, costo)) mover(...);   // false: no le alcanza
 *       if (tecla_enter || fw_turns_all_done(turnos)) fw_turns_end_turn(turnos);
 *   }
 *
 * Al empezar el turno de un jugador, sus piezas recuperan todos sus puntos.
 * Las piezas son numeros (1, 2, ...): el juego las asocia con sus entidades
 * o agentes. "Esperar" la manda al final de la fila de este turno; "dormir"
 * (fortificar, centinela) la saca de la fila en todos los turnos hasta
 * despertarla. Los jugadores eliminados (set_player_active false) se saltean.
 *
 * Para mover por un mapa con puntos: fw_grid_find_path y despues
 * fw_path_steps_within(puntos) dice hasta que paso se llega (fw_grid.h).
 */
#ifndef FW_TURNS_H
#define FW_TURNS_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwTurns FW_CALL fw_turns_create(void);
FW_API void    FW_CALL fw_turns_free(FwTurns turns);

/* Jugadores */
FW_API int32_t     FW_CALL fw_turns_add_player(FwTurns turns, const char *name);     /* indice, -1 si falla */
FW_API int32_t     FW_CALL fw_turns_player_count(FwTurns turns);
FW_API const char *FW_CALL fw_turns_player_name(FwTurns turns, int32_t player);
FW_API void        FW_CALL fw_turns_set_player_active(FwTurns turns, int32_t player, FwBool active);
FW_API FwBool      FW_CALL fw_turns_player_active(FwTurns turns, int32_t player);
FW_API int32_t     FW_CALL fw_turns_active_count(FwTurns turns);

/* El turno */
FW_API int32_t FW_CALL fw_turns_current(FwTurns turns);     /* jugador que juega, -1 si no hay */
FW_API int32_t FW_CALL fw_turns_round(FwTurns turns);       /* 1, 2, ... sube cuando todos jugaron */
FW_API void    FW_CALL fw_turns_end_turn(FwTurns turns);
FW_API FwBool  FW_CALL fw_turns_started(FwTurns turns);     /* true el frame siguiente a un cambio de turno */

/* Piezas */
FW_API int32_t FW_CALL fw_turns_add_unit(FwTurns turns, int32_t player, float moves);  /* 0 si falla */
FW_API void    FW_CALL fw_turns_remove_unit(FwTurns turns, int32_t unit);
FW_API FwBool  FW_CALL fw_turns_unit_exists(FwTurns turns, int32_t unit);
FW_API int32_t FW_CALL fw_turns_unit_owner(FwTurns turns, int32_t unit);              /* -1 si no existe */
FW_API void    FW_CALL fw_turns_set_unit_owner(FwTurns turns, int32_t unit, int32_t player);
FW_API int32_t FW_CALL fw_turns_unit_count(FwTurns turns, int32_t player);            /* -1 = de todos */
FW_API int32_t FW_CALL fw_turns_unit(FwTurns turns, int32_t player, int32_t index);   /* para recorrerlas */

/* Puntos de movimiento */
FW_API float  FW_CALL fw_turns_moves(FwTurns turns, int32_t unit);          /* lo que le queda */
FW_API float  FW_CALL fw_turns_max_moves(FwTurns turns, int32_t unit);
FW_API void   FW_CALL fw_turns_set_moves(FwTurns turns, int32_t unit, float moves);
FW_API void   FW_CALL fw_turns_set_max_moves(FwTurns turns, int32_t unit, float moves);
FW_API FwBool FW_CALL fw_turns_spend(FwTurns turns, int32_t unit, float amount);   /* false: no le alcanza */
FW_API void   FW_CALL fw_turns_finish(FwTurns turns, int32_t unit);         /* gasta todo: ya hizo lo suyo */

/* Quien espera ordenes */
FW_API int32_t FW_CALL fw_turns_next_unit(FwTurns turns);   /* del jugador actual; 0 si ninguna */
FW_API int32_t FW_CALL fw_turns_ready_count(FwTurns turns);
FW_API FwBool  FW_CALL fw_turns_all_done(FwTurns turns);
FW_API void    FW_CALL fw_turns_wait(FwTurns turns, int32_t unit);          /* al final de la fila */
FW_API void    FW_CALL fw_turns_set_sleeping(FwTurns turns, int32_t unit, FwBool sleeping);
FW_API FwBool  FW_CALL fw_turns_sleeping(FwTurns turns, int32_t unit);

/* Partidas */
FW_API FwBool FW_CALL fw_turns_to_data(FwTurns turns, FwData data, const char *path);
FW_API FwBool FW_CALL fw_turns_from_data(FwTurns turns, FwData data, const char *path);

FW_EXTERN_C_END
#endif
