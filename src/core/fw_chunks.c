/* fw_chunks.c - Mundos por pedazos (fw_chunks.h).
 * Cada pedazo cargado es un FwGrid ya ubicado en el mundo. update decide
 * cuales hacen falta (cerca del jugador) y cuales sobran (lejos), y deja
 * avisos en una cola que el juego lee con poll. Los cambiados se guardan
 * en un FwData al soltarlos: la version de la grilla dice si se toco. */
#include "fw_internal.h"
#include "fw_handles.h"
#include "fw_grid_shape.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int32_t  cx, cy;
    FwGrid   grid;
    uint32_t base;          /* version de la grilla al quedar lista */
    bool     settled;       /* ya paso su aviso LOADED (lo que cambie despues cuenta) */
} Chunk;

typedef struct {
    int32_t kind, cx, cy;
    FwGrid  grid;
} Event;

typedef struct {
    int32_t size, fill;
    float   cw, ch;
    FwGrid  templ;
    int32_t load_r, keep_r, budget, pending;
    char   *pattern;
    FwData  data;
    Chunk  *chunk;
    int32_t n, cap;
    Event  *ev;
    int32_t ev_n, ev_cap, ev_read;
    Event   cur;
    int32_t hit;            /* ultimo pedazo encontrado (las consultas van seguidas) */
} Chunks;

static FwPool g_pool;

static void destroy(void *item)
{
    Chunks *w = item;
    for (int32_t i = 0; i < w->n; i++) fw_grid_free(w->chunk[i].grid);
    for (int32_t i = w->ev_read; i < w->ev_n; i++)
        if (w->ev[i].kind == FW_CHUNK_UNLOADED) fw_grid_free(w->ev[i].grid);
    if (w->cur.kind == FW_CHUNK_UNLOADED) fw_grid_free(w->cur.grid);
    fw_grid_free(w->templ);
    fw_data_free(w->data);
    free(w->chunk); free(w->ev); free(w->pattern);
    free(w);
}

static bool ch_init(void)      { fw__pool_init(&g_pool); return true; }
static void ch_shutdown(void)  { fw__pool_clear(&g_pool, destroy); }

static void ch_debug_text(char *out, size_t size)
{
    snprintf(out, size, "pedazos: %u mundos", (unsigned)fw__pool_live_count(&g_pool));
}

const FwSubsystem fw__chunks_subsystem = {
    .name = "chunks",
    .init = ch_init,
    .shutdown = ch_shutdown,
    .debug_text = ch_debug_text,
};

static Chunks *get(FwChunks h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Chunks *w = fw__pool_get(&g_pool, h);
    if (!w) fw__set_error("%s: mundo invalido (%u)", fn, (unsigned)h);
    return w;
}

