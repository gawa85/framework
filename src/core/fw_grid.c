/* fw_grid.c - Mapas de casillas (handles) y A* sobre ellos. */
#include "fw_grid_shape.h"
#include "fw_handles.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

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
    if (g && inside(g, col, row)) g->cells[row * g->cols + col] = value;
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

FW_API int32_t FW_CALL fw_grid_find_path(FwGrid grid, int32_t fc, int32_t fr, int32_t tc, int32_t tr,
                                         const char *walkable, FwBool diagonal)
{
    g_path_len = 0;
    Grid *g = get(grid, "fw_grid_find_path");
    if (!g) return 0;
    if (!inside(g, fc, fr) || !inside(g, tc, tr)) return 0;
    if (fc == tc && fr == tr) return 0;
    if (!fw__grid_in_chars(g->cells[tr * g->cols + tc], walkable)) return 0;

    const int32_t n = g->cols * g->rows;
    int32_t *cost = malloc((size_t)n * sizeof *cost);
    int32_t *from = malloc((size_t)n * sizeof *from);
    if (!cost || !from) { free(cost); free(from); fw__set_error("fw_grid_find_path: sin memoria"); return 0; }
    for (int32_t i = 0; i < n; i++) { cost[i] = INT32_MAX; from[i] = -1; }

    const FwGridShape *S = g->shape;
    const bool diag = diagonal != 0;
    const int32_t dirs = S->directions(diag);
    const int32_t start = fr * g->cols + fc, goal = tr * g->cols + tc;
    bool found = false;

    heap_n = 0;
    cost[start] = 0;
    heap_push(S->estimate(fc, fr, tc, tr, diag), start);
    while (heap_n > 0) {
        Node cur = heap_pop();
        int32_t c = cur.idx % g->cols, r = cur.idx / g->cols;
        if (cur.f - S->estimate(c, r, tc, tr, diag) > cost[cur.idx]) continue;   /* entrada vieja */
        if (cur.idx == goal) { found = true; break; }
        for (int d = 0; d < dirs; d++) {
            int32_t nc, nr;
            S->neighbor(c, r, d, &nc, &nr);
            if (!inside(g, nc, nr) || !fw__grid_in_chars(g->cells[nr * g->cols + nc], walkable)) continue;
            if (S->corner_cut(d) && (!fw__grid_in_chars(g->cells[r * g->cols + nc], walkable) ||      /* sin cortar */
                           !fw__grid_in_chars(g->cells[nr * g->cols + c], walkable))) continue; /* esquinas  */
            int32_t ni = nr * g->cols + nc, nuevo = cost[cur.idx] + S->step_cost(d);
            if (nuevo < cost[ni]) {
                cost[ni] = nuevo;
                from[ni] = cur.idx;
                if (!heap_push(nuevo + S->estimate(nc, nr, tc, tr, diag), ni)) {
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

/* ==== Forma y lugar en el mundo ============================================ */
FW_API void FW_CALL fw_grid_set_shape(FwGrid grid, int32_t shape)
{
    Grid *g = get(grid, "fw_grid_set_shape");
    if (!g) return;
    if (shape != FW_GRID_SQUARE && shape != FW_GRID_HEX) { fw__set_error("fw_grid_set_shape: forma invalida (%d)", (int)shape); return; }
    g->shape = shape == FW_GRID_HEX ? &fw__grid_hex : &fw__grid_square;
    if (!g->size_set) { g->cw = shape == FW_GRID_HEX ? 28.0f : 32.0f; g->ch = 32; }
}

FW_API int32_t FW_CALL fw_grid_shape(FwGrid grid)
{
    Grid *g = get(grid, "fw_grid_shape");
    return g && g->shape == &fw__grid_hex ? FW_GRID_HEX : FW_GRID_SQUARE;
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
        if (nv + (FW_GRID_MAX_CORNERS - 2) * 3 > BATCH * 3 || i == count - 1) {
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
