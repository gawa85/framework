/* fw_grid.c - Mapas de casillas (handles) y A* sobre ellos. */
#include "fw_grid_shape.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FwPool   g_pool;
static int32_t *g_path;           /* ultimo camino: pares col,fila */
static int32_t  g_path_len;
static float    g_path_cost;
static float   *g_path_acc;       /* costo acumulado hasta cada paso */
static bool fill_path_acc(const Grid *g, int32_t fc, int32_t fr);
static struct {                   /* ultimo alcance (fw_grid_reach) */
    int32_t *cost;                /* por casilla, x10; -1 = no llega */
    int32_t *list;                /* pares col,fila (sin el origen) */
    int32_t  n, cols, rows;
} R;
typedef FwAstarNode Node;         /* cola de prioridad de A* (abajo) */
static FwAstarHeap g_heap;        /* la del hilo principal; los trabajos (fw_jobs.c) traen la suya */

static void destroy_grid(void *item) { Grid *g = item; fw__hpa_free(g->hpa); free(g->cells); free(g); }

static bool grid_init(void) { fw__pool_init(&g_pool); g_path = NULL; g_path_len = 0; return true; }
static void grid_shutdown(void)
{
    fw__pool_clear(&g_pool, destroy_grid);
    free(g_path); g_path = NULL; g_path_len = 0;
    free(g_path_acc); g_path_acc = NULL;
    free(g_heap.v); memset(&g_heap, 0, sizeof g_heap);
    free(R.cost); free(R.list); memset(&R, 0, sizeof R);
    fw__hpa_release_scratch();
}

const FwSubsystem fw__grid_subsystem = {
    .name = "grid",
    .init = grid_init,
    .shutdown = grid_shutdown,
};

static Grid *get(FwGrid h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Grid *g = fw__pool_get(&g_pool, h);
    if (!g) fw__set_error("%s: mapa invalido (%u)", fn, (unsigned)h);
    return g;
}

static FwGrid wrap(Grid *g)
{
    FwGrid h = fw__pool_add(&g_pool, g);
    if (!h) { destroy_grid(g); fw__set_error("mapa: sin memoria"); }
    return h;
}

static Grid *alloc_grid(int32_t cols, int32_t rows)
{
    Grid *g = calloc(1, sizeof *g);
    if (!g) return NULL;
    g->cols = cols; g->rows = rows;
    g->shape = &fw__grid_square;
    g->cw = g->ch = 32;
    g->cells = malloc((size_t)cols * (size_t)rows * sizeof *g->cells);
    if (!g->cells) { free(g); return NULL; }
    return g;
}

FW_API FwGrid FW_CALL fw_grid_create(int32_t cols, int32_t rows, int32_t fill)
{
    FW_CHECK_INIT(FW_NONE);
    if (cols <= 0 || rows <= 0 || cols > 16384 || rows > 16384) {
        fw__set_error("fw_grid_create: tamano invalido (%dx%d)", (int)cols, (int)rows);
        return FW_NONE;
    }
    Grid *g = alloc_grid(cols, rows);
    if (!g) { fw__set_error("fw_grid_create: sin memoria"); return FW_NONE; }
    for (int32_t i = 0; i < cols * rows; i++) g->cells[i] = fill;
    return wrap(g);
}

/* Texto -> mapa. Ancho = linea mas larga (las cortas se rellenan con ' ').
 * Se ignoran '\r' y las lineas vacias del final. Bytes: 1 casilla por byte. */
FW_API FwGrid FW_CALL fw_grid_from_text(const char *text)
{
    FW_CHECK_INIT(FW_NONE);
    if (!text) text = "";
    int32_t cols = 0, rows = 0, cur = 0, last_nonempty = 0;
    for (const char *p = text;; p++) {
        if (*p == '\n' || *p == '\0') {
            if (cur > 0 || *p == '\n') rows++;
            if (cur > 0) last_nonempty = rows;
            if (cur > cols) cols = cur;
            cur = 0;
            if (*p == '\0') break;
        } else if (*p != '\r') {
            cur++;
        }
    }
    rows = last_nonempty;
    if (cols == 0 || rows == 0) { fw__set_error("fw_grid: el mapa esta vacio"); return FW_NONE; }
    Grid *g = alloc_grid(cols, rows);
    if (!g) { fw__set_error("fw_grid: sin memoria"); return FW_NONE; }
    for (int32_t i = 0; i < cols * rows; i++) g->cells[i] = ' ';
    int32_t r = 0, c = 0;
    for (const char *p = text; *p && r < rows; p++) {
        if (*p == '\n') { r++; c = 0; }
        else if (*p != '\r') g->cells[r * cols + c++] = (unsigned char)*p;
    }
    return wrap(g);
}

FW_API FwGrid FW_CALL fw_grid_load(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path || !*path) { fw__set_error("fw_grid_load: ruta vacia"); return FW_NONE; }
    size_t size = 0;
    void *data = fw__file_load(path, &size);
    if (!data) { fw__set_error("fw_grid_load: no se pudo leer '%s'", path); return FW_NONE; }
    char *text = malloc(size + 1);
    FwGrid h = FW_NONE;
    if (text) {
        memcpy(text, data, size);
        text[size] = '\0';
        h = fw_grid_from_text(text);
        free(text);
    }
    fw__file_free(data);
    return h;
}

