/* fw_physics.c - Cuerpos AABB: integra el movimiento (gravedad, saltos) y
 * delega los choques en las fuentes de k_colliders (ver fw_body.h). */
#include "fw_body.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Abierto/cerrado: una fuente de choque nueva es una fila mas. */
static const FwCollider *const k_colliders[] = { &fw__tile_collider, &fw__slope_collider, &fw__body_collider };
#define NCOLLIDERS ((int)(sizeof k_colliders / sizeof k_colliders[0]))

static FwPool  g_pool;
static Body  **g_list;            /* cuerpos vivos de este frame */
static int32_t g_n, g_cap;

Body *const *fw__bodies(int32_t *count) { *count = g_n; return g_list; }
Body *fw__body_peek(FwBody h) { return h ? fw__pool_get(&g_pool, h) : NULL; }

Body *fw__body_get(FwBody h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Body *b = fw__pool_get(&g_pool, h);
    if (!b) fw__set_error("%s: cuerpo invalido (%u)", fn, (unsigned)h);
    return b;
}

static void collect(void *item, void *ud)
{
    (void)ud;
    if (g_n == g_cap) {
        int32_t cap = g_cap ? g_cap * 2 : 64;
        Body **p = realloc(g_list, (size_t)cap * sizeof *p);
        if (!p) return;
        g_list = p; g_cap = cap;
    }
    g_list[g_n++] = item;
}

static void move_x(Body *b, float dx)
{
    float nx = b->x + dx;
    for (int i = 0; i < NCOLLIDERS; i++)
        if (k_colliders[i]->clip_x && k_colliders[i]->clip_x(b, dx, &nx)) { b->vx = 0; b->wall = true; }
    b->x = nx;
}

static void move_y(Body *b, float dy)
{
    float ny = b->y + dy;
    for (int i = 0; i < NCOLLIDERS; i++)
        if (k_colliders[i]->clip_y) {
            FwBody before = b->ground;
            if (k_colliders[i]->clip_y(b, dy, &ny)) {
                b->vy = 0;
                if (dy > 0) b->floor = true; else b->ceiling = true;
                if (b->ground == before && dy > 0) b->ground = FW_NONE;   /* lo freno algo que no es un cuerpo */
            }
        }
    b->y = ny;
}

/* Viajar con lo que piso (plataformas moviles) */
static void carry(Body *b)
{
    const Body *g = fw__body_peek(b->ground);
    if (!g || (g->mx == 0 && g->my == 0)) return;
    if (g->mx != 0) { bool wall = b->wall; move_x(b, g->mx); b->wall = wall; }
    b->y += g->my;
}

static void step(Body *b, float dt)
{
    carry(b);
    for (int i = 0; i < NCOLLIDERS; i++) if (k_colliders[i]->depenetrate) k_colliders[i]->depenetrate(b);
    b->jumped = false;
    if (b->climbing && !fw__body_ladder(b, NULL)) b->climbing = false;    /* se fue de la escalera */
    if (b->want > 0) {                           /* salto pedido: en el piso, recien salido (coyote) o trepando */
        if (b->floor || b->air <= b->coyote || b->climbing) {
            b->vy = -b->want_speed;
            b->want = 0;
            b->jumped = true;
            b->climbing = false;
            b->on_slope = false;
            b->air = b->coyote + 1;              /* el coyote se usa una sola vez */
        } else {
            b->want -= dt;                       /* buffer: sigue pidiendo un rato */
        }
    }
    if (b->dash > 0) {                           /* dash: velocidad fija, sin gravedad */
        b->vx = b->dash_vx; b->vy = b->dash_vy;
        b->dash -= dt;
        if (b->dash < 0) b->dash = 0;
    } else if (!b->climbing) {
        b->vy += b->gravity * dt;
        if (b->max_fall > 0 && b->vy > b->max_fall) b->vy = b->max_fall;
    }
    if (b->drop > 0) b->drop -= dt;
    float dx = b->vx * dt, dy = b->vy * dt;
    bool was_floor = b->floor;
    b->floor = b->ceiling = b->wall = false;
    b->ground = FW_NONE;
    /* sub-pasos: el mas exigente de los colliders manda */
    float lim = 0;
    for (int i = 0; i < NCOLLIDERS; i++) {
        float s = k_colliders[i]->max_step ? k_colliders[i]->max_step(b) : 0;
        if (s > 0 && (lim == 0 || s < lim)) lim = s;
    }
    int n = lim > 0 ? (int)ceilf(fmaxf(fabsf(dx), fabsf(dy)) / lim) : 1;
    if (n < 1) n = 1;
    float sx = dx / (float)n, sy = dy / (float)n;
    for (int i = 0; i < n; i++) {
        if (sx != 0) { move_x(b, sx); if (b->wall) sx = 0; }
        if (sy != 0) { move_y(b, sy); if (b->floor || b->ceiling) sy = 0; }
        for (int k = 0; k < NCOLLIDERS; k++)
            if (k_colliders[k]->after_move) k_colliders[k]->after_move(b, was_floor || b->floor);
        if (b->on_slope && sy > 0) sy = 0;       /* apoyado en la rampa: no sigue cayendo */
    }
    if (b->wall && b->dash > 0 && b->dash_vx != 0) b->dash = 0;           /* el dash se corta contra la pared */
    if (b->floor) b->air = 0; else b->air += dt;
}

