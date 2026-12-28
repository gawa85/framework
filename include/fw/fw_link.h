/*
 * fw_link.h - Red para juegos de accion: conexiones sobre UDP.
 *
 * fw_net (TCP) entrega todo en orden, pero un paquete perdido frena a los
 * que vienen detras: sirve para turnos y lockstep, no para un juego de
 * accion. fw_link usa UDP y deja elegir por mensaje:
 *   - confiable (FW_LINK_RELIABLE): llega seguro y en orden (chat, ordenes,
 *     "abrio la puerta"); se reenvia solo hasta que el otro confirma.
 *   - rapido (FW_LINK_FAST): sale una vez; si se pierde no importa porque
 *     ya viene uno mas nuevo (posiciones, lo que se aprieta).
 *
 * Servidor:                                  Cliente:
 *   fw_link_host(5000, 8, "Partida de Ana");   fw_link_connect("192.168.0.10", 5000);
 *
 * Los dos, cada frame (como fw_net):
 *   while ((ev = fw_link_poll()) != FW_LINK_NONE) {
 *       if (ev == FW_LINK_CONNECTED)    ... fw_link_event_peer() entro
 *       if (ev == FW_LINK_MESSAGE)      ... fw_link_event_text() de fw_link_event_peer()
 *       if (ev == FW_LINK_DISCONNECTED) ... se fue, se corto o no se pudo conectar
 *       if (ev == FW_LINK_FOUND)        ... fw_link_discover encontro una partida
 *   }
 *   fw_link_send(par, "abrir 3", FW_LINK_RELIABLE);
 *   fw_link_broadcast("pos 10 20", FW_LINK_FAST);   // servidor: a todos; cliente: al servidor
 *
 * El servidor es siempre el par FW_LINK_SERVER (1); los clientes reciben
 * numeros desde 2 (fw_link_me dice el propio). Si no llega nada en 5
 * segundos el par se da por perdido.
 *
 * Buscar partidas en la red local: fw_link_discover(5000) pregunta a toda la
 * red; cada servidor contesta con un FW_LINK_FOUND (fw_link_event_text = su
 * nombre, fw_link_event_address = "ip:puerto" para fw_link_connect(dir, 0)).
 *
 * Probar con una red mala sin salir de casa: fw_link_simulate(150, 30, 10)
 * agrega 150 ms (+- 30) y pierde el 10% de lo que sale de esta maquina.
 * Para sincronizar objetos con prediccion ver fw_replica.h; para la sala de
 * espera, fw_lobby.h.
 */
#ifndef FW_LINK_H
#define FW_LINK_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_LINK_NONE         0
#define FW_LINK_CONNECTED    1
#define FW_LINK_DISCONNECTED 2
#define FW_LINK_MESSAGE      3
#define FW_LINK_FOUND        4

#define FW_LINK_FAST         0       /* sale una vez, puede perderse */
#define FW_LINK_RELIABLE     1       /* llega seguro y en orden */

#define FW_LINK_SERVER       1
#define FW_LINK_MAX_MESSAGE  1000    /* bytes por mensaje */

FW_API FwBool      FW_CALL fw_link_host(int32_t port, int32_t max_peers, const char *name);
FW_API FwBool      FW_CALL fw_link_connect(const char *host, int32_t port);  /* port 0: host "ip:puerto" */
FW_API void        FW_CALL fw_link_close(void);
FW_API FwBool      FW_CALL fw_link_is_host(void);
FW_API FwBool      FW_CALL fw_link_is_connected(void);  /* cliente: aceptado; servidor: abierto */
FW_API int32_t     FW_CALL fw_link_me(void);            /* mi numero (servidor 1, 0 sin conexion) */

FW_API int32_t     FW_CALL fw_link_poll(void);
FW_API int32_t     FW_CALL fw_link_event_peer(void);
FW_API const char *FW_CALL fw_link_event_text(void);
FW_API const char *FW_CALL fw_link_event_address(void);  /* FW_LINK_FOUND: "ip:puerto" */

FW_API FwBool      FW_CALL fw_link_send(int32_t peer, const char *text, int32_t mode);
FW_API void        FW_CALL fw_link_broadcast(const char *text, int32_t mode);
FW_API void        FW_CALL fw_link_kick(int32_t peer);
FW_API int32_t     FW_CALL fw_link_peer_count(void);
FW_API int32_t     FW_CALL fw_link_peer(int32_t index);
FW_API float       FW_CALL fw_link_ping(int32_t peer);   /* ida y vuelta en ms (0 sin medir) */

FW_API FwBool      FW_CALL fw_link_discover(int32_t port);
FW_API void        FW_CALL fw_link_simulate(float lag_ms, float jitter_ms, float loss_percent);

FW_EXTERN_C_END
#endif /* FW_LINK_H */
