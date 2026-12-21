/* fw_tile_shape.c - Tabla de formas de tile (ver fw_tile_shape.h). */
#include "fw_tile_shape.h"
#include <string.h>

static const FwTileShapeDef k_shapes[] = {
    [FW_TILE_NORMAL]          = { "normal",          "normal",         FW_SHAPE_KIND_BLOCK,  0, 0 },
    [FW_TILE_SOLID]           = { "solid",           "solido",         FW_SHAPE_KIND_BLOCK,  0, 0 },
    [FW_TILE_ONEWAY]          = { "oneway",          "plataforma",     FW_SHAPE_KIND_ONEWAY, 0, 0 },
    [FW_TILE_SLOPE_UP]        = { "slope_up",        "rampa_sube",     FW_SHAPE_KIND_SLOPE,  0.0f, 1.0f },
    [FW_TILE_SLOPE_DOWN]      = { "slope_down",      "rampa_baja",     FW_SHAPE_KIND_SLOPE,  1.0f, 0.0f },
    [FW_TILE_SLOPE_UP_LOW]    = { "slope_up_low",    "rampa_sube_1",   FW_SHAPE_KIND_SLOPE,  0.0f, 0.5f },
    [FW_TILE_SLOPE_UP_HIGH]   = { "slope_up_high",   "rampa_sube_2",   FW_SHAPE_KIND_SLOPE,  0.5f, 1.0f },
    [FW_TILE_SLOPE_DOWN_HIGH] = { "slope_down_high", "rampa_baja_1",   FW_SHAPE_KIND_SLOPE,  1.0f, 0.5f },
    [FW_TILE_SLOPE_DOWN_LOW]  = { "slope_down_low",  "rampa_baja_2",   FW_SHAPE_KIND_SLOPE,  0.5f, 0.0f },
    [FW_TILE_LADDER]          = { "ladder",          "escalera",       FW_SHAPE_KIND_LADDER, 0, 0 },
    [FW_TILE_EMPTY]           = { "empty",           "vacio",          FW_SHAPE_KIND_NONE,   0, 0 },
};
#define NSHAPES ((int32_t)(sizeof k_shapes / sizeof k_shapes[0]))

const FwTileShapeDef *fw__tile_shape(int32_t s) { return s >= 0 && s < NSHAPES ? &k_shapes[s] : NULL; }
int32_t fw__tile_shape_count(void) { return NSHAPES; }

int32_t fw__tile_shape_parse(const char *name)
{
    if (!name) return -1;
    for (int32_t i = 0; i < NSHAPES; i++)
        if (!strcmp(name, k_shapes[i].name) || !strcmp(name, k_shapes[i].alias)) return i;
    return -1;
}
