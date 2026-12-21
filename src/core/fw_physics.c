/* fw_physics.c - Cuerpos AABB con gravedad y choque contra capas de un tilemap. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

bool     fw__tilemap_dims(FwTilemap h, int32_t *cols, int32_t *rows, int32_t *tw, int32_t *th);
uint32_t fw__tilemap_gid(FwTilemap h, int32_t layer, int32_t col, int32_t row);

#define EPS 0.001f

typedef struct Body {
    float     x, y, w, h, vx, vy, gravity, max_fall;
    FwTilemap map;
    int32_t   solid, oneway;
    bool      floor, ceiling, wall;
    float     drop;                      /* segundos atravesando plataformas */
    /* Ayudas de salto: regla de MOVIMIENTO, por eso vive aca y no en la entrada */
    float     coyote, buffer;            /* configuracion (segundos)            */
    float     air, want, want_speed;     /* tiempo en el aire, salto pedido     */
    bool      jumped;
} Body;

static FwPool g_pool;

typedef struct { int32_t cols, rows, tw, th; } Dims;

static bool solid_at(const Body *b, int32_t layer, int32_t c, int32_t r)
{
    return layer >= 0 && fw__tilemap_gid(b->map, layer, c, r) != 0;
}

/* Mueve en X hasta 'dx', frenando contra la capa solida. */
static void move_x(Body *b, const Dims *d, float dx)
{
    float nx = b->x + dx;
    int32_t r0 = (int32_t)floorf(b->y / (float)d->th), r1 = (int32_t)floorf((b->y + b->h - EPS) / (float)d->th);
    if (dx > 0) {
        int32_t c = (int32_t)floorf((nx + b->w - EPS) / (float)d->tw);
        for (int32_t r = r0; r <= r1; r++)
            if (solid_at(b, b->solid, c, r)) { nx = (float)(c * d->tw) - b->w; b->vx = 0; b->wall = true; break; }
    } else if (dx < 0) {
        int32_t c = (int32_t)floorf(nx / (float)d->tw);
        for (int32_t r = r0; r <= r1; r++)
            if (solid_at(b, b->solid, c, r)) { nx = (float)((c + 1) * d->tw); b->vx = 0; b->wall = true; break; }
    }
    b->x = nx;
}

static void move_y(Body *b, const Dims *d, float dy)
{
    float ny = b->y + dy;
    int32_t c0 = (int32_t)floorf(b->x / (float)d->tw), c1 = (int32_t)floorf((b->x + b->w - EPS) / (float)d->tw);
    if (dy > 0) {
        int32_t r = (int32_t)floorf((ny + b->h - EPS) / (float)d->th);
        float top = (float)(r * d->th);
        bool was_above = b->y + b->h <= top + EPS;    /* one-way: solo si venia de arriba */
        for (int32_t c = c0; c <= c1; c++)
            if (solid_at(b, b->solid, c, r) || (was_above && b->drop <= 0 && solid_at(b, b->oneway, c, r))) {
                ny = top - b->h; b->vy = 0; b->floor = true; break;
            }
    } else if (dy < 0) {
        int32_t r = (int32_t)floorf(ny / (float)d->th);
        for (int32_t c = c0; c <= c1; c++)
            if (solid_at(b, b->solid, c, r)) { ny = (float)((r + 1) * d->th); b->vy = 0; b->ceiling = true; break; }
    }
    b->y = ny;
}