static void finish(Body *b)
{
    b->px = b->lx; b->py = b->ly;               /* donde estaba al final del paso anterior */
    b->mx = b->x - b->lx; b->my = b->y - b->ly;
    b->lx = b->x; b->ly = b->y;
}

static void simulate(float dt)
{
    if (dt <= 0) return;                         /* pausa: no cambia nada */
    g_n = 0;
    fw__pool_each(&g_pool, collect, NULL);
    /* 1) primero los solidos (plataformas, cajas): asi ya se sabe cuanto se movieron
     * 2) despues el resto, que viaja con lo que pisa */
    for (int pass = 0; pass < 2; pass++)
        for (int32_t i = 0; i < g_n; i++)
            if ((g_list[i]->solid_mode != FW_SOLID_NONE) == (pass == 0)) { step(g_list[i], dt); finish(g_list[i]); }
    fw__body_update_contacts();
}

/* Sin tiempo fijo: un paso por frame. Con tiempo fijo: en cada paso fijo. */
static void ph_begin_frame(void) { if (!fw__fixed_on()) simulate(fw_delta()); }
static void ph_fixed_step(float dt) { simulate(dt); }

static bool ph_init(void) { fw__pool_init(&g_pool); g_n = 0; return true; }
static void ph_shutdown(void) { fw__pool_clear(&g_pool, free); free(g_list); g_list = NULL; g_n = g_cap = 0; }

/* Depuracion: solidos celestes; el resto verde apoyado, amarillo en el aire, rojo contra pared */
static void dbg_body(void *item, void *ud)
{
    (void)ud;
    const Body *b = item;
    FwColor c = b->solid_mode ? 0x40C8FFFFu : b->wall ? 0xFF4040FFu : b->floor ? 0x40FF60FFu : 0xFFE040FFu;
    fw_draw_rect(b->x, b->y, b->w, b->h, c);
    if (b->solid_mode == FW_SOLID_TOP) fw_draw_line(b->x, b->y + 1, b->x + b->w, b->y + 1, c);
    float cx = b->x + b->w * 0.5f, cy = b->y + b->h * 0.5f;
    fw_draw_line(cx, cy, cx + b->vx * 0.1f, cy + b->vy * 0.1f, c);
    if (b->ncontacts) fw_fill_rect(b->x + 1, b->y + 1, 3, 3, 0xFF60FFFFu);   /* marca: toca algo */
}
static void ph_debug_draw(void) { fw__pool_each(&g_pool, dbg_body, NULL); }
static void count_b(void *item, void *ud) { int32_t *c = ud; const Body *b = item; c[0] += b->solid_mode != 0; c[1] += b->ncontacts; }
static void ph_debug_text(char *out, size_t size)
{
    int32_t c[2] = {0, 0};
    fw__pool_each(&g_pool, count_b, c);
    snprintf(out, size, "cuerpos: %u (%d solidos, %d contactos)", (unsigned)fw__pool_live_count(&g_pool), (int)c[0], (int)c[1]);
}

