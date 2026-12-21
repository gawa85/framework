/*
 * fw_tween.h - Animar valores con curvas suaves (tweens / easing).
 *
 * Forma rapida: un tween es un numero que va de 'from' a 'to' en 'seconds'.
 *   FwTween entrar = fw_tween_create(-100, 80, 0.8f, FW_EASE_OUT_BACK, FW_TWEEN_ONCE);
 *   ...
 *   fw_draw_text(fuente, "Jugar", fw_tween_value(entrar), 60, FW_WHITE);
 * fw lo avanza solo cada frame (respeta fw_set_time_scale).
 *
 * Forma manual: fw_ease(curva, t) con t de 0 a 1 devuelve el t "curvado":
 *   x = fw_lerp(desde, hasta, fw_ease(FW_EASE_OUT_BOUNCE, t));
 */
#ifndef FW_TWEEN_H
#define FW_TWEEN_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Curvas */
#define FW_EASE_LINEAR        0
#define FW_EASE_IN_QUAD       1   /* arranca lento                         */
#define FW_EASE_OUT_QUAD      2   /* frena al final                        */
#define FW_EASE_IN_OUT_QUAD   3
#define FW_EASE_IN_CUBIC      4
#define FW_EASE_OUT_CUBIC     5
#define FW_EASE_IN_OUT_CUBIC  6
#define FW_EASE_IN_OUT_SINE   7   /* suave, ideal para ir y volver         */
#define FW_EASE_OUT_BACK      8   /* se pasa un poco y vuelve (menus)      */
#define FW_EASE_OUT_ELASTIC   9   /* resorte                               */
#define FW_EASE_OUT_BOUNCE   10   /* rebota al llegar                      */
#define FW_EASE_COUNT        11

/* Repeticion */
#define FW_TWEEN_ONCE      0      /* llega y se queda                      */
#define FW_TWEEN_LOOP      1      /* vuelve a empezar                      */
#define FW_TWEEN_PINGPONG  2      /* va y vuelve                           */

FW_API float FW_CALL fw_ease(int32_t ease, float t);

FW_API FwTween FW_CALL fw_tween_create(float from, float to, float seconds, int32_t ease, int32_t repeat);
FW_API void    FW_CALL fw_tween_free(FwTween tween);
FW_API float   FW_CALL fw_tween_value(FwTween tween);
FW_API float   FW_CALL fw_tween_progress(FwTween tween);   /* 0..1 sin curva            */
FW_API FwBool  FW_CALL fw_tween_done(FwTween tween);       /* termino (solo ONCE)       */
FW_API void    FW_CALL fw_tween_restart(FwTween tween);
FW_API void    FW_CALL fw_tween_set_delay(FwTween tween, float seconds);  /* espera antes de arrancar */
FW_API void    FW_CALL fw_tween_set_range(FwTween tween, float from, float to);  /* y reinicia */

FW_EXTERN_C_END
#endif /* FW_TWEEN_H */