static int32_t floor_div(int32_t a, int32_t b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

static void key_of(char *out, size_t size, int32_t cx, int32_t cy)
{
    snprintf(out, size, "c%d_%d", (int)cx, (int)cy);
}

static int32_t find(Chunks *w, int32_t cx, int32_t cy)
{
    if (w->hit >= 0 && w->hit < w->n && w->chunk[w->hit].cx == cx && w->chunk[w->hit].cy == cy)
        return w->hit;
    for (int32_t i = 0; i < w->n; i++)
        if (w->chunk[i].cx == cx && w->chunk[i].cy == cy) return w->hit = i;
    return -1;
}

static void push(Chunks *w, int32_t kind, int32_t cx, int32_t cy, FwGrid grid)
{
    if (w->ev_read == w->ev_n) w->ev_read = w->ev_n = 0;          /* cola vacia: de nuevo */
    if (w->ev_n == w->ev_cap) {
        int32_t cap = w->ev_cap ? w->ev_cap * 2 : 32;
        Event *p = realloc(w->ev, (size_t)cap * sizeof *p);
        if (!p) { fw__set_error("fw_chunks: sin memoria"); return; }
        w->ev = p; w->ev_cap = cap;
    }
    w->ev[w->ev_n++] = (Event){ kind, cx, cy, grid };
}

FW_API FwChunks FW_CALL fw_chunks_create(int32_t chunk_size, float cell_w, float cell_h, int32_t fill)
{
    FW_CHECK_INIT(FW_NONE);
    if (chunk_size < 2 || chunk_size > 1024 || cell_w <= 0 || cell_h <= 0) {
        fw__set_error("fw_chunks_create: tamano invalido");
        return FW_NONE;
    }
    Chunks *w = calloc(1, sizeof *w);
    if (!w) { fw__set_error("fw_chunks_create: sin memoria"); return FW_NONE; }
    w->size = chunk_size; w->fill = fill; w->cw = cell_w; w->ch = cell_h;
    w->load_r = 1; w->keep_r = 2; w->budget = 2; w->hit = -1;
    w->templ = fw_grid_create(1, 1, fill);
    w->data = fw_data_create();
    FwChunks h = w->templ && w->data ? fw__pool_add(&g_pool, w) : FW_NONE;
    if (!h) { destroy(w); fw__set_error("fw_chunks_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_chunks_free(FwChunks chunks)
{
    FW_CHECK_INIT_VOID();
    Chunks *w = fw__pool_remove(&g_pool, chunks);
    if (w) destroy(w);
}

FW_API FwGrid FW_CALL fw_chunks_template(FwChunks chunks)
{
    Chunks *w = get(chunks, __func__);
    return w ? w->templ : FW_NONE;
}

FW_API void FW_CALL fw_chunks_set_radius(FwChunks chunks, int32_t load, int32_t keep)
{
    Chunks *w = get(chunks, __func__);
    if (!w) return;
    w->load_r = load < 0 ? 0 : load;
    w->keep_r = keep < w->load_r ? w->load_r : keep;   /* se suelta mas lejos de lo que se carga */
}

FW_API void FW_CALL fw_chunks_set_budget(FwChunks chunks, int32_t per_update)
{
    Chunks *w = get(chunks, __func__);
    if (w) w->budget = per_update < 0 ? 0 : per_update;
}

FW_API void FW_CALL fw_chunks_set_files(FwChunks chunks, const char *pattern)
{
    Chunks *w = get(chunks, __func__);
    if (!w) return;
    free(w->pattern);
    w->pattern = NULL;
    if (!pattern || !*pattern) return;
    size_t len = strlen(pattern) + 1;
    w->pattern = malloc(len);
    if (w->pattern) memcpy(w->pattern, pattern, len);
}

FW_API FwData FW_CALL fw_chunks_data(FwChunks chunks)
{
    Chunks *w = get(chunks, __func__);
    return w ? w->data : FW_NONE;
}

/* ---- Cargar y soltar ------------------------------------------------------ */

static Grid *cell(Chunks *w, int32_t col, int32_t row, int32_t *i_out, int32_t *idx);

/* El autotiling de un pedazo mira las casillas del vecino (si esta cargado) */
static int32_t neighbor(void *ctx, const Grid *g, int32_t col, int32_t row)
{
    Chunks *w = ctx;
    int32_t c0 = (int32_t)lroundf(g->ox / w->cw), r0 = (int32_t)lroundf(g->oy / w->ch);
    int32_t i, idx;
    Grid *o = cell(w, c0 + col, r0 + row, &i, &idx);
    return o ? o->cells[idx] : -1;
}

static void copy_template(Chunks *w, FwGrid grid)
{
    Grid *t = fw__grid_peek(w->templ), *g = fw__grid_peek(grid);
    if (!t || !g) return;
    memcpy(g->color, t->color, sizeof g->color);
    memcpy(g->cost, t->cost, sizeof g->cost);
    fw__grid_touch(g);
}

/* Un archivo de otro tamano: se copia lo que entra sobre uno del tamano justo */
static FwGrid fit(Chunks *w, FwGrid read)
{
    if (fw_grid_cols(read) == w->size && fw_grid_rows(read) == w->size) return read;
    fw__logf(FW_LOG_WARN, "fw_chunks: un archivo mide %dx%d y el pedazo %dx%d",
             (int)fw_grid_cols(read), (int)fw_grid_rows(read), (int)w->size, (int)w->size);
    FwGrid g = fw_grid_create(w->size, w->size, w->fill);
    for (int32_t r = 0; r < w->size && r < fw_grid_rows(read); r++)
        for (int32_t c = 0; c < w->size && c < fw_grid_cols(read); c++)
            fw_grid_set(g, c, r, fw_grid_get(read, c, r));
    fw_grid_free(read);
    return g;
}

static void load(Chunks *w, int32_t cx, int32_t cy)
{
    char key[48];
    key_of(key, sizeof key, cx, cy);
    FwGrid g = FW_NONE;
    bool fresh = false;
    if (fw_data_has(w->data, key)) g = fw_grid_from_data(w->data, key);
    if (!g && w->pattern) {
        char path[512];
        snprintf(path, sizeof path, w->pattern, (int)cx, (int)cy);
        if (fw_file_exists(path)) g = fw_grid_load(path);
        if (g) g = fit(w, g);
    }
    if (!g) { g = fw_grid_create(w->size, w->size, w->fill); fresh = true; }
    if (!g) return;
    fw_grid_set_cell_size(g, w->cw, w->ch);
    fw_grid_set_origin(g, (float)cx * (float)w->size * w->cw, (float)cy * (float)w->size * w->ch);
    copy_template(w, g);
    Grid *gg = fw__grid_peek(g);
    if (gg) { gg->outside = neighbor; gg->outside_ctx = w; }
    if (w->n == w->cap) {
        int32_t cap = w->cap ? w->cap * 2 : 32;
        Chunk *p = realloc(w->chunk, (size_t)cap * sizeof *p);
        if (!p) { fw_grid_free(g); fw__set_error("fw_chunks: sin memoria"); return; }
        w->chunk = p; w->cap = cap;
    }
    w->chunk[w->n++] = (Chunk){ cx, cy, g, 0, false };
    if (fresh) push(w, FW_CHUNK_GENERATE, cx, cy, g);
    push(w, FW_CHUNK_LOADED, cx, cy, g);
}

static void keep_changes(Chunks *w, const Chunk *k)
{
    Grid *g = fw__grid_peek(k->grid);
    if (!g || !k->settled || g->version == k->base) return;
    char key[48];
    key_of(key, sizeof key, k->cx, k->cy);
    fw_grid_to_data(k->grid, w->data, key);
}

static void unload(Chunks *w, int32_t i)
{
    Chunk k = w->chunk[i];
    keep_changes(w, &k);
    Grid *gg = fw__grid_peek(k.grid);
    if (gg) gg->outside = NULL;                       /* ya no es parte del mundo */
    w->chunk[i] = w->chunk[--w->n];
    w->hit = -1;
    push(w, FW_CHUNK_UNLOADED, k.cx, k.cy, k.grid);   /* la grilla se libera en el proximo poll */
}

typedef struct { int32_t cx, cy, d; } Want;

static int by_distance(const void *a, const void *b)
{
    const Want *x = a, *y = b;
    if (x->d != y->d) return x->d - y->d;
    if (x->cy != y->cy) return x->cy - y->cy;
    return x->cx - y->cx;
}

FW_API void FW_CALL fw_chunks_update(FwChunks chunks, float world_x, float world_y)
{
    Chunks *w = get(chunks, __func__);
    if (!w) return;
    int32_t ccx = (int32_t)floorf(world_x / (w->cw * (float)w->size));
    int32_t ccy = (int32_t)floorf(world_y / (w->ch * (float)w->size));
    for (int32_t i = w->n - 1; i >= 0; i--) {
        int32_t dx = abs(w->chunk[i].cx - ccx), dy = abs(w->chunk[i].cy - ccy);
        if (dx > w->keep_r || dy > w->keep_r) unload(w, i);
    }
    int32_t side = 2 * w->load_r + 1;
    Want *want = malloc((size_t)side * (size_t)side * sizeof *want);
    if (!want) { fw__set_error("fw_chunks_update: sin memoria"); return; }
    int32_t nw = 0;
    for (int32_t dy = -w->load_r; dy <= w->load_r; dy++)
        for (int32_t dx = -w->load_r; dx <= w->load_r; dx++)
            if (find(w, ccx + dx, ccy + dy) < 0) want[nw++] = (Want){ ccx + dx, ccy + dy, dx * dx + dy * dy };
    qsort(want, (size_t)nw, sizeof *want, by_distance);    /* primero los de al lado */
    int32_t todo = w->budget > 0 && w->budget < nw ? w->budget : nw;
    for (int32_t i = 0; i < todo; i++) load(w, want[i].cx, want[i].cy);
    w->pending = nw - todo;
    free(want);
}

/* ---- Avisos ---------------------------------------------------------------- */

FW_API int32_t FW_CALL fw_chunks_poll(FwChunks chunks)
{
    Chunks *w = get(chunks, __func__);
    if (!w) return FW_CHUNK_NONE;
    if (w->cur.kind == FW_CHUNK_UNLOADED) fw_grid_free(w->cur.grid);
    if (w->cur.kind == FW_CHUNK_LOADED) {                 /* listo: desde aca, los cambios cuentan */
        int32_t i = find(w, w->cur.cx, w->cur.cy);
        Grid *g = i >= 0 ? fw__grid_peek(w->chunk[i].grid) : NULL;
        if (g && w->chunk[i].grid == w->cur.grid) { w->chunk[i].base = g->version; w->chunk[i].settled = true; }
    }
    w->cur = (Event){ FW_CHUNK_NONE, 0, 0, FW_NONE };
    if (w->ev_read < w->ev_n) w->cur = w->ev[w->ev_read++];
    return w->cur.kind;
}

FW_API int32_t FW_CALL fw_chunks_event_x(FwChunks chunks) { Chunks *w = get(chunks, __func__); return w ? w->cur.cx : 0; }
FW_API int32_t FW_CALL fw_chunks_event_y(FwChunks chunks) { Chunks *w = get(chunks, __func__); return w ? w->cur.cy : 0; }
FW_API FwGrid  FW_CALL fw_chunks_event_grid(FwChunks chunks) { Chunks *w = get(chunks, __func__); return w ? w->cur.grid : FW_NONE; }

/* ---- Casillas del mundo ---------------------------------------------------- */

static Grid *cell(Chunks *w, int32_t col, int32_t row, int32_t *i_out, int32_t *idx)
{
    int32_t cx = floor_div(col, w->size), cy = floor_div(row, w->size);
    int32_t i = find(w, cx, cy);
    if (i < 0) return NULL;
    Grid *g = fw__grid_peek(w->chunk[i].grid);
    if (!g) return NULL;
    *i_out = i;
    *idx = (row - cy * w->size) * g->cols + (col - cx * w->size);
    return g;
}

FW_API int32_t FW_CALL fw_chunks_get(FwChunks chunks, int32_t col, int32_t row)
{
    Chunks *w = get(chunks, __func__);
    int32_t i, idx;
    Grid *g = w ? cell(w, col, row, &i, &idx) : NULL;
    return g ? g->cells[idx] : -1;
}

FW_API void FW_CALL fw_chunks_set(FwChunks chunks, int32_t col, int32_t row, int32_t value)
{
    Chunks *w = get(chunks, __func__);
    int32_t i, idx;
    Grid *g = w ? cell(w, col, row, &i, &idx) : NULL;
    if (!g) return;
    int32_t cx = w->chunk[i].cx, cy = w->chunk[i].cy;
    fw_grid_set(w->chunk[i].grid, col - cx * w->size, row - cy * w->size, value);
}

FW_API int32_t FW_CALL fw_chunks_col_at(FwChunks chunks, float world_x)
{
    Chunks *w = get(chunks, __func__);
    return w ? (int32_t)floorf(world_x / w->cw) : 0;
}

FW_API int32_t FW_CALL fw_chunks_row_at(FwChunks chunks, float world_y)
{
    Chunks *w = get(chunks, __func__);
    return w ? (int32_t)floorf(world_y / w->ch) : 0;
}

FW_API int32_t FW_CALL fw_chunks_get_at(FwChunks chunks, float world_x, float world_y)
{
    return fw_chunks_get(chunks, fw_chunks_col_at(chunks, world_x), fw_chunks_row_at(chunks, world_y));
}

FW_API FwGrid FW_CALL fw_chunks_grid(FwChunks chunks, int32_t cx, int32_t cy)
{
    Chunks *w = get(chunks, __func__);
    int32_t i = w ? find(w, cx, cy) : -1;
    return i >= 0 ? w->chunk[i].grid : FW_NONE;
}

FW_API int32_t FW_CALL fw_chunks_count(FwChunks chunks)   { Chunks *w = get(chunks, __func__); return w ? w->n : 0; }
FW_API int32_t FW_CALL fw_chunks_pending(FwChunks chunks) { Chunks *w = get(chunks, __func__); return w ? w->pending : 0; }

/* ---- Partidas ---------------------------------------------------------------- */

FW_API void FW_CALL fw_chunks_store(FwChunks chunks)
{
    Chunks *w = get(chunks, __func__);
    if (!w) return;
    for (int32_t i = 0; i < w->n; i++) {
        keep_changes(w, &w->chunk[i]);
        Grid *g = fw__grid_peek(w->chunk[i].grid);
        if (g && w->chunk[i].settled) w->chunk[i].base = g->version;   /* ya guardado */
    }
}

FW_API void FW_CALL fw_chunks_clear(FwChunks chunks)
{
    Chunks *w = get(chunks, __func__);
    if (!w) return;
    while (w->n > 0) {                       /* sin guardar: es para volver a lo guardado */
        Chunk k = w->chunk[--w->n];
        Grid *gg = fw__grid_peek(k.grid);
        if (gg) gg->outside = NULL;
        push(w, FW_CHUNK_UNLOADED, k.cx, k.cy, k.grid);
    }
    w->hit = -1;
    w->pending = 0;
}

/* ---- Dibujo ------------------------------------------------------------------ */

static void view_rect(float *x0, float *y0, float *x1, float *y1)
{
    float sw = (float)fw_screen_width(), sh = (float)fw_screen_height();
    float px[4] = { 0, sw, 0, sw }, py[4] = { 0, 0, sh, sh };
    *x0 = *y0 = INFINITY; *x1 = *y1 = -INFINITY;
    for (int i = 0; i < 4; i++) {
        float wx = fw_screen_to_world_x(px[i], py[i]), wy = fw_screen_to_world_y(px[i], py[i]);
        if (wx < *x0) *x0 = wx;
        if (wx > *x1) *x1 = wx;
        if (wy < *y0) *y0 = wy;
        if (wy > *y1) *y1 = wy;
    }
}

static void draw(FwChunks chunks, FwTileset tileset, const char *fn)
{
    Chunks *w = get(chunks, fn);
    if (!w) return;
    float x0, y0, x1, y1;
    view_rect(&x0, &y0, &x1, &y1);
    float pw = w->cw * (float)w->size, ph = w->ch * (float)w->size;
    float margin = w->ch * 2;                     /* lo alto (arboles) asoma desde abajo */
    for (int32_t i = 0; i < w->n; i++) {
        float cx = (float)w->chunk[i].cx * pw, cy = (float)w->chunk[i].cy * ph;
        if (cx > x1 || cx + pw < x0 || cy > y1 + margin || cy + ph < y0) continue;
        if (tileset) fw_tileset_draw(tileset, w->chunk[i].grid);
        else fw_grid_draw(w->chunk[i].grid);
    }
}

FW_API void FW_CALL fw_chunks_draw(FwChunks chunks) { draw(chunks, FW_NONE, __func__); }
FW_API void FW_CALL fw_chunks_draw_tiles(FwChunks chunks, FwTileset tileset)
{
    if (!tileset) { fw__set_error("fw_chunks_draw_tiles: falta el tileset"); return; }
    draw(chunks, tileset, __func__);
}