FW_API FwBool FW_CALL fw_grid_save(FwGrid grid, const char *path)
{
    Grid *g = get(grid, "fw_grid_save");
    if (!g) return FW_FALSE;
    if (!path || !*path) { fw__set_error("fw_grid_save: ruta vacia"); return FW_FALSE; }
    size_t size = (size_t)(g->cols + 1) * (size_t)g->rows + 1;
    char *text = malloc(size), *w = text;
    if (!text) { fw__set_error("fw_grid_save: sin memoria"); return FW_FALSE; }
    for (int32_t r = 0; r < g->rows; r++) {
        for (int32_t c = 0; c < g->cols; c++) {
            int32_t v = g->cells[r * g->cols + c];
            *w++ = v >= 32 && v < 256 && v != 127 ? (char)v : '?';   /* solo caracteres */
        }
        *w++ = '\n';
    }
    *w = '\0';
    FwBool ok = fw_file_write_text(path, text);
    free(text);
    return ok;
}

FW_API void FW_CALL fw_grid_free(FwGrid grid)
{
    FW_CHECK_INIT_VOID();
    Grid *g = fw__pool_remove(&g_pool, grid);
    if (g) destroy_grid(g);
}

FW_API int32_t FW_CALL fw_grid_cols(FwGrid grid) { Grid *g = get(grid, "fw_grid_cols"); return g ? g->cols : 0; }
FW_API int32_t FW_CALL fw_grid_rows(FwGrid grid) { Grid *g = get(grid, "fw_grid_rows"); return g ? g->rows : 0; }

static bool inside(const Grid *g, int32_t c, int32_t r) { return c >= 0 && r >= 0 && c < g->cols && r < g->rows; }
bool  fw__grid_inside(const Grid *g, int32_t c, int32_t r) { return inside(g, c, r); }
Grid *fw__grid_peek(FwGrid grid) { return fw__ctx.initialized ? fw__pool_get(&g_pool, grid) : NULL; }

FW_API FwBool FW_CALL fw_grid_inside(FwGrid grid, int32_t col, int32_t row)
{
    Grid *g = get(grid, "fw_grid_inside");
    return g && inside(g, col, row);
}

FW_API int32_t FW_CALL fw_grid_get(FwGrid grid, int32_t col, int32_t row)
{
    Grid *g = get(grid, "fw_grid_get");
    return g && inside(g, col, row) ? g->cells[row * g->cols + col] : 0;
}

FW_API void FW_CALL fw_grid_set(FwGrid grid, int32_t col, int32_t row, int32_t value)
{
    Grid *g = get(grid, "fw_grid_set");
    if (g && inside(g, col, row) && g->cells[row * g->cols + col] != value) {
        g->cells[row * g->cols + col] = value;
        fw__grid_touch(g);
    }
}

bool fw__grid_in_chars(int32_t v, const char *chars)
{
    if (!chars || v <= 0 || v > 255) return false;
    for (const unsigned char *p = (const unsigned char *)chars; *p; p++)
        if (*p == v) return true;
    return false;
}

FW_API FwBool FW_CALL fw_grid_is(FwGrid grid, int32_t col, int32_t row, const char *chars)
{
    Grid *g = get(grid, "fw_grid_is");
    return g && inside(g, col, row) && fw__grid_in_chars(g->cells[row * g->cols + col], chars);
}

static int32_t find_cell(FwGrid grid, const char *chars, const char *fn)
{
    Grid *g = get(grid, fn);
    if (!g) return -1;
    for (int32_t i = 0; i < g->cols * g->rows; i++)
        if (fw__grid_in_chars(g->cells[i], chars)) return i;
    return -1;
}

FW_API int32_t FW_CALL fw_grid_find_col(FwGrid grid, const char *chars)
{
    int32_t i = find_cell(grid, chars, "fw_grid_find_col");
    return i < 0 ? -1 : i % ((Grid *)fw__pool_get(&g_pool, grid))->cols;
}

FW_API int32_t FW_CALL fw_grid_find_row(FwGrid grid, const char *chars)
{
    int32_t i = find_cell(grid, chars, "fw_grid_find_row");
    return i < 0 ? -1 : i / ((Grid *)fw__pool_get(&g_pool, grid))->cols;
}

/* ==== A* ================================================================== *
 * Costos enteros: recto 10, diagonal 14. Heuristica octil (o Manhattan sin
 * diagonales): admisible, asi el camino es el mas corto. Cola de prioridad
 * con heap binario; las entradas viejas se descartan al sacarlas.          */
static bool heap_push(FwAstarHeap *H, int32_t f, int32_t idx)
{
    if (H->n == H->cap) {
        int32_t cap = H->cap ? H->cap * 2 : 1024;
        Node *n = realloc(H->v, (size_t)cap * sizeof *n);
        if (!n) return false;
        H->v = n; H->cap = cap;
    }
    int32_t i = H->n++;
    while (i > 0) {
        int32_t p = (i - 1) / 2;
        if (H->v[p].f <= f) break;
        H->v[i] = H->v[p];
        i = p;
    }
    H->v[i] = (Node){ f, idx };
    return true;
}

static Node heap_pop(FwAstarHeap *H)
{
    Node top = H->v[0], last = H->v[--H->n];
    int32_t i = 0;
    for (;;) {
        int32_t c = 2 * i + 1;
        if (c >= H->n) break;
        if (c + 1 < H->n && H->v[c + 1].f < H->v[c].f) c++;
        if (H->v[c].f >= last.f) break;
        H->v[i] = H->v[c];
        i = c;
    }
    if (H->n > 0) H->v[i] = last;
    return top;
}

/* A* sin estado global: solo lee el mapa y usa la cola que le pasan, asi
 * tambien corre en otro hilo (fw_jobs.c). Devuelve los pasos (0 = no hay
 * camino, -1 = sin memoria); *path queda con pares col,fila (free()). */
