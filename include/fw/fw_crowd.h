/* fw_crowd.h - Muchas unidades que se mueven sin encimarse (estrategia, hordas).
 *
 * Cada unidad es un agente: un circulo con velocidad que va a donde se le
 * dice, esquiva a las otras antes de chocarlas (mira hacia adelante, no
 * solo se empuja), se desliza por las paredes del mapa y se detiene al
 * llegar. Las que estan quietas se corren para dejar pasar.
 *
 *   FwCrowd multitud = fw_crowd_create(mapa, ".,");         // pisables; 0 = campo abierto
 *   FwAgent soldado = fw_agent_create(multitud, x, y, 6, 60); // radio y pixeles por segundo
 *   fw_agent_set_entity(soldado, entidad);                    // la entidad lo sigue (opcional)
 *   fw_agent_move_to(soldado, destino_x, destino_y);          // con mapa: busca el camino
 *   // o, para un grupo grande al mismo lugar, un solo campo de flujo:
 *   fw_agent_follow(soldado, flujo);
 *   while (fw_frame()) {
 *       fw_crowd_update(multitud, fw_delta());
 *       dibujar en fw_agent_x(soldado), fw_agent_y(soldado);
 *   }
 *
 * LLEGAR EN GRUPO: no entran todos en el mismo punto. Un agente tambien
 * llega cuando toca a otro que ya llego al mismo destino, asi el grupo se
 * junta alrededor en vez de empujarse para siempre. Si no avanza durante un
 * rato cerca del destino, se queda ahi; si se traba lejos (trafico, una
 * esquina), espera y vuelve a buscar el camino desde donde quedo.
 *
 * SI EL MAPA CAMBIA (un edificio nuevo, un puente roto) no hay que avisar:
 * los que quedaron adentro salen a la casilla libre mas cercana y los que
 * caminaban buscan el camino otra vez.
 *
 * Las posiciones son el CENTRO del agente. Las paredes salen del mapa (las
 * casillas que no estan en "walkable") y frenan segun su costo
 * (fw_grid_set_cost). En mapas cuadrados el choque con paredes es exacto;
 * en otras formas se revisa el centro.
 */
#ifndef FW_CROWD_H
#define FW_CROWD_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwCrowd FW_CALL fw_crowd_create(FwGrid grid, const char *walkable);
FW_API void    FW_CALL fw_crowd_free(FwCrowd crowd);                  /* y sus agentes */
FW_API void    FW_CALL fw_crowd_update(FwCrowd crowd, float dt);
FW_API int32_t FW_CALL fw_crowd_count(FwCrowd crowd);
FW_API FwAgent FW_CALL fw_crowd_agent_at(FwCrowd crowd, float x, float y);   /* 0 si no hay */
FW_API int32_t FW_CALL fw_crowd_count_in_rect(FwCrowd crowd, float x, float y, float w, float h);
/* Lugar libre mas cercano a (x, y) para un agente de ese radio (pisable y sin
 * tocar a otro): donde sale una unidad recien hecha. Resultado en spot_x/y. */
FW_API FwBool  FW_CALL fw_crowd_find_spot(FwCrowd crowd, float x, float y, float radius);
FW_API float   FW_CALL fw_crowd_spot_x(void);
FW_API float   FW_CALL fw_crowd_spot_y(void);
FW_API void    FW_CALL fw_crowd_draw_debug(FwCrowd crowd, FwColor color);     /* circulos y rumbos */

FW_API FwAgent FW_CALL fw_agent_create(FwCrowd crowd, float x, float y, float radius, float speed);
FW_API void    FW_CALL fw_agent_free(FwAgent agent);
FW_API float   FW_CALL fw_agent_x(FwAgent agent);
FW_API float   FW_CALL fw_agent_y(FwAgent agent);
FW_API float   FW_CALL fw_agent_vel_x(FwAgent agent);     /* para mirar hacia donde camina */
FW_API float   FW_CALL fw_agent_vel_y(FwAgent agent);
FW_API void    FW_CALL fw_agent_set_position(FwAgent agent, float x, float y);
FW_API void    FW_CALL fw_agent_set_speed(FwAgent agent, float speed);
FW_API void    FW_CALL fw_agent_set_anchored(FwAgent agent, FwBool anchored);  /* no lo empujan */
FW_API void    FW_CALL fw_agent_set_entity(FwAgent agent, FwEntity entity);    /* centrada en el agente */

FW_API FwBool  FW_CALL fw_agent_move_to(FwAgent agent, float x, float y);  /* false: no hay camino */
FW_API void    FW_CALL fw_agent_follow(FwAgent agent, FwFlow flow);
FW_API void    FW_CALL fw_agent_stop(FwAgent agent);
FW_API FwBool  FW_CALL fw_agent_arrived(FwAgent agent);   /* llego (o se detuvo) */
FW_API FwBool  FW_CALL fw_agent_is_moving(FwAgent agent);

FW_EXTERN_C_END
#endif
