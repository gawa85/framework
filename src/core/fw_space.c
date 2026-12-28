/* fw_space.c - Grilla espacial publica sobre fw_spatial.c (la de las entidades).
 * Las cosas se guardan en una lista (id -> lugar con una tabla hash) y la
 * grilla se rearma, una sola vez, en la primera consulta despues de cambios. */
#include "fw_internal.h"
#include "fw_handles.h"
#include "fw_spatial.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int32_t id; float x, y, r; uint32_t seen; } Item;

typedef struct {
    uint32_t   handle;
    float      cell;
    Item      *it;
    int32_t    n, cap;
    int32_t   *slot;                     /* tabla hash: id -> lugar + 1 (0 = vacio) */
    int32_t    slot_cap;                 /* potencia de 2 */
    FwSpatial *grid;
    bool       dirty;
    float      max_r;
    uint32_t   seen;                     /* para no repetir resultados */
} Space;

typedef struct { float d; int32_t id; } Hit;

static FwPool   g_pool;
static Hit     *g_hits;
static int32_t  g_nhits, g_caphits;

static uint32_t mix(int32_t id) { uint32_t x = (uint32_t)id * 0x9E3779B1u; return x ^ (x >> 15); }

/* lugar de id en la tabla (la casilla donde esta o donde iria) */
static int32_t find_slot(const Space *s, int32_t id)
{
    int32_t mask = s->slot_cap - 1, i = (int32_t)(mix(id) & (uint32_t)mask);
    while (s->slot[i] && s->it[s->slot[i] - 1].id != id) i = (i + 1) & mask;
    return i;
}

static bool grow_table(Space *s)
{
    int32_t cap = s->slot_cap ? s->slot_cap * 2 : 256;
    int32_t *t = calloc((size_t)cap, sizeof *t);
    if (!t) return false;
    free(s->slot);
    s->slot = t;
    s->slot_cap = cap;
    for (int32_t k = 0; k < s->n; k++) s->slot[find_slot(s, s->it[k].id)] = k + 1;
    return true;
}

/* borrar de la tabla sin marcas: corre hacia atras los que siguen */
static void table_erase(Space *s, int32_t i)
{
    int32_t mask = s->slot_cap - 1, j = i;
    s->slot[i] = 0;
    for (;;) {
        j = (j + 1) & mask;
        if (!s->slot[j]) return;
        int32_t home = (int32_t)(mix(s->it[s->slot[j] - 1].id) & (uint32_t)mask);
        bool between = i <= j ? (i < home && home <= j) : (i < home || home <= j);
        if (between) continue;
        s->slot[i] = s->slot[j];
        s->slot[j] = 0;
        i = j;
    }
}

static Space *get(FwSpace h, const char *who)
{
    Space *s = fw__pool_get(&g_pool, h);
    if (!s) fw__set_error("%s: espacio invalido (%u)", who, (unsigned)h);
    return s;
}

FW_API FwSpace FW_CALL fw_space_create(float cell_size)
{
    FW_CHECK_INIT(0);
    Space *s = calloc(1, sizeof *s);
    if (!s) return 0;
    s->cell = cell_size >= 1 ? cell_size : 32;
    s->grid = fw__spatial_create(s->cell);
    if (!s->grid || !grow_table(s)) { fw__spatial_destroy(s->grid); free(s); return 0; }
    s->handle = fw__pool_add(&g_pool, s);
    if (!s->handle) { fw__spatial_destroy(s->grid); free(s->slot); free(s); return 0; }
    return s->handle;
}

static void destroy(void *p) { Space *s = p; fw__spatial_destroy(s->grid); free(s->it); free(s->slot); free(s); }

FW_API void FW_CALL fw_space_free(FwSpace h) { FW_CHECK_INIT_VOID(); Space *s = fw__pool_remove(&g_pool, h); if (s) destroy(s); }

FW_API void FW_CALL fw_space_clear(FwSpace h)
{
    FW_CHECK_INIT_VOID();
    Space *s = get(h, "fw_space_clear");
    if (!s) return;
    s->n = 0;
    memset(s->slot, 0, (size_t)s->slot_cap * sizeof *s->slot);
    s->dirty = true;
}