int32_t fw__grid_astar(const Grid *g, int32_t fc, int32_t fr, int32_t tc, int32_t tr,
                       const char *walkable, bool diag, FwAstarHeap *H, int32_t **path, int32_t *cost10)
{
    *path = NULL;
    *cost10 = 0;
    if (!fw__grid_inside(g, fc, fr) || !fw__grid_inside(g, tc, tr)) return 0;
    if (fc == tc && fr == tr) return 0;
    if (!fw__grid_in_chars(g->cells[tr * g->cols + tc], walkable)) return 0;

    const int32_t n = g->cols * g->rows;
    int32_t *cost = malloc((size_t)n * sizeof *cost);
    int32_t *from = malloc((size_t)n * sizeof *from);
    if (!cost || !from) { free(cost); free(from); return -1; }
    for (int32_t i = 0; i < n; i++) { cost[i] = INT32_MAX; from[i] = -1; }

    const FwGridShape *S = g->shape;
    const int32_t dirs = S->directions(diag);
    const int32_t start = fr * g->cols + fc, goal = tr * g->cols + tc;
    bool found = false, broke = false;

    H->n = 0;
    cost[start] = 0;
    heap_push(H, S->estimate(fc, fr, tc, tr, diag), start);
    while (H->n > 0 && !broke) {
        Node cur = heap_pop(H);
        int32_t c = cur.idx % g->cols, r = cur.idx / g->cols;
        if (cur.f - S->estimate(c, r, tc, tr, diag) > cost[cur.idx]) continue;   /* entrada vieja */
        if (cur.idx == goal) { found = true; break; }
        for (int d = 0; d < dirs; d++) {
            int32_t nc, nr;
            S->neighbor(c, r, d, &nc, &nr);
            if (!fw__grid_inside(g, nc, nr) || !fw__grid_in_chars(g->cells[nr * g->cols + nc], walkable)) continue;
            if (S->corner_cut(d) && (!fw__grid_in_chars(g->cells[r * g->cols + nc], walkable) ||      /* sin cortar */
                           !fw__grid_in_chars(g->cells[nr * g->cols + c], walkable))) continue; /* esquinas  */
            int32_t ni = nr * g->cols + nc;
            int32_t nuevo = cost[cur.idx] + S->step_cost(d) * fw__grid_cost(g, g->cells[ni]);
            if (nuevo < cost[ni]) {
                cost[ni] = nuevo;
                from[ni] = cur.idx;
                if (!heap_push(H, nuevo + S->estimate(nc, nr, tc, tr, diag), ni)) { broke = true; break; }
            }
        }
    }

    int32_t len = broke ? -1 : 0;
    if (found) {
        for (int32_t i = goal; i != start; i = from[i]) len++;
        int32_t *p = malloc((size_t)len * 2 * sizeof *p);
        if (p) {
            int32_t k = len;
            for (int32_t i = goal; i != start; i = from[i]) {
                k--;
                p[2 * k] = i % g->cols;
                p[2 * k + 1] = i / g->cols;
            }
            *path = p;
            *cost10 = cost[goal];
        } else {
            len = -1;
        }
    }
    free(cost);
    free(from);
    return len;
}

FW_API int32_t FW_CALL fw_grid_find_path(FwGrid grid, int32_t fc, int32_t fr, int32_t tc, int32_t tr,
                                         const char *walkable, FwBool diagonal)
{
    g_path_len = 0;
    g_path_cost = 0;
    Grid *g = get(grid, "fw_grid_find_path");
    if (!g) return 0;
    int32_t *p, cost10;
    int32_t len = fw__grid_astar(g, fc, fr, tc, tr, walkable, diagonal != 0, &g_heap, &p, &cost10);
    if (len < 0) { fw__set_error("fw_grid_find_path: sin memoria"); return 0; }
    if (len == 0) return 0;
    free(g_path);
    g_path = p;
    g_path_len = len;
    g_path_cost = (float)cost10 / 10.0f;
    if (!fill_path_acc(g, fc, fr)) { g_path_len = 0; fw__set_error("fw_grid_find_path: sin memoria"); }
    return g_path_len;
}

/* Costo acumulado de cada paso del ultimo camino (que sale de fc, fr);
 * false sin memoria */
static bool fill_path_acc(const Grid *g, int32_t fc, int32_t fr)
{
    float *acc = realloc(g_path_acc, (size_t)(g_path_len > 0 ? g_path_len : 1) * sizeof *acc);
    if (!acc) return false;
    g_path_acc = acc;
    const FwGridShape *S = g->shape;
    int32_t pc = fc, pr = fr, dirs = S->directions(true);
    float total = 0;
    for (int32_t k = 0; k < g_path_len; k++) {
        int32_t c = g_path[2 * k], r = g_path[2 * k + 1], step = 10;
        for (int32_t d = 0; d < dirs; d++) {
            int32_t nc, nr;
            S->neighbor(pc, pr, d, &nc, &nr);
            if (nc == c && nr == r) { step = S->step_cost(d); break; }
        }
        total += (float)(step * fw__grid_cost(g, g->cells[r * g->cols + c])) / 10.0f;
        acc[k] = total;
        pc = c;
        pr = r;
    }
    return true;
}

