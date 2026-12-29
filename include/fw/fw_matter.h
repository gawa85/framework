/*
 * fw_matter.h - Materia: materiales, estados y leyes naturales.
 *
 * En vez de escribir cada combinacion a mano ("acero + rayo", "cuero +
 * fuego"), cada MATERIAL tiene unas pocas PROPIEDADES (conduce, inflamable,
 * se oxida...) y cada COSA (un arma, una armadura, una persona) tiene ESTADOS
 * entre 0 y 1 (mojado, oxidado, ardiendo, envenenado, confundido...). Las
 * combinaciones salen solas de cuatro tipos de regla:
 *
 *   REGLA    causa -> estado, por segundo, segun una propiedad
 *            "agua" -> "wet" 1.5        "wet" -> "rust" 0.03 segun "rusts"
 *            "poison" -> "poisoned" 0.6 segun "living"
 *            La causa es algo del ambiente (fw_matter_expose) o un estado de
 *            la misma cosa. Con ritmo negativo, baja ("water" -> "burning" -5).
 *            Si la propiedad empieza con '!', cuenta 1 - propiedad
 *            ("cold" -> "chilled" segun "!insulate": lo que abriga, protege).
 *   BLOQUEO  un estado frena lo que sube otro: aceitado no se oxida, mojado
 *            no prende fuego (lo que sube se multiplica por 1 - bloqueador).
 *   CAMBIO   un estado cambia una propiedad: el oxido apaga el brillo, mojado
 *            conduce el doble, la tela mojada pesa el doble.
 *            valor = base * producto(1 + factor * estado [* propiedad])
 *   SE VA    lo que baja solo por segundo (el aturdimiento pasa rapido).
 *
 * EXPONER es estar en algo (bajo la lluvia, en una nube de veneno): cuenta por
 * segundo, en cada update. GOLPE es algo de un instante (un rayo, un balde de
 * agua, un dardo): aplica de una vez lo que esa causa haria en un segundo.
 *
 * Las reglas usan las propiedades YA cambiadas: aceitado sube "flammable", y
 * entonces prende mas. Asi, con armadura de acero el rayo electrocuta (y
 * mojado, peor); el cuero prende y sigue ardiendo pegado al cuerpo; el acero
 * no arde pero se calienta.
 *
 *   FwMatter leyes = fw_matter_create();
 *   fw_matter_add_nature(leyes);                 // las leyes de base (abajo)
 *   int espada = fw_matter_thing(leyes, "iron");
 *   // cada cuadro:
 *   if (llueve) fw_matter_expose(leyes, espada, "rain", 1);
 *   fw_matter_update(leyes, dt);
 *   float brillo = fw_matter_value(leyes, espada, "shine");   // baja con el oxido
 *   if (fw_matter_rose(leyes, heroe, "burning", 0.5f)) ... "te prendiste fuego"
 *
 * Para balancear, todo se puede cargar de un json (fw_matter_load):
 *   { "materials": { "iron": { "rusts": 0.8, "shine": 0.5 } },
 *     "rules":   [ { "cause": "wet", "state": "rust", "rate": 0.03, "by": "rusts" } ],
 *     "blocks":  [ { "blocker": "oiled", "state": "rust" } ],
 *     "changes": [ { "property": "shine", "state": "rust", "factor": -0.9 } ],
 *     "fade":    { "shocked": 1 } }
 * Cargar suma; fw_matter_clear borra las reglas (no las cosas) para recargar.
 *
 * LEYES DE BASE (fw_matter_add_nature), nombres en ingles:
 *   propiedades: density hardness conduct flammable absorb rusts shine noise
 *                insulate brittle living dries
 *   materiales:  iron steel tempered_steel bronze silver leather cloth wood
 *                bone stone glass flesh
 *   ambiente:    water rain fire cold lightning blood mud oil poison spores
 *                smoke
 *   remedios:    ground (tirarse al piso: apaga y descarga) sand antidote
 *                blessing fresh_air rest bandage warmth scrub (lija, piedra)
 *                y los de siempre: el agua apaga y lava, el fuego seca y
 *                abriga, casi todo se va solo con el tiempo. La madera no
 *                descarga: aisla (conduce poco), protege del rayo.
 *   estados:     wet bloody muddy oiled rust hot chilled burning shocked
 *                stunned poisoned confused bleeding
 */
#ifndef FW_MATTER_H
#define FW_MATTER_H

#include "fw_types.h"

#ifdef __cplusplus
extern "C" {
#endif

FW_API FwMatter FW_CALL fw_matter_create(void);
FW_API void     FW_CALL fw_matter_free(FwMatter matter);
FW_API void     FW_CALL fw_matter_add_nature(FwMatter matter);
FW_API FwBool   FW_CALL fw_matter_load(FwMatter matter, FwData data, const char *path);   /* "" = todo */
FW_API void     FW_CALL fw_matter_clear(FwMatter matter);   /* reglas y materiales; las cosas quedan */

/* Materiales */
FW_API void  FW_CALL fw_matter_set_property(FwMatter matter, const char *material, const char *property,
                                            float value);
FW_API float FW_CALL fw_matter_property(FwMatter matter, const char *material, const char *property);

/* Reglas (ver arriba) */
FW_API void FW_CALL fw_matter_add_rule(FwMatter matter, const char *cause, const char *state, float rate,
                                       const char *by_property);   /* "" = sin propiedad */
FW_API void FW_CALL fw_matter_add_block(FwMatter matter, const char *blocker, const char *state);
FW_API void FW_CALL fw_matter_add_change(FwMatter matter, const char *property, const char *state,
                                         float factor, const char *by_property);
FW_API void FW_CALL fw_matter_set_fade(FwMatter matter, const char *state, float per_second);

/* Cosas */
FW_API int32_t     FW_CALL fw_matter_thing(FwMatter matter, const char *material);   /* 0 si falla */
FW_API void        FW_CALL fw_matter_remove(FwMatter matter, int32_t thing);
FW_API const char *FW_CALL fw_matter_material(FwMatter matter, int32_t thing);      /* "" si no esta */
FW_API void        FW_CALL fw_matter_expose(FwMatter matter, int32_t thing, const char *cause,
                                            float intensity);   /* hasta el proximo update */
FW_API void        FW_CALL fw_matter_hit(FwMatter matter, int32_t thing, const char *cause,
                                         float intensity);      /* de una vez: rayo, salpicadura */
FW_API void        FW_CALL fw_matter_update(FwMatter matter, float dt);
FW_API float       FW_CALL fw_matter_state(FwMatter matter, int32_t thing, const char *state);
FW_API void        FW_CALL fw_matter_set_state(FwMatter matter, int32_t thing, const char *state,
                                               float value);   /* curar, aceitar, mojar a mano */
FW_API FwBool      FW_CALL fw_matter_rose(FwMatter matter, int32_t thing, const char *state, float level);
FW_API FwBool      FW_CALL fw_matter_fell(FwMatter matter, int32_t thing, const char *state, float level);
FW_API float       FW_CALL fw_matter_value(FwMatter matter, int32_t thing, const char *property);

#ifdef __cplusplus
}
#endif

#endif