FW_API void FW_CALL fw_space_set(FwSpace h, int32_t id, float x, float y, float radius)
{
    FW_CHECK_INIT_VOID();
    Space *s = get(h, "fw_space_set");
    if (!s) return;
    if (id < 0) { fw__set_error("fw_space_set: el id tiene que ser 0 o mas (%d)", (int)id); return; }
    if (radius < 0) radius = 0;
    int32_t i = find_slot(s, id);
    if (!s->slot[i]) {
        if ((s->n + 1) * 2 > s->slot_cap) {
            if (!grow_table(s)) { fw__set_error("fw_space_set: sin memoria"); return; }
            i = find_slot(s, id);
        }
        if (s->n == s->cap) {
            int32_t cap = s->cap ? s->cap * 2 : 256;
            Item *it = realloc(s->it, (size_t)cap * sizeof *it);
            if (!it) { fw__set_error("fw_space_set: sin memoria"); return; }
            s->it = it;
            s->cap = cap;
        }
        s->it[s->n] = (Item){ id, x, y, radius, 0 };
        s->slot[i] = ++s->n;
    } else {
        Item *it = &s->it[s->slot[i] - 1];
        it->x = x; it->y = y; it->r = radius;
    }
    s->dirty = true;
}

FW_API void FW_CALL fw_space_remove(FwSpace h, int32_t id)
{
    FW_CHECK_INIT_VOID();
    Space *s = get(h, "fw_space_remove");
    if (!s || id < 0) return;
    int32_t i = find_slot(s, id);
    if (!s->slot[i]) return;
    int32_t k = s->slot[i] - 1, last = s->n - 1;
    table_erase(s, i);
    if (k != last) {                     /* el ultimo pasa al hueco */
        s->it[k] = s->it[last];
        s->slot[find_slot(s, s->it[k].id)] = k + 1;
    }
    s->n--;
    s->dirty = true;
}

FW_API FwBool FW_CALL fw_space_has(FwSpace h, int32_t id)
{
    FW_CHECK_INIT(FW_FALSE);
    Space *s = get(h, "fw_space_has");
    return s && id >= 0 && s->slot[find_slot(s, id)] != 0;
}

FW_API int32_t FW_CALL fw_space_count(FwSpace h) { FW_CHECK_INIT(0); Space *s = get(h, "fw_space_count"); return s ? s->n : 0; }

static void rebuild(Space *s)
{
    if (!s->dirty) return;
    fw__spatial_clear(s->grid, s->cell);
    s->max_r = 0;
    for (int32_t k = 0; k < s->n; k++) {
        const Item *it = &s->it[k];
        fw__spatial_insert(s->grid, (uint32_t)k, it->x - it->r, it->y - it->r, it->r * 2, it->r * 2);
        if (it->r > s->max_r) s->max_r = it->r;
    }
    s->dirty = false;
}

static bool push_hit(float d, int32_t id)
{
    if (g_nhits == g_caphits) {
        int32_t cap = g_caphits ? g_caphits * 2 : 256;
        Hit *h = realloc(g_hits, (size_t)cap * sizeof *h);
        if (!h) return false;
        g_hits = h;
        g_caphits = cap;
    }
    g_hits[g_nhits++] = (Hit){ d, id };
    return true;
}

typedef struct { Space *s; float x, y, r, x1, y1; bool circle; } Query;

static void on_found(uint32_t k, void *ud)
{
    Query *q = ud;
    Item *it = &q->s->it[k];
    if (it->seen == q->s->seen) return;
    it->seen = q->s->seen;
    if (q->circle) {
        float dx = it->x - q->x, dy = it->y - q->y, reach = q->r + it->r;
        float d2 = dx * dx + dy * dy;
        if (d2 <= reach * reach) push_hit(sqrtf(d2), it->id);
    } else {
        float cx = it->x < q->x ? q->x : it->x > q->x1 ? q->x1 : it->x;      /* punto del rect mas cerca */
        float cy = it->y < q->y ? q->y : it->y > q->y1 ? q->y1 : it->y;
        float dx = it->x - cx, dy = it->y - cy;
        if (dx * dx + dy * dy <= it->r * it->r) push_hit(0, it->id);
    }
}

