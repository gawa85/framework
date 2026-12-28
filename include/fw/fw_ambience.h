/*
 * fw_ambience.h - El sonido de cada lugar: zonas con sonidos de fondo en
 * loop, sonidos sueltos al azar alrededor (una gota, un cuervo) y el eco de
 * la sala. Al pasar de una zona a otra todo se funde solo.
 *
 *   fw_ambience_zone("patio", 0, 0, 640, 360);            // un rectangulo
 *   fw_ambience_zone_cells("charcos", mapa, "~");          // o casillas del mapa
 *   fw_ambience_loop("patio", lluvia, 0.6f);               // de fondo, mientras estes ahi
 *   fw_ambience_random("cripta", gota, 1.5f, 4.0f, 0.7f);  // cada 1.5..4 s, en algun lugar cerca
 *   fw_ambience_reverb("cripta", 0.6f, 0.9f);              // eco de sala grande
 *   fw_ambience_muffle("charcos", 0.3f);
 *
 * Donde esta el oyente (el de fw_audio: la camara o fw_audio_set_listener)
 * manda: si hay varias zonas encima gana la ultima creada (la mas chica,
 * en general: la sala adentro del patio). Afuera de todas suena la zona por
 * defecto (fw_ambience_set_default), si hay. Si alguna zona tiene eco o
 * sonido apagado, fw_ambience maneja fw_audio_set_reverb / _set_muffle.
 */
#ifndef FW_AMBIENCE_H
#define FW_AMBIENCE_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_AMBIENCE_MAX_ZONES 32

/* Zonas (por nombre; volver a crearla la redefine) ---------------------------- */
FW_API FwBool FW_CALL fw_ambience_zone(const char *name, float x, float y, float w, float h);
FW_API FwBool FW_CALL fw_ambience_zone_cells(const char *name, FwGrid grid, const char *chars);
FW_API void   FW_CALL fw_ambience_set_default(const char *name);   /* "" = ninguna */
FW_API void   FW_CALL fw_ambience_clear(void);                     /* borra todo y calla */

/* Que suena en cada una (hasta 4 loops y 4 sueltos por zona) --------------- */
FW_API FwBool FW_CALL fw_ambience_loop(const char *zone, FwSound sound, float volume);
FW_API FwBool FW_CALL fw_ambience_random(const char *zone, FwSound sound, float min_seconds,
                                         float max_seconds, float volume);
FW_API void   FW_CALL fw_ambience_reverb(const char *zone, float amount, float room);
FW_API void   FW_CALL fw_ambience_muffle(const char *zone, float amount);

/* Fundidos y consultas ---------------------------------------------------------- */
FW_API void        FW_CALL fw_ambience_set_fade(float seconds);    /* al cambiar de zona (1.5) */
FW_API const char *FW_CALL fw_ambience_current(void);              /* "" si ninguna */
FW_API float       FW_CALL fw_ambience_level(const char *zone);    /* 0..1: cuanto suena ahora */
FW_API void        FW_CALL fw_ambience_set_volume(float volume);   /* todo el ambiente (1) */

FW_EXTERN_C_END
#endif /* FW_AMBIENCE_H */
