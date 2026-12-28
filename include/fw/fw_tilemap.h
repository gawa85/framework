/*
 * fw_tilemap.h - Mapas hechos con Tiled (https://www.mapeditor.org), de
 * cualquier tamano: se dibuja solo la parte que ve la camara.
 *
 *   FwTilemap mapa = fw_tilemap_load("assets/nivel.tmx");
 *   fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa));
 *   while (fw_frame()) {
 *       fw_camera_follow(jugador_x, jugador_y, 6);   // el mapa "corre"
 *       fw_tilemap_draw(mapa);
 *   }
 *
 * Soportado (lo que Tiled guarda por defecto):
 *   - mapas ortogonales .tmx, capas de tiles en formato CSV
 *   - tilesets embebidos o externos (.tsx) con una imagen; margin/spacing
 *   - tiles volteados (horizontal/vertical)
 *   - capas de objetos: nombre, tipo/clase y rectangulo de cada objeto
 *     (puntos de inicio, monedas, meta, zonas...)
 *   - mapas ISOMETRICOS (ver abajo)
 *   - propiedades propias (Custom Properties) del mapa, capas, objetos y tiles
 *   - tiles animados (Tiled: Tileset > Editor de animacion): se animan solos
 *   - formas de tile para la fisica: rampas, escaleras, plataformas (ver abajo)
 * No soportado: mapas infinitos, capas comprimidas (base64/zlib).
 * En Tiled: Mapa > Propiedades > Formato de capa: CSV.
 *
 * Mapas isometricos: al cargarlos fw configura fw_iso (tamano y origen), asi
 * fw_iso_draw_*, fw_iso_mouse_col/row y las casillas del mapa coinciden.
 * fw_tilemap_draw dibuja la PRIMERA capa como piso y las demas ordenadas con
 * los personajes (un arbol del mapa tapa al heroe que pasa por detras).
 * El rombo del mapa entra en el rectangulo (0, 0, width, height):
 *   fw_camera_set_bounds(0, 0, fw_tilemap_width(m), fw_tilemap_height(m));
 *
 * Coordenadas: el mapa empieza en (0,0) del mundo; los tiles valen su "gid"
 * (0 = vacio), el numero que usa Tiled.
 */
#ifndef FW_TILEMAP_H
#define FW_TILEMAP_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwTilemap FW_CALL fw_tilemap_load(const char *tmx_path);
/* Un nivel de LDtk (.ldtk; level = su nombre, "" = el primero). Queda como
 * un mapa de Tiled: las capas de tiles y auto-tiles se dibujan igual; las
 * IntGrid quedan como capas de valores (no se dibujan; fw_tilemap_get da el
 * valor y fw_tilemap_layer_to_grid pone '1', '2'... para usar en fw_grid);
 * si una IntGrid tiene auto-tiles, esos van en la capa "<nombre>_tiles".
 * Las entidades son objetos (nombre y tipo = su identificador, campos =
 * propiedades) y los campos del nivel, propiedades del mapa. Para la lista
 * de niveles: fw_data_load(ruta) y "levels[i].identifier".               */
FW_API FwTilemap FW_CALL fw_tilemap_load_ldtk(const char *ldtk_path, const char *level);
FW_API void      FW_CALL fw_tilemap_free(FwTilemap map);

/* Tamanos */
FW_API int32_t FW_CALL fw_tilemap_width(FwTilemap map);       /* en pixeles */
FW_API int32_t FW_CALL fw_tilemap_height(FwTilemap map);
FW_API int32_t FW_CALL fw_tilemap_cols(FwTilemap map);        /* en tiles   */
FW_API int32_t FW_CALL fw_tilemap_rows(FwTilemap map);
FW_API int32_t FW_CALL fw_tilemap_tile_width(FwTilemap map);
FW_API int32_t FW_CALL fw_tilemap_tile_height(FwTilemap map);

/* Dibujo (solo lo visible): todas las capas visibles, o una */
FW_API void FW_CALL fw_tilemap_draw(FwTilemap map);
FW_API void FW_CALL fw_tilemap_draw_layer(FwTilemap map, int32_t layer);         /* iso: como piso */
FW_API void FW_CALL fw_tilemap_draw_layer_sorted(FwTilemap map, int32_t layer);  /* iso: ordenada con fw_iso */
FW_API FwBool FW_CALL fw_tilemap_is_isometric(FwTilemap map);

/* Capas de tiles: indice 0 = la de mas abajo en Tiled */
FW_API int32_t     FW_CALL fw_tilemap_layer_count(FwTilemap map);
FW_API int32_t     FW_CALL fw_tilemap_layer_find(FwTilemap map, const char *name);   /* -1 si no esta */
FW_API const char *FW_CALL fw_tilemap_layer_name(FwTilemap map, int32_t layer);
FW_API void        FW_CALL fw_tilemap_layer_set_visible(FwTilemap map, int32_t layer, FwBool visible);