static int by_distance(const void *a, const void *b)
{
    const Hit *x = a, *y = b;
    if (x->d != y->d) return x->d < y->d ? -1 : 1;
    return (x->id > y->id) - (x->id < y->id);
}

static void run_query(Space *s, Query *q, float x0, float y0, float x1, float y1)
{
    rebuild(s);
    if (++s->seen == 0) {                /* dio la vuelta: limpiar marcas */
        for (int32_t k = 0; k < s->n; k++) s->it[k].seen = 0;
        s->seen = 1;
    }
    fw__spatial_query(s->grid, x0 - s->max_r, y0 - s->max_r, x1 + s->max_r, y1 + s->max_r, on_found, q);
    if (g_nhits > 1) qsort(g_hits, (size_t)g_nhits, sizeof *g_hits, by_distance);
}

FW_API int32_t FW_CALL fw_space_query_radius(FwSpace h, float x, float y, float radius)
{
    FW_CHECK_INIT(0);
    g_nhits = 0;
    Space *s = get(h, "fw_space_query_radius");
    if (!s || radius < 0) return 0;
    Query q = { s, x, y, radius, 0, 0, true };
    run_query(s, &q, x - radius, y - radius, x + radius, y + radius);
    return g_nhits;
}

FW_API int32_t FW_CALL fw_space_query_rect(FwSpace h, float x, float y, float w, float hgt)
{
    FW_CHECK_INIT(0);
    g_nhits = 0;
    Space *s = get(h, "fw_space_query_rect");
    if (!s) return 0;
    if (w < 0) { x += w; w = -w; }
    if (hgt < 0) { y += hgt; hgt = -hgt; }
    Query q = { s, x, y, 0, x + w, y + hgt, false };
    run_query(s, &q, x, y, x + w, y + hgt);       /* todas a distancia 0: quedan por id */
    return g_nhits;
}

FW_API int32_t FW_CALL fw_space_result(int32_t i) { FW_CHECK_INIT(-1); return i >= 0 && i < g_nhits ? g_hits[i].id : -1; }

FW_API int32_t FW_CALL fw_space_nearest(FwSpace h, float x, float y, float max_distance, int32_t except_id)
{
    FW_CHECK_INIT(-1);
    Space *s = get(h, "fw_space_nearest");
    if (!s || s->n == 0) return -1;
    float limit = max_distance > 0 ? max_distance : 1e30f;
    float r = s->cell;
    for (;;) {                           /* circulos cada vez mas grandes */
        if (r > limit) r = limit;
        g_nhits = 0;
        Query q = { s, x, y, r, 0, 0, true };
        run_query(s, &q, x - r, y - r, x + r, y + r);
        int32_t best = -1;
        float best_d = 0;
        for (int32_t k = 0; k < g_nhits; k++) {
            int32_t id = g_hits[k].id;
            if (id == except_id) continue;
            const Item *it = &s->it[s->slot[find_slot(s, id)] - 1];
            float dx = it->x - x, dy = it->y - y, d = sqrtf(dx * dx + dy * dy);
            if (d <= r && d <= limit && (best < 0 || d < best_d || (d == best_d && id < best))) { best = id; best_d = d; }
        }
        g_nhits = 0;
        if (best >= 0 || r >= limit || r > 1e7f) return best;
        r *= 2;
    }
}

static void free_all(void *p) { destroy(p); }
static bool space_init(void) { fw__pool_init(&g_pool); g_nhits = 0; return true; }
static void space_shutdown(void) { fw__pool_clear(&g_pool, free_all); free(g_hits); g_hits = NULL; g_nhits = g_caphits = 0; }

const FwSubsystem fw__space_subsystem = { .name = "space", .init = space_init, .shutdown = space_shutdown };
