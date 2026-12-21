/* fw_collide_slopes.c - Fuente de choque: rampas de un mapa de Tiled.
 * El piso inclinado se mide en el CENTRO de los pies (como la mayoria de los
 * juegos de plataformas): al subir, el cuerpo se apoya en la rampa; al bajar
 * caminando, se "pega" a ella en vez de salir volando a saltitos. */
#include "fw_body.h"
#include <math.h>

#define EPS FW_BODY_EPS

/* Altura del piso (y del mundo) de la rampa 'shape' en la celda (c,r) para x */
static float ground_y(int32_t shape, int32_t c, int32_t r, float x, int32_t tw, int32_t th)
{
    const FwTileShapeDef *d = fw__tile_shape(shape);
    float f = (x - (float)(c * tw)) / (float)tw;
    f = f < 0 ? 0 : f > 1 ? 1 : f;
    float h = d->hl + (d->hr - d->hl) * f;
    return (float)((r + 1) * th) - h * (float)th;
}

static void after_move(Body *b, bool was_floor)
{
    int32_t tw, th;
    if (!fw__body_tile_dims(b, &tw, &th)) return;
    if (b->vy < 0 || b->climbing) { b->on_slope = false; return; }      /* saltando o trepando */
    float fx = b->x + b->w * 0.5f, bottom = b->y + b->h;
    int32_t c = (int32_t)floorf(fx / (float)tw), rb = (int32_t)floorf((bottom - EPS) / (float)th);
    int32_t shape = -1;
    float g = 0;
    bool found = false, slope = false;
    int32_t k = fw__body_tile_kinds(b, c, rb, &shape);
    if (k & FW_TK_SLOPE) { g = ground_y(shape, c, rb, fx, tw, th); found = slope = true; }
    else if ((k & FW_TK_BLOCK) && b->on_slope && (float)(rb * th) >= bottom - (float)th * 0.5f) { g = (float)(rb * th); found = true; }
    if (!found && (fw__body_tile_kinds(b, c, rb + 1, &shape) & FW_TK_SLOPE)) {
        g = ground_y(shape, c, rb + 1, fx, tw, th);
        found = slope = true;
    }
    /* saliendo de la rampa: apoyarse en el bloque de abajo sin un cuadro en el aire */
    for (int32_t r = rb; !found && b->on_slope && r <= rb + 1; r++)
        if ((fw__body_tile_kinds(b, c, r, NULL) & FW_TK_BLOCK) && (float)(r * th) >= bottom - (float)th * 0.5f) {
            g = (float)(r * th);
            found = true;
        }
    if (!found) { b->on_slope = false; return; }
    float snap = (was_floor || b->on_slope) ? (float)tw * 0.75f : 0;       /* bajando: seguir pegado */
    if (bottom <= g - EPS && g - bottom > snap) { b->on_slope = false; return; }   /* en el aire, arriba */
    b->y = g - b->h;
    if (b->vy > 0) b->vy = 0;
    b->floor = true;
    b->ground = FW_NONE;
    b->on_slope = slope;                       /* en el bloque de arriba de la rampa ya no */
}

const FwCollider fw__slope_collider = {
    .name = "rampas",
    .after_move = after_move,
};
