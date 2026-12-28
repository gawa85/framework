/*
 * fw_procgen.h - Generar contenido: azar por semilla, puntos repartidos,
 * biomas, mapas que copian el estilo de un ejemplo y nombres inventados.
 * (El ruido, las cuevas y las mazmorras de salas estan en fw_util.h y fw_grid.h.)
 *
 * Azar propio: cada FwRng es una corriente aparte, con su semilla. Generar el
 * mundo con una no cambia el azar del juego (fw_random), y la misma semilla
 * da siempre el mismo mundo. En todas las funciones, rng 0 = fw_random.
 *   FwRng azar = fw_rng_create(fw_seed_text("Valle Hondo"));     // semilla con nombre
 *   uint32_t s = fw_seed_mix(semilla, pedazo_x, pedazo_y);       // una por pedazo
 *
 * Puntos repartidos (Poisson): ninguno mas cerca que min_dist de otro, sin
 * huecos grandes. Arboles, ciudades, cofres:
 *   int n = fw_scatter_grid(mapa, azar, ".T", 6, 12);            // 12 en tierra, a 6 casillas
 *   for (i = 0; i < n; i++) ciudad(fw_scatter_x(i), fw_scatter_y(i));
 *
 * Biomas (estilo Civilization): altura y humedad, cada una con su ruido, y
 * una tabla: un renglon por altura (de lo mas bajo a lo mas alto, separados
 * por "|") y en cada uno un caracter por humedad (de seco a humedo):
 *   fw_grid_biomes(mapa, semilla, 0.08, 0.7, "~~~~|,..T|..TT|^^TT|^^**");
 * island 0..1: cuanto se hunden los bordes (1 = un continente al medio).
 *
 * Copiar el estilo (Wave Function Collapse): de una grilla de muestra aprende
 * sus bloques de 2x2 y llena el mapa solo con bloques que estan en la
 * muestra, encajados entre si. Las casillas que no valen free_value quedan
 * como estan y lo nuevo encaja con ellas:
 *   FwGrid muestra = fw_grid_from_text("####\n#..#\n#.D#\n####");
 *   fw_grid_synthesize(pueblo, muestra, semilla, '?');
 * Solo grillas cuadradas; hasta unos 100x100 va rapido.
 *
 * Nombres (cadenas de Markov): aprende de ejemplos separados por coma.
 *   FwNames n = fw_names_create("Ana,Brisa,Carmela,Delfina,...", 2);
 *   fw_names_make(n, azar, 4, 9);                                 // "Carisa"
 */
#ifndef FW_PROCGEN_H
#define FW_PROCGEN_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Azar por semilla */
FW_API FwRng    FW_CALL fw_rng_create(uint32_t seed);
FW_API void     FW_CALL fw_rng_free(FwRng rng);
FW_API void     FW_CALL fw_rng_seed(FwRng rng, uint32_t seed);
FW_API uint32_t FW_CALL fw_rng_state(FwRng rng);
FW_API int32_t  FW_CALL fw_rng_int(FwRng rng, int32_t min, int32_t max);     /* inclusivo */
FW_API float    FW_CALL fw_rng_float(FwRng rng, float min, float max);
FW_API int32_t  FW_CALL fw_rng_pick(FwRng rng, const char *weights);        /* "60,30,10" */
FW_API uint32_t FW_CALL fw_seed_text(const char *text);
FW_API uint32_t FW_CALL fw_seed_mix(uint32_t seed, int32_t a, int32_t b);

/* Puntos repartidos */
FW_API int32_t  FW_CALL fw_scatter(FwRng rng, float x, float y, float w, float h, float min_dist,
                                   int32_t max_points);
FW_API int32_t  FW_CALL fw_scatter_grid(FwGrid grid, FwRng rng, const char *chars, float min_cells,
                                        int32_t max_points);                /* en casillas */
FW_API float    FW_CALL fw_scatter_x(int32_t index);
FW_API float    FW_CALL fw_scatter_y(int32_t index);

/* Mapas */
FW_API void     FW_CALL fw_grid_biomes(FwGrid grid, uint32_t seed, float scale, float island,
                                       const char *table);
FW_API FwBool   FW_CALL fw_grid_synthesize(FwGrid grid, FwGrid sample, uint32_t seed,
                                           int32_t free_value);

/* Nombres */
FW_API FwNames     FW_CALL fw_names_create(const char *examples, int32_t order);
FW_API void        FW_CALL fw_names_free(FwNames names);
FW_API const char *FW_CALL fw_names_make(FwNames names, FwRng rng, int32_t min_len, int32_t max_len);

FW_EXTERN_C_END
#endif /* FW_PROCGEN_H */
