/*
 * fw_weather.h - Clima y atmosfera: lluvia, nieve, nubes, niebla, viento y tormenta.
 *
 * Se dibuja sobre el mundo, en coordenadas de pantalla, pero anclado al mundo:
 * si la camara se mueve, la lluvia y la niebla no "viajan" con ella.
 *
 *   fw_weather_set_rain(0.7f);                       // cantidad: 0 nada .. 1 diluvio
 *   fw_weather_set_rain_intensity(0.8f);             // fuerza: 0 garua .. 1 aguacero
 *   fw_weather_set_wind(-0.3f);                      // inclina la lluvia, corre la niebla
 *   fw_weather_set_fog(0.5f, fw_rgb(60, 66, 80));    // niebla tramada en bancos
 *   fw_weather_set_storm(6);                         // ~6 relampagos por minuto
 *   fw_weather_set_snow(0.5f);                       // copos que bajan lento y se mecen
 *   fw_weather_set_clouds(0.6f);                     // sombras de nubes que corre el viento
 *   ...cada frame, despues del mundo y antes de la interfaz:
 *   fw_weather_draw();
 *   if (fw_weather_lightning_started()) ...trueno (con demora)...
 *   luz = fw_weather_lightning_level();              // 0..1 para aclarar el ambiente
 *
 * Cantidad e intensidad van aparte: mucha lluvia floja (garua espesa) o
 * pocas gotas que caen con fuerza (aguacero que empieza). La intensidad
 * (0.5 si no se dice) cambia la velocidad y el largo de las gotas, lo que
 * se notan y cuanto salpican. La nieve la lleva el viento mucho mas que a la
 * lluvia. Las nubes no tapan la vista: son sombras suaves que pasan por el
 * suelo; para que el dia se oscurezca, el juego baja su luz con
 * fw_weather_cloud_level().
 * Atmosfera que cambia: fw_weather_set_transition(8) hace que los proximos
 * cambios lleguen de a poco en 8 segundos (se nubla, para de llover...).
 * El azar es propio: no cambia fw_random y se repite igual en partidas
 * grabadas. Si el juego no llama a fw_weather_draw, se dibuja al final del
 * frame (antes de fw_post).
 */
#ifndef FW_WEATHER_H
#define FW_WEATHER_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void   FW_CALL fw_weather_set_rain(float amount);                 /* 0..1 */
FW_API void   FW_CALL fw_weather_set_rain_intensity(float intensity);   /* 0..1 (0.5) */
FW_API void   FW_CALL fw_weather_set_wind(float wind);                   /* -1..1 */
FW_API void   FW_CALL fw_weather_set_snow(float amount);                 /* 0..1 */
FW_API void   FW_CALL fw_weather_set_clouds(float amount);               /* 0..1 */
FW_API float  FW_CALL fw_weather_snow_level(void);                       /* valor actual */
FW_API float  FW_CALL fw_weather_cloud_level(void);                      /* valor actual */
FW_API float  FW_CALL fw_weather_wind_level(void);                       /* valor actual */
FW_API void   FW_CALL fw_weather_set_fog(float amount, FwColor color);   /* 0..1 */
FW_API void   FW_CALL fw_weather_set_storm(float strikes_per_minute);    /* 0 = sin relampagos */
FW_API void   FW_CALL fw_weather_set_transition(float seconds);          /* 0 = cambios de una */
FW_API void   FW_CALL fw_weather_lightning(void);                        /* un relampago ahora */
FW_API float  FW_CALL fw_weather_lightning_level(void);                  /* 0..1 */
FW_API FwBool FW_CALL fw_weather_lightning_started(void);                /* este frame */
FW_API float  FW_CALL fw_weather_rain_level(void);                       /* valor actual (en transicion) */
FW_API float  FW_CALL fw_weather_rain_intensity_level(void);             /* valor actual */
FW_API float  FW_CALL fw_weather_fog_level(void);
FW_API void   FW_CALL fw_weather_draw(void);
FW_API void   FW_CALL fw_weather_reset(void);                            /* despejado */

FW_EXTERN_C_END
#endif /* FW_WEATHER_H */
