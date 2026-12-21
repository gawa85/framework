/* fw_tile_shape.h - INTERNO. Formas de tile para la fisica.
 * Abierto/cerrado: una forma nueva es una fila en k_shapes (fw_tile_shape.c);
 * los colliders preguntan por el TIPO (bloque, plataforma, rampa...) y la
 * altura del piso, no por cada forma. */
#ifndef FW_TILE_SHAPE_H
#define FW_TILE_SHAPE_H
#include "fw_internal.h"

#define FW_SHAPE_KIND_NONE   0   /* no choca (vacio)                       */
#define FW_SHAPE_KIND_BLOCK  1   /* frena por todos lados                   */
#define FW_SHAPE_KIND_ONEWAY 2   /* solo se apoya desde arriba              */
#define FW_SHAPE_KIND_SLOPE  3   /* piso inclinado (de hl a hr)             */
#define FW_SHAPE_KIND_LADDER 4   /* se trepa; la de arriba es plataforma    */

typedef struct FwTileShapeDef {
    const char *name, *alias;    /* como se escribe en Tiled (ingles / castellano) */
    int32_t     kind;
    float       hl, hr;          /* rampas: altura del piso a izquierda y derecha (0..1 del tile) */
} FwTileShapeDef;

const FwTileShapeDef *fw__tile_shape(int32_t shape);          /* NULL si no existe */
int32_t               fw__tile_shape_parse(const char *name); /* -1 si no la conoce */
int32_t               fw__tile_shape_count(void);

/* Del mapa (fw_tilemap.c): forma efectiva del tile en (col,row) de la capa.
 * Tile vacio = -1; tile sin forma asignada = default_shape. */
int32_t fw__tilemap_shape_at(FwTilemap map, int32_t layer, int32_t col, int32_t row, int32_t default_shape);

#endif
