/* fw_territory.c - De quien es cada casilla y que rinde (ver fw_territory.h).
 * SOLID: usa la forma del mapa (FwGridShape) para distancias y contornos,
 * asi sirve en cuadrado, hexagono e isometrico sin preguntar cual es. */
#include "fw_internal.h"
#include "fw_handles.h"
#include "fw_grid_shape.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_OWNERS  16
#define MAX_YIELDS  8
#define NAME_LEN    24

typedef struct { int32_t id, owner, col, row; float radius; } Source;
typedef struct { char name[NAME_LEN]; } YieldName;

typedef struct {
    FwGrid    grid;
    uint32_t  grid_version;
    int32_t   cols, rows;
    int32_t  *claim;                 /* fuente de cada casilla, 0 = ninguna */
    int32_t  *worked;                /* fuente que la trabaja, 0 = ninguna */
    bool      dirty;
    bool      claimable_all;
    char      claimable[257];
    Source   *sources;
    int32_t   nsources, capsources, next_id;
    YieldName names[MAX_YIELDS];
    int32_t   nnames;
    float     yield[256][MAX_YIELDS];  /* por valor de casilla */
    FwColor   color[MAX_OWNERS];
} Territory;

static FwPool g_pool;

static void free_territory(void *p)
{
    Territory *t = p;
    free(t->claim);
    free(t->worked);
    free(t->sources);
    free(t);
}

