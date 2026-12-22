/* fw_crowd.c - Agentes que esquivan, se deslizan por paredes y llegan en grupo.
 * Ver fw_crowd.h.
 *
 * Cada actualizacion, por agente:
 *  1. rumbo deseado: hacia el proximo punto del camino o del campo de flujo,
 *     frenando al acercarse al destino;
 *  2. esquivar: con las vecinas (grilla espacial) calcula en cuanto tiempo
 *     chocarian si siguen igual y se corre de costado antes; cuanto mas
 *     cerca el choque, mas fuerte;
 *  3. la velocidad gira hacia ese rumbo de a poco (aceleracion limitada);
 *  4. se mueve, se separa de las que quedaron encimadas (las quietas ceden
 *     mas que las que caminan) y sale de las paredes;
 *  5. llego: cerca del destino, o tocando a otra que ya llego al mismo.
 * SOLID: no sabe de entidades ni de dibujo; la entidad que se le asocia
 * solo recibe la posicion. */
#include "fw_internal.h"
#include "fw_handles.h"
#include "fw_grid_shape.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PATH       256
#define HORIZON        1.2f    /* segundos que mira hacia adelante para esquivar */
#define ACCEL          10.0f   /* que tan rapido cambia de rumbo (1/s) */
#define STUCK_SECONDS  2.0f    /* sin avanzar este tiempo: se detiene */

enum { GOAL_NONE, GOAL_POINT, GOAL_FLOW };

typedef struct Agent {
    FwAgent  handle;
    FwCrowd  crowd;
    float    x, y, vx, vy, radius, speed;
    float    nvx, nvy;               /* velocidad nueva (se aplica a todos juntos) */
    bool     anchored, arrived;
    int8_t   goal;
    float    gx, gy;                 /* destino final */
    FwFlow   flow;
    float   *path;                   /* puntos x,y del camino */
    int32_t  npath, ipath;
    FwEntity entity;
    float    best_dist, stuck;       /* para darse cuenta de que no avanza */
} Agent;

typedef struct {
    FwGrid    grid;
    uint32_t  grid_version;          /* para darse cuenta de que el mapa cambio */
    char      walkable[257];
    Agent   **agents;
    int32_t   n, cap;
    int32_t  *head, *next;           /* grilla espacial */
    int32_t   nbuckets, cap_next;
    float     bucket;
} Crowd;

static FwPool g_crowds, g_agents;

static void free_agent(void *p) { Agent *a = p; free(a->path); free(a); }
static void free_crowd(void *p)
{
    Crowd *c = p;
    free(c->agents);
    free(c->head);
    free(c->next);
    free(c);
}

static bool cr_init(void) { fw__pool_init(&g_crowds); fw__pool_init(&g_agents); return true; }
static void cr_shutdown(void) { fw__pool_clear(&g_agents, free_agent); fw__pool_clear(&g_crowds, free_crowd); }
static void cr_debug_text(char *out, size_t size)
{
    snprintf(out, size, "multitudes: %u  agentes: %u", (unsigned)fw__pool_live_count(&g_crowds),
             (unsigned)fw__pool_live_count(&g_agents));
}

const FwSubsystem fw__crowd_subsystem = {
    .name = "crowd",
    .init = cr_init,
    .shutdown = cr_shutdown,
    .debug_text = cr_debug_text,
};

static Crowd *get_crowd(FwCrowd h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Crowd *c = fw__pool_get(&g_crowds, h);
    if (!c) fw__set_error("%s: multitud invalida (%u)", fn, (unsigned)h);
    return c;
}

static Agent *get_agent(FwAgent h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Agent *a = fw__pool_get(&g_agents, h);
    if (!a) fw__set_error("%s: agente invalido (%u)", fn, (unsigned)h);
    return a;
}

