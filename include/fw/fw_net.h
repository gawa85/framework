/*
 * fw_net.h - Red: mensajes de texto entre un servidor y sus clientes (TCP).
 *
 * Servidor:                                   Cliente:
 *   fw_net_host(5000, 8);                       fw_net_connect("192.168.0.10", 5000);
 *
 * Los dos, cada frame (los eventos llegan solos, sin hilos ni callbacks):
 *   int32_t ev;
 *   while ((ev = fw_net_poll()) != FW_NET_NONE) {
 *       if (ev == FW_NET_CONNECTED)    ... fw_net_event_peer() se conecto
 *       if (ev == FW_NET_MESSAGE)      ... fw_net_event_text() llego de fw_net_event_peer()
 *       if (ev == FW_NET_DISCONNECTED) ... se fue (o no se pudo conectar)
 *   }
 *   fw_net_send(par, "mover 3 4");      // a uno
 *   fw_net_broadcast("turno 2");        // servidor: a todos; cliente: al servidor
 *
 * Los mensajes llegan enteros y en orden (ideal para juegos por turnos o
 * lockstep de estrategia). Para datos, mandar JSON: fw_data_to_text /
 * fw_data_parse. El cliente ve al servidor como el par FW_NET_SERVER.
 */
#ifndef FW_NET_H
#define FW_NET_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_NET_NONE         0
#define FW_NET_CONNECTED    1
#define FW_NET_DISCONNECTED 2
#define FW_NET_MESSAGE      3

#define FW_NET_SERVER       1        /* el par "servidor", visto desde un cliente */
#define FW_NET_MAX_MESSAGE  65536    /* bytes por mensaje */

FW_API FwBool      FW_CALL fw_net_host(int32_t port, int32_t max_peers);
FW_API FwBool      FW_CALL fw_net_connect(const char *host, int32_t port);   /* el resultado llega como evento */
FW_API void        FW_CALL fw_net_close(void);                               /* cierra todo */
FW_API FwBool      FW_CALL fw_net_is_host(void);
FW_API FwBool      FW_CALL fw_net_is_connected(void);   /* cliente: conectado; servidor: escuchando */

FW_API int32_t     FW_CALL fw_net_poll(void);           /* proximo evento (FW_NET_NONE: no hay mas) */
FW_API int32_t     FW_CALL fw_net_event_peer(void);
FW_API const char *FW_CALL fw_net_event_text(void);

FW_API FwBool      FW_CALL fw_net_send(int32_t peer, const char *text);
FW_API void        FW_CALL fw_net_broadcast(const char *text);
FW_API void        FW_CALL fw_net_kick(int32_t peer);   /* servidor: desconectar a uno */
FW_API int32_t     FW_CALL fw_net_peer_count(void);
FW_API int32_t     FW_CALL fw_net_peer(int32_t index);  /* id del par numero 'index' */

FW_EXTERN_C_END
#endif /* FW_NET_H */
