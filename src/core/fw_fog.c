/* fw_fog.c - Niebla de guerra sobre un FwGrid.
 * SOLID: no sabe de cuadrados ni hexagonos; distancia, linea de vista y
 * contorno de las casillas los pide a la forma del mapa (FwGridShape). */
#include "fw_grid_shape.h"
#include "fw_handles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 512

typedef struct Fog {
    FwGrid   grid;
    int32_t  cols, rows;
    uint8_t *state;
    char     blockers[64];
    FwColor  hidden, seen;
    int32_t *vis, nvis, capvis;       /* casillas que se hicieron visibles (para fw_fog_begin) */
    bool     vis_all;                 /* la lista no alcanza: recorrer todo */
} Fog;

/* Visible + anotarla, asi fw_fog_begin no recorre todo el mapa */
static void mark_visible(Fog *f, int32_t i)
{
    if (f->state[i] == FW_FOG_VISIBLE) return;
    f->state[i] = FW_FOG_VISIBLE;
    if (f->vis_all) return;
    if (f->nvis == f->capvis) {
        int32_t cap = f->capvis ? f->capvis * 2 : 256;
        int32_t *n = realloc(f->vis, (size_t)cap * sizeof *n);
        if (!n) { f->vis_all = true; return; }
        f->vis = n; f->capvis = cap;
    }
    f->vis[f->nvis++] = i;
}

static FwPool g_pool;
static int32_t *g_cells;      /* lista de casillas para dibujar en tandas */
static int32_t  g_cells_cap;