static bool te_init(void) { fw__pool_init(&g_pool); return true; }
static void te_shutdown(void) { fw__pool_clear(&g_pool, free_territory); }
static void te_debug_text(char *out, size_t size) { snprintf(out, size, "territorios: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__territory_subsystem = {
    .name = "territory",
    .init = te_init,
    .shutdown = te_shutdown,
    .debug_text = te_debug_text,
};

static Territory *get(FwTerritory h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Territory *t = fw__pool_get(&g_pool, h);
    if (!t) fw__set_error("%s: territorio invalido (%u)", fn, (unsigned)h);
    return t;
}

static Source *find_source(Territory *t, int32_t id)
{
    for (int32_t i = 0; i < t->nsources; i++) if (t->sources[i].id == id) return &t->sources[i];
    return NULL;
}

/* El mapa: si cambio de tamano (no deberia) no se usa */
static Grid *grid_of(Territory *t)
{
    Grid *g = fw__grid_peek(t->grid);
    return g && g->cols == t->cols && g->rows == t->rows ? g : NULL;
}

/* Recalcula de quien es cada casilla si algo cambio */
static void refresh(Territory *t)
{
    Grid *g = grid_of(t);
    if (!g) return;
    if (!t->dirty && g->version == t->grid_version) return;
    t->dirty = false;
    t->grid_version = g->version;
    int32_t n = t->cols * t->rows;
    float *best = malloc((size_t)n * sizeof *best);
    if (!best) { fw__set_error("fw_territory: sin memoria"); return; }
    for (int32_t i = 0; i < n; i++) { t->claim[i] = 0; best[i] = 1e30f; }
    for (int32_t s = 0; s < t->nsources; s++) {             /* en orden de creacion: empata la mas vieja */
        const Source *src = &t->sources[s];
        int32_t reach = (int32_t)ceilf(src->radius) + 1;
        for (int32_t r = src->row - reach; r <= src->row + reach; r++)
            for (int32_t c = src->col - reach; c <= src->col + reach; c++) {
                if (!fw__grid_inside(g, c, r)) continue;
                int32_t i = r * t->cols + c;
                bool center = c == src->col && r == src->row;
                if (!center && !t->claimable_all && !fw__grid_in_chars(g->cells[i], t->claimable)) continue;
                float d = center ? 0 : g->shape->radius_distance(src->col, src->row, c, r);
                if (d > src->radius + 1e-4f || d >= best[i]) continue;
                best[i] = d;
                t->claim[i] = src->id;
            }
    }
    free(best);
    for (int32_t i = 0; i < n; i++)                          /* ya no es suya: no la trabaja */
        if (t->worked[i] && t->worked[i] != t->claim[i]) t->worked[i] = 0;
}

FW_API FwTerritory FW_CALL fw_territory_create(FwGrid grid)
{
    FW_CHECK_INIT(FW_NONE);
    Grid *g = fw__grid_peek(grid);
    if (!g) { fw__set_error("fw_territory_create: mapa invalido (%u)", (unsigned)grid); return FW_NONE; }
    Territory *t = calloc(1, sizeof *t);
    if (t) {
        t->claim = calloc((size_t)g->cols * (size_t)g->rows, sizeof *t->claim);
        t->worked = calloc((size_t)g->cols * (size_t)g->rows, sizeof *t->worked);
    }
    if (!t || !t->claim || !t->worked) {
        if (t) free_territory(t);
        fw__set_error("fw_territory_create: sin memoria");
        return FW_NONE;
    }
    t->grid = grid;
    t->cols = g->cols;
    t->rows = g->rows;
    t->claimable_all = true;
    t->next_id = 1;
    t->dirty = true;
    for (int32_t i = 0; i < MAX_OWNERS; i++) t->color[i] = 0xFFFFFF60;
    FwTerritory h = fw__pool_add(&g_pool, t);
    if (!h) { free_territory(t); fw__set_error("fw_territory_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_territory_free(FwTerritory h)
{
    FW_CHECK_INIT_VOID();
    Territory *t = fw__pool_remove(&g_pool, h);
    if (t) free_territory(t);
}

FW_API void FW_CALL fw_territory_set_claimable(FwTerritory h, const char *chars)
{
    Territory *t = get(h, "fw_territory_set_claimable");
    if (!t) return;
    t->claimable_all = chars == NULL;
    snprintf(t->claimable, sizeof t->claimable, "%s", chars ? chars : "");
    t->dirty = true;
}

/* ---- Fuentes ---------------------------------------------------------------------------- */
FW_API int32_t FW_CALL fw_territory_add_source(FwTerritory h, int32_t owner, int32_t col, int32_t row, float radius)
{
    Territory *t = get(h, "fw_territory_add_source");
    if (!t) return 0;
    if (owner < 0 || owner >= MAX_OWNERS) { fw__set_error("fw_territory_add_source: dueno %d fuera de 0..%d", (int)owner, MAX_OWNERS - 1); return 0; }
    if (col < 0 || row < 0 || col >= t->cols || row >= t->rows) { fw__set_error("fw_territory_add_source: (%d,%d) fuera del mapa", (int)col, (int)row); return 0; }
    if (t->nsources == t->capsources) {
        int32_t cap = t->capsources ? t->capsources * 2 : 8;
        Source *p = realloc(t->sources, (size_t)cap * sizeof *p);
        if (!p) { fw__set_error("fw_territory_add_source: sin memoria"); return 0; }
        t->sources = p;
        t->capsources = cap;
    }
    Source *s = &t->sources[t->nsources++];
    s->id = t->next_id++;
    s->owner = owner;
    s->col = col;
    s->row = row;
    s->radius = radius < 0 ? 0 : radius;
    t->dirty = true;
    return s->id;
}

FW_API void FW_CALL fw_territory_remove_source(FwTerritory h, int32_t source)
{
    Territory *t = get(h, "fw_territory_remove_source");
    if (!t) return;
    for (int32_t i = 0; i < t->nsources; i++)
        if (t->sources[i].id == source) {
            memmove(&t->sources[i], &t->sources[i + 1], (size_t)(t->nsources - i - 1) * sizeof *t->sources);
            t->nsources--;
            t->dirty = true;
            return;
        }
}

FW_API int32_t FW_CALL fw_territory_source_count(FwTerritory h) { Territory *t = get(h, "fw_territory_source_count"); return t ? t->nsources : 0; }

FW_API int32_t FW_CALL fw_territory_source(FwTerritory h, int32_t index)
{
    Territory *t = get(h, "fw_territory_source");
    return t && index >= 0 && index < t->nsources ? t->sources[index].id : 0;
}

#define SOURCE_GETTER(fn, field, none) \
    FW_API int32_t FW_CALL fn(FwTerritory h, int32_t source) \
    { Territory *t = get(h, #fn); Source *s = t ? find_source(t, source) : NULL; return s ? s->field : none; }
SOURCE_GETTER(fw_territory_source_owner, owner, -1)
SOURCE_GETTER(fw_territory_source_col, col, -1)
SOURCE_GETTER(fw_territory_source_row, row, -1)

FW_API float FW_CALL fw_territory_source_radius(FwTerritory h, int32_t source)
{
    Territory *t = get(h, "fw_territory_source_radius");
    Source *s = t ? find_source(t, source) : NULL;
    return s ? s->radius : 0;
}

FW_API void FW_CALL fw_territory_set_source_radius(FwTerritory h, int32_t source, float radius)
{
    Territory *t = get(h, "fw_territory_set_source_radius");
    Source *s = t ? find_source(t, source) : NULL;
    if (!s) { if (t) fw__set_error("fw_territory_set_source_radius: no hay una fuente %d", (int)source); return; }
    s->radius = radius < 0 ? 0 : radius;
    t->dirty = true;
}

FW_API void FW_CALL fw_territory_set_source_owner(FwTerritory h, int32_t source, int32_t owner)
{
    Territory *t = get(h, "fw_territory_set_source_owner");
    Source *s = t ? find_source(t, source) : NULL;
    if (!s) { if (t) fw__set_error("fw_territory_set_source_owner: no hay una fuente %d", (int)source); return; }
    if (owner < 0 || owner >= MAX_OWNERS) { fw__set_error("fw_territory_set_source_owner: dueno %d fuera de 0..%d", (int)owner, MAX_OWNERS - 1); return; }
    s->owner = owner;
}

FW_API int32_t FW_CALL fw_territory_source_at(FwTerritory h, int32_t col, int32_t row)
{
    Territory *t = get(h, "fw_territory_source_at");
    for (int32_t i = 0; t && i < t->nsources; i++)
        if (t->sources[i].col == col && t->sources[i].row == row) return t->sources[i].id;
    return 0;
}

/* ---- De quien es ------------------------------------------------------------------------- */
static bool inside(const Territory *t, int32_t c, int32_t r) { return c >= 0 && r >= 0 && c < t->cols && r < t->rows; }

FW_API int32_t FW_CALL fw_territory_claimed_by(FwTerritory h, int32_t col, int32_t row)
{
    Territory *t = get(h, "fw_territory_claimed_by");
    if (!t || !inside(t, col, row)) return 0;
    refresh(t);
    return t->claim[row * t->cols + col];
}

FW_API int32_t FW_CALL fw_territory_owner(FwTerritory h, int32_t col, int32_t row)
{
    int32_t s = fw_territory_claimed_by(h, col, row);
    Territory *t = fw__pool_get(&g_pool, h);
    Source *src = s && t ? find_source(t, s) : NULL;
    return src ? src->owner : -1;
}

FW_API int32_t FW_CALL fw_territory_count(FwTerritory h, int32_t owner)
{
    Territory *t = get(h, "fw_territory_count");
    if (!t) return 0;
    refresh(t);
    int32_t n = 0;
    for (int32_t i = 0; i < t->cols * t->rows; i++) {
        Source *s = t->claim[i] ? find_source(t, t->claim[i]) : NULL;
        n += s && s->owner == owner;
    }
    return n;
}

FW_API int32_t FW_CALL fw_territory_source_cells(FwTerritory h, int32_t source)
{
    Territory *t = get(h, "fw_territory_source_cells");
    if (!t || source <= 0) return 0;
    refresh(t);
    int32_t n = 0;
    for (int32_t i = 0; i < t->cols * t->rows; i++) n += t->claim[i] == source;
    return n;
}

/* ---- Rendimientos ------------------------------------------------------------------------ */
static int32_t yield_index(Territory *t, const char *name, bool create)
{
    for (int32_t i = 0; i < t->nnames; i++) if (!strcmp(t->names[i].name, name)) return i;
    if (!create || t->nnames == MAX_YIELDS || strlen(name) >= NAME_LEN) return -1;
    snprintf(t->names[t->nnames].name, NAME_LEN, "%s", name);
    return t->nnames++;
}

/* "comida:2,oro:1" -> fn(nombre, valor); false si esta mal escrito */
static bool parse_pairs(const char *text, bool (*fn)(void *ud, const char *name, float v), void *ud)
{
    const char *s = text ? text : "";
    while (*s) {
        while (*s == ' ' || *s == ',') s++;
        if (!*s) break;
        char name[NAME_LEN];
        size_t n = 0;
        while (*s && *s != ':' && *s != ',' && n + 1 < sizeof name) { if (*s != ' ') name[n++] = *s; s++; }
        name[n] = 0;
        if (*s != ':' || !n) return false;
        s++;
        float v = 0, scale = 0;
        bool neg = *s == '-', digits = false;
        if (neg) s++;
        for (; (*s >= '0' && *s <= '9') || (*s == '.' && scale == 0); s++) {
            if (*s == '.') { scale = 1; continue; }
            digits = true;
            if (scale > 0) { scale /= 10; v += (float)(*s - '0') * scale; }
            else v = v * 10 + (float)(*s - '0');
        }
        while (*s == ' ') s++;
        if (!digits || (*s && *s != ',')) return false;
        if (fn && !fn(ud, name, neg ? -v : v)) return false;
    }
    return true;
}

typedef struct { Territory *t; float values[MAX_YIELDS]; } YieldCtx;

static bool collect(void *ud, const char *name, float v)
{
    YieldCtx *y = ud;
    int32_t k = yield_index(y->t, name, true);
    if (k < 0) return false;
    y->values[k] = v;
    return true;
}

FW_API void FW_CALL fw_territory_set_yield(FwTerritory h, const char *chars, const char *yield)
{
    Territory *t = get(h, "fw_territory_set_yield");
    if (!t || !chars) return;
    YieldCtx y = { .t = t };
    if (!parse_pairs(yield, collect, &y)) {
        fw__set_error("fw_territory_set_yield: rendimiento mal escrito '%s' (ej: \"comida:2,oro:1\"; hasta %d nombres)", yield ? yield : "", MAX_YIELDS);
        return;
    }
    for (const unsigned char *c = (const unsigned char *)chars; *c; c++)
        memcpy(t->yield[*c], y.values, sizeof y.values);
}

static float yield_at(Territory *t, const Grid *g, int32_t i, int32_t k)
{
    int32_t v = g->cells[i];
    return v >= 0 && v < 256 && k >= 0 ? t->yield[v][k] : 0;
}

FW_API float FW_CALL fw_territory_cell_yield(FwTerritory h, int32_t col, int32_t row, const char *name)
{
    Territory *t = get(h, "fw_territory_cell_yield");
    Grid *g = t ? grid_of(t) : NULL;
    if (!g || !name || !inside(t, col, row)) return 0;
    return yield_at(t, g, row * t->cols + col, yield_index(t, name, false));
}

FW_API FwBool FW_CALL fw_territory_set_worked(FwTerritory h, int32_t source, int32_t col, int32_t row, FwBool worked)
{
    Territory *t = get(h, "fw_territory_set_worked");
    if (!t || !inside(t, col, row) || !find_source(t, source)) return FW_FALSE;
    refresh(t);
    int32_t i = row * t->cols + col;
    if (t->claim[i] != source) return FW_FALSE;              /* no es suya */
    Source *s = find_source(t, source);
    if (s->col == col && s->row == row) return FW_FALSE;     /* el centro siempre */
    t->worked[i] = worked ? source : 0;
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_territory_worked(FwTerritory h, int32_t col, int32_t row)
{
    Territory *t = get(h, "fw_territory_worked");
    if (!t || !inside(t, col, row)) return FW_FALSE;
    refresh(t);
    return t->worked[row * t->cols + col] != 0;
}

FW_API int32_t FW_CALL fw_territory_worked_count(FwTerritory h, int32_t source)
{
    Territory *t = get(h, "fw_territory_worked_count");
    if (!t || source <= 0) return 0;
    refresh(t);
    int32_t n = 0;
    for (int32_t i = 0; i < t->cols * t->rows; i++) n += t->worked[i] == source;
    return n;
}

FW_API void FW_CALL fw_territory_work_best(FwTerritory h, int32_t source, int32_t count, const char *weights)
{
    Territory *t = get(h, "fw_territory_work_best");
    Grid *g = t ? grid_of(t) : NULL;
    Source *s = t ? find_source(t, source) : NULL;
    if (!g || !s) { if (t) fw__set_error("fw_territory_work_best: no hay una fuente %d", (int)source); return; }
    YieldCtx w = { .t = t };
    if (!parse_pairs(weights, collect, &w)) { fw__set_error("fw_territory_work_best: pesos mal escritos '%s'", weights ? weights : ""); return; }
    refresh(t);
    int32_t n = t->cols * t->rows, center = s->row * t->cols + s->col;
    for (int32_t i = 0; i < n; i++) if (t->worked[i] == source) t->worked[i] = 0;
    for (int32_t k = 0; k < count; k++) {                    /* la mejor que queda; empata la primera */
        int32_t best = -1;
        float best_score = -1e30f;
        for (int32_t i = 0; i < n; i++) {
            if (t->claim[i] != source || t->worked[i] || i == center) continue;
            float score = 0;
            for (int32_t y = 0; y < t->nnames; y++) score += w.values[y] * yield_at(t, g, i, y);
            if (score > best_score) { best_score = score; best = i; }
        }
        if (best < 0) break;
        t->worked[best] = source;
    }
}

FW_API float FW_CALL fw_territory_source_yield(FwTerritory h, int32_t source, const char *name)
{
    Territory *t = get(h, "fw_territory_source_yield");
    Grid *g = t ? grid_of(t) : NULL;
    Source *s = t ? find_source(t, source) : NULL;
    if (!g || !s || !name) return 0;
    refresh(t);
    int32_t k = yield_index(t, name, false);
    if (k < 0) return 0;
    float total = yield_at(t, g, s->row * t->cols + s->col, k);
    for (int32_t i = 0; i < t->cols * t->rows; i++)
        if (t->worked[i] == source) total += yield_at(t, g, i, k);
    return total;
}

/* ---- Dibujo ---------------------------------------------------------------------------------- */
FW_API void FW_CALL fw_territory_set_color(FwTerritory h, int32_t owner, FwColor color)
{
    Territory *t = get(h, "fw_territory_set_color");
    if (!t) return;
    if (owner < 0 || owner >= MAX_OWNERS) { fw__set_error("fw_territory_set_color: dueno %d fuera de 0..%d", (int)owner, MAX_OWNERS - 1); return; }
    t->color[owner] = color;
}

static int32_t owner_at(Territory *t, int32_t c, int32_t r)
{
    if (!inside(t, c, r) || !t->claim[r * t->cols + c]) return -1;
    Source *s = find_source(t, t->claim[r * t->cols + c]);
    return s ? s->owner : -1;
}

/* Lado k de la casilla: si del otro lado hay otro dueno, una linea un poco
 * hacia adentro (asi se ven las dos fronteras pegadas) */
static void draw_borders(Territory *t, const Grid *g, int32_t c, int32_t r, int32_t owner)
{
    float xy[FW_GRID_MAX_CORNERS * 2], cx, cy;
    int32_t n = g->shape->corners(g, c, r, xy);
    g->shape->center(g, c, r, &cx, &cy);
    FwColor line = (t->color[owner] & 0xFFFFFF00u) | 0xFFu;
    for (int32_t k = 0; k < n; k++) {
        int32_t j = (k + 1) % n;
        float mx = (xy[2 * k] + xy[2 * j]) / 2, my = (xy[2 * k + 1] + xy[2 * j + 1]) / 2;
        int32_t nc, nr;
        g->shape->cell_at(g, mx + (mx - cx) * 0.2f, my + (my - cy) * 0.2f, &nc, &nr);   /* la de al lado */
        if (owner_at(t, nc, nr) == owner) continue;
        float in = 0.1f;
        fw_draw_line(xy[2 * k] + (cx - xy[2 * k]) * in, xy[2 * k + 1] + (cy - xy[2 * k + 1]) * in,
                     xy[2 * j] + (cx - xy[2 * j]) * in, xy[2 * j + 1] + (cy - xy[2 * j + 1]) * in, line);
    }
}

FW_API void FW_CALL fw_territory_draw(FwTerritory h)
{
    Territory *t = get(h, "fw_territory_draw");
    Grid *g = t ? grid_of(t) : NULL;
    if (!g) return;
    refresh(t);
    int32_t c0, r0, c1, r1;
    fw__grid_view(g, &c0, &r0, &c1, &r1);
    int32_t cap = (c1 - c0 + 1) * (r1 - r0 + 1);
    if (cap <= 0) return;
    int32_t *cells = malloc((size_t)cap * 2 * sizeof *cells);
    if (!cells) { fw__set_error("fw_territory_draw: sin memoria"); return; }
    for (int32_t owner = 0; owner < MAX_OWNERS; owner++) {   /* un relleno por dueno */
        int32_t n = 0;
        for (int32_t r = r0; r <= r1; r++)
            for (int32_t c = c0; c <= c1; c++)
                if (owner_at(t, c, r) == owner) { cells[2 * n] = c; cells[2 * n + 1] = r; n++; }
        if (n == 0) continue;
        fw__grid_fill(g, cells, n, t->color[owner]);
        for (int32_t i = 0; i < n; i++) draw_borders(t, g, cells[2 * i], cells[2 * i + 1], owner);
    }
    free(cells);
}

FW_API void FW_CALL fw_territory_draw_worked(FwTerritory h, int32_t source, FwColor color)
{
    Territory *t = get(h, "fw_territory_draw_worked");
    Grid *g = t ? grid_of(t) : NULL;
    if (!g) return;
    refresh(t);
    for (int32_t i = 0; i < t->cols * t->rows; i++) {
        if (t->worked[i] != source) continue;
        float xy[FW_GRID_MAX_CORNERS * 2], cx, cy;
        int32_t c = i % t->cols, r = i / t->cols;
        int32_t n = g->shape->corners(g, c, r, xy);
        g->shape->center(g, c, r, &cx, &cy);
        for (int32_t k = 0; k < n; k++) {                    /* contorno un poco mas chico */
            int32_t j = (k + 1) % n;
            float in = 0.25f;
            fw_draw_line(xy[2 * k] + (cx - xy[2 * k]) * in, xy[2 * k + 1] + (cy - xy[2 * k + 1]) * in,
                         xy[2 * j] + (cx - xy[2 * j]) * in, xy[2 * j + 1] + (cy - xy[2 * j + 1]) * in, color);
        }
    }
}

/* ---- Partidas ------------------------------------------------------------------------------- *
 * { "next_id": 4, "sources": [{"id": 1, "owner": 0, "col": 3, "row": 4, "radius": 2,
 *   "worked": [c, r, c, r, ...]}] }  (los rendimientos y colores los pone el juego) */
FW_API FwBool FW_CALL fw_territory_to_data(FwTerritory h, FwData data, const char *path)
{
    Territory *t = get(h, "fw_territory_to_data");
    if (!t) return FW_FALSE;
    refresh(t);
    char root[200], k[300];
    snprintf(root, sizeof root, "%s%s", path ? path : "", path && *path ? "." : "");
    snprintf(k, sizeof k, "%snext_id", root);
    fw_data_set_number(data, k, t->next_id);
    snprintf(k, sizeof k, "%ssources", root);
    fw_data_set_list(data, k);
    for (int32_t s = 0; s < t->nsources; s++) {
        const Source *src = &t->sources[s];
        snprintf(k, sizeof k, "%ssources[%d].id", root, (int)s);
        fw_data_set_number(data, k, src->id);
        snprintf(k, sizeof k, "%ssources[%d].owner", root, (int)s);
        fw_data_set_number(data, k, src->owner);
        snprintf(k, sizeof k, "%ssources[%d].col", root, (int)s);
        fw_data_set_number(data, k, src->col);
        snprintf(k, sizeof k, "%ssources[%d].row", root, (int)s);
        fw_data_set_number(data, k, src->row);
        snprintf(k, sizeof k, "%ssources[%d].radius", root, (int)s);
        fw_data_set_number(data, k, src->radius);
        snprintf(k, sizeof k, "%ssources[%d].worked", root, (int)s);
        fw_data_set_list(data, k);
        snprintf(k, sizeof k, "%ssources[%d].worked[]", root, (int)s);
        for (int32_t i = 0; i < t->cols * t->rows; i++)
            if (t->worked[i] == src->id) {
                fw_data_set_number(data, k, i % t->cols);
                fw_data_set_number(data, k, i / t->cols);
            }
    }
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_territory_from_data(FwTerritory h, FwData data, const char *path)
{
    Territory *t = get(h, "fw_territory_from_data");
    if (!t) return FW_FALSE;
    char root[200], k[300];
    snprintf(root, sizeof root, "%s%s", path ? path : "", path && *path ? "." : "");
    snprintf(k, sizeof k, "%ssources", root);
    if (!fw_data_has(data, k)) { fw__set_error("fw_territory_from_data: no hay un territorio en '%s'", path ? path : ""); return FW_FALSE; }
    int32_t ns = fw_data_count(data, k);
    t->nsources = 0;
    memset(t->worked, 0, (size_t)t->cols * (size_t)t->rows * sizeof *t->worked);
    for (int32_t s = 0; s < ns; s++) {
        char kk[360];
        snprintf(kk, sizeof kk, "%s[%d].owner", k, (int)s);
        int32_t owner = (int32_t)fw_data_get_number(data, kk, 0);
        snprintf(kk, sizeof kk, "%s[%d].col", k, (int)s);
        int32_t col = (int32_t)fw_data_get_number(data, kk, 0);
        snprintf(kk, sizeof kk, "%s[%d].row", k, (int)s);
        int32_t row = (int32_t)fw_data_get_number(data, kk, 0);
        snprintf(kk, sizeof kk, "%s[%d].radius", k, (int)s);
        float radius = (float)fw_data_get_number(data, kk, 0);
        int32_t id = fw_territory_add_source(h, owner, col, row, radius);
        if (!id) return FW_FALSE;
        snprintf(kk, sizeof kk, "%s[%d].id", k, (int)s);
        find_source(t, id)->id = (int32_t)fw_data_get_number(data, kk, id);
    }
    snprintf(k, sizeof k, "%snext_id", root);
    t->next_id = (int32_t)fw_data_get_number(data, k, t->next_id);
    t->dirty = true;
    refresh(t);
    snprintf(k, sizeof k, "%ssources", root);
    for (int32_t s = 0; s < ns; s++) {
        char kk[360];
        snprintf(kk, sizeof kk, "%s[%d].worked", k, (int)s);
        int32_t nw = fw_data_count(data, kk);
        for (int32_t i = 0; i + 1 < nw; i += 2) {
            char kc[400], kr[400];
            snprintf(kc, sizeof kc, "%s[%d]", kk, (int)i);
            snprintf(kr, sizeof kr, "%s[%d]", kk, (int)i + 1);
            fw_territory_set_worked(h, t->sources[s].id, (int32_t)fw_data_get_number(data, kc, -1),
                                    (int32_t)fw_data_get_number(data, kr, -1), FW_TRUE);
        }
    }
    return FW_TRUE;
}
