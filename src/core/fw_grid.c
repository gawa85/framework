/* fw_grid.c - Mapas de casillas (handles) y A* sobre ellos. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <stdlib.h>
#include <string.h>

typedef struct Grid {
    int32_t  cols, rows;
    int32_t *cells;
} Grid;

static FwPool   g_pool;
static int32_t *g_path;           /* ultimo camino: pares col,fila */
static int32_t  g_path_len;
typedef struct { int32_t f, idx; } Node;  /* cola de prioridad de A* (abajo) */
static Node    *heap;
static int32_t  heap_n, heap_cap;

static void destroy_grid(void *item) { Grid *g = item; free(g->cells); free(g); }

static bool grid_init(void) { fw__pool_init(&g_pool); g_path = NULL; g_path_len = 0; return true; }
static void grid_shutdown(void)
{
    fw__pool_clear(&g_pool, destroy_grid);
    free(g_path); g_path = NULL; g_path_len = 0;
    free(heap); heap = NULL; heap_n = heap_cap = 0;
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
    Grid *g = malloc(sizeof *g);
    if (!g) return NULL;
    g->cols = cols; g->rows = rows;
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
    void *data = fw__ctx.backend->platform->load_file(fw__ctx.backend->self, path, &size);
    if (!data) { fw__set_error("fw_grid_load: no se pudo leer '%s'", path); return FW_NONE; }
    char *text = malloc(size + 1);
    FwGrid h = FW_NONE;
    if (text) {
        memcpy(text, data, size);
        text[size] = '\0';
        h = fw_grid_from_text(text);
        free(text);
    }
    fw__ctx.backend->platform->free_file(fw__ctx.backend->self, data);
    return h;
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
    if (g && inside(g, col, row)) g->cells[row * g->cols + col] = value;
}

static bool in_chars(int32_t v, const char *chars)
{
    if (!chars || v <= 0 || v > 255) return false;
    for (const unsigned char *p = (const unsigned char *)chars; *p; p++)
        if (*p == v) return true;
    return false;
}

FW_API FwBool FW_CALL fw_grid_is(FwGrid grid, int32_t col, int32_t row, const char *chars)
{
    Grid *g = get(grid, "fw_grid_is");
    return g && inside(g, col, row) && in_chars(g->cells[row * g->cols + col], chars);
}

static int32_t find_cell(FwGrid grid, const char *chars, const char *fn)
{
    Grid *g = get(grid, fn);
    if (!g) return -1;
    for (int32_t i = 0; i < g->cols * g->rows; i++)
        if (in_chars(g->cells[i], chars)) return i;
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
static bool heap_push(int32_t f, int32_t idx)
{
    if (heap_n == heap_cap) {
        int32_t cap = heap_cap ? heap_cap * 2 : 1024;
        Node *n = realloc(heap, (size_t)cap * sizeof *n);
        if (!n) return false;
        heap = n; heap_cap = cap;
    }
    int32_t i = heap_n++;
    while (i > 0) {
        int32_t p = (i - 1) / 2;
        if (heap[p].f <= f) break;
        heap[i] = heap[p];
        i = p;
    }
    heap[i] = (Node){ f, idx };
    return true;
}

static Node heap_pop(void)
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

static int32_t heuristic(int32_t c, int32_t r, int32_t tc, int32_t tr, bool diag)
{
    int32_t dx = abs(c - tc), dy = abs(r - tr);
    if (!diag) return 10 * (dx + dy);
    return dx > dy ? 14 * dy + 10 * (dx - dy) : 14 * dx + 10 * (dy - dx);
}

FW_API int32_t FW_CALL fw_grid_find_path(FwGrid grid, int32_t fc, int32_t fr, int32_t tc, int32_t tr,
                                         const char *walkable, FwBool diagonal)
{
    g_path_len = 0;
    Grid *g = get(grid, "fw_grid_find_path");
    if (!g) return 0;
    if (!inside(g, fc, fr) || !inside(g, tc, tr)) return 0;
    if (fc == tc && fr == tr) return 0;
    if (!in_chars(g->cells[tr * g->cols + tc], walkable)) return 0;

    const int32_t n = g->cols * g->rows;
    int32_t *cost = malloc((size_t)n * sizeof *cost);
    int32_t *from = malloc((size_t)n * sizeof *from);
    if (!cost || !from) { free(cost); free(from); fw__set_error("fw_grid_find_path: sin memoria"); return 0; }
    for (int32_t i = 0; i < n; i++) { cost[i] = INT32_MAX; from[i] = -1; }

    static const int dc[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
    static const int dr[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
    const int dirs = diagonal ? 8 : 4;
    const int32_t start = fr * g->cols + fc, goal = tr * g->cols + tc;
    bool found = false;

    heap_n = 0;
    cost[start] = 0;
    heap_push(heuristic(fc, fr, tc, tr, diagonal), start);
    while (heap_n > 0) {
        Node cur = heap_pop();
        int32_t c = cur.idx % g->cols, r = cur.idx / g->cols;
        if (cur.f - heuristic(c, r, tc, tr, diagonal) > cost[cur.idx]) continue;   /* entrada vieja */
        if (cur.idx == goal) { found = true; break; }
        for (int d = 0; d < dirs; d++) {
            int32_t nc = c + dc[d], nr = r + dr[d];
            if (!inside(g, nc, nr) || !in_chars(g->cells[nr * g->cols + nc], walkable)) continue;
            if (d >= 4 && (!in_chars(g->cells[r * g->cols + nc], walkable) ||      /* sin cortar */
                           !in_chars(g->cells[nr * g->cols + c], walkable))) continue; /* esquinas  */
            int32_t ni = nr * g->cols + nc, nuevo = cost[cur.idx] + (d >= 4 ? 14 : 10);
            if (nuevo < cost[ni]) {
                cost[ni] = nuevo;
                from[ni] = cur.idx;
                if (!heap_push(nuevo + heuristic(nc, nr, tc, tr, diagonal), ni)) {
                    fw__set_error("fw_grid_find_path: sin memoria");
                    heap_n = 0;
                    break;
                }
            }
        }
    }

    if (found) {
        int32_t len = 0;
        for (int32_t i = goal; i != start; i = from[i]) len++;
        int32_t *p = realloc(g_path, (size_t)len * 2 * sizeof *p);
        if (p) {
            g_path = p;
            int32_t k = len;
            for (int32_t i = goal; i != start; i = from[i]) {
                k--;
                g_path[2 * k] = i % g->cols;
                g_path[2 * k + 1] = i / g->cols;
            }
            g_path_len = len;
        } else {
            fw__set_error("fw_grid_find_path: sin memoria");
        }
    }
    free(cost);
    free(from);
    return g_path_len;
}

FW_API int32_t FW_CALL fw_path_col(int32_t step) { return step >= 0 && step < g_path_len ? g_path[2 * step] : -1; }
FW_API int32_t FW_CALL fw_path_row(int32_t step) { return step >= 0 && step < g_path_len ? g_path[2 * step + 1] : -1; }
