/* fw_flow.c - Campo de flujo: Dijkstra desde el destino hacia todo el mapa
 * y, por casilla, cual es la proxima. La forma (cuadrada/hexagonal) la
 * resuelve FwGridShape. */
#include "fw_grid_shape.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Flow {
    FwGrid   grid;
    int32_t  cols, rows, tc, tr;
    int32_t *dist;            /* x10; -1 = no llega */
    int32_t *next;            /* indice de la proxima casilla; -1 = ninguna */
    char     walkable[64];
    bool     diagonal, built;
} Flow;

typedef struct { int32_t f, idx; } Node;
static FwPool g_pool;
static Node  *heap;
static int32_t heap_n, heap_cap;

static void free_flow(void *p) { Flow *f = p; free(f->dist); free(f->next); free(f); }
static bool flow_init(void) { fw__pool_init(&g_pool); heap = NULL; heap_n = heap_cap = 0; return true; }
static void flow_shutdown(void) { fw__pool_clear(&g_pool, free_flow); free(heap); heap = NULL; heap_n = heap_cap = 0; }
static void flow_debug_text(char *out, size_t size) { snprintf(out, size, "campos de flujo: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__flow_subsystem = {
    .name = "flow",
    .init = flow_init,
    .shutdown = flow_shutdown,
    .debug_text = flow_debug_text,
};

static bool push(int32_t f, int32_t idx)
{
    if (heap_n == heap_cap) {
        int32_t cap = heap_cap ? heap_cap * 2 : 1024;
        Node *n = realloc(heap, (size_t)cap * sizeof *n);
        if (!n) return false;
        heap = n; heap_cap = cap;
    }
    int32_t i = heap_n++;
    while (i > 0 && heap[(i - 1) / 2].f > f) { heap[i] = heap[(i - 1) / 2]; i = (i - 1) / 2; }
    heap[i] = (Node){ f, idx };
    return true;
}

static Node pop(void)
{
    Node top = heap[0], last = heap[--heap_n];
    int32_t i = 0;
    for (;;) {
        int32_t c = 2 * i + 1;
        if (c >= heap_n) break;
        if (c + 1 < heap_n && heap[c + 1].f < heap[c].f) c++;
        if (heap[c].f >= last.f) break;
        heap[i] = heap[c];
        i = c;
    }
    if (heap_n > 0) heap[i] = last;
    return top;
}

static Flow *get(FwFlow h, const Grid **grid, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Flow *f = fw__pool_get(&g_pool, h);
    if (!f) { fw__set_error("%s: campo de flujo invalido (%u)", fn, (unsigned)h); return NULL; }
    if (grid) {
        *grid = fw__grid_peek(f->grid);
        if (!*grid || (*grid)->cols != f->cols || (*grid)->rows != f->rows) { fw__set_error("%s: el mapa ya no existe", fn); return NULL; }
    }
    return f;
}

FW_API FwFlow FW_CALL fw_flow_create(FwGrid grid)
{
    FW_CHECK_INIT(FW_NONE);
    const Grid *g = fw__grid_peek(grid);
    if (!g) { fw__set_error("fw_flow_create: mapa invalido (%u)", (unsigned)grid); return FW_NONE; }
    Flow *f = calloc(1, sizeof *f);
    size_t n = (size_t)g->cols * (size_t)g->rows;
    if (f) { f->dist = malloc(n * sizeof *f->dist); f->next = malloc(n * sizeof *f->next); }
    if (!f || !f->dist || !f->next) { if (f) free_flow(f); fw__set_error("fw_flow_create: sin memoria"); return FW_NONE; }
    for (size_t i = 0; i < n; i++) { f->dist[i] = -1; f->next[i] = -1; }
    f->grid = grid; f->cols = g->cols; f->rows = g->rows; f->tc = f->tr = -1;
    FwFlow h = fw__pool_add(&g_pool, f);
    if (!h) { free_flow(f); fw__set_error("fw_flow_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_flow_free(FwFlow h) { FW_CHECK_INIT_VOID(); Flow *f = fw__pool_remove(&g_pool, h); if (f) free_flow(f); }

static bool walk(const Flow *f, const Grid *g, int32_t c, int32_t r) { return fw__grid_inside(g, c, r) && fw__grid_in_chars(g->cells[r * g->cols + c], f->walkable); }

/* Paso de (c,r) a la vecina d: valido y su costo (entrar a la vecina). */
static int32_t step(const Flow *f, const Grid *g, int32_t c, int32_t r, int32_t d, int32_t *ni)
{
    int32_t nc, nr;
    g->shape->neighbor(c, r, d, &nc, &nr);
    if (!walk(f, g, nc, nr)) return -1;
    if (g->shape->corner_cut(d) && (!walk(f, g, nc, r) || !walk(f, g, c, nr))) return -1;
    *ni = nr * g->cols + nc;
    return g->shape->step_cost(d) * fw__grid_cost(g, g->cells[*ni]);
}

static bool build(Flow *f, const Grid *g)
{
    const int32_t n = f->cols * f->rows, dirs = g->shape->directions(f->diagonal);
    for (int32_t i = 0; i < n; i++) { f->dist[i] = -1; f->next[i] = -1; }
    f->built = true;
    if (!walk(f, g, f->tc, f->tr)) return false;
    /* Dijkstra desde el destino. Los pasos son simetricos (vecinos y esquinas),
     * asi que la distancia de X es la de ir de X al destino: dist[X] =
     * dist[N] + paso(X->N) con el costo de entrar a N. */
    heap_n = 0;
    int32_t goal = f->tr * f->cols + f->tc;
    f->dist[goal] = 0;
    push(0, goal);
    while (heap_n > 0) {
        Node cur = pop();
        if (cur.f > f->dist[cur.idx]) continue;
        int32_t c = cur.idx % f->cols, r = cur.idx / f->cols;
        int32_t enter = fw__grid_cost(g, g->cells[cur.idx]);
        for (int32_t d = 0; d < dirs; d++) {
            int32_t ni;
            if (step(f, g, c, r, d, &ni) < 0) continue;
            int32_t nd = cur.f + g->shape->step_cost(d) * enter;      /* ir desde la vecina hasta aca */
            if (f->dist[ni] < 0 || nd < f->dist[ni]) {
                f->dist[ni] = nd;
                if (!push(nd, ni)) { fw__set_error("fw_flow_build: sin memoria"); return false; }
            }
        }
    }
    /* La proxima casilla de cada una: la vecina con menor costo total */
    for (int32_t i = 0; i < n; i++) {
        if (f->dist[i] <= 0) continue;
        int32_t c = i % f->cols, r = i / f->cols, best = -1, bd = 0;
        for (int32_t d = 0; d < dirs; d++) {
            int32_t ni, s = step(f, g, c, r, d, &ni);
            if (s < 0 || f->dist[ni] < 0) continue;
            int32_t t = f->dist[ni] + s;
            if (best < 0 || t < bd) { best = ni; bd = t; }
        }
        f->next[i] = best;
    }
    return true;
}

FW_API FwBool FW_CALL fw_flow_build(FwFlow h, int32_t tc, int32_t tr, const char *walkable, FwBool diagonal)
{
    const Grid *g;
    Flow *f = get(h, &g, "fw_flow_build");
    if (!f) return FW_FALSE;
    f->tc = tc; f->tr = tr; f->diagonal = diagonal != 0;
    snprintf(f->walkable, sizeof f->walkable, "%s", walkable ? walkable : "");
    return build(f, g);
}

FW_API FwBool FW_CALL fw_flow_rebuild(FwFlow h)
{
    const Grid *g;
    Flow *f = get(h, &g, "fw_flow_rebuild");
    return f && f->built && build(f, g);
}

/* Hacia donde ir desde (x,y): al centro de la proxima casilla. Si el punto
 * quedo en una casilla sin salida (empujado contra una pared), a la vecina
 * que mas cerca este del destino. */
static void dir_at(FwFlow h, float x, float y, float *dx, float *dy, const char *fn)
{
    *dx = *dy = 0;
    const Grid *g;
    Flow *f = get(h, &g, fn);
    if (!f || !f->built) return;
    int32_t c, r;
    g->shape->cell_at(g, x, y, &c, &r);
    int32_t target = -1;
    if (fw__grid_inside(g, c, r)) {
        int32_t i = r * f->cols + c;
        if (f->dist[i] == 0) target = i;
        else if (f->dist[i] > 0) target = f->next[i];
    }
    if (target < 0) {                                         /* rescate */
        int32_t bd = -1;
        for (int32_t d = 0; d < g->shape->directions(true); d++) {
            int32_t nc, nr;
            g->shape->neighbor(c, r, d, &nc, &nr);
            if (!fw__grid_inside(g, nc, nr)) continue;
            int32_t ni = nr * f->cols + nc;
            if (f->dist[ni] >= 0 && (bd < 0 || f->dist[ni] < bd)) { bd = f->dist[ni]; target = ni; }
        }
        if (target < 0) return;
    }
    float tx, ty;
    g->shape->center(g, target % f->cols, target / f->cols, &tx, &ty);
    float vx = tx - x, vy = ty - y, len = sqrtf(vx * vx + vy * vy);
    if (len < 0.5f) return;
    *dx = vx / len; *dy = vy / len;
}

FW_API float FW_CALL fw_flow_dir_x(FwFlow h, float x, float y) { float dx, dy; dir_at(h, x, y, &dx, &dy, "fw_flow_dir_x"); return dx; }
FW_API float FW_CALL fw_flow_dir_y(FwFlow h, float x, float y) { float dx, dy; dir_at(h, x, y, &dx, &dy, "fw_flow_dir_y"); return dy; }

FW_API float FW_CALL fw_flow_distance(FwFlow h, float x, float y)
{
    const Grid *g;
    Flow *f = get(h, &g, "fw_flow_distance");
    if (!f || !f->built) return -1;
    int32_t c, r;
    g->shape->cell_at(g, x, y, &c, &r);
    if (!fw__grid_inside(g, c, r) || f->dist[r * f->cols + c] < 0) return -1;
    return (float)f->dist[r * f->cols + c] / 10.0f;
}

FW_API int32_t FW_CALL fw_flow_target_col(FwFlow h) { Flow *f = get(h, NULL, "fw_flow_target_col"); return f ? f->tc : -1; }
FW_API int32_t FW_CALL fw_flow_target_row(FwFlow h) { Flow *f = get(h, NULL, "fw_flow_target_row"); return f ? f->tr : -1; }

FW_API void FW_CALL fw_flow_draw(FwFlow h, FwColor color)
{
    const Grid *g;
    Flow *f = get(h, &g, "fw_flow_draw");
    if (!f || !f->built) return;
    int32_t c0, r0, c1, r1;
    fw__grid_view(g, &c0, &r0, &c1, &r1);
    float len = (g->cw < g->ch ? g->cw : g->ch) * 0.35f;
    for (int32_t r = r0; r <= r1; r++)
        for (int32_t c = c0; c <= c1; c++) {
            int32_t i = r * f->cols + c;
            if (f->next[i] < 0) continue;
            float x, y, tx, ty;
            g->shape->center(g, c, r, &x, &y);
            g->shape->center(g, f->next[i] % f->cols, f->next[i] / f->cols, &tx, &ty);
            float vx = tx - x, vy = ty - y, l = sqrtf(vx * vx + vy * vy);
            vx /= l; vy /= l;
            float ex = x + vx * len, ey = y + vy * len;
            fw_draw_line(x - vx * len, y - vy * len, ex, ey, color);
            fw_draw_line(ex, ey, ex - vx * len * 0.5f - vy * len * 0.4f, ey - vy * len * 0.5f + vx * len * 0.4f, color);
            fw_draw_line(ex, ey, ex - vx * len * 0.5f + vy * len * 0.4f, ey - vy * len * 0.5f - vx * len * 0.4f, color);
        }
}