/* Igual que fw_grid_find_path, pero con HPA* (fw_grid_hpa.c) */
FW_API int32_t FW_CALL fw_grid_find_path_fast(FwGrid grid, int32_t fc, int32_t fr, int32_t tc, int32_t tr,
                                              const char *walkable, FwBool diagonal)
{
    g_path_len = 0;
    g_path_cost = 0;
    Grid *g = get(grid, "fw_grid_find_path_fast");
    if (!g || !walkable) return 0;
    if (!inside(g, fc, fr) || !inside(g, tc, tr)) return 0;
    if (fc == tc && fr == tr) return 0;
    if (!fw__grid_in_chars(g->cells[tr * g->cols + tc], walkable)) return 0;
    const int32_t *p;
    int32_t cost10, n = fw__hpa_find(g, fr * g->cols + fc, tr * g->cols + tc, walkable, diagonal != 0, &p, &cost10);
    if (n < 0) { fw__set_error("fw_grid_find_path_fast: sin memoria"); return 0; }
    if (n == 0) return 0;
    int32_t *q = realloc(g_path, (size_t)n * 2 * sizeof *q);
    if (!q) { fw__set_error("fw_grid_find_path_fast: sin memoria"); return 0; }
    g_path = q;
    memcpy(g_path, p, (size_t)n * 2 * sizeof *p);
    g_path_len = n;
    g_path_cost = (float)cost10 / 10.0f;
    if (!fill_path_acc(g, fc, fr)) { g_path_len = 0; fw__set_error("fw_grid_find_path_fast: sin memoria"); }
    return g_path_len;
}

FW_API void FW_CALL fw_grid_prepare_paths(FwGrid grid, const char *walkable, FwBool diagonal)
{
    Grid *g = get(grid, "fw_grid_prepare_paths");
    if (g && walkable && !fw__hpa_prepare(g, walkable, diagonal != 0)) fw__set_error("fw_grid_prepare_paths: sin memoria");
}

FW_API void FW_CALL fw_grid_set_cluster_size(FwGrid grid, int32_t cells)
{
    Grid *g = get(grid, "fw_grid_set_cluster_size");
    if (!g) return;
    if (cells < 4 || cells > 64) { fw__set_error("fw_grid_set_cluster_size: va de 4 a 64 (%d)", (int)cells); return; }
    g->cluster_size = cells;
}

/* ==== Partidas: el mapa adentro de un FwData ================================= */
static void key(char *out, size_t n, const char *base, const char *k) { snprintf(out, n, "%s.%s", base, k); }

FW_API FwBool FW_CALL fw_grid_to_data(FwGrid grid, FwData data, const char *path)
{
    Grid *g = get(grid, "fw_grid_to_data");
    if (!g) return FW_FALSE;
    if (!path || !*path) { fw__set_error("fw_grid_to_data: falta el camino"); return FW_FALSE; }
    fw_data_set_object(data, path);
    if (fw_data_type(data, path) != FW_DATA_OBJECT) return FW_FALSE;        /* FwData invalido */
    char k[320];
    key(k, sizeof k, path, "cols");     fw_data_set_number(data, k, g->cols);
    key(k, sizeof k, path, "rows");     fw_data_set_number(data, k, g->rows);
    key(k, sizeof k, path, "shape");    fw_data_set_number(data, k, g->shape->id);
    key(k, sizeof k, path, "cell_w");   fw_data_set_number(data, k, g->cw);
    key(k, sizeof k, path, "cell_h");   fw_data_set_number(data, k, g->ch);
    key(k, sizeof k, path, "origin_x"); fw_data_set_number(data, k, g->ox);
    key(k, sizeof k, path, "origin_y"); fw_data_set_number(data, k, g->oy);
    const bool as_text = fw__rle_chars_ok(g->cells, g->cols * g->rows);   /* mapa de caracteres: mas corto */
    char *cells = as_text ? fw__rle_encode_chars(g->cells, g->cols * g->rows) : fw__rle_encode(g->cells, g->cols * g->rows);
    int32_t costs[256];
    for (int32_t i = 0; i < 256; i++) costs[i] = g->cost[i];
    char *ctext = fw__rle_encode(costs, 256);
    if (!cells || !ctext) { free(cells); free(ctext); fw__set_error("fw_grid_to_data: sin memoria"); return FW_FALSE; }
    key(k, sizeof k, path, as_text ? "text" : "cells"); fw_data_set_text(data, k, cells);
    key(k, sizeof k, path, "costs"); fw_data_set_text(data, k, ctext);
    free(cells); free(ctext);
    return FW_TRUE;
}

FW_API FwGrid FW_CALL fw_grid_from_data(FwData data, const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path || !*path) { fw__set_error("fw_grid_from_data: falta el camino"); return FW_NONE; }
    char k[320];
    key(k, sizeof k, path, "cols"); int32_t cols = (int32_t)fw_data_get_number(data, k, 0);
    key(k, sizeof k, path, "rows"); int32_t rows = (int32_t)fw_data_get_number(data, k, 0);
    if (cols <= 0 || rows <= 0 || cols > 16384 || rows > 16384) { fw__set_error("fw_grid_from_data: no hay un mapa en '%s'", path); return FW_NONE; }
    Grid *g = alloc_grid(cols, rows);
    if (!g) { fw__set_error("fw_grid_from_data: sin memoria"); return FW_NONE; }
    char kt[320];
    key(k, sizeof k, path, "cells");
    key(kt, sizeof kt, path, "text");
    int32_t got = fw_data_has(data, kt) ? fw__rle_decode_chars(fw_data_get_text(data, kt, ""), g->cells, cols * rows)
                                        : fw__rle_decode(fw_data_get_text(data, k, ""), g->cells, cols * rows);
    if (got != cols * rows) {
        destroy_grid(g);
        fw__set_error("fw_grid_from_data: las casillas de '%s' estan incompletas o rotas", path);
        return FW_NONE;
    }
    int32_t costs[256];
    key(k, sizeof k, path, "costs");
    if (fw__rle_decode(fw_data_get_text(data, k, ""), costs, 256) == 256)
        for (int32_t i = 0; i < 256; i++) g->cost[i] = (uint16_t)(costs[i] < 0 ? 0 : costs[i] > 1000 ? 1000 : costs[i]);
    key(k, sizeof k, path, "shape");
    const FwGridShape *shape = fw__grid_shape_by_id((int32_t)fw_data_get_number(data, k, FW_GRID_SQUARE));
    if (shape) { g->shape = shape; g->cw = shape->default_w; g->ch = shape->default_h; }
    key(k, sizeof k, path, "cell_w"); float cw = (float)fw_data_get_number(data, k, 0);
    key(k, sizeof k, path, "cell_h"); float ch = (float)fw_data_get_number(data, k, 0);
    if (cw > 0 && ch > 0) { g->cw = cw; g->ch = ch; g->size_set = true; }
    key(k, sizeof k, path, "origin_x"); g->ox = (float)fw_data_get_number(data, k, 0);
    key(k, sizeof k, path, "origin_y"); g->oy = (float)fw_data_get_number(data, k, 0);
    return wrap(g);
}