static void step(void *item, void *ud)
{
    (void)ud;
    Body *b = item;
    float dt = fw_delta();
    if (dt <= 0) return;                         /* pausa: no cambia nada */
    b->jumped = false;
    if (b->want > 0) {                           /* salto pedido: en el piso o recien salido (coyote) */
        if (b->floor || b->air <= b->coyote) {
            b->vy = -b->want_speed;
            b->want = 0;
            b->jumped = true;
            b->air = b->coyote + 1;              /* el coyote se usa una sola vez */
        } else {
            b->want -= dt;                       /* buffer: sigue pidiendo un rato */
        }
    }
    b->vy += b->gravity * dt;
    if (b->max_fall > 0 && b->vy > b->max_fall) b->vy = b->max_fall;
    if (b->drop > 0) b->drop -= dt;
    float dx = b->vx * dt, dy = b->vy * dt;
    b->floor = b->ceiling = b->wall = false;
    Dims d;
    if (!b->map || !fw__tilemap_dims(b->map, &d.cols, &d.rows, &d.tw, &d.th)) { b->x += dx; b->y += dy; return; }
    /* pasos chicos (media celda) para no atravesar nada aunque vaya rapido */
    float lim = 0.5f * (float)(d.tw < d.th ? d.tw : d.th);
    int n = (int)ceilf(fmaxf(fabsf(dx), fabsf(dy)) / lim);
    if (n < 1) n = 1;
    float sx = dx / (float)n, sy = dy / (float)n;
    for (int i = 0; i < n; i++) {
        if (sx != 0) { move_x(b, &d, sx); if (b->wall) sx = 0; }
        if (sy != 0) { move_y(b, &d, sy); if (b->floor || b->ceiling) sy = 0; }
    }
    if (b->floor) b->air = 0; else b->air += dt;
}

static bool ph_init(void) { fw__pool_init(&g_pool); return true; }

/* Depuracion: caja de cada cuerpo (verde apoyado, amarillo en el aire, rojo contra pared) */
static void dbg_body(void *item, void *ud)
{
    (void)ud;
    const Body *b = item;
    FwColor c = b->wall ? 0xFF4040FFu : b->floor ? 0x40FF60FFu : 0xFFE040FFu;
    fw_draw_rect(b->x, b->y, b->w, b->h, c);
    fw_draw_line(b->x + b->w * 0.5f, b->y + b->h * 0.5f, b->x + b->w * 0.5f + b->vx * 0.1f, b->y + b->h * 0.5f + b->vy * 0.1f, c);
}
static void ph_debug_draw(void) { fw__pool_each(&g_pool, dbg_body, NULL); }
static void ph_debug_text(char *out, size_t size) { snprintf(out, size, "cuerpos: %u", (unsigned)fw__pool_live_count(&g_pool)); }
static void ph_shutdown(void) { fw__pool_clear(&g_pool, free); }
static void ph_begin_frame(void) { fw__pool_each(&g_pool, step, NULL); }

const FwSubsystem fw__physics_subsystem = {
    .name = "physics",
    .init = ph_init,
    .shutdown = ph_shutdown,
    .begin_frame = ph_begin_frame,
    .debug_draw = ph_debug_draw,
    .debug_text = ph_debug_text,
};

static Body *get(FwBody h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Body *b = fw__pool_get(&g_pool, h);
    if (!b) fw__set_error("%s: cuerpo invalido (%u)", fn, (unsigned)h);
    return b;
}

FW_API FwBody FW_CALL fw_body_create(float x, float y, float w, float h)
{
    FW_CHECK_INIT(FW_NONE);
    if (w <= 0 || h <= 0) { fw__set_error("fw_body_create: tamano invalido"); return FW_NONE; }
    Body *b = calloc(1, sizeof *b);
    if (!b) { fw__set_error("fw_body_create: sin memoria"); return FW_NONE; }
    b->x = x; b->y = y; b->w = w; b->h = h; b->solid = b->oneway = -1;
    FwBody hd = fw__pool_add(&g_pool, b);
    if (!hd) { free(b); fw__set_error("fw_body_create: sin memoria"); }
    return hd;
}

FW_API void FW_CALL fw_body_free(FwBody h) { FW_CHECK_INIT_VOID(); free(fw__pool_remove(&g_pool, h)); }

