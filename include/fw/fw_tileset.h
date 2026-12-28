/* fw_tileset.h - Dibujar un FwGrid con imagenes: tiles, variantes y autotiling.
 *
 * El mapa (FwGrid) dice QUE hay en cada casilla; el tileset dice COMO se ve.
 * Un mismo mapa puede dibujarse con distintos tilesets (cuadrado, isometrico,
 * de invierno...), y un tileset sirve para muchos mapas.
 *
 *   FwTileset terreno = fw_tileset_create(fw_texture_load("tiles.png"), 16, 16);
 *   fw_tileset_set_tile(terreno, ".", 0);                 // pasto: cuadro 0
 *   fw_tileset_set_variants(terreno, ",", 1, 3);           // cuadros 1..3, uno por casilla
 *   fw_tileset_set_autotile(terreno, "~", 16, FW_AUTOTILE_EDGES, "~");  // agua con orilla
 *   fw_tileset_set_animation(terreno, "~", 2, 3, 16);      // 2 pasos, 3 por segundo
 *   fw_tileset_set_under(terreno, "T", '.');               // el arbol, sobre pasto
 *   fw_tileset_set_raised(terreno, "T#", FW_TRUE);         // altos: se ordenan con los sprites
 *   ...
 *   fw_tileset_draw(terreno, mapa);                        // solo lo que se ve
 *
 * Los cuadros se numeran como en fw_draw_frame: de izquierda a derecha y de
 * arriba a abajo, en una hoja de tiles del mismo tamano.
 *
 * AUTOTILING: el tile de cada casilla depende de sus vecinas. "joins" son los
 * valores que cuentan como iguales (las de afuera del mapa, tambien).
 *  - FW_AUTOTILE_EDGES: 16 tiles, uno por cada combinacion de los 4 lados.
 *    Tile = primero + N*1 + E*2 + S*4 + O*8 (1 si ese vecino es igual).
 *    N es la fila de arriba (en isometrico, arriba a la derecha) y E la
 *    columna siguiente.
 *  - FW_AUTOTILE_BLOB: 47 tiles con esquinas (paredes, costas redondeadas).
 *    Las 8 vecinas forman un numero (N=1, NE=2, E=4, SE=8, S=16, SO=32,
 *    O=64, NO=128); una esquina solo cuenta si sus dos lados tambien. Quedan
 *    47 numeros distintos: el tile i es fw_autotile_blob_mask(i), en orden.
 * Sirven para mapas cuadrados e isometricos (en hexagonos, solo tiles fijos).
 *
 * Donde cae la imagen: centrada en la casilla y apoyada en su borde de abajo
 * (un arbol o una pared mas alta que la casilla crece hacia arriba).
 */
#ifndef FW_TILESET_H
#define FW_TILESET_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_AUTOTILE_EDGES 0
#define FW_AUTOTILE_BLOB  1

FW_API FwTileset FW_CALL fw_tileset_create(FwTexture sheet, int32_t tile_w, int32_t tile_h);
FW_API void      FW_CALL fw_tileset_free(FwTileset tileset);

/* Reglas, por valor de casilla (chars: uno o varios) */
FW_API void FW_CALL fw_tileset_set_tile(FwTileset tileset, const char *chars, int32_t frame);
FW_API void FW_CALL fw_tileset_set_variants(FwTileset tileset, const char *chars, int32_t first_frame, int32_t count);
/* Cuadros con recorte propio (arte empaquetado, tiles de distinto tamano):
 * el punto (anchor_x, anchor_y) de la imagen va en el centro de la casilla.
 * fw_tileset_load lee una hoja asi desde un JSON:
 *   { "image": "mazmorra.png", "tile_w": 96, "tile_h": 48,
 *     "tiles": [ { "id": 16, "x": 0, "y": 0, "w": 96, "h": 48, "ox": 48, "oy": 24 } ] }
 * (id = numero de cuadro; la imagen es relativa al JSON y la libera el tileset). */
FW_API FwTileset FW_CALL fw_tileset_load(const char *json_path);
FW_API void FW_CALL fw_tileset_set_region(FwTileset tileset, int32_t frame, float sx, float sy, float sw, float sh,
                                          float anchor_x, float anchor_y);
/* En vista de arriba, si se dibuja entre fw_sort_begin y fw_sort_end, lo alto
 * (set_raised) se ordena con los personajes por el borde de abajo de su casilla
 * y los pisos quedan debajo de todo: se puede pasar por detras de una columna.
 *
 * Como set_variants y set_autotile, pero con los cuadros en una lista ("16,17,36";
 * -1 = no dibujar nada, para el relleno de una pared gruesa, por ejemplo):
 * para hojas donde las piezas no estan seguidas. El autotile pide 16 o 47. */
FW_API void FW_CALL fw_tileset_set_variant_list(FwTileset tileset, const char *chars, const char *frames);
FW_API void FW_CALL fw_tileset_set_autotile_list(FwTileset tileset, const char *chars, const char *frames,
                                                 int32_t mode, const char *joins);
FW_API void FW_CALL fw_tileset_set_autotile(FwTileset tileset, const char *chars, int32_t first_frame,
                                            int32_t mode, const char *joins);
FW_API void FW_CALL fw_tileset_set_animation(FwTileset tileset, const char *chars, int32_t steps, float fps,
                                             int32_t stride);   /* stride: cuadros entre un paso y el otro */
FW_API void FW_CALL fw_tileset_set_under(FwTileset tileset, const char *chars, int32_t under);  /* -1 = nada */
FW_API void FW_CALL fw_tileset_set_raised(FwTileset tileset, const char *chars, FwBool raised);
FW_API void FW_CALL fw_tileset_clear(FwTileset tileset, const char *chars);   /* sin regla: no se dibuja */

/* Dibujo y consultas */
FW_API void    FW_CALL fw_tileset_draw(FwTileset tileset, FwGrid grid);
/* En dos partes (mapas cuadrados): primero los pisos, despues el agua, las
 * marcas o los reflejos, y despues lo alto (paredes, columnas) con fw_sort */
#define FW_TILESET_ALL    0
#define FW_TILESET_FLOOR  1   /* pisos y lo que va debajo de lo alto */
#define FW_TILESET_RAISED 2   /* solo lo alto (set_raised) */
FW_API void    FW_CALL fw_tileset_draw_part(FwTileset tileset, FwGrid grid, int32_t part);
FW_API int32_t FW_CALL fw_tileset_frame(FwTileset tileset, FwGrid grid, int32_t col, int32_t row);  /* -1: nada */
/* La imagen de un valor (con lo que lleva abajo) en un rectangulo de la
 * pantalla, sin mapa: para paletas, menus o el editor. En autotiles, la del
 * medio (todas las vecinas iguales). */
FW_API void    FW_CALL fw_tileset_draw_value(FwTileset tileset, int32_t value, float x, float y, float w, float h);
FW_API int32_t FW_CALL fw_autotile_index(FwGrid grid, int32_t col, int32_t row, int32_t mode, const char *joins);
FW_API int32_t FW_CALL fw_autotile_blob_mask(int32_t index);   /* 0..46 -> vecinas (para dibujar el tileset) */

FW_EXTERN_C_END
#endif
