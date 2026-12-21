/* fw_collide_tiles.c - Fuente de choque: capas de un mapa de Tiled.
 * Capa solida frena por todos lados; capa one-way solo desde arriba. */
#include "fw_body.h"
#include <math.h>

bool     fw__tilemap_dims(FwTilemap h, int32_t *cols, int32_t *rows, int32_t *tw, int32_t *th);
uint32_t fw__tilemap_gid(FwTilemap h, int32_t layer, int32_t col, int32_t row);

#define EPS FW_BODY_EPS

static bool dims(const Body *b, int32_t *tw, int32_t *th)
{
    int32_t c, r;
    return b->map && fw__tilemap_dims(b->map, &c, &r, tw, th);
}

static bool tile(const Body *b, int32_t layer, int32_t c, int32_t r)
{
    return layer >= 0 && fw__tilemap_gid(b->map, layer, c, r) != 0;
}

static bool clip_x(Body *b, float dx, float *nx)
{
    int32_t tw, th;
    if (!dims(b, &tw, &th) || dx == 0) return false;
    int32_t r0 = (int32_t)floorf(b->y / (float)th), r1 = (int32_t)floorf((b->y + b->h - EPS) / (float)th);
    int32_t c = dx > 0 ? (int32_t)floorf((*nx + b->w - EPS) / (float)tw) : (int32_t)floorf(*nx / (float)tw);
    for (int32_t r = r0; r <= r1; r++)
        if (tile(b, b->solid, c, r)) {
            *nx = dx > 0 ? (float)(c * tw) - b->w : (float)((c + 1) * tw);
            return true;
        }
    return false;
}

static bool clip_y(Body *b, float dy, float *ny)
{
    int32_t tw, th;
    if (!dims(b, &tw, &th) || dy == 0) return false;
    int32_t c0 = (int32_t)floorf(b->x / (float)tw), c1 = (int32_t)floorf((b->x + b->w - EPS) / (float)tw);
    if (dy > 0) {
        int32_t r = (int32_t)floorf((*ny + b->h - EPS) / (float)th);
        float top = (float)(r * th);
        bool was_above = b->y + b->h <= top + EPS;     /* one-way: solo si venia de arriba */
        for (int32_t c = c0; c <= c1; c++)
            if (tile(b, b->solid, c, r) || (was_above && b->drop <= 0 && tile(b, b->oneway, c, r))) {
                *ny = top - b->h;
                return true;
            }
    } else {
        int32_t r = (int32_t)floorf(*ny / (float)th);
        for (int32_t c = c0; c <= c1; c++)
            if (tile(b, b->solid, c, r)) { *ny = (float)((r + 1) * th); return true; }
    }
    return false;
}

/* media celda: la deteccion mira la celda de destino, asi no se saltea ninguna */
static float max_step(const Body *b)
{
    int32_t tw, th;
    return dims(b, &tw, &th) ? 0.5f * (float)(tw < th ? tw : th) : 0.0f;
}

const FwCollider fw__tile_collider = {
    .name = "tiles",
    .clip_x = clip_x,
    .clip_y = clip_y,
    .max_step = max_step,
};