FW_API int32_t FW_CALL fw_path_col(int32_t step) { return step >= 0 && step < g_path_len ? g_path[2 * step] : -1; }
FW_API int32_t FW_CALL fw_path_row(int32_t step) { return step >= 0 && step < g_path_len ? g_path[2 * step + 1] : -1; }
FW_API float   FW_CALL fw_path_cost(void) { return g_path_cost; }
FW_API float   FW_CALL fw_path_step_cost(int32_t step) { return step >= 0 && step < g_path_len ? g_path_acc[step] : 0; }

FW_API int32_t FW_CALL fw_path_steps_within(float points)
{
    int32_t n = 0;
    while (n < g_path_len && g_path_acc[n] <= points + 1e-4f) n++;
    return n;
}

/* ==== Costos y alcance (Dijkstra) ============================================ */
FW_API void FW_CALL fw_grid_set_cost(FwGrid grid, const char *chars, int32_t cost)
{
    Grid *g = get(grid, "fw_grid_set_cost");
    if (!g || !chars) return;
    if (cost < 1 || cost > 1000) { fw__set_error("fw_grid_set_cost: costo invalido (%d), va de 1 a 1000", (int)cost); return; }
    for (const unsigned char *p = (const unsigned char *)chars; *p; p++) g->cost[*p] = (uint16_t)cost;
    fw__grid_touch(g);
}

FW_API int32_t FW_CALL fw_grid_cost(FwGrid grid, int32_t col, int32_t row)
{
    Grid *g = get(grid, "fw_grid_cost");
    return g && inside(g, col, row) ? fw__grid_cost(g, g->cells[row * g->cols + col]) : 0;
}

FW_API int32_t FW_CALL fw_grid_reach(FwGrid grid, int32_t col, int32_t row, float max_cost,
                                     const char *walkable, FwBool diagonal)
{
    R.n = 0;
    Grid *g = get(grid, "fw_grid_reach");
    if (!g || !inside(g, col, row)) return 0;
    const int32_t n = g->cols * g->rows;
    if (R.cols * R.rows != n) {
        int32_t *c = realloc(R.cost, (size_t)n * sizeof *c), *l = c ? realloc(R.list, (size_t)n * 2 * sizeof *l) : NULL;
        if (c) R.cost = c;
        if (!c || !l) { R.cols = R.rows = 0; fw__set_error("fw_grid_reach: sin memoria"); return 0; }
        R.list = l;
    }
    R.cols = g->cols; R.rows = g->rows;
    for (int32_t i = 0; i < n; i++) R.cost[i] = -1;
    const FwGridShape *S = g->shape;
    const int32_t dirs = S->directions(diagonal != 0), limit = (int32_t)(max_cost * 10.0f + 0.5f);
    const int32_t start = row * g->cols + col;
    g_heap.n = 0;
    R.cost[start] = 0;
    heap_push(&g_heap, 0, start);
    while (g_heap.n > 0) {
        Node cur = heap_pop(&g_heap);
        if (cur.f > R.cost[cur.idx]) continue;
        int32_t c = cur.idx % g->cols, r = cur.idx / g->cols;
        for (int32_t d = 0; d < dirs; d++) {
            int32_t nc, nr;
            S->neighbor(c, r, d, &nc, &nr);
            if (!inside(g, nc, nr) || !fw__grid_in_chars(g->cells[nr * g->cols + nc], walkable)) continue;
            if (S->corner_cut(d) && (!fw__grid_in_chars(g->cells[r * g->cols + nc], walkable) ||
                                     !fw__grid_in_chars(g->cells[nr * g->cols + c], walkable))) continue;
            int32_t ni = nr * g->cols + nc, nuevo = cur.f + S->step_cost(d) * fw__grid_cost(g, g->cells[ni]);
            if (nuevo > limit || (R.cost[ni] >= 0 && nuevo >= R.cost[ni])) continue;
            R.cost[ni] = nuevo;
            if (!heap_push(&g_heap, nuevo, ni)) { fw__set_error("fw_grid_reach: sin memoria"); g_heap.n = 0; break; }
        }
    }
    for (int32_t i = 0; i < n; i++)
        if (R.cost[i] > 0 || (R.cost[i] == 0 && i != start)) { R.list[2 * R.n] = i % g->cols; R.list[2 * R.n + 1] = i / g->cols; R.n++; }
    return R.n;
}

