/*
 * fw_time.h - Tiempo del bucle de juego.
 */
#ifndef FW_TIME_H
#define FW_TIME_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API float   FW_CALL fw_delta(void);            /* segundos desde el frame anterior (acotado) */
FW_API float   FW_CALL fw_delta_unscaled(void);   /* igual pero sin fw_set_time_scale (menus de pausa) */
FW_API double  FW_CALL fw_time(void);             /* segundos desde fw_init                     */
FW_API int32_t FW_CALL fw_fps(void);              /* FPS medidos                                */
FW_API int64_t FW_CALL fw_frame_count(void);
FW_API void    FW_CALL fw_set_target_fps(int32_t fps);  /* 0 = sin limite (o vsync)        */
FW_API void    FW_CALL fw_set_time_scale(float scale);  /* camara lenta / pausa (0)        */
FW_API float   FW_CALL fw_time_scale(void);
/* Impacto (hit-stop): el juego queda quieto unos segundos REALES (fw_delta
 * da 0; fw_delta_unscaled no). Un golpe fuerte se siente mas:
 *   if (critico) fw_time_freeze(0.08f);                                    */
FW_API void    FW_CALL fw_time_freeze(float seconds);
FW_API FwBool  FW_CALL fw_time_is_frozen(void);
FW_API void    FW_CALL fw_sleep_ms(int32_t ms);

/* Tiempo fijo: la logica avanza en pasos iguales (p. ej. 30 por segundo) aunque
 * los frames duren distinto. El resultado no depende de la PC: mismas entradas,
 * misma partida (necesario en estrategia en tiempo real y para jugar en red).
 *
 *   fw_set_fixed_step(30);
 *   while (fw_frame()) {
 *       while (fw_fixed_update()) logica(fw_fixed_delta());   // 0, 1 o varias veces
 *       dibujar();   // con fw_body_render_x / fw_entity_render_x: se ve suave
 *   }
 *
 * La fisica de fw_body tambien pasa a correr en esos pasos. Sin
 * fw_set_fixed_step, fw_fixed_update devuelve true una vez por frame. */
FW_API void    FW_CALL fw_set_fixed_step(int32_t steps_per_second);   /* 0 = apagado */
FW_API FwBool  FW_CALL fw_fixed_update(void);
FW_API float   FW_CALL fw_fixed_delta(void);    /* segundos de cada paso */
FW_API float   FW_CALL fw_fixed_alpha(void);    /* 0..1: cuanto del proximo paso ya paso (para suavizar el dibujo) */
FW_API int64_t FW_CALL fw_fixed_tick(void);     /* pasos dados desde el inicio */

FW_EXTERN_C_END
#endif /* FW_TIME_H */