FW_API FwCrowd FW_CALL fw_crowd_create(FwGrid grid, const char *walkable)
{
    FW_CHECK_INIT(FW_NONE);
    if (grid && !fw__grid_peek(grid)) { fw__set_error("fw_crowd_create: mapa invalido (%u)", (unsigned)grid); return FW_NONE; }
    if (grid && (!walkable || !*walkable)) { fw__set_error("fw_crowd_create: falta que casillas son pisables"); return FW_NONE; }
    Crowd *c = calloc(1, sizeof *c);
    if (!c) { fw__set_error("fw_crowd_create: sin memoria"); return FW_NONE; }
    c->grid = grid;
    c->grid_version = grid ? fw__grid_peek(grid)->version : 0;
    snprintf(c->walkable, sizeof c->walkable, "%s", walkable ? walkable : "");
    FwCrowd h = fw__pool_add(&g_crowds, c);
    if (!h) { free(c); fw__set_error("fw_crowd_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_crowd_free(FwCrowd h)
{
    FW_CHECK_INIT_VOID();
    Crowd *c = fw__pool_remove(&g_crowds, h);
    if (!c) return;
    for (int32_t i = 0; i < c->n; i++) free_agent(fw__pool_remove(&g_agents, c->agents[i]->handle));
    free_crowd(c);
}

FW_API int32_t FW_CALL fw_crowd_count(FwCrowd h)
{
    Crowd *c = get_crowd(h, "fw_crowd_count");
    return c ? c->n : 0;
}

/* ---- Agentes ------------------------------------------------------------------------ */
FW_API FwAgent FW_CALL fw_agent_create(FwCrowd h, float x, float y, float radius, float speed)
{
    Crowd *c = get_crowd(h, "fw_agent_create");
    if (!c) return FW_NONE;
    if (radius <= 0 || speed < 0) { fw__set_error("fw_agent_create: radio o velocidad invalidos"); return FW_NONE; }
    if (c->n == c->cap) {
        int32_t cap = c->cap ? c->cap * 2 : 32;
        Agent **bigger = realloc(c->agents, (size_t)cap * sizeof *bigger);
        if (!bigger) { fw__set_error("fw_agent_create: sin memoria"); return FW_NONE; }
        c->agents = bigger;
        c->cap = cap;
    }
    Agent *a = calloc(1, sizeof *a);
    if (!a) { fw__set_error("fw_agent_create: sin memoria"); return FW_NONE; }
    a->crowd = h;
    a->x = x; a->y = y;
    a->radius = radius;
    a->speed = speed;
    a->arrived = true;
    a->handle = fw__pool_add(&g_agents, a);
    if (!a->handle) { free(a); fw__set_error("fw_agent_create: sin memoria"); return FW_NONE; }
    c->agents[c->n++] = a;
    return a->handle;
}

FW_API void FW_CALL fw_agent_free(FwAgent h)
{
    FW_CHECK_INIT_VOID();
    Agent *a = fw__pool_remove(&g_agents, h);
    if (!a) return;
    Crowd *c = fw__pool_get(&g_crowds, a->crowd);
    for (int32_t i = 0; c && i < c->n; i++)
        if (c->agents[i] == a) { c->agents[i] = c->agents[--c->n]; break; }
    free_agent(a);
}

FW_API float FW_CALL fw_agent_x(FwAgent h) { Agent *a = get_agent(h, "fw_agent_x"); return a ? a->x : 0; }
FW_API float FW_CALL fw_agent_y(FwAgent h) { Agent *a = get_agent(h, "fw_agent_y"); return a ? a->y : 0; }
FW_API float FW_CALL fw_agent_vel_x(FwAgent h) { Agent *a = get_agent(h, "fw_agent_vel_x"); return a ? a->vx : 0; }
FW_API float FW_CALL fw_agent_vel_y(FwAgent h) { Agent *a = get_agent(h, "fw_agent_vel_y"); return a ? a->vy : 0; }

static void sync_entity(const Agent *a)
{
    if (!a->entity || !fw_entity_exists(a->entity)) return;
    fw_entity_set_position(a->entity, a->x - fw_entity_w(a->entity) * 0.5f, a->y - fw_entity_h(a->entity) * 0.5f);
}

FW_API void FW_CALL fw_agent_set_position(FwAgent h, float x, float y)
{
    Agent *a = get_agent(h, "fw_agent_set_position");
    if (!a) return;
    a->x = x;
    a->y = y;
    sync_entity(a);
}

FW_API void FW_CALL fw_agent_set_speed(FwAgent h, float speed)
{
    Agent *a = get_agent(h, "fw_agent_set_speed");
    if (a) a->speed = speed < 0 ? 0 : speed;
}

FW_API void FW_CALL fw_agent_set_anchored(FwAgent h, FwBool anchored)
{
    Agent *a = get_agent(h, "fw_agent_set_anchored");
    if (a) a->anchored = anchored != 0;
}

FW_API void FW_CALL fw_agent_set_entity(FwAgent h, FwEntity entity)
{
    Agent *a = get_agent(h, "fw_agent_set_entity");
    if (!a) return;
    a->entity = entity;
    sync_entity(a);
}

static void start_goal(Agent *a, int8_t kind, float gx, float gy)
{
    a->goal = kind;
    a->gx = gx;
    a->gy = gy;
    a->arrived = false;
    a->best_dist = 1e30f;
    a->stuck = 0;
}

/* Camino por el mapa hasta x,y (puntos x,y de cada casilla; el ultimo es el destino) */
static bool plan_path(const Crowd *c, Agent *a, float x, float y, const char *fn)
{
    a->npath = 0;
    a->ipath = 0;
    Grid *g = c && c->grid ? fw__grid_peek(c->grid) : NULL;
    if (!g) return true;                                 /* campo abierto: en linea recta */
    int32_t c0 = fw_grid_col_at(c->grid, a->x, a->y), r0 = fw_grid_row_at(c->grid, a->x, a->y);
    int32_t c1 = fw_grid_col_at(c->grid, x, y), r1 = fw_grid_row_at(c->grid, x, y);
    if (!fw__grid_inside(g, c1, r1) || !fw__grid_in_chars(g->cells[r1 * g->cols + c1], c->walkable)) {
        fw__set_error("%s: el destino no es pisable", fn);
        return false;
    }
    if (c0 == c1 && r0 == r1) return true;
    int32_t steps = fw_grid_find_path(c->grid, c0, r0, c1, r1, c->walkable, FW_TRUE);
    if (steps <= 0) return false;                        /* no hay camino */
    if (steps > MAX_PATH) steps = MAX_PATH;
    float *p = realloc(a->path, (size_t)steps * 2 * sizeof *p);
    if (!p) { fw__set_error("%s: sin memoria", fn); return false; }
    a->path = p;
    for (int32_t i = 0; i < steps - 1; i++) {
        p[2 * i] = fw_grid_cell_x(c->grid, fw_path_col(i), fw_path_row(i));
        p[2 * i + 1] = fw_grid_cell_y(c->grid, fw_path_col(i), fw_path_row(i));
    }
    a->npath = steps - 1;
    return true;
}

FW_API FwBool FW_CALL fw_agent_move_to(FwAgent h, float x, float y)
{
    Agent *a = get_agent(h, "fw_agent_move_to");
    if (!a) return FW_FALSE;
    Crowd *c = fw__pool_get(&g_crowds, a->crowd);
    if (!plan_path(c, a, x, y, "fw_agent_move_to")) return FW_FALSE;   /* se queda donde esta */
    start_goal(a, GOAL_POINT, x, y);
    return FW_TRUE;
}

FW_API void FW_CALL fw_agent_follow(FwAgent h, FwFlow flow)
{
    Agent *a = get_agent(h, "fw_agent_follow");
    if (!a) return;
    Crowd *c = fw__pool_get(&g_crowds, a->crowd);
    int32_t col = fw_flow_target_col(flow), row = fw_flow_target_row(flow);
    if (!c || !c->grid || col < 0) { fw__set_error("fw_agent_follow: hace falta un campo de flujo armado y un mapa"); return; }
    a->flow = flow;
    a->npath = 0;
    start_goal(a, GOAL_FLOW, fw_grid_cell_x(c->grid, col, row), fw_grid_cell_y(c->grid, col, row));
}

FW_API void FW_CALL fw_agent_stop(FwAgent h)
{
    Agent *a = get_agent(h, "fw_agent_stop");
    if (!a) return;
    a->goal = GOAL_NONE;
    a->arrived = true;
}

FW_API FwBool FW_CALL fw_agent_arrived(FwAgent h) { Agent *a = get_agent(h, "fw_agent_arrived"); return a && a->arrived; }
FW_API FwBool FW_CALL fw_agent_is_moving(FwAgent h)
{
    Agent *a = get_agent(h, "fw_agent_is_moving");
    return a && (a->vx * a->vx + a->vy * a->vy) > 1.0f;
}

/* ---- Mapa -------------------------------------------------------------------------- */
static bool walkable_at(const Crowd *c, const Grid *g, float x, float y)
{
    if (!g) return true;
    int32_t col, row;
    g->shape->cell_at(g, x, y, &col, &row);
    return fw__grid_inside(g, col, row) && fw__grid_in_chars(g->cells[row * g->cols + col], c->walkable);
}

static float cost_at(const Grid *g, float x, float y)
{
    if (!g) return 1;
    int32_t col, row;
    g->shape->cell_at(g, x, y, &col, &row);
    if (!fw__grid_inside(g, col, row)) return 1;
    return (float)fw__grid_cost(g, g->cells[row * g->cols + col]);
}

/* Linea libre de x0,y0 a x1,y1 (para saltear puntos del camino) */
static bool clear_line(const Crowd *c, const Grid *g, float x0, float y0, float x1, float y1, float radius)
{
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
    float step = fminf(g->cw, g->ch) * 0.3f;
    int32_t n = (int32_t)(len / step) + 1;
    float px = -dy / (len > 0 ? len : 1) * radius, py = dx / (len > 0 ? len : 1) * radius;
    for (int32_t i = 0; i <= n; i++) {
        float t = (float)i / (float)n, x = x0 + dx * t, y = y0 + dy * t;
        if (!walkable_at(c, g, x, y) || !walkable_at(c, g, x + px, y + py) || !walkable_at(c, g, x - px, y - py))
            return false;
    }
    return true;
}

/* Sale de las paredes: en cuadrado, circulo contra cada casilla bloqueada */
static void push_out_of_walls(const Crowd *c, const Grid *g, Agent *a, float old_x, float old_y)
{
    if (!g) return;
    if (g->shape != &fw__grid_square) {                  /* otras formas: el centro, eje por eje */
        if (!walkable_at(c, g, a->x, old_y)) a->x = old_x;
        if (!walkable_at(c, g, a->x, a->y)) a->y = old_y;
        return;
    }
    for (int pass = 0; pass < 2; pass++) {
        int32_t c0 = (int32_t)floorf((a->x - a->radius - g->ox) / g->cw), c1 = (int32_t)floorf((a->x + a->radius - g->ox) / g->cw);
        int32_t r0 = (int32_t)floorf((a->y - a->radius - g->oy) / g->ch), r1 = (int32_t)floorf((a->y + a->radius - g->oy) / g->ch);
        for (int32_t r = r0; r <= r1; r++)
            for (int32_t col = c0; col <= c1; col++) {
                bool blocked = !fw__grid_inside(g, col, r) || !fw__grid_in_chars(g->cells[r * g->cols + col], c->walkable);
                if (!blocked) continue;
                float left = g->ox + (float)col * g->cw, top = g->oy + (float)r * g->ch;
                float nx = fmaxf(left, fminf(a->x, left + g->cw)), ny = fmaxf(top, fminf(a->y, top + g->ch));
                float dx = a->x - nx, dy = a->y - ny, d2 = dx * dx + dy * dy;
                if (d2 >= a->radius * a->radius) continue;
                if (d2 < 1e-6f) {                         /* el centro adentro: volver */
                    a->x = old_x;
                    a->y = old_y;
                    return;
                }
                float d = sqrtf(d2), push = a->radius - d;
                a->x += dx / d * push;
                a->y += dy / d * push;
            }
    }
}

/* ---- Grilla espacial ---------------------------------------------------------------- */
static uint32_t bucket_of(const Crowd *c, float x, float y)
{
    int32_t bx = (int32_t)floorf(x / c->bucket), by = (int32_t)floorf(y / c->bucket);
    return ((uint32_t)bx * 73856093u ^ (uint32_t)by * 19349663u) & (uint32_t)(c->nbuckets - 1);
}

static bool build_buckets(Crowd *c)
{
    float biggest = 1;
    for (int32_t i = 0; i < c->n; i++) {
        float reach = c->agents[i]->radius * 2 + c->agents[i]->speed * 0.5f;
        if (reach > biggest) biggest = reach;
    }
    c->bucket = biggest;
    int32_t nb = 64;
    while (nb < c->n * 2) nb *= 2;
    if (nb != c->nbuckets) {
        int32_t *h = realloc(c->head, (size_t)nb * sizeof *h);
        if (!h) return false;
        c->head = h;
        c->nbuckets = nb;
    }
    if (c->n > c->cap_next) {
        int32_t *nx = realloc(c->next, (size_t)c->n * sizeof *nx);
        if (!nx) return false;
        c->next = nx;
        c->cap_next = c->n;
    }
    for (int32_t i = 0; i < nb; i++) c->head[i] = -1;
    for (int32_t i = 0; i < c->n; i++) {
        uint32_t b = bucket_of(c, c->agents[i]->x, c->agents[i]->y);
        c->next[i] = c->head[b];
        c->head[b] = i;
    }
    return true;
}

/* Llama fn(otro) para cada agente en las casillas de la grilla espacial que tocan el radio */
#define FOR_NEAR(c, px, py, range, j)                                                         \
    for (int32_t by_ = (int32_t)floorf(((py) - (range)) / (c)->bucket);                       \
         by_ <= (int32_t)floorf(((py) + (range)) / (c)->bucket); by_++)                        \
        for (int32_t bx_ = (int32_t)floorf(((px) - (range)) / (c)->bucket);                   \
             bx_ <= (int32_t)floorf(((px) + (range)) / (c)->bucket); bx_++)                    \
            for (int32_t j = (c)->head[((uint32_t)bx_ * 73856093u ^ (uint32_t)by_ * 19349663u) \
                                       & (uint32_t)((c)->nbuckets - 1)];                       \
                 j >= 0; j = (c)->next[j])

static bool same_goal(const Agent *a, const Agent *b)
{
    if (a->goal == GOAL_NONE || b->goal == GOAL_NONE) return false;
    float dx = a->gx - b->gx, dy = a->gy - b->gy;
    return dx * dx + dy * dy < (a->radius + b->radius) * (a->radius + b->radius);
}

/* ---- Paso ---------------------------------------------------------------------------- */
static void desired_velocity(const Crowd *c, const Grid *g, Agent *a, float *dvx, float *dvy)
{
    *dvx = 0;
    *dvy = 0;
    if (a->arrived || a->goal == GOAL_NONE) return;
    float tx = a->gx, ty = a->gy;
    if (a->goal == GOAL_POINT && a->ipath < a->npath) {
        while (a->ipath + 1 < a->npath &&                    /* atajo: si ve el siguiente, saltea */
               clear_line(c, g, a->x, a->y, a->path[2 * (a->ipath + 1)], a->path[2 * (a->ipath + 1) + 1], a->radius))
            a->ipath++;
        if (a->ipath + 1 >= a->npath && clear_line(c, g, a->x, a->y, a->gx, a->gy, a->radius)) a->ipath = a->npath;
        if (a->ipath < a->npath) {
            tx = a->path[2 * a->ipath];
            ty = a->path[2 * a->ipath + 1];
            float reach = fminf(g->cw, g->ch) * 0.5f;
            if (fabsf(tx - a->x) < reach && fabsf(ty - a->y) < reach) a->ipath++;
        }
    }
    float dx = tx - a->x, dy = ty - a->y, dist = sqrtf(dx * dx + dy * dy);
    if (a->goal == GOAL_FLOW) {
        float gdx = a->gx - a->x, gdy = a->gy - a->y;
        float to_goal = sqrtf(gdx * gdx + gdy * gdy);
        float cell = fminf(g->cw, g->ch);
        if (to_goal > cell) {                               /* lejos: lo que dice el campo */
            dx = fw_flow_dir_x(a->flow, a->x, a->y);
            dy = fw_flow_dir_y(a->flow, a->x, a->y);
            dist = 1e9f;
            float l = sqrtf(dx * dx + dy * dy);
            if (l < 1e-4f) { dx = gdx; dy = gdy; l = to_goal; }
            dx /= l > 0 ? l : 1;
            dy /= l > 0 ? l : 1;
            dx *= to_goal;
            dy *= to_goal;
            dist = to_goal;
        }
    }
    if (dist < 1e-3f) return;
    float speed = a->speed / cost_at(g, a->x, a->y);
    float final_dx = a->gx - a->x, final_dy = a->gy - a->y;
    float to_end = sqrtf(final_dx * final_dx + final_dy * final_dy);
    float slow = fminf(1.0f, to_end / (a->radius * 3));        /* frena al llegar */
    if (slow < 0.25f) slow = 0.25f;
    *dvx = dx / dist * speed * slow;
    *dvy = dy / dist * speed * slow;
}

/* Esquivar: el choque mas proximo en el tiempo, si sigue cada una como va */
static void avoid(Crowd *c, int32_t i, float *dvx, float *dvy)
{
    Agent *a = c->agents[i];
    float range = a->radius * 2 + a->speed * HORIZON;
    float fx = 0, fy = 0;
    FOR_NEAR(c, a->x, a->y, range, j) {
        if (j == i) continue;
        Agent *b = c->agents[j];
        float px = b->x - a->x, py = b->y - a->y;
        float rr = a->radius + b->radius;
        float dist2 = px * px + py * py;
        if (dist2 > range * range * 4) continue;
        if (dist2 < rr * rr) {                               /* ya se tocan: separarse */
            float d = sqrtf(dist2);
            if (d < 1e-3f) { px = (float)((i % 3) - 1) + 0.5f; py = 1; d = sqrtf(px * px + 1); }
            float w = (rr - d) / rr * a->speed * 2;
            fx -= px / d * w;
            fy -= py / d * w;
            continue;
        }
        float vx = *dvx - b->vx, vy = *dvy - b->vy;          /* yo con mi deseo, la otra como va */
        float aa = vx * vx + vy * vy;
        if (aa < 1e-4f) continue;
        float bb = px * vx + py * vy;                        /* tau: |p - v t| = rr */
        float cc = dist2 - rr * rr;
        float disc = bb * bb - aa * cc;
        if (bb <= 0 || disc <= 0) continue;                  /* se alejan o no se cruzan */
        float tau = (bb - sqrtf(disc)) / aa;
        if (tau <= 0 || tau > HORIZON) continue;
        /* correrse de costado (frenar no alcanza): lo que en el choque queda
         * de lado respecto del rumbo; si vienen justo de frente, a la derecha */
        float vl = sqrtf(aa), ux = vx / vl, uy = vy / vl;
        float cx = vx * tau - px, cy = vy * tau - py;
        float along = cx * ux + cy * uy;
        cx -= along * ux;
        cy -= along * uy;
        float cl = sqrtf(cx * cx + cy * cy);
        if (cl < 0.2f * rr) { cx = -uy; cy = ux; cl = 1; }
        float w = (HORIZON - tau) / (tau + 0.1f) * a->speed * 0.35f;
        if (b->arrived) w *= 0.5f;                           /* las quietas igual se corren */
        fx += cx / cl * w;
        fy += cy / cl * w;
    }
    float max = a->speed * 1.5f;
    float fl = sqrtf(fx * fx + fy * fy);
    if (fl > max) { fx = fx / fl * max; fy = fy / fl * max; }
    *dvx += fx;
    *dvy += fy;
}

/* Las encimadas se separan; la que camina empuja a la que esta quieta */
static void separate(Crowd *c)
{
    for (int32_t i = 0; i < c->n; i++) {
        Agent *a = c->agents[i];
        FOR_NEAR(c, a->x, a->y, a->radius * 2, j) {
            if (j <= i) continue;
            Agent *b = c->agents[j];
            float dx = b->x - a->x, dy = b->y - a->y, rr = a->radius + b->radius;
            float d2 = dx * dx + dy * dy;
            if (d2 >= rr * rr) continue;
            float d = sqrtf(d2);
            if (d < 1e-4f) { dx = 1; dy = 0; d = 1; d2 = 0; }
            float overlap = rr - sqrtf(d2);
            float wa = a->anchored ? 0 : (a->arrived ? 0.8f : 0.4f);
            float wb = b->anchored ? 0 : (b->arrived ? 0.8f : 0.4f);
            if (wa + wb <= 0) continue;
            float sa = wa / (wa + wb) * overlap, sb = wb / (wa + wb) * overlap;
            a->x -= dx / d * sa;
            a->y -= dy / d * sa;
            b->x += dx / d * sb;
            b->y += dy / d * sb;
        }
    }
}

/* Cuantas ya llegaron a cada destino: el grupo amontonado ocupa un circulo
 * que crece con la raiz de la cantidad. */
#define MAX_GOALS 64
typedef struct { float x, y, r; int32_t count; } GoalCount;

static int32_t count_goals(const Crowd *c, GoalCount *goals)
{
    int32_t n = 0;
    for (int32_t i = 0; i < c->n; i++) {
        const Agent *a = c->agents[i];
        if (!a->arrived || a->goal == GOAL_NONE) continue;
        int32_t k = 0;
        for (; k < n; k++) {
            float dx = goals[k].x - a->gx, dy = goals[k].y - a->gy, rr = goals[k].r + a->radius;
            if (dx * dx + dy * dy < rr * rr) break;
        }
        if (k == n) {
            if (n == MAX_GOALS) continue;
            goals[n].x = a->gx;
            goals[n].y = a->gy;
            goals[n].r = a->radius;
            goals[n].count = 0;
            n++;
        }
        goals[k].count++;
    }
    return n;
}

static int32_t arrived_at(const GoalCount *goals, int32_t n, const Agent *a)
{
    for (int32_t k = 0; k < n; k++) {
        float dx = goals[k].x - a->gx, dy = goals[k].y - a->gy, rr = goals[k].r + a->radius;
        if (dx * dx + dy * dy < rr * rr) return goals[k].count;
    }
    return 0;
}

static void check_arrival(Crowd *c, int32_t i, float dt, const GoalCount *goals, int32_t ngoals)
{
    Agent *a = c->agents[i];
    if (a->arrived || a->goal == GOAL_NONE) return;
    float dx = a->gx - a->x, dy = a->gy - a->y, d = sqrtf(dx * dx + dy * dy);
    bool done = d <= fmaxf(a->radius * 0.5f, 1.0f);
    int32_t already = arrived_at(goals, ngoals, a);
    float group_radius = a->radius * (1.3f * sqrtf((float)already + 1) + 1.5f);
    FOR_NEAR(c, a->x, a->y, a->radius * 2 + 2, j) {         /* toca a una que ya llego al mismo lugar */
        if (done || d > group_radius) break;
        Agent *b = c->agents[j];
        if (b == a || !b->arrived || !same_goal(a, b)) continue;
        float ex = b->x - a->x, ey = b->y - a->y, rr = a->radius + b->radius + 2;
        if (ex * ex + ey * ey <= rr * rr) done = true;
    }
    if (d < a->best_dist - 1.0f) {                          /* avanza: se cuenta de nuevo */
        a->best_dist = d;
        a->stuck = 0;
    } else {
        a->stuck += dt;
        bool near_goal = d <= group_radius + a->radius * 2;
        if (near_goal && a->stuck > STUCK_SECONDS * 0.5f) done = true;   /* ya no entra mas cerca */
        else if (!near_goal && a->stuck > STUCK_SECONDS) {   /* trabada lejos: otro camino desde aca */
            if (a->goal == GOAL_POINT) plan_path(c, a, a->gx, a->gy, "fw_crowd_update");
            a->best_dist = d;
            a->stuck = 0;
        }
    }
    if (done) {
        a->arrived = true;
        a->npath = 0;
    }
}

/* El centro en una casilla bloqueada (pusieron un edificio encima): a la
 * casilla libre mas cercana */
static void eject(const Crowd *c, const Grid *g, Agent *a)
{
    if (walkable_at(c, g, a->x, a->y)) return;
    int32_t col, row;
    g->shape->cell_at(g, a->x, a->y, &col, &row);
    float best = 1e30f, bx = a->x, by = a->y;
    for (int32_t ring = 1; ring <= 16 && best == 1e30f; ring++)
        for (int32_t r = row - ring; r <= row + ring; r++)
            for (int32_t k = col - ring; k <= col + ring; k++) {
                if (abs(r - row) != ring && abs(k - col) != ring) continue;   /* solo el borde del anillo */
                if (!fw__grid_inside(g, k, r) || !fw__grid_in_chars(g->cells[r * g->cols + k], c->walkable)) continue;
                float x, y;
                g->shape->center(g, k, r, &x, &y);
                float d = (x - a->x) * (x - a->x) + (y - a->y) * (y - a->y);
                if (d < best) { best = d; bx = x; by = y; }
            }
    a->x = bx;
    a->y = by;
}

/* El mapa cambio: nadie queda adentro de una pared y los que caminan
 * buscan el camino otra vez */
static void grid_changed(Crowd *c, const Grid *g)
{
    c->grid_version = g->version;
    for (int32_t i = 0; i < c->n; i++) {
        Agent *a = c->agents[i];
        eject(c, g, a);
        if (!a->arrived && a->goal == GOAL_POINT && !plan_path(c, a, a->gx, a->gy, "fw_crowd_update")) {
            a->arrived = true;                               /* ya no hay forma de llegar */
            a->npath = 0;
        }
    }
}

FW_API void FW_CALL fw_crowd_update(FwCrowd h, float dt)
{
    Crowd *c = get_crowd(h, "fw_crowd_update");
    if (!c || c->n == 0 || dt <= 0) return;
    if (dt > 0.1f) dt = 0.1f;
    Grid *g = c->grid ? fw__grid_peek(c->grid) : NULL;
    if (g && g->version != c->grid_version) grid_changed(c, g);
    if (!build_buckets(c)) { fw__set_error("fw_crowd_update: sin memoria"); return; }
    for (int32_t i = 0; i < c->n; i++) {                    /* rumbo de todos con las velocidades de antes */
        Agent *a = c->agents[i];
        float dvx, dvy;
        desired_velocity(c, g, a, &dvx, &dvy);
        if (!a->arrived) avoid(c, i, &dvx, &dvy);
        float k = fminf(1.0f, ACCEL * dt);
        a->nvx = a->vx + (dvx - a->vx) * k;
        a->nvy = a->vy + (dvy - a->vy) * k;
        float s = sqrtf(a->nvx * a->nvx + a->nvy * a->nvy), max = a->speed * 1.2f;
        if (s > max) { a->nvx *= max / s; a->nvy *= max / s; }
    }
    for (int32_t i = 0; i < c->n; i++) {
        Agent *a = c->agents[i];
        float ox = a->x, oy = a->y;
        a->vx = a->nvx;
        a->vy = a->nvy;
        a->x += a->vx * dt;
        a->y += a->vy * dt;
        push_out_of_walls(c, g, a, ox, oy);
    }
    build_buckets(c);
    separate(c);
    GoalCount goals[MAX_GOALS];
    int32_t ngoals = count_goals(c, goals);
    for (int32_t i = 0; i < c->n; i++) {
        Agent *a = c->agents[i];
        push_out_of_walls(c, g, a, a->x, a->y);
        check_arrival(c, i, dt, goals, ngoals);
        if (a->arrived) { a->vx *= 0.5f; a->vy *= 0.5f; }
        sync_entity(a);
    }
}

FW_API FwAgent FW_CALL fw_crowd_agent_at(FwCrowd h, float x, float y)
{
    Crowd *c = get_crowd(h, "fw_crowd_agent_at");
    if (!c) return FW_NONE;
    FwAgent best = FW_NONE;
    float best_d = 1e30f;
    for (int32_t i = 0; i < c->n; i++) {
        Agent *a = c->agents[i];
        float dx = a->x - x, dy = a->y - y, d2 = dx * dx + dy * dy;
        if (d2 <= a->radius * a->radius && d2 < best_d) { best_d = d2; best = a->handle; }
    }
    return best;
}

FW_API int32_t FW_CALL fw_crowd_count_in_rect(FwCrowd h, float x, float y, float w, float hgt)
{
    Crowd *c = get_crowd(h, "fw_crowd_count_in_rect");
    if (!c) return 0;
    int32_t n = 0;
    for (int32_t i = 0; i < c->n; i++) {
        const Agent *a = c->agents[i];
        float nx = fmaxf(x, fminf(a->x, x + w)), ny = fmaxf(y, fminf(a->y, y + hgt));
        if ((a->x - nx) * (a->x - nx) + (a->y - ny) * (a->y - ny) < a->radius * a->radius) n++;
    }
    return n;
}

/* Lugar libre para un agente nuevo: pisable (con su radio) y sin tocar a nadie */
static float g_spot_x, g_spot_y;

static bool spot_free(const Crowd *c, const Grid *g, float x, float y, float radius)
{
    if (g && (!walkable_at(c, g, x, y) || !walkable_at(c, g, x + radius, y) || !walkable_at(c, g, x - radius, y) ||
              !walkable_at(c, g, x, y + radius) || !walkable_at(c, g, x, y - radius)))
        return false;
    for (int32_t i = 0; i < c->n; i++) {
        const Agent *a = c->agents[i];
        float rr = a->radius + radius;
        if ((a->x - x) * (a->x - x) + (a->y - y) * (a->y - y) < rr * rr) return false;
    }
    return true;
}

FW_API FwBool FW_CALL fw_crowd_find_spot(FwCrowd h, float x, float y, float radius)
{
    Crowd *c = get_crowd(h, "fw_crowd_find_spot");
    if (!c) return FW_FALSE;
    Grid *g = c->grid ? fw__grid_peek(c->grid) : NULL;
    float step = radius * 2 + 1;
    for (int32_t ring = 0; ring <= 24; ring++) {             /* anillos cada vez mas grandes */
        int32_t count = ring == 0 ? 1 : ring * 6;
        for (int32_t k = 0; k < count; k++) {
            float ang = 6.2831853f * (float)k / (float)count;
            float px = x + cosf(ang) * step * (float)ring, py = y + sinf(ang) * step * (float)ring;
            if (spot_free(c, g, px, py, radius)) {
                g_spot_x = px;
                g_spot_y = py;
                return FW_TRUE;
            }
        }
    }
    return FW_FALSE;
}

FW_API float FW_CALL fw_crowd_spot_x(void) { return g_spot_x; }
FW_API float FW_CALL fw_crowd_spot_y(void) { return g_spot_y; }

FW_API void FW_CALL fw_crowd_draw_debug(FwCrowd h, FwColor color)
{
    Crowd *c = get_crowd(h, "fw_crowd_draw_debug");
    if (!c) return;
    for (int32_t i = 0; i < c->n; i++) {
        Agent *a = c->agents[i];
        fw_draw_circle(a->x, a->y, a->radius, color);
        fw_draw_line(a->x, a->y, a->x + a->vx * 0.3f, a->y + a->vy * 0.3f, color);
        if (!a->arrived && a->goal != GOAL_NONE) fw_draw_line(a->gx - 2, a->gy, a->gx + 2, a->gy, color);
    }
}