FW_API void  FW_CALL fw_body_set_position(FwBody h, float x, float y) { Body *b = get(h, "fw_body_set_position"); if (b) { b->x = x; b->y = y; } }
FW_API float FW_CALL fw_body_x(FwBody h)  { Body *b = get(h, "fw_body_x");  return b ? b->x : 0; }
FW_API float FW_CALL fw_body_y(FwBody h)  { Body *b = get(h, "fw_body_y");  return b ? b->y : 0; }
FW_API float FW_CALL fw_body_w(FwBody h)  { Body *b = get(h, "fw_body_w");  return b ? b->w : 0; }
FW_API float FW_CALL fw_body_h(FwBody h)  { Body *b = get(h, "fw_body_h");  return b ? b->h : 0; }
FW_API float FW_CALL fw_body_vx(FwBody h) { Body *b = get(h, "fw_body_vx"); return b ? b->vx : 0; }
FW_API float FW_CALL fw_body_vy(FwBody h) { Body *b = get(h, "fw_body_vy"); return b ? b->vy : 0; }

FW_API void FW_CALL fw_body_set_velocity(FwBody h, float vx, float vy) { Body *b = get(h, "fw_body_set_velocity"); if (b) { b->vx = vx; b->vy = vy; } }
FW_API void FW_CALL fw_body_set_velocity_x(FwBody h, float vx) { Body *b = get(h, "fw_body_set_velocity_x"); if (b) b->vx = vx; }
FW_API void FW_CALL fw_body_set_velocity_y(FwBody h, float vy) { Body *b = get(h, "fw_body_set_velocity_y"); if (b) { b->vy = vy; if (vy < 0) b->floor = false; } }

FW_API void FW_CALL fw_body_set_gravity(FwBody h, float g, float max_fall)
{
    Body *b = get(h, "fw_body_set_gravity");
    if (b) { b->gravity = g; b->max_fall = max_fall; }
}

FW_API void FW_CALL fw_body_set_tilemap(FwBody h, FwTilemap map, int32_t solid_layer, int32_t oneway_layer)
{
    Body *b = get(h, "fw_body_set_tilemap");
    if (b) { b->map = map; b->solid = solid_layer; b->oneway = oneway_layer; }
}

FW_API void FW_CALL fw_body_drop_through(FwBody h)
{
    Body *b = get(h, "fw_body_drop_through");
    if (b) { b->drop = 0.25f; b->floor = false; }
}

FW_API void FW_CALL fw_body_set_jump_assist(FwBody h, float coyote_seconds, float buffer_seconds)
{
    Body *b = get(h, "fw_body_set_jump_assist");
    if (b) { b->coyote = coyote_seconds > 0 ? coyote_seconds : 0; b->buffer = buffer_seconds > 0 ? buffer_seconds : 0; }
}

FW_API void FW_CALL fw_body_jump(FwBody h, float speed)
{
    Body *b = get(h, "fw_body_jump");
    if (!b) return;
    b->want = b->buffer > 0 ? b->buffer : 0.0001f;   /* sin buffer: vale solo para el proximo paso */
    b->want_speed = speed;
}

FW_API void FW_CALL fw_body_cut_jump(FwBody h, float factor)
{
    Body *b = get(h, "fw_body_cut_jump");
    if (!b) return;
    b->want = 0;
    if (b->vy < 0) b->vy *= factor < 0 ? 0 : factor > 1 ? 1 : factor;
}

FW_API FwBool FW_CALL fw_body_jumped(FwBody h) { Body *b = get(h, "fw_body_jumped"); return b && b->jumped; }

FW_API FwBool FW_CALL fw_body_on_floor(FwBody h)   { Body *b = get(h, "fw_body_on_floor");   return b && b->floor; }
FW_API FwBool FW_CALL fw_body_on_ceiling(FwBody h) { Body *b = get(h, "fw_body_on_ceiling"); return b && b->ceiling; }
FW_API FwBool FW_CALL fw_body_on_wall(FwBody h)    { Body *b = get(h, "fw_body_on_wall");    return b && b->wall; }

FW_API FwBool FW_CALL fw_body_overlaps(FwBody ha, FwBody hb)
{
    Body *a = get(ha, "fw_body_overlaps"), *b = get(hb, "fw_body_overlaps");
    return a && b && a->x < b->x + b->w && b->x < a->x + a->w && a->y < b->y + b->h && b->y < a->y + a->h;
}
