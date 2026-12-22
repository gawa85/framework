/* fw_combat.h - Combate cuerpo a cuerpo: movimientos por fases y luchadores.
 *
 * Un MOVIMIENTO (ataque, esquive, parry, salto, magia) se define una vez y
 * tiene tres fases: preparacion (se ve venir), activa (pega, esquiva...) y
 * recuperacion (no se puede hacer otra cosa). Un LUCHADOR tiene vida,
 * recursos que se regeneran (aguante, mana, equilibrio), hacia donde mira,
 * bloqueo, puntos debiles y aturdimiento. El motor lleva los tiempos solo.
 *
 *   fw_move_set(TAJO, FW_MOVE_ATTACK, 0.25f, 0.15f, 0.35f);
 *   fw_move_set_damage(TAJO, 20, 30);
 *   fw_move_set_cost(TAJO, FW_RES_STAMINA, 25);
 *   FwFighter heroe = fw_fighter_create(100);
 *   fw_fighter_set_resource(heroe, FW_RES_STAMINA, 100, 40, 0.6f);
 *   if (click) fw_fighter_start(heroe, TAJO);           // si no alcanza el aguante, no
 *   if (cerca) resultado = fw_fighter_hit(heroe, jefe);  // una vez por golpe
 *   if (resultado == FW_HIT_PARRIED) ...                // el jefe lo desvio: heroe aturdido
 *
 * Las posiciones y angulos son del juego (pixeles, casillas...): solo se
 * usan para saber de que lado llega un golpe. Angulos en grados, 0 = +x,
 * 90 = +y.                                                                 */
#ifndef FW_COMBAT_H
#define FW_COMBAT_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Fases */
#define FW_PHASE_NONE     0   /* libre */
#define FW_PHASE_WINDUP   1   /* preparando el movimiento */
#define FW_PHASE_ACTIVE   2   /* pega, esquiva, desvia, esta en el aire */
#define FW_PHASE_RECOVERY 3   /* terminando */
#define FW_PHASE_STAGGER  4   /* aturdido: recibe golpes criticos */

/* Que hace un movimiento en su fase activa */
#define FW_MOVE_ATTACK 0      /* pega: el juego llama a fw_fighter_hit */
#define FW_MOVE_DODGE  1      /* no lo toca nada */
#define FW_MOVE_PARRY  2      /* desvia los golpes de adelante y aturde al atacante */
#define FW_MOVE_JUMP   3      /* en el aire: los golpes bajos pasan por debajo */
#define FW_MOVE_CAST   4      /* magia: el juego la lanza con fw_fighter_entered */
#define FW_MOVE_MAX    64     /* numeros de movimiento: de 0 a 63 */

/* Recursos */
#define FW_RES_STAMINA 0      /* aguante: atacar, esquivar, bloquear */
#define FW_RES_MANA    1      /* magia */
#define FW_RES_POISE   2      /* equilibrio: si llega a 0, aturdido */
#define FW_RES_COUNT   3

/* Resultado de un golpe */
#define FW_HIT_NONE      0    /* no corresponde (no esta pegando, ya le pego, muerto) */
#define FW_HIT_DODGED    1    /* esquivado o saltado */
#define FW_HIT_PARRIED   2    /* desviado: el atacante queda aturdido */
#define FW_HIT_BLOCKED   3    /* con la guardia: poco dano, gasta aguante */
#define FW_HIT_TAKEN     4    /* recibido */
#define FW_HIT_STAGGERED 5    /* recibido y aturdido (equilibrio o guardia rotos) */
#define FW_HIT_KILLED    6

/* Movimientos ---------------------------------------------------------------- */
FW_API void FW_CALL fw_move_set(int32_t move, int32_t kind, float windup, float active, float recovery);
FW_API void FW_CALL fw_move_set_cost(int32_t move, int32_t resource, float amount);
FW_API void FW_CALL fw_move_set_damage(int32_t move, float damage, float poise_damage);
FW_API void FW_CALL fw_move_set_low(int32_t move, FwBool low);   /* barrido: se salta */
FW_API void FW_CALL fw_move_set_unblockable(int32_t move, FwBool unblockable);

/* Luchadores ----------------------------------------------------------------- */
FW_API FwFighter FW_CALL fw_fighter_create(float health);
FW_API void      FW_CALL fw_fighter_free(FwFighter fighter);
FW_API void      FW_CALL fw_fighter_set_position(FwFighter fighter, float x, float y);
FW_API void      FW_CALL fw_fighter_set_facing(FwFighter fighter, float degrees);
FW_API float     FW_CALL fw_fighter_facing(FwFighter fighter);

FW_API float  FW_CALL fw_fighter_health(FwFighter fighter);
FW_API float  FW_CALL fw_fighter_max_health(FwFighter fighter);
FW_API void   FW_CALL fw_fighter_heal(FwFighter fighter, float amount);   /* hasta el maximo */
FW_API FwBool FW_CALL fw_fighter_is_dead(FwFighter fighter);