FW_API int32_t FW_CALL fw_reach_col(int32_t i) { return i >= 0 && i < R.n ? R.list[2 * i] : -1; }
FW_API int32_t FW_CALL fw_reach_row(int32_t i) { return i >= 0 && i < R.n ? R.list[2 * i + 1] : -1; }
FW_API float FW_CALL fw_reach_cost(int32_t col, int32_t row)
{
    if (col < 0 || row < 0 || col >= R.cols || row >= R.rows || R.cost[row * R.cols + col] < 0) return -1;
    return (float)R.cost[row * R.cols + col] / 10.0f;
}
FW_API FwBool FW_CALL fw_reach_contains(int32_t col, int32_t row) { return fw_reach_cost(col, row) > 0; }

/* ==== Forma y lugar en el mundo ============================================ */
FW_API void FW_CALL fw_grid_set_shape(FwGrid grid, int32_t shape)
{
    Grid *g = get(grid, "fw_grid_set_shape");
    if (!g) return;
    const FwGridShape *s = fw__grid_shape_by_id(shape);
    if (!s) { fw__set_error("fw_grid_set_shape: forma invalida (%d): FW_GRID_SQUARE, FW_GRID_HEX o FW_GRID_ISO", (int)shape); return; }
    g->shape = s;
    fw__hpa_free(g->hpa); g->hpa = NULL;          /* otros vecinos: los caminos rapidos se rehacen */
    if (!g->size_set) { g->cw = s->default_w; g->ch = s->default_h; }
}

FW_API int32_t FW_CALL fw_grid_shape(FwGrid grid)
{
    Grid *g = get(grid, "fw_grid_shape");
    return g ? g->shape->id : FW_GRID_SQUARE;
}

FW_API void FW_CALL fw_grid_set_cell_size(FwGrid grid, float w, float h)
{
    Grid *g = get(grid, "fw_grid_set_cell_size");
    if (!g) return;
    if (w <= 0 || h <= 0) { fw__set_error("fw_grid_set_cell_size: tamano invalido"); return; }
    g->cw = w; g->ch = h; g->size_set = true;
}

FW_API void FW_CALL fw_grid_set_origin(FwGrid grid, float x, float y)
{
    Grid *g = get(grid, "fw_grid_set_origin");
    if (g) { g->ox = x; g->oy = y; }
}

FW_API float FW_CALL fw_grid_cell_x(FwGrid grid, int32_t col, int32_t row)
{
    Grid *g = get(grid, "fw_grid_cell_x");
    float x = 0, y = 0;
    if (g) g->shape->center(g, col, row, &x, &y);
    return x;
}

FW_API float FW_CALL fw_grid_cell_y(FwGrid grid, int32_t col, int32_t row)
{
    Grid *g = get(grid, "fw_grid_cell_y");
    float x = 0, y = 0;
    if (g) g->shape->center(g, col, row, &x, &y);
    return y;
}

FW_API int32_t FW_CALL fw_grid_col_at(FwGrid grid, float x, float y)
{
    Grid *g = get(grid, "fw_grid_col_at");
    int32_t c = -1, r = -1;
    if (g) g->shape->cell_at(g, x, y, &c, &r);
    return c;
}

FW_API int32_t FW_CALL fw_grid_row_at(FwGrid grid, float x, float y)
{
    Grid *g = get(grid, "fw_grid_row_at");
    int32_t c = -1, r = -1;
    if (g) g->shape->cell_at(g, x, y, &c, &r);
    return r;
}

static float mouse_wx(void) { return fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y()); }
static float mouse_wy(void) { return fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y()); }
FW_API int32_t FW_CALL fw_grid_mouse_col(FwGrid grid) { return fw_grid_col_at(grid, mouse_wx(), mouse_wy()); }
FW_API int32_t FW_CALL fw_grid_mouse_row(FwGrid grid) { return fw_grid_row_at(grid, mouse_wx(), mouse_wy()); }

FW_API int32_t FW_CALL fw_grid_directions(FwGrid grid)
{
    Grid *g = get(grid, "fw_grid_directions");
    return g ? g->shape->directions(false) : 0;
}

FW_API int32_t FW_CALL fw_grid_neighbor_col(FwGrid grid, int32_t col, int32_t row, int32_t dir)
{
    Grid *g = get(grid, "fw_grid_neighbor_col");
    int32_t c = col, r = row;
    if (g) g->shape->neighbor(col, row, dir, &c, &r);
    return c;
}

FW_API int32_t FW_CALL fw_grid_neighbor_row(FwGrid grid, int32_t col, int32_t row, int32_t dir)
{
    Grid *g = get(grid, "fw_grid_neighbor_row");
    int32_t c = col, r = row;
    if (g) g->shape->neighbor(col, row, dir, &c, &r);
    return r;
}

FW_API int32_t FW_CALL fw_grid_distance(FwGrid grid, int32_t col1, int32_t row1, int32_t col2, int32_t row2)
{
    Grid *g = get(grid, "fw_grid_distance");
    return g ? g->shape->distance(col1, row1, col2, row2) : 0;
}

/* Linea recta de casilla a casilla (la de la forma del mapa): se ve si
 * ninguna casilla del medio tapa. Las puntas no cuentan: un monstruo parado
 * en una puerta ve al jugador. */
FW_API FwBool FW_CALL fw_grid_can_see(FwGrid grid, int32_t col1, int32_t row1,
                                      int32_t col2, int32_t row2, const char *blockers)
{
    Grid *g = get(grid, "fw_grid_can_see");
    if (!g) return FW_FALSE;
    if (!fw__grid_inside(g, col1, row1) || !fw__grid_inside(g, col2, row2)) return FW_FALSE;
    int32_t n = g->shape->distance(col1, row1, col2, row2) + 1;
    int32_t local[2 * 256], *line = n <= 256 ? local : malloc((size_t)n * 2 * sizeof *line);
    if (!line) { fw__set_error("fw_grid_can_see: sin memoria"); return FW_FALSE; }
    int32_t k = g->shape->line(col1, row1, col2, row2, line, n);
    bool ve = true;
    for (int32_t i = 1; i + 1 < k && ve; i++) {
        int32_t c = line[2 * i], r = line[2 * i + 1];
        ve = fw__grid_inside(g, c, r) && !fw__grid_in_chars(g->cells[r * g->cols + c], blockers);
    }
    if (line != local) free(line);
    return ve;
}

