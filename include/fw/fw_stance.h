/* fw_stance.h - Posturas: de pie, agachado, nadando, trepando.
 *
 * Un juego de casillas decide como se mueve cada uno segun DONDE esta: en
 * agua honda se nada, en una enredadera o una pared de roca se trepa, y uno
 * puede agacharse donde esta parado. Cada postura dice que tan rapido se va,
 * cuanto aguante gasta por segundo y QUE SE PUEDE HACER: nadando o trepando
 * no se usa un arma de dos manos ni un arco, si una daga o magia.
 *
 *   FwStance reglas = fw_stance_create();             // con valores de siempre
 *   fw_stance_set_terrain(reglas, "~", FW_STANCE_SWIM);  // agua honda
 *   fw_stance_set_terrain(reglas, "%", FW_STANCE_CLIMB); // enredadera
 *   fw_stance_set_cover(reglas, "=");                    // murete: tapa al agachado
 *   int32_t postura = fw_stance_at(reglas, mapa, col, fila, agachado);
 *   velocidad *= fw_stance_speed(reglas, postura);
 *   if (fw_stance_allows(reglas, postura, FW_CAN_TWO_HANDS)) ... golpe con el mandoble
 *   if (fw_stance_covered(reglas, mapa, col, fila, col_tirador, fila_tirador, agachado))
 *       ... la flecha pega en el murete
 *
 * Valores de siempre (se cambian con fw_stance_set_*):
 *   de pie      velocidad 1     aguante 0   todo
 *   agachado    velocidad 0.5   aguante 0   una mano, arco, magia, bloquear
 *   nadando     velocidad 0.45  aguante 8   una mano, magia
 *   trepando    velocidad 0.35  aguante 6   una mano, magia
 * Lo que puede hacer cada postura es una suma de FW_CAN_*; los bits de
 * FW_CAN_USER en adelante son del juego.
 *
 * FACILIDAD DEL TERRENO: cada letra tiene una facilidad (1 = normal). El agua
 * salada sostiene mas que la dulce (1.3), el cieno es espeso (0.6), una ladera
 * de roca se trepa mejor que una enredadera (1.6) y una pared lisa peor (0.5);
 * el barro tambien frena al que camina. Lo que es mas dificil que lo normal
 * frena aunque uno no lleve nada; lo facil cansa menos.
 *
 * CARGA: lo que uno lleva encima (en kilos, o en la unidad del juego) pesa, y
 * no es todo o nada. Cada postura tiene una carga maxima (por la facilidad del
 * terreno) y un margen:
 *   FW_LOAD_EASY      hasta la maxima: comodo
 *   FW_LOAD_STRAIN    hasta maxima * margen: se puede, pero a la mitad de
 *                     velocidad y con el doble de cansancio (nadando asi, al
 *                     acabarse el aguante uno se hunde: eso lo decide el juego)
 *   FW_LOAD_TOO_MUCH  mas: no se puede (con placas no se nada)
 * Y el peso frena y cansa, mas en el agua que en el piso:
 *   velocidad = postura * min(facilidad, 1) * (1 - carga * freno / facilidad)
 *               (* 0.5 con esfuerzo; nunca menos de 0.15 de la postura)
 *   aguante   = (postura + carga * cansancio) / facilidad   (* 2 con esfuerzo)
 *                carga maxima  margen  freno por kilo  cansancio por kilo
 *   de pie      sin limite             0.008           0
 *   agachado    sin limite             0.012           0
 *   nadando     8             1.6      0.05            0.6
 *   trepando    20            1.6      0.025           0.3
 *
 *   float facil = fw_stance_ease_at(reglas, mapa, col, fila);
 *   if (fw_stance_load_level(reglas, postura, kilos, facil) == FW_LOAD_TOO_MUCH) ... no entra
 *   velocidad *= fw_stance_speed_loaded(reglas, postura, kilos, facil); */
#ifndef FW_STANCE_H
#define FW_STANCE_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_STANCE_STAND  0
#define FW_STANCE_CROUCH 1
#define FW_STANCE_SWIM   2
#define FW_STANCE_CLIMB  3
#define FW_STANCE_COUNT  4