/* Tiles */
FW_API int32_t FW_CALL fw_tilemap_get(FwTilemap map, int32_t layer, int32_t col, int32_t row);
FW_API void    FW_CALL fw_tilemap_set(FwTilemap map, int32_t layer, int32_t col, int32_t row, int32_t gid);
FW_API int32_t FW_CALL fw_tilemap_get_at(FwTilemap map, int32_t layer, float world_x, float world_y);
/* Capa -> mapa de casillas para buscar caminos: '#' donde hay tile, '.' donde no.
 *   FwGrid g = fw_tilemap_layer_to_grid(m, fw_tilemap_layer_find(m, "objetos"));
 *   fw_grid_find_path(g, c0, f0, c1, f1, ".", FW_TRUE);                         */
FW_API FwGrid  FW_CALL fw_tilemap_layer_to_grid(FwTilemap map, int32_t layer);

/* Objetos (de todas las capas de objetos, en orden) */
FW_API int32_t     FW_CALL fw_tilemap_object_count(FwTilemap map);
FW_API int32_t     FW_CALL fw_tilemap_object_find(FwTilemap map, const char *name);  /* -1 si no esta */
FW_API const char *FW_CALL fw_tilemap_object_name(FwTilemap map, int32_t index);
FW_API const char *FW_CALL fw_tilemap_object_type(FwTilemap map, int32_t index);    /* "type" o "class" */
FW_API float       FW_CALL fw_tilemap_object_x(FwTilemap map, int32_t index);
FW_API float       FW_CALL fw_tilemap_object_y(FwTilemap map, int32_t index);
FW_API float       FW_CALL fw_tilemap_object_w(FwTilemap map, int32_t index);
FW_API float       FW_CALL fw_tilemap_object_h(FwTilemap map, int32_t index);
/* Casilla donde esta el objeto (con decimales); sirve en mapas ortogonales e isometricos */
FW_API float       FW_CALL fw_tilemap_object_col(FwTilemap map, int32_t index);
FW_API float       FW_CALL fw_tilemap_object_row(FwTilemap map, int32_t index);

/* Propiedades propias de Tiled (texto; "" si no esta). Para numeros:
 * fw_parse_number(texto, por_defecto), que no depende del idioma del sistema. */
FW_API const char *FW_CALL fw_tilemap_property(FwTilemap map, const char *name);
FW_API const char *FW_CALL fw_tilemap_layer_property(FwTilemap map, int32_t layer, const char *name);
FW_API const char *FW_CALL fw_tilemap_object_property(FwTilemap map, int32_t index, const char *name);
FW_API const char *FW_CALL fw_tilemap_tile_property(FwTilemap map, int32_t gid, const char *name);

/* Tiles animados: el gid que se ve ahora (el mismo si no esta animado). */
FW_API int32_t FW_CALL fw_tilemap_tile_frame(FwTilemap map, int32_t gid);

/* Formas de tile para fw_physics. Por defecto la capa solida frena con
 * todo el tile y la de plataformas solo desde arriba; una forma cambia eso
 * para ese gid. En Tiled: propiedad "shape" (o "forma") del tile, con el
 * nombre entre parentesis:
 *   rampas (el piso va de una altura a otra, de izquierda a derecha):
 *     /  slope_up  (rampa_sube)        \  slope_down (rampa_baja)
 *     rampas suaves de dos tiles: slope_up_low + slope_up_high (rampa_sube_1/2)
 *                                 slope_down_high + slope_down_low (rampa_baja_1/2)
 *   ladder (escalera): no frena; se trepa con fw_body_set_climbing y la de
 *     mas arriba sirve de plataforma
 *   solid (solido), oneway (plataforma), empty (vacio: se dibuja, no choca) */
#define FW_TILE_NORMAL          0
#define FW_TILE_SOLID           1
#define FW_TILE_ONEWAY          2
#define FW_TILE_SLOPE_UP        3
#define FW_TILE_SLOPE_DOWN      4
#define FW_TILE_SLOPE_UP_LOW    5
#define FW_TILE_SLOPE_UP_HIGH   6
#define FW_TILE_SLOPE_DOWN_HIGH 7
#define FW_TILE_SLOPE_DOWN_LOW  8
#define FW_TILE_LADDER          9
#define FW_TILE_EMPTY           10
FW_API void    FW_CALL fw_tilemap_set_tile_shape(FwTilemap map, int32_t gid, int32_t shape);
FW_API int32_t FW_CALL fw_tilemap_tile_shape(FwTilemap map, int32_t gid);

FW_EXTERN_C_END
#endif /* FW_TILEMAP_H */