/* ==== Dibujo ================================================================== */
#define B (fw__ctx.backend)

void fw__grid_fill(const Grid *g, const int32_t *cells, int32_t count, FwColor color)
{
    enum { BATCH = 256 };
    float tri[BATCH * (FW_GRID_MAX_CORNERS - 2) * 6], xy[FW_GRID_MAX_CORNERS * 2];
    int32_t nv = 0;
    FW_BEFORE_DRAW();
    for (int32_t i = 0; i < count; i++) {
        int32_t n = g->shape->corners(g, cells[2 * i], cells[2 * i + 1], xy);
        for (int32_t k = 0; k < 2 * n; k += 2) fw__cam_apply(&xy[k], &xy[k + 1]);
        for (int32_t k = 1; k + 1 < n; k++) {                       /* abanico */
            float *t = &tri[nv * 2];
            t[0] = xy[0]; t[1] = xy[1];
            t[2] = xy[2 * k]; t[3] = xy[2 * k + 1];
            t[4] = xy[2 * k + 2]; t[5] = xy[2 * k + 3];
            nv += 3;
        }
        if (nv + (FW_GRID_MAX_CORNERS - 2) * 3 > BATCH * (FW_GRID_MAX_CORNERS - 2) * 3 || i == count - 1) {
            B->render->triangles(B->self, tri, nv, color);
            nv = 0;
        }
    }
}

FW_API void FW_CALL fw_grid_draw_cell(FwGrid grid, int32_t col, int32_t row, FwColor color, FwBool filled)
{
    Grid *g = get(grid, "fw_grid_draw_cell");
    if (!g) return;
    if (filled) { int32_t cell[2] = { col, row }; fw__grid_fill(g, cell, 1, color); return; }
    float xy[FW_GRID_MAX_CORNERS * 2];
    int32_t n = g->shape->corners(g, col, row, xy);
    for (int32_t k = 0; k < n; k++) {
        int32_t j = (k + 1) % n;
        fw_draw_line(xy[2 * k], xy[2 * k + 1], xy[2 * j], xy[2 * j + 1], color);
    }
}

void fw__grid_view(const Grid *g, int32_t *c0, int32_t *r0, int32_t *c1, int32_t *r1)
{
    float sw = (float)fw_screen_width(), sh = (float)fw_screen_height();
    float px[4] = { 0, sw, 0, sw }, py[4] = { 0, 0, sh, sh };
    int32_t minc = INT32_MAX, minr = INT32_MAX, maxc = INT32_MIN, maxr = INT32_MIN;
    for (int i = 0; i < 4; i++) {
        float wx = px[i], wy = py[i];
        if (fw__cam_active()) { wx = fw_screen_to_world_x(px[i], py[i]); wy = fw_screen_to_world_y(px[i], py[i]); }
        int32_t c, r;
        g->shape->cell_at(g, wx, wy, &c, &r);
        if (c < minc) minc = c;
        if (c > maxc) maxc = c;
        if (r < minr) minr = r;
        if (r > maxr) maxr = r;
    }
    *c0 = minc - 1 < 0 ? 0 : minc - 1;
    *r0 = minr - 1 < 0 ? 0 : minr - 1;
    *c1 = maxc + 1 >= g->cols ? g->cols - 1 : maxc + 1;
    *r1 = maxr + 1 >= g->rows ? g->rows - 1 : maxr + 1;
}

/* ==== Colores, dibujo de todo el mapa y caja en el mundo ====================== */
FW_API void FW_CALL fw_grid_set_color(FwGrid grid, const char *chars, FwColor color)
{
    Grid *g = get(grid, "fw_grid_set_color");
    if (!g || !chars) return;
    for (const unsigned char *p = (const unsigned char *)chars; *p; p++) g->color[*p] = color;
}

/* Tramos (col, fila, largo) de una grilla cuadrada, rellenos */
static void fill_runs(const Grid *g, const int32_t *runs, int32_t count, FwColor color)
{
    enum { BATCH = 512 };
    float tri[BATCH * 12];
    int32_t nv = 0;
    FW_BEFORE_DRAW();
    for (int32_t i = 0; i < count; i++) {
        float x0 = g->ox + (float)runs[3 * i] * g->cw, y0 = g->oy + (float)runs[3 * i + 1] * g->ch;
        float x1 = x0 + (float)runs[3 * i + 2] * g->cw, y1 = y0 + g->ch;
        float q[8] = { x0, y0, x1, y0, x1, y1, x0, y1 };
        for (int k = 0; k < 8; k += 2) fw__cam_apply(&q[k], &q[k + 1]);
        float *t = &tri[nv * 2];
        t[0] = q[0]; t[1] = q[1]; t[2] = q[2]; t[3] = q[3]; t[4] = q[4]; t[5] = q[5];
        t[6] = q[0]; t[7] = q[1]; t[8] = q[4]; t[9] = q[5]; t[10] = q[6]; t[11] = q[7];
        nv += 6;
        if (nv == BATCH * 6 || i == count - 1) { B->render->triangles(B->self, tri, nv, color); nv = 0; }
    }
}