const FwSubsystem fw__physics_subsystem = {
    .name = "physics",
    .init = ph_init,
    .shutdown = ph_shutdown,
    .begin_frame = ph_begin_frame,
    .fixed_step = ph_fixed_step,
    .debug_draw = ph_debug_draw,
    .debug_text = ph_debug_text,
};

FW_API FwBody FW_CALL fw_body_create(float x, float y, float w, float h)
{
    FW_CHECK_INIT(FW_NONE);
    if (w <= 0 || h <= 0) { fw__set_error("fw_body_create: tamano invalido"); return FW_NONE; }
    Body *b = calloc(1, sizeof *b);
    if (!b) { fw__set_error("fw_body_create: sin memoria"); return FW_NONE; }
    b->x = b->lx = b->px = x; b->y = b->ly = b->py = y; b->w = w; b->h = h; b->solid = b->oneway = b->ladders = -1;
    b->layer = 1; b->mask = 0xFFFFFFFFu;
    FwBody hd = fw__pool_add(&g_pool, b);
    if (!hd) { free(b); fw__set_error("fw_body_create: sin memoria"); }
    b->self = hd;
    return hd;
}

FW_API void FW_CALL fw_body_free(FwBody h) { FW_CHECK_INIT_VOID(); free(fw__pool_remove(&g_pool, h)); }

FW_API void  FW_CALL fw_body_set_position(FwBody h, float x, float y) { Body *b = fw__body_get(h, "fw_body_set_position"); if (b) { b->x = x; b->y = y; } }
FW_API float FW_CALL fw_body_x(FwBody h)  { Body *b = fw__body_get(h, "fw_body_x");  return b ? b->x : 0; }
FW_API float FW_CALL fw_body_y(FwBody h)  { Body *b = fw__body_get(h, "fw_body_y");  return b ? b->y : 0; }
FW_API float FW_CALL fw_body_render_x(FwBody h) { Body *b = fw__body_get(h, "fw_body_render_x"); return b ? b->px + (b->x - b->px) * fw_fixed_alpha() : 0; }
FW_API float FW_CALL fw_body_render_y(FwBody h) { Body *b = fw__body_get(h, "fw_body_render_y"); return b ? b->py + (b->y - b->py) * fw_fixed_alpha() : 0; }
FW_API float FW_CALL fw_body_w(FwBody h)  { Body *b = fw__body_get(h, "fw_body_w");  return b ? b->w : 0; }
FW_API float FW_CALL fw_body_h(FwBody h)  { Body *b = fw__body_get(h, "fw_body_h");  return b ? b->h : 0; }
FW_API float FW_CALL fw_body_vx(FwBody h) { Body *b = fw__body_get(h, "fw_body_vx"); return b ? b->vx : 0; }
FW_API float FW_CALL fw_body_vy(FwBody h) { Body *b = fw__body_get(h, "fw_body_vy"); return b ? b->vy : 0; }

FW_API void FW_CALL fw_body_set_velocity(FwBody h, float vx, float vy) { Body *b = fw__body_get(h, "fw_body_set_velocity"); if (b) { b->vx = vx; b->vy = vy; } }
FW_API void FW_CALL fw_body_set_velocity_x(FwBody h, float vx) { Body *b = fw__body_get(h, "fw_body_set_velocity_x"); if (b) b->vx = vx; }
FW_API void FW_CALL fw_body_set_velocity_y(FwBody h, float vy) { Body *b = fw__body_get(h, "fw_body_set_velocity_y"); if (b) { b->vy = vy; if (vy < 0) { b->floor = false; b->ground = FW_NONE; } } }

FW_API void FW_CALL fw_body_set_gravity(FwBody h, float g, float max_fall)
{
    Body *b = fw__body_get(h, "fw_body_set_gravity");
    if (b) { b->gravity = g; b->max_fall = max_fall; }
}

FW_API void FW_CALL fw_body_set_tilemap(FwBody h, FwTilemap map, int32_t solid_layer, int32_t oneway_layer)
{
    Body *b = fw__body_get(h, "fw_body_set_tilemap");
    if (b) { b->map = map; b->solid = solid_layer; b->oneway = oneway_layer; }
}

FW_API void FW_CALL fw_body_drop_through(FwBody h)
{
    Body *b = fw__body_get(h, "fw_body_drop_through");
    if (b) { b->drop = 0.25f; b->floor = false; b->ground = FW_NONE; }
}

