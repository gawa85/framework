/*
 * fw_lobby.h - Sala de espera antes de la partida (con fw_link).
 *
 * Cada jugador tiene nombre y un "listo". El servidor lleva la lista y se la
 * pasa a todos cada vez que cambia; cuando quiere, arranca la partida con un
 * texto (el mapa, la semilla...) que les llega a todos.
 *
 *   fw_lobby_set_name("Ana");                 // cualquiera, cuando quiera
 *   fw_lobby_set_ready(FW_TRUE);
 *   for (i = 0; i < fw_lobby_count(); i++) {
 *       int par = fw_lobby_player(i);         // el numero de fw_link (servidor = 1)
 *       dibujar(fw_lobby_name(par), fw_lobby_is_ready(par));
 *   }
 *   if (fw_link_is_host() && fw_lobby_all_ready()) fw_lobby_start("mapa 3 semilla 77");
 *   if (fw_lobby_started()) empezar(fw_lobby_start_text());
 */
#ifndef FW_LOBBY_H
#define FW_LOBBY_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void        FW_CALL fw_lobby_set_name(const char *name);
FW_API void        FW_CALL fw_lobby_set_ready(FwBool ready);
FW_API int32_t     FW_CALL fw_lobby_count(void);
FW_API int32_t     FW_CALL fw_lobby_player(int32_t index);     /* numero de par */
FW_API const char *FW_CALL fw_lobby_name(int32_t peer);
FW_API FwBool      FW_CALL fw_lobby_is_ready(int32_t peer);
FW_API FwBool      FW_CALL fw_lobby_all_ready(void);           /* todos listos (y al menos 2) */
FW_API void        FW_CALL fw_lobby_start(const char *text);   /* servidor */
FW_API FwBool      FW_CALL fw_lobby_started(void);
FW_API const char *FW_CALL fw_lobby_start_text(void);

FW_EXTERN_C_END
#endif /* FW_LOBBY_H */