#define FW_CAN_ONE_HAND  1     /* golpear con un arma de una mano (daga, espada corta) */
#define FW_CAN_TWO_HANDS 2     /* golpear con un arma de dos manos */
#define FW_CAN_BOW       4     /* tirar con arco */
#define FW_CAN_CAST      8     /* hacer magia */
#define FW_CAN_BLOCK     16    /* ponerse en guardia */
#define FW_CAN_ROLL      32    /* rodar o esquivar */
#define FW_CAN_USER      256   /* del juego: FW_CAN_USER, FW_CAN_USER * 2, ... */
#define FW_CAN_ALL       (-1)

#define FW_LOAD_EASY     0     /* comodo */
#define FW_LOAD_STRAIN   1     /* se puede, con esfuerzo */
#define FW_LOAD_TOO_MUCH 2     /* no se puede */

FW_API FwStance FW_CALL fw_stance_create(void);
FW_API void     FW_CALL fw_stance_free(FwStance rules);

/* Las letras del mapa que imponen una postura (las demas: de pie, o agachado si se pide) */
FW_API void    FW_CALL fw_stance_set_terrain(FwStance rules, const char *chars, int32_t stance);
FW_API int32_t FW_CALL fw_stance_terrain(FwStance rules, int32_t cell);   /* -1 si no impone */
/* Que tan facil es moverse en esas letras (1 = normal; agua salada 1.3, cieno 0.6...) */
FW_API void    FW_CALL fw_stance_set_ease(FwStance rules, const char *chars, float ease);
FW_API float   FW_CALL fw_stance_ease(FwStance rules, int32_t cell);
FW_API float   FW_CALL fw_stance_ease_at(FwStance rules, FwGrid grid, int32_t col, int32_t row);
/* Las letras que tapan a quien esta agachado al lado (muretes, cajas, rocas) */
FW_API void    FW_CALL fw_stance_set_cover(FwStance rules, const char *chars);

FW_API void    FW_CALL fw_stance_set_speed(FwStance rules, int32_t stance, float multiplier);
FW_API void    FW_CALL fw_stance_set_stamina(FwStance rules, int32_t stance, float per_second);
FW_API void    FW_CALL fw_stance_set_allowed(FwStance rules, int32_t stance, int32_t can);
FW_API float   FW_CALL fw_stance_speed(FwStance rules, int32_t stance);
FW_API float   FW_CALL fw_stance_stamina(FwStance rules, int32_t stance);   /* gasto por segundo */
FW_API int32_t FW_CALL fw_stance_allowed(FwStance rules, int32_t stance);
FW_API FwBool  FW_CALL fw_stance_allows(FwStance rules, int32_t stance, int32_t can);   /* todo lo pedido */

/* Carga: maximo (0 = sin limite), margen con esfuerzo (1 = ninguno) y cuanto frena y
 * cansa cada unidad de carga. ease: la facilidad del terreno (fw_stance_ease_at). */
FW_API void    FW_CALL fw_stance_set_max_load(FwStance rules, int32_t stance, float max_load,
                                              float strain);
FW_API float   FW_CALL fw_stance_max_load(FwStance rules, int32_t stance);
FW_API void    FW_CALL fw_stance_set_load_effect(FwStance rules, int32_t stance, float slowdown,
                                                 float stamina);
FW_API int32_t FW_CALL fw_stance_load_level(FwStance rules, int32_t stance, float load, float ease);
FW_API FwBool  FW_CALL fw_stance_can_carry(FwStance rules, int32_t stance, float load, float ease);
FW_API float   FW_CALL fw_stance_speed_loaded(FwStance rules, int32_t stance, float load, float ease);
FW_API float   FW_CALL fw_stance_stamina_loaded(FwStance rules, int32_t stance, float load,
                                                float ease);

/* La postura en esa casilla: la que impone el terreno; si no impone ninguna, agachado
 * si se pide (crouching) y si no de pie. Fuera del mapa: de pie. */
FW_API int32_t FW_CALL fw_stance_at(FwStance rules, FwGrid grid, int32_t col, int32_t row,
                                    FwBool crouching);
/* Quien esta en (col, row), agachado, queda tapado de algo que viene desde (from_col,
 * from_row) si hay una casilla de cobertura pegada a el de ese lado. De pie, nadando o
 * trepando no lo tapa nada. */
FW_API FwBool  FW_CALL fw_stance_covered(FwStance rules, FwGrid grid, int32_t col, int32_t row,
                                         int32_t from_col, int32_t from_row, FwBool crouching);

FW_EXTERN_C_END
#endif /* FW_STANCE_H */