FW_API void FW_CALL fw_body_set_jump_assist(FwBody h, float coyote_seconds, float buffer_seconds)
{
    Body *b = fw__body_get(h, "fw_body_set_jump_assist");
    if (b) { b->coyote = coyote_seconds > 0 ? coyote_seconds : 0; b->buffer = buffer_seconds > 0 ? buffer_seconds : 0; }
}

FW_API void FW_CALL fw_body_jump(FwBody h, float speed)
{
    Body *b = fw__body_get(h, "fw_body_jump");
    if (!b) return;
    b->want = b->buffer > 0 ? b->buffer : 0.0001f;   /* sin buffer: vale solo para el proximo paso */
    b->want_speed = speed;
}

FW_API void FW_CALL fw_body_cut_jump(FwBody h, float factor)
{
    Body *b = fw__body_get(h, "fw_body_cut_jump");
    if (!b) return;
    b->want = 0;
    if (b->vy < 0) b->vy *= factor < 0 ? 0 : factor > 1 ? 1 : factor;
}

FW_API FwBool FW_CALL fw_body_jumped(FwBody h) { Body *b = fw__body_get(h, "fw_body_jumped"); return b && b->jumped; }

FW_API FwBool FW_CALL fw_body_on_floor(FwBody h)   { Body *b = fw__body_get(h, "fw_body_on_floor");   return b && b->floor; }
FW_API FwBool FW_CALL fw_body_on_ceiling(FwBody h) { Body *b = fw__body_get(h, "fw_body_on_ceiling"); return b && b->ceiling; }
FW_API FwBool FW_CALL fw_body_on_wall(FwBody h)    { Body *b = fw__body_get(h, "fw_body_on_wall");    return b && b->wall; }

FW_API FwBool FW_CALL fw_body_overlaps(FwBody ha, FwBody hb)
{
    Body *a = fw__body_get(ha, "fw_body_overlaps"), *b = fw__body_get(hb, "fw_body_overlaps");
    return a && b && a->x < b->x + b->w && b->x < a->x + a->w && a->y < b->y + b->h && b->y < a->y + a->h;
}

FW_API void FW_CALL fw_body_set_ladder_layer(FwBody h, int32_t layer)
{
    Body *b = fw__body_get(h, "fw_body_set_ladder_layer");
    if (b) b->ladders = layer;
}

FW_API FwBool FW_CALL fw_body_on_ladder(FwBody h)
{
    Body *b = fw__body_get(h, "fw_body_on_ladder");
    return b && fw__body_ladder(b, NULL);
}

FW_API float FW_CALL fw_body_ladder_x(FwBody h)
{
    Body *b = fw__body_get(h, "fw_body_ladder_x");
    if (!b) return 0;
    float x = b->x + b->w * 0.5f;
    fw__body_ladder(b, &x);
    return x;
}

FW_API void FW_CALL fw_body_set_climbing(FwBody h, FwBool on)
{
    Body *b = fw__body_get(h, "fw_body_set_climbing");
    if (!b) return;
    if (on && !b->climbing && fw__body_ladder(b, NULL)) { b->climbing = true; b->vy = 0; b->on_slope = false; b->want = 0; }
    else if (!on) b->climbing = false;
}

FW_API FwBool FW_CALL fw_body_is_climbing(FwBody h) { Body *b = fw__body_get(h, "fw_body_is_climbing"); return b && b->climbing; }
FW_API FwBool FW_CALL fw_body_on_slope(FwBody h)    { Body *b = fw__body_get(h, "fw_body_on_slope");    return b && b->on_slope; }

FW_API void FW_CALL fw_body_dash(FwBody h, float vx, float vy, float seconds)
{
    Body *b = fw__body_get(h, "fw_body_dash");
    if (!b || seconds <= 0) return;
    b->dash = seconds; b->dash_vx = vx; b->dash_vy = vy;
    b->vx = vx; b->vy = vy;
    b->climbing = false;
    if (vy < 0) { b->floor = false; b->on_slope = false; b->ground = FW_NONE; }
}

FW_API FwBool FW_CALL fw_body_is_dashing(FwBody h) { Body *b = fw__body_get(h, "fw_body_is_dashing"); return b && b->dash > 0; }
