/*
 * fw_collision.h - Choques y contactos ENTRE cuerpos (complementa fw_physics.h).
 *
 * Solidos: frenan a los demas cuerpos (paredes, cajas, plataformas moviles).
 *   fw_body_set_solid(caja, FW_SOLID_FULL);        // no se atraviesa
 *   fw_body_set_solid(plataforma, FW_SOLID_TOP);   // solo se pisa desde arriba
 * Quien esta parado sobre un solido que se mueve, viaja con el (aunque se
 * lo mueva con velocidad o con fw_body_set_position, por ejemplo con un tween).
 *
 * Contactos: con quien se toca este frame (solidos o no).
 *   FwBody e = fw_body_find_contact(yo, ENEMIGO);   // ENEMIGO = tu etiqueta
 *   for (int i = 0; i < fw_body_contact_count(yo); i++)
 *       if (fw_body_contact_began(yo, i)) ...       // recien empezo a tocarlo
 *
 * Capas (hasta 32, en bits): un cuerpo choca con / detecta a otro si
 * (su mascara & la capa del otro) != 0. Por defecto capa 1 y mascara todas.
 *   fw_body_set_layers(fantasma, CAPA_ENEMIGOS, CAPA_MUNDO | CAPA_JUGADOR);
 */
#ifndef FW_COLLISION_H
#define FW_COLLISION_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_SOLID_NONE 0   /* no frena a nadie (por defecto) */
#define FW_SOLID_FULL 1   /* frena por todos lados          */
#define FW_SOLID_TOP  2   /* solo desde arriba (one-way)    */

FW_API void    FW_CALL fw_body_set_solid(FwBody body, int32_t mode);
FW_API void    FW_CALL fw_body_set_layers(FwBody body, uint32_t layer, uint32_t mask);
FW_API void    FW_CALL fw_body_set_tag(FwBody body, int32_t tag);      /* numero libre del juego */
FW_API int32_t FW_CALL fw_body_tag(FwBody body);

FW_API FwBody  FW_CALL fw_body_ground(FwBody body);       /* cuerpo que pisa (0 = mapa o aire) */
FW_API int32_t FW_CALL fw_body_contact_count(FwBody body);
FW_API FwBody  FW_CALL fw_body_contact(FwBody body, int32_t index);
FW_API FwBool  FW_CALL fw_body_contact_began(FwBody body, int32_t index);   /* no lo tocaba antes */
FW_API FwBody  FW_CALL fw_body_find_contact(FwBody body, int32_t tag);     /* primero con esa etiqueta */
FW_API FwBool  FW_CALL fw_body_touching(FwBody a, FwBody b);

FW_EXTERN_C_END
#endif /* FW_COLLISION_H */