FW_API void FW_CALL fw_grid_draw(FwGrid grid)
{
    Grid *g = get(grid, "fw_grid_draw");
    if (!g) return;
    int32_t c0, r0, c1, r1;
    fw__grid_view(g, &c0, &r0, &c1, &r1);
    if (c1 < c0 || r1 < r0) return;
    static int32_t *cells;
    static int32_t cap;
    int32_t need = (c1 - c0 + 1) * (r1 - r0 + 1) * 3;
    if (need > cap) {
        int32_t *p = realloc(cells, (size_t)need * sizeof *p);
        if (!p) { fw__set_error("fw_grid_draw: sin memoria"); return; }
        cells = p; cap = need;
    }
    bool used[256] = { false };
    for (int32_t r = r0; r <= r1; r++)
        for (int32_t c = c0; c <= c1; c++) {
            int32_t v = g->cells[r * g->cols + c];
            if (v >= 0 && v < 256 && g->color[v]) used[v] = true;
        }
    const bool square = g->shape == &fw__grid_square;
    for (int32_t v = 0; v < 256; v++) {                    /* una tanda por color */
        if (!used[v]) continue;
        int32_t n = 0;
        if (square) {                                       /* iguales seguidas en la fila: un solo rectangulo */
            for (int32_t r = r0; r <= r1; r++) {
                const int32_t *row = &g->cells[r * g->cols];
                for (int32_t c = c0; c <= c1; c++) {
                    if (row[c] != v) continue;
                    int32_t s = c;
                    while (c + 1 <= c1 && row[c + 1] == v) c++;
                    cells[3 * n] = s; cells[3 * n + 1] = r; cells[3 * n + 2] = c - s + 1; n++;
                }
            }
            fill_runs(g, cells, n, g->color[v]);
            continue;
        }
        for (int32_t r = r0; r <= r1; r++)
            for (int32_t c = c0; c <= c1; c++)
                if (g->cells[r * g->cols + c] == v) { cells[2 * n] = c; cells[2 * n + 1] = r; n++; }
        fw__grid_fill(g, cells, n, g->color[v]);
    }
}

float fw__grid_row_height(const Grid *g) { return g->ch * g->shape->row_height; }

void fw__grid_bounds(const Grid *g, float *x, float *y, float *w, float *h)
{
    float minx = 1e30f, miny = 1e30f, maxx = -1e30f, maxy = -1e30f, xy[FW_GRID_MAX_CORNERS * 2];
    int32_t cs[2] = { 0, g->cols - 1 }, rs[4] = { 0, g->rows > 1 ? 1 : 0, g->rows - 1, g->rows > 1 ? g->rows - 2 : 0 };
    for (int i = 0; i < 2; i++)
        for (int k = 0; k < 4; k++) {
            int32_t n = g->shape->corners(g, cs[i], rs[k], xy);
            for (int32_t p = 0; p < n; p++) {
                if (xy[2 * p] < minx) minx = xy[2 * p];
                if (xy[2 * p] > maxx) maxx = xy[2 * p];
                if (xy[2 * p + 1] < miny) miny = xy[2 * p + 1];
                if (xy[2 * p + 1] > maxy) maxy = xy[2 * p + 1];
            }
        }
    *x = minx; *y = miny; *w = maxx - minx; *h = maxy - miny;
}

FW_API float FW_CALL fw_grid_world_width(FwGrid grid)
{
    Grid *g = get(grid, "fw_grid_world_width");
    float x, y, w = 0, h = 0;
    if (g) fw__grid_bounds(g, &x, &y, &w, &h);
    return w;
}

FW_API float FW_CALL fw_grid_world_height(FwGrid grid)
{
    Grid *g = get(grid, "fw_grid_world_height");
    float x, y, w = 0, h = 0;
    if (g) fw__grid_bounds(g, &x, &y, &w, &h);
    return h;
}

/* ==== Zonas ===================================================================== */
FW_API FwBool FW_CALL fw_grid_area_is(FwGrid grid, int32_t col, int32_t row, int32_t w, int32_t h, const char *chars)
{
    Grid *g = get(grid, "fw_grid_area_is");
    if (!g || w <= 0 || h <= 0) return FW_FALSE;
    for (int32_t r = row; r < row + h; r++)
        for (int32_t c = col; c < col + w; c++)
            if (!inside(g, c, r) || !fw__grid_in_chars(g->cells[r * g->cols + c], chars)) return FW_FALSE;
    return FW_TRUE;
}

/* Vista previa de un edificio: cada casilla verde si se puede, roja si no */
FW_API FwBool FW_CALL fw_grid_draw_footprint(FwGrid grid, int32_t col, int32_t row, int32_t w, int32_t h,
                                             const char *chars, FwColor ok, FwColor bad)
{
    Grid *g = get(grid, "fw_grid_draw_footprint");
    if (!g || w <= 0 || h <= 0) return FW_FALSE;
    bool all = true;
    for (int32_t r = row; r < row + h; r++)
        for (int32_t c = col; c < col + w; c++) {
            bool fits = inside(g, c, r) && fw__grid_in_chars(g->cells[r * g->cols + c], chars);
            all = all && fits;
            int32_t cell[2] = { c, r };
            fw__grid_fill(g, cell, 1, fits ? ok : bad);
        }
    return all;
}

FW_API void FW_CALL fw_grid_fill_area(FwGrid grid, int32_t col, int32_t row, int32_t w, int32_t h, int32_t value)
{
    Grid *g = get(grid, "fw_grid_fill_area");
    if (!g) return;
    for (int32_t r = row; r < row + h; r++)
        for (int32_t c = col; c < col + w; c++)
            if (inside(g, c, r)) g->cells[r * g->cols + c] = value;
    fw__grid_touch(g);
}
