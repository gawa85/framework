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
 * EL MAPA: cada letra puede ser de un material (fw_matter_set_cell) y, al
 * enganchar el mapa (fw_matter_attach), cada casilla es una cosa mas. Lo que
 * tiene una casilla alcanza a sus 4 vecinas (fw_matter_add_spread: el fuego
 * pasa al pasto de al lado; el agua no prende, asi que un rio lo corta), y el
 * viento empuja: a favor pasa el doble, en contra nada. Una casilla puede
 * volverse otra letra (fw_matter_add_transform): la enredadera quemada es
 * ceniza (ya no se trepa) y el puente quemado, agua. El mapa cambia de verdad,
 * asi que fw_stance y los caminos lo ven. fw_matter_hit_connected pega en
 * todas las casillas unidas que cumplan algo: el rayo en el rio electriza todo
 * el rio, pero no el charco de al lado; keep es lo que queda en cada casilla
 * que pasa (0.8: se debilita con la distancia; 1: llega igual a todas).
 *
 * INTENSIDAD: todo lo natural tiene intensidad. Exponer y golpear reciben una
 * (llovizna 0.3, tormenta 1; una antorcha 0.5, un incendio 1), el viento es un
 * vector (largo 0.5 brisa, 1 fuerte, 2 vendaval) y lo que pasa a las vecinas
 * es proporcional a cuanto tiene la casilla (un fuego que se apaga contagia
 * menos).
 *
 *   fw_matter_set_cell(leyes, "\"", "grass");
 *   fw_matter_set_cell(leyes, "~", "water");
 *   fw_matter_add_transform(leyes, "grass", "charred", 0.9f, ",");
 *   fw_matter_attach(leyes, mapa);
 *   fw_matter_hit(leyes, fw_matter_cell(leyes, col, fila), "fire", 1);   // una antorcha
 *
 * GOLPEAR (fw_matter_strike): lo que rompe un golpe sale de los materiales.
 *   FW_STRIKE_CUT    el filo corta lo que es mas blando que el (madera,
 *                    enredadera, cuero) y casi nada lo mas duro; contra lo
 *                    duro se mella ("dull": corta peor hasta afilarlo)
 *   FW_STRIKE_BLUNT  el golpe rompe lo quebradizo (vidrio, hueso, hielo,
 *                    piedra con mucha fuerza); casi no gasta el arma
 *   FW_STRIKE_PIERCE la punta entra en lo blando
 * force es del juego: la fuerza de quien pega por el peso del arma. Suma al
 * estado "broken" del blanco (en 1 esta roto: con fw_matter_add_transform la
 * puerta rota es piso). Si "el arma" esta viva (un puno), en vez de mellarse
 * sangra. El oxido, lo quemado y el frio (en lo fragil) debilitan.
 *
 * ATRIBUTOS: los estados cambian los atributos de un FwStats (fw_stats.h):
 *   fw_matter_add_stat_effect(leyes, "poisoned", "strength", -0.4f);  // -40 %
 *   fw_matter_apply_stats(leyes, heroe, stats);   // cada cuadro: fuente "matter"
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
 *                bone stone glass flesh grass vine water
 *   ambiente:    water rain fire cold lightning blood mud oil poison spores
 *                smoke
 *   remedios:    ground (tirarse al piso: apaga y descarga) sand antidote
 *                blessing fresh_air rest bandage warmth scrub (lija, piedra)
 *                y los de siempre: el agua apaga y lava, el fuego seca y
 *                abriga, casi todo se va solo con el tiempo. La madera no
 *                descarga: aisla (conduce poco), protege del rayo.
 *   estados:     wet bloody muddy oiled rust hot chilled burning shocked
 *                stunned poisoned confused bleeding charred (quemado: ya no
 *                arde) frozen (el agua se congela con frio)
 *                dull (filo mellado) broken (roto)
 *   el fuego (burning) pasa a las casillas vecinas como "fire"
 *   atributos:   strength dexterity speed magic (el veneno y la sangre
 *                quitan fuerza; el frio, la confusion y el rayo, destreza;
 *                aturdido no se mueve; confundido no se concentra)
 *   remedios:    whetstone (afilar) repair (arreglar lo roto)
 */
#ifndef FW_MATTER_H
#define FW_MATTER_H

#include "fw_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FW_STRIKE_CUT    0     /* filo: espada, hacha, daga */
#define FW_STRIKE_BLUNT  1     /* contundente: maza, martillo, puno */
#define FW_STRIKE_PIERCE 2     /* punta: lanza, flecha, estoque */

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
FW_API void        FW_CALL fw_matter_expose_all(FwMatter matter, const char *cause,
                                                float intensity);   /* lluvia sobre todo */

/* Golpear y atributos (ver arriba). Devuelve cuanto rompio (lo que subio "broken"). */
FW_API float FW_CALL fw_matter_strike(FwMatter matter, int32_t target, int32_t weapon, float force,
                                      int32_t kind);
FW_API void  FW_CALL fw_matter_add_stat_effect(FwMatter matter, const char *state, const char *stat,
                                               float percent);
FW_API void  FW_CALL fw_matter_apply_stats(FwMatter matter, int32_t thing, FwStats stats);

/* El mapa (ver arriba) */
FW_API void    FW_CALL fw_matter_set_cell(FwMatter matter, const char *chars,
                                          const char *material);   /* "" = de ninguno */
FW_API void    FW_CALL fw_matter_attach(FwMatter matter, FwGrid grid);   /* 0 = soltar; rearma todo */
FW_API int32_t FW_CALL fw_matter_cell(FwMatter matter, int32_t col, int32_t row);   /* 0 si no hay */
FW_API void    FW_CALL fw_matter_add_spread(FwMatter matter, const char *state, const char *cause,
                                            float rate);
FW_API void    FW_CALL fw_matter_set_wind(FwMatter matter, float dx, float dy);   /* (1, 0) = al este */
FW_API void    FW_CALL fw_matter_add_transform(FwMatter matter, const char *material, const char *state,
                                               float level, const char *to);   /* to: una letra */
FW_API int32_t FW_CALL fw_matter_hit_connected(FwMatter matter, int32_t col, int32_t row,
                                               const char *cause, float intensity,
                                               const char *property, float min_value,
                                               float keep);   /* cuantas */

#ifdef __cplusplus
}
#endif

#endif