static void free_fog(void *item) { Fog *f = item; free(f->state); free(f->vis); free(f); }
static bool fog_init(void) { fw__pool_init(&g_pool); g_cells = NULL; g_cells_cap = 0; return true; }
static void fog_shutdown(void) { fw__pool_clear(&g_pool, free_fog); free(g_cells); g_cells = NULL; g_cells_cap = 0; }
static void fog_debug_text(char *out, size_t size) { snprintf(out, size, "nieblas: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__fog_subsystem = {
    .name = "fog",
    .init = fog_init,
    .shutdown = fog_shutdown,
    .debug_text = fog_debug_text,
};

/* La niebla y su mapa (el mapa tiene que seguir vivo y del mismo tamano). */
static Fog *get(FwFog h, const Grid **grid, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Fog *f = fw__pool_get(&g_pool, h);
    if (!f) { fw__set_error("%s: niebla invalida (%u)", fn, (unsigned)h); return NULL; }
    if (grid) {
        *grid = fw__grid_peek(f->grid);
        if (!*grid || (*grid)->cols != f->cols || (*grid)->rows != f->rows) {
            fw__set_error("%s: el mapa de la niebla ya no existe", fn);
            return NULL;
        }
    }
    return f;
}

FW_API FwFog FW_CALL fw_fog_create(FwGrid grid)
{
    FW_CHECK_INIT(FW_NONE);
    const Grid *g = fw__grid_peek(grid);
    if (!g) { fw__set_error("fw_fog_create: mapa invalido (%u)", (unsigned)grid); return FW_NONE; }
    Fog *f = calloc(1, sizeof *f);
    if (f) f->state = calloc((size_t)g->cols * (size_t)g->rows, 1);
    if (!f || !f->state) { free(f); fw__set_error("fw_fog_create: sin memoria"); return FW_NONE; }
    f->grid = grid; f->cols = g->cols; f->rows = g->rows;
    f->hidden = 0x000000FF;
    f->seen = 0x0000008C;
    FwFog h = fw__pool_add(&g_pool, f);
    if (!h) { free_fog(f); fw__set_error("fw_fog_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_fog_free(FwFog h) { FW_CHECK_INIT_VOID(); Fog *f = fw__pool_remove(&g_pool, h); if (f) free_fog(f); }

FW_API void FW_CALL fw_fog_set_blockers(FwFog h, const char *chars)
{
    Fog *f = get(h, NULL, "fw_fog_set_blockers");
    if (f) snprintf(f->blockers, sizeof f->blockers, "%s", chars ? chars : "");
}

FW_API void FW_CALL fw_fog_begin(FwFog h)
{
    Fog *f = get(h, NULL, "fw_fog_begin");
    if (!f) return;
    if (f->vis_all) {
        for (int32_t i = 0; i < f->cols * f->rows; i++)
            if (f->state[i] == FW_FOG_VISIBLE) f->state[i] = FW_FOG_SEEN;
    } else {
        for (int32_t k = 0; k < f->nvis; k++)
            if (f->state[f->vis[k]] == FW_FOG_VISIBLE) f->state[f->vis[k]] = FW_FOG_SEEN;
    }
    f->nvis = 0;
    f->vis_all = false;
}

const uint8_t *fw__fog_states(FwFog h, int32_t cols, int32_t rows)
{
    Fog *f = fw__ctx.initialized ? fw__pool_get(&g_pool, h) : NULL;
    return f && f->cols == cols && f->rows == rows ? f->state : NULL;
}

void fw__fog_mark_all(FwFog h)              /* despues de cambiar estados en bloque */
{
    Fog *f = fw__ctx.initialized ? fw__pool_get(&g_pool, h) : NULL;
    if (f) f->vis_all = true;
}

static bool sight_clear(const Fog *f, const Grid *g, int32_t c0, int32_t r0, int32_t c1, int32_t r1)
{
    if (!f->blockers[0]) return true;
    int32_t line[MAX_LINE * 2];
    int32_t n = g->shape->line(c0, r0, c1, r1, line, MAX_LINE);
    for (int32_t i = 1; i < n - 1; i++) {                  /* ni el origen ni el destino */
        int32_t c = line[2 * i], r = line[2 * i + 1];
        if (fw__grid_inside(g, c, r) && fw__grid_in_chars(g->cells[r * g->cols + c], f->blockers)) return false;
    }
    return true;
}

FW_API void FW_CALL fw_fog_reveal(FwFog h, int32_t col, int32_t row, int32_t radius)
{
    const Grid *g;
    Fog *f = get(h, &g, "fw_fog_reveal");
    if (!f || radius < 0) return;
    if (radius > MAX_LINE - 2) radius = MAX_LINE - 2;
    for (int32_t r = row - radius; r <= row + radius; r++) {
        for (int32_t c = col - radius - 1; c <= col + radius + 1; c++) {
            if (!fw__grid_inside(g, c, r)) continue;
            if (g->shape->radius_distance(col, row, c, r) > (float)radius + 0.5f) continue;
            if (f->state[r * f->cols + c] == FW_FOG_VISIBLE) continue;
            if (sight_clear(f, g, col, row, c, r)) mark_visible(f, r * f->cols + c);
        }
    }
}

FW_API void FW_CALL fw_fog_reveal_all(FwFog h)
{
    Fog *f = get(h, NULL, "fw_fog_reveal_all");
    if (f) { memset(f->state, FW_FOG_VISIBLE, (size_t)f->cols * (size_t)f->rows); f->vis_all = true; }
}
FW_API void FW_CALL fw_fog_reset(FwFog h)
{
    Fog *f = get(h, NULL, "fw_fog_reset");
    if (f) { memset(f->state, FW_FOG_HIDDEN, (size_t)f->cols * (size_t)f->rows); f->nvis = 0; f->vis_all = false; }
}

FW_API int32_t FW_CALL fw_fog_state(FwFog h, int32_t col, int32_t row)
{
    Fog *f = get(h, NULL, "fw_fog_state");
    if (!f || col < 0 || row < 0 || col >= f->cols || row >= f->rows) return FW_FOG_HIDDEN;
    return f->state[row * f->cols + col];
}

FW_API void FW_CALL fw_fog_set_state(FwFog h, int32_t col, int32_t row, int32_t state)
{
    Fog *f = get(h, NULL, "fw_fog_set_state");
    if (!f || col < 0 || row < 0 || col >= f->cols || row >= f->rows) return;
    if (state < FW_FOG_HIDDEN || state > FW_FOG_VISIBLE) { fw__set_error("fw_fog_set_state: estado invalido (%d)", (int)state); return; }
    if (state == FW_FOG_VISIBLE) mark_visible(f, row * f->cols + col);
    else f->state[row * f->cols + col] = (uint8_t)state;
}

/* ==== Partidas ============================================================== */
FW_API FwBool FW_CALL fw_fog_to_data(FwFog h, FwData data, const char *path)
{
    Fog *f = get(h, NULL, "fw_fog_to_data");
    if (!f) return FW_FALSE;
    if (!path || !*path) { fw__set_error("fw_fog_to_data: falta el camino"); return FW_FALSE; }
    int32_t n = f->cols * f->rows, *v = malloc((size_t)n * sizeof *v);
    if (!v) { fw__set_error("fw_fog_to_data: sin memoria"); return FW_FALSE; }
    for (int32_t i = 0; i < n; i++) v[i] = f->state[i] == FW_FOG_VISIBLE ? FW_FOG_SEEN : f->state[i];   /* lo visible se recalcula */
    char *text = fw__rle_encode(v, n);
    free(v);
    if (!text) { fw__set_error("fw_fog_to_data: sin memoria"); return FW_FALSE; }
    char k[320];
    fw_data_set_object(data, path);
    bool ok = fw_data_type(data, path) == FW_DATA_OBJECT;
    if (ok) {
        snprintf(k, sizeof k, "%s.cols", path);   fw_data_set_number(data, k, f->cols);
        snprintf(k, sizeof k, "%s.rows", path);   fw_data_set_number(data, k, f->rows);
        snprintf(k, sizeof k, "%s.states", path); fw_data_set_text(data, k, text);
    }
    free(text);
    return ok;
}

FW_API FwBool FW_CALL fw_fog_from_data(FwFog h, FwData data, const char *path)
{
    Fog *f = get(h, NULL, "fw_fog_from_data");
    if (!f) return FW_FALSE;
    if (!path || !*path) { fw__set_error("fw_fog_from_data: falta el camino"); return FW_FALSE; }
    char k[320];
    snprintf(k, sizeof k, "%s.cols", path); int32_t cols = (int32_t)fw_data_get_number(data, k, -1);
    snprintf(k, sizeof k, "%s.rows", path); int32_t rows = (int32_t)fw_data_get_number(data, k, -1);
    if (cols != f->cols || rows != f->rows) {
        fw__set_error("fw_fog_from_data: la niebla guardada es de %dx%d y esta de %dx%d", (int)cols, (int)rows, (int)f->cols, (int)f->rows);
        return FW_FALSE;
    }
    int32_t n = cols * rows, *v = malloc((size_t)n * sizeof *v);
    if (!v) { fw__set_error("fw_fog_from_data: sin memoria"); return FW_FALSE; }
    snprintf(k, sizeof k, "%s.states", path);
    bool ok = fw__rle_decode(fw_data_get_text(data, k, ""), v, n) == n;
    for (int32_t i = 0; ok && i < n; i++) ok = v[i] >= FW_FOG_HIDDEN && v[i] <= FW_FOG_VISIBLE;
    if (ok) { for (int32_t i = 0; i < n; i++) f->state[i] = (uint8_t)v[i]; f->nvis = 0; f->vis_all = true; }
    else fw__set_error("fw_fog_from_data: los estados de '%s' estan incompletos o rotos", path);
    free(v);
    return ok;
}

FW_API FwBool FW_CALL fw_fog_is_visible(FwFog h, int32_t col, int32_t row) { return fw_fog_state(h, col, row) == FW_FOG_VISIBLE; }

FW_API FwBool FW_CALL fw_fog_is_visible_at(FwFog h, float x, float y)
{
    const Grid *g;
    Fog *f = get(h, &g, "fw_fog_is_visible_at");
    if (!f) return FW_FALSE;
    int32_t c, r;
    g->shape->cell_at(g, x, y, &c, &r);
    return fw_fog_state(h, c, r) == FW_FOG_VISIBLE;
}

FW_API int32_t FW_CALL fw_fog_count(FwFog h, int32_t state)
{
    Fog *f = get(h, NULL, "fw_fog_count");
    int32_t n = 0;
    if (f) for (int32_t i = 0; i < f->cols * f->rows; i++) n += f->state[i] == state;
    return n;
}

FW_API void FW_CALL fw_fog_set_colors(FwFog h, FwColor hidden, FwColor seen)
{
    Fog *f = get(h, NULL, "fw_fog_set_colors");
    if (f) { f->hidden = hidden; f->seen = seen; }
}

FW_API void FW_CALL fw_fog_draw(FwFog h)
{
    const Grid *g;
    Fog *f = get(h, &g, "fw_fog_draw");
    if (!f) return;
    int32_t c0, r0, c1, r1;
    fw__grid_view(g, &c0, &r0, &c1, &r1);
    if (c1 < c0 || r1 < r0) return;
    int32_t need = (c1 - c0 + 1) * (r1 - r0 + 1) * 2;
    if (need > g_cells_cap) {
        int32_t *p = realloc(g_cells, (size_t)need * sizeof *p);
        if (!p) { fw__set_error("fw_fog_draw: sin memoria"); return; }
        g_cells = p; g_cells_cap = need;
    }
    for (int pass = 0; pass < 2; pass++) {                  /* oculto y explorado: una tanda cada uno */
        uint8_t want = pass == 0 ? FW_FOG_HIDDEN : FW_FOG_SEEN;
        FwColor color = pass == 0 ? f->hidden : f->seen;
        if ((color & 0xFF) == 0) continue;
        int32_t n = 0;
        for (int32_t r = r0; r <= r1; r++)
            for (int32_t c = c0; c <= c1; c++)
                if (f->state[r * f->cols + c] == want) { g_cells[2 * n] = c; g_cells[2 * n + 1] = r; n++; }
        if (n) fw__grid_fill(g, g_cells, n, color);
    }
}
