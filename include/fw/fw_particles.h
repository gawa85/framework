/*
 * fw_particles.h - Particulas: explosiones, humo, fuego, brillos, nieve.
 *
 *   FwEmitter boom = fw_emitter_create(FW_PARTICLES_EXPLOSION);
 *   ...
 *   fw_emitter_set_position(boom, x, y);
 *   fw_emitter_burst(boom, 40);          // una explosion de 40 particulas
 *   ...
 *   fw_emitter_draw(boom);               // cada frame, donde quieras en el orden
 *
 * Emision continua (fuego, humo): fw_emitter_set_rate(e, 30) = 30 por segundo
 * desde la posicion (o un area: fw_emitter_set_area). Los presets ya traen una.
 * Las particulas se mueven solas cada frame (respetan fw_set_time_scale);
 * vos solo las dibujas. Coordenadas de mundo: la camara las afecta.
 * Angulos en grados: 0 = derecha, 90 = abajo, 270 = arriba.
 */
#ifndef FW_PARTICLES_H
#define FW_PARTICLES_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Presets (puntos de partida; despues se puede cambiar todo) */
#define FW_PARTICLES_BASIC      0
#define FW_PARTICLES_EXPLOSION  1   /* rafaga naranja hacia todos lados      */
#define FW_PARTICLES_SMOKE      2   /* continuo: gris que sube y se agranda  */
#define FW_PARTICLES_FIRE       3   /* continuo: llamas aditivas             */
#define FW_PARTICLES_SPARKLE    4   /* brillos chiquitos (estelas, monedas)  */
#define FW_PARTICLES_SNOW       5   /* continuo: copos que caen en un area   */

FW_API FwEmitter FW_CALL fw_emitter_create(int32_t preset);
FW_API void      FW_CALL fw_emitter_free(FwEmitter e);

FW_API void FW_CALL fw_emitter_set_position(FwEmitter e, float x, float y);
FW_API void FW_CALL fw_emitter_set_area(FwEmitter e, float w, float h);       /* nacen al azar en w x h centrado */
FW_API void FW_CALL fw_emitter_set_rate(FwEmitter e, float per_second);       /* 0 = solo rafagas */
FW_API void FW_CALL fw_emitter_set_direction(FwEmitter e, float angle_deg, float spread_deg);
FW_API void FW_CALL fw_emitter_set_speed(FwEmitter e, float min, float max);  /* pixeles/segundo */
FW_API void FW_CALL fw_emitter_set_life(FwEmitter e, float min, float max);   /* segundos */
FW_API void FW_CALL fw_emitter_set_size(FwEmitter e, float start, float end);
FW_API void FW_CALL fw_emitter_set_colors(FwEmitter e, FwColor start, FwColor end);  /* con alfa */
FW_API void FW_CALL fw_emitter_set_gravity(FwEmitter e, float gx, float gy);
FW_API void FW_CALL fw_emitter_set_texture(FwEmitter e, FwTexture tex);       /* FW_NONE = cuadrados */
FW_API void FW_CALL fw_emitter_set_additive(FwEmitter e, FwBool additive);    /* brilla al superponerse */

FW_API void    FW_CALL fw_emitter_burst(FwEmitter e, int32_t count);
FW_API void    FW_CALL fw_emitter_clear(FwEmitter e);
FW_API int32_t FW_CALL fw_emitter_count(FwEmitter e);                         /* particulas vivas */
FW_API void    FW_CALL fw_emitter_draw(FwEmitter e);

FW_EXTERN_C_END
#endif /* FW_PARTICLES_H */
