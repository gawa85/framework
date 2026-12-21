/* fw_collide_tiles.c - Fuente de choque: capas de un mapa de Tiled.
 * Cada tile tiene una FORMA (fw_tile_shape): la capa solida frena con todo
 * el tile, la de plataformas solo desde arriba, salvo que el tile tenga otra
 * forma asignada. Las rampas las resuelve fw_collide_slopes.c. */
#include "fw_body.h"
#include <math.h>

bool fw__tilemap_dims(FwTilemap h, int32_t *cols, int32_t *rows, int32_t *tw, int32_t *th);

#define EPS FW_BODY_EPS

bool fw__body_tile_dims(const Body *b, int32_t *tw, int32_t *th)
{
    int32_t c, r;
    return b->map && fw__tilemap_dims(b->map, &c, &r, tw, th);
}

static int32_t kind_of(const Body *b, int32_t layer, int32_t c, int32_t r, int32_t def, int32_t *slope)
{
    if (layer < 0) return 0;
    int32_t s = fw__tilemap_shape_at(b->map, layer, c, r, def);
    const FwTileShapeDef *d = s < 0 ? NULL : fw__tile_shape(s);
    if (!d) return 0;
    if (d->kind == FW_SHAPE_KIND_SLOPE && slope) *slope = s;
    return 1 << d->kind;
}

int32_t fw__body_tile_kinds(const Body *b, int32_t c, int32_t r, int32_t *slope)
{
    return kind_of(b, b->solid, c, r, FW_TILE_SOLID, slope)
         | kind_of(b, b->oneway, c, r, FW_TILE_ONEWAY, slope)
         | kind_of(b, b->ladders, c, r, FW_TILE_LADDER, slope);
}

bool fw__body_ladder(const Body *b, float *center_x)
{
    int32_t tw, th;
    if (!fw__body_tile_dims(b, &tw, &th)) return false;
    float fx = b->x + b->w * 0.5f, bottom = b->y + b->h;
    int32_t c = (int32_t)floorf(fx / (float)tw);
    int32_t rows[3] = { (int32_t)floorf((bottom - EPS) / (float)th), (int32_t)floorf((bottom + EPS) / (float)th),
                        (int32_t)floorf((b->y + b->h * 0.5f) / (float)th) };
    for (int i = 0; i < 3; i++)
        if (fw__body_tile_kinds(b, c, rows[i], NULL) & FW_TK_LADDER) {
            if (center_x) *center_x = ((float)c + 0.5f) * (float)tw;
            return true;
        }
    return false;
}

/* Sobre una rampa, los bloques de la fila de los pies que estan a menos de
 * medio tile los maneja el collider de rampas (asi se sale de la rampa arriba). */
static bool blocks(const Body *b, int32_t c, int32_t r, int32_t th)
{
    if (!(fw__body_tile_kinds(b, c, r, NULL) & FW_TK_BLOCK)) return false;
    if (b->on_slope) {
        float bottom = b->y + b->h;
        if (r == (int32_t)floorf((bottom - EPS) / (float)th) && (float)(r * th) >= bottom - (float)th * 0.5f) return false;
    }
    return true;
}

/* Plataforma: tile one-way, o el escalon de arriba de una escalera (si no trepa) */
static bool platform(const Body *b, int32_t c, int32_t r)
{
    int32_t k = fw__body_tile_kinds(b, c, r, NULL);
    if (k & FW_TK_ONEWAY) return true;
    return (k & FW_TK_LADDER) && !b->climbing && !(fw__body_tile_kinds(b, c, r - 1, NULL) & FW_TK_LADDER);
}

static bool clip_x(Body *b, float dx, float *nx)
{
    int32_t tw, th;
    if (!fw__body_tile_dims(b, &tw, &th) || dx == 0) return false;
    int32_t r0 = (int32_t)floorf(b->y / (float)th), r1 = (int32_t)floorf((b->y + b->h - EPS) / (float)th);
    int32_t c = dx > 0 ? (int32_t)floorf((*nx + b->w - EPS) / (float)tw) : (int32_t)floorf(*nx / (float)tw);
    for (int32_t r = r0; r <= r1; r++)
        if (blocks(b, c, r, th)) {
            *nx = dx > 0 ? (float)(c * tw) - b->w : (float)((c + 1) * tw);
            return true;
        }
    return false;
}

static bool clip_y(Body *b, float dy, float *ny)
{
    int32_t tw, th;
    if (!fw__body_tile_dims(b, &tw, &th) || dy == 0) return false;
    int32_t c0 = (int32_t)floorf(b->x / (float)tw), c1 = (int32_t)floorf((b->x + b->w - EPS) / (float)tw);
    if (dy > 0) {
        int32_t r = (int32_t)floorf((*ny + b->h - EPS) / (float)th);
        float top = (float)(r * th);
        bool was_above = b->y + b->h <= top + EPS;     /* one-way: solo si venia de arriba */
        for (int32_t c = c0; c <= c1; c++)
            if (blocks(b, c, r, th) || (was_above && b->drop <= 0 && platform(b, c, r))) {
                *ny = top - b->h;
                return true;
            }
    } else {
        int32_t r = (int32_t)floorf(*ny / (float)th);
        for (int32_t c = c0; c <= c1; c++)
            if (blocks(b, c, r, th)) { *ny = (float)((r + 1) * th); return true; }
    }
    return false;
}

/* media celda: la deteccion mira la celda de destino, asi no se saltea ninguna */
static float max_step(const Body *b)
{
    int32_t tw, th;
    return fw__body_tile_dims(b, &tw, &th) ? 0.5f * (float)(tw < th ? tw : th) : 0.0f;
}

const FwCollider fw__tile_collider = {
    .name = "tiles",
    .clip_x = clip_x,
    .clip_y = clip_y,
    .max_step = max_step,
};