/* Recursos: max, cuanto vuelve por segundo y cuantos segundos espera despues
 * de gastar. No vuelven mientras hace un movimiento; bloqueando, a la mitad. */
FW_API void   FW_CALL fw_fighter_set_resource(FwFighter fighter, int32_t resource, float max,
                                              float regen, float delay);
FW_API float  FW_CALL fw_fighter_resource(FwFighter fighter, int32_t resource);
FW_API float  FW_CALL fw_fighter_resource_max(FwFighter fighter, int32_t resource);
FW_API FwBool FW_CALL fw_fighter_spend(FwFighter fighter, int32_t resource, float amount);

/* fw_fighter_start: empieza el movimiento si esta libre y le alcanza el
 * recurso (y lo gasta). Si esta terminando otro (ultimos 0.3 s) lo guarda y
 * lo empieza solo al terminar: devuelve verdadero en los dos casos. */
FW_API FwBool  FW_CALL fw_fighter_start(FwFighter fighter, int32_t move);
FW_API int32_t FW_CALL fw_fighter_phase(FwFighter fighter);
FW_API int32_t FW_CALL fw_fighter_move(FwFighter fighter);           /* -1 si esta libre */
FW_API float   FW_CALL fw_fighter_phase_progress(FwFighter fighter); /* 0..1 dentro de la fase */
FW_API FwBool  FW_CALL fw_fighter_entered(FwFighter fighter, int32_t phase);  /* empezo en este frame */
FW_API FwBool  FW_CALL fw_fighter_is_free(FwFighter fighter);

/* Guardia: bloquea lo que llega de adelante (arc grados, 120 por defecto) y
 * deja pasar una parte del dano (keep, 0.2). Cuesta aguante igual al dano;
 * si no alcanza, la guardia se rompe y queda aturdido. Solo estando libre. */
FW_API void   FW_CALL fw_fighter_set_blocking(FwFighter fighter, FwBool blocking);
FW_API FwBool FW_CALL fw_fighter_is_blocking(FwFighter fighter);
FW_API void   FW_CALL fw_fighter_set_guard(FwFighter fighter, float arc, float keep);

/* Punto debil: los golpes que llegan desde ese angulo (relativo a donde mira:
 * 180 = la espalda) hacen multiplier veces el dano. */
FW_API void FW_CALL fw_fighter_set_weak_spot(FwFighter fighter, float angle, float arc, float multiplier);
/* Aturdimiento: cuanto dura y cuanto multiplica el dano (golpe critico). */
FW_API void FW_CALL fw_fighter_set_stagger(FwFighter fighter, float seconds, float critical);
FW_API void FW_CALL fw_fighter_stagger(FwFighter fighter);   /* aturdirlo ya */

/* Golpes. fw_fighter_hit: el movimiento activo del atacante contra el
 * objetivo, una sola vez por movimiento. fw_fighter_damage: dano que no viene
 * de un luchador (una bola de fuego, una trampa) desde el punto (x, y). */
FW_API int32_t FW_CALL fw_fighter_hit(FwFighter attacker, FwFighter target);
FW_API int32_t FW_CALL fw_fighter_damage(FwFighter target, float from_x, float from_y, float damage,
                                         float poise_damage, FwBool low);
FW_API float   FW_CALL fw_fighter_last_damage(FwFighter fighter);       /* el ultimo recibido */
FW_API float   FW_CALL fw_fighter_last_multiplier(FwFighter fighter);   /* mayor a 1: debil o critico */

/* Recarga (habilidades): despues de empezar el movimiento, no se puede
 * repetir hasta que pasen 'seconds'. fw_fighter_cooldown: cuanto falta. */
FW_API void  FW_CALL fw_move_set_cooldown(int32_t move, float seconds);
FW_API float FW_CALL fw_fighter_cooldown(FwFighter fighter, int32_t move);

/* Empujones: un golpe con knockback empuja al que lo recibe (la mitad si lo
 * bloquea) durante 0.15 s. El juego mueve al luchador lo que diga push_x/y
 * en cada frame (ya multiplicado por el tiempo):
 *   x += fw_fighter_push_x(f);  y += fw_fighter_push_y(f);                 */
FW_API void  FW_CALL fw_move_set_knockback(int32_t move, float distance);
FW_API void  FW_CALL fw_fighter_push(FwFighter fighter, float dir_x, float dir_y, float distance);
FW_API float FW_CALL fw_fighter_push_x(FwFighter fighter);
FW_API float FW_CALL fw_fighter_push_y(FwFighter fighter);

/* Ataque y armadura del luchador (por ejemplo, de sus estadisticas):
 * el dano de sus movimientos se multiplica por 'multiplier' (1) y el que
 * recibe se reduce en 'reduction' (0 = nada, 0.3 = 30 %, hasta 0.95). */
FW_API void FW_CALL fw_fighter_set_attack_multiplier(FwFighter fighter, float multiplier);
FW_API void FW_CALL fw_fighter_set_armor(FwFighter fighter, float reduction);

FW_EXTERN_C_END
#endif /* FW_COMBAT_H */
