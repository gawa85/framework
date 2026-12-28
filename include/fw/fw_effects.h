/* fw_effects.h - Efectos de pantalla listos, sin escribir shaders.
 *
 * El motor trae su propio shader (dentro de la DLL) con efectos que los
 * juegos usan siempre: el mundo en gris al morir, colores corridos al
 * recibir un golpe, la imagen que ondula envenenado o mareado, bordes rojos
 * que laten con poca vida, pixelar para una transicion y oscurecer.
 *
 *   fw_init("Juego", 640, 360, FW_INIT_SHADERS);
 *   fw_effects_set(FW_EFFECT_BLOOD, 1 - vida / vida_maxima);     // fijo
 *   fw_effects_pulse(FW_EFFECT_ABERRATION, 3, 0.3f);           // al golpear: 3 px que se van en 0.3 s
 *
 *   fw_effects_begin();          // lo que se dibuje desde aca...
 *   ...dibujar el mundo...
 *   fw_effects_end();            // ...pasa por los efectos; la interfaz va despues
 *
 * Un efecto vale lo fijo o el golpe que este pasando (el mayor). Si todos
 * valen 0, begin y end no hacen nada (no cuesta). Sin FW_INIT_SHADERS o sin
 * una GPU que acepte el shader, no se ve nada y el juego sigue igual.
 */
#ifndef FW_EFFECTS_H
#define FW_EFFECTS_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_EFFECT_DESATURATE 0   /* 0..1: todo en gris          */
#define FW_EFFECT_ABERRATION 1   /* pixeles: rojo y azul corridos */
#define FW_EFFECT_WAVE       2   /* 0..1: la imagen ondula      */
#define FW_EFFECT_BLOOD      3   /* 0..1: bordes rojos que laten */
#define FW_EFFECT_PIXELATE   4   /* pixeles: celdas grandes     */
#define FW_EFFECT_DARKEN     5   /* 0..1: hacia el negro        */
#define FW_EFFECT_COUNT      6

FW_API FwBool FW_CALL fw_effects_supported(void);
FW_API void   FW_CALL fw_effects_set(int32_t effect, float amount);
/* Sube de golpe a 'amount' y baja hasta 0 en 'seconds' (con fw_delta) */
FW_API void   FW_CALL fw_effects_pulse(int32_t effect, float amount, float seconds);
FW_API float  FW_CALL fw_effects_get(int32_t effect);       /* lo que vale ahora */
FW_API FwBool FW_CALL fw_effects_active(void);              /* alguno distinto de 0 */
FW_API void   FW_CALL fw_effects_clear(void);
FW_API void   FW_CALL fw_effects_begin(void);
FW_API void   FW_CALL fw_effects_end(void);

FW_EXTERN_C_END
#endif /* FW_EFFECTS_H */
