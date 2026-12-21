/* fw_entity.c - Entidades: datos del juego + partes del motor pegadas.
 *
 * SOLID:
 *  - Cada tipo de parte pegable (cuerpo, animador, emisor) es una fila de
 *    k_parts con sus operaciones (liberar, leer/mover posicion): sumar otro
 *    tipo no toca el resto (abierto/cerrado).
 *  - Las partes se manejan por su API publica (fw_body_x, fw_emitter_...),
 *    nunca por sus estructuras (inversion de dependencias).
 *  - La grilla espacial es un modulo aparte (fw_spatial.c) que no sabe que
 *    son entidades; aca solo se decide cuando reconstruirla.
 */
#include "fw_internal.h"
#include "fw_handles.h"
#include "fw_spatial.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TAGS   64
#define MAX_KEYS   256
#define NAME_LEN   32
#define MAX_RESULTS 4096

enum { PART_BODY, PART_ANIM, PART_EMITTER, PART_KINDS };

typedef struct { int16_t key; float value; } Prop;

typedef struct Entity {
    FwEntity self;
    char     name[NAME_LEN];
    float    x, y, w, h;
    float    end_x, end_y, prev_x, prev_y;   /* al final de los ultimos dos pasos (suavizado) */
    uint64_t tags;
    Prop    *props; int32_t nprops, capprops;
    uint32_t part[PART_KINDS];
    bool     dead;
    uint32_t stamp;                          /* para no repetir en una consulta */
} Entity;

/* ---- Partes pegables (estrategias) ------------------------------------------ */
typedef struct {
    void (*release)(uint32_t h);
    bool (*get_pos)(uint32_t h, float *x, float *y, float *w, float *h_);   /* la parte manda la posicion */
    void (*follow)(uint32_t h, const Entity *e);                              /* la parte sigue a la entidad */
    void (*set_pos)(uint32_t h, float x, float y);
} PartOps;

static void rel_body(uint32_t h) { fw_body_free(h); }
static void rel_anim(uint32_t h) { fw_anim_free(h); }
static void rel_emitter(uint32_t h) { fw_emitter_free(h); }
static bool body_pos(uint32_t h, float *x, float *y, float *w, float *hh) { *x = fw_body_x(h); *y = fw_body_y(h); *w = fw_body_w(h); *hh = fw_body_h(h); return true; }
static void body_set(uint32_t h, float x, float y) { fw_body_set_position(h, x, y); }
static void emitter_follow(uint32_t h, const Entity *e) { fw_emitter_set_position(h, e->x + e->w * 0.5f, e->y + e->h * 0.5f); }

static const PartOps k_parts[PART_KINDS] = {
    [PART_BODY]    = { .release = rel_body, .get_pos = body_pos, .set_pos = body_set },
    [PART_ANIM]    = { .release = rel_anim },
    [PART_EMITTER] = { .release = rel_emitter, .follow = emitter_follow },
};

/* ---- Estado ------------------------------------------------------------------ */
static FwPool     g_pool;
static char       g_tags[MAX_TAGS][NAME_LEN]; static int32_t g_ntags;
static char       g_keys[MAX_KEYS][NAME_LEN]; static int32_t g_nkeys;
static FwSpatial *g_grid;
static float      g_cell = 64;
static int64_t    g_built_frame = -1;
static bool       g_dirty = true;
static FwEntity   g_res[MAX_RESULTS]; static float g_dist[MAX_RESULTS]; static int32_t g_nres;
static uint32_t   g_stamp;

static Entity *peek(FwEntity h) { Entity *e = fw__pool_get(&g_pool, h); return e && !e->dead ? e : NULL; }
static Entity *get(FwEntity h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Entity *e = peek(h);
    if (!e) fw__set_error("%s: entidad invalida (%u)", fn, (unsigned)h);
    return e;
}

/* La posicion verdadera: la de su cuerpo si tiene, si no la propia */
static void sync(Entity *e)
{
    for (int k = 0; k < PART_KINDS; k++)
        if (e->part[k] && k_parts[k].get_pos && k_parts[k].get_pos(e->part[k], &e->x, &e->y, &e->w, &e->h)) break;
}

static void free_entity(void *item)
{
    Entity *e = item;
    for (int k = 0; k < PART_KINDS; k++) if (e->part[k]) k_parts[k].release(e->part[k]);
    free(e->props);
    free(e);
}

static void ent_begin_frame(void)
{
    /* liberar las destruidas el frame anterior */
    for (uint32_t h = fw__pool_next(&g_pool, 0); h; ) {
        uint32_t next = fw__pool_next(&g_pool, h);
        Entity *e = fw__pool_get(&g_pool, h);
        if (e && e->dead) free_entity(fw__pool_remove(&g_pool, h));
        h = next;
    }
}

/* Despues de la fisica (orden de la tabla): las partes que siguen a la entidad */
static void ent_after_events(void)
{
    for (uint32_t h = fw__pool_next(&g_pool, 0); h; h = fw__pool_next(&g_pool, h)) {
        Entity *e = peek(h);
        if (!e) continue;
        sync(e);
        for (int k = 0; k < PART_KINDS; k++) if (e->part[k] && k_parts[k].follow) k_parts[k].follow(e->part[k], e);
    }
    g_dirty = true;
}

/* Al terminar cada paso fijo: recordar donde quedo (para suavizar el dibujo) */
static void ent_fixed_step(float dt)
{
    (void)dt;
    for (uint32_t h = fw__pool_next(&g_pool, 0); h; h = fw__pool_next(&g_pool, h)) {
        Entity *e = peek(h);
        if (!e) continue;
        sync(e);
        e->prev_x = e->end_x; e->prev_y = e->end_y;
        e->end_x = e->x; e->end_y = e->y;
    }
    g_dirty = true;
}

static bool ent_init(void)
{
    fw__pool_init(&g_pool);
    g_ntags = g_nkeys = 0; g_cell = 64; g_built_frame = -1; g_dirty = true; g_nres = 0;
    g_grid = fw__spatial_create(g_cell);
    return g_grid != NULL;
}

static void ent_shutdown(void) { fw__pool_clear(&g_pool, free_entity); fw__spatial_destroy(g_grid); g_grid = NULL; }

static void ent_debug_text(char *out, size_t size)
{
    snprintf(out, size, "entidades: %u (%d etiquetas, grilla %d celdas de %.0f px)", (unsigned)fw__pool_live_count(&g_pool),
             (int)g_ntags, g_grid ? (int)fw__spatial_cells_used(g_grid) : 0, (double)g_cell);
}

const FwSubsystem fw__entity_subsystem = {
    .name = "entity",
    .init = ent_init,
    .shutdown = ent_shutdown,
    .begin_frame = ent_begin_frame,
    .after_events = ent_after_events,
    .fixed_step = ent_fixed_step,
    .debug_text = ent_debug_text,
};

/* ---- Nombres internos (etiquetas y claves) ----------------------------------- */
static int32_t intern(char (*table)[NAME_LEN], int32_t *n, int32_t max, const char *s, bool create, const char *fn)
{
    for (int32_t i = 0; i < *n; i++) if (!strcmp(table[i], s)) return i;
    if (!create) return -1;
    if (*n == max) { fw__set_error("%s: demasiados nombres distintos (max %d)", fn, (int)max); return -1; }
    if (strlen(s) >= NAME_LEN) { fw__set_error("%s: nombre demasiado largo '%s'", fn, s); return -1; }
    strcpy(table[*n], s);
    return (*n)++;
}

/* mascara de una etiqueta; 0 = todas (sin etiqueta), UINT64_MAX... no: usamos bool */
static bool tag_mask(const char *tag, uint64_t *mask)
{
    if (!tag || !*tag) { *mask = 0; return true; }
    int32_t i = intern(g_tags, &g_ntags, MAX_TAGS, tag, false, "");
    if (i < 0) return false;                     /* etiqueta que nadie tiene: ninguna coincide */
    *mask = 1ull << i;
    return true;
}
static bool matches(const Entity *e, uint64_t mask) { return mask == 0 || (e->tags & mask); }

/* ---- API ------------------------------------------------------------------------ */
FW_API FwEntity FW_CALL fw_entity_create(float x, float y, float w, float h)
{
    FW_CHECK_INIT(FW_NONE);
    Entity *e = calloc(1, sizeof *e);
    if (!e) { fw__set_error("fw_entity_create: sin memoria"); return FW_NONE; }
    e->x = e->end_x = e->prev_x = x; e->y = e->end_y = e->prev_y = y;
    e->w = w > 0 ? w : 0; e->h = h > 0 ? h : 0;
    FwEntity hd = fw__pool_add(&g_pool, e);
    if (!hd) { free(e); fw__set_error("fw_entity_create: sin memoria"); return FW_NONE; }
    e->self = hd;
    g_dirty = true;
    return hd;
}

FW_API void FW_CALL fw_entity_destroy(FwEntity h)
{
    FW_CHECK_INIT_VOID();
    Entity *e = peek(h);
    if (e) { e->dead = true; g_dirty = true; }
}

FW_API FwBool  FW_CALL fw_entity_exists(FwEntity h) { FW_CHECK_INIT(FW_FALSE); return peek(h) != NULL; }

FW_API int32_t FW_CALL fw_entity_count(const char *tag)
{
    FW_CHECK_INIT(0);
    uint64_t m;
    if (!tag_mask(tag, &m)) return 0;
    int32_t n = 0;
    for (uint32_t h = fw__pool_next(&g_pool, 0); h; h = fw__pool_next(&g_pool, h)) { Entity *e = peek(h); n += e && matches(e, m); }
    return n;
}

FW_API void FW_CALL fw_entity_set_name(FwEntity h, const char *name)
{
    Entity *e = get(h, "fw_entity_set_name");
    if (e) snprintf(e->name, sizeof e->name, "%s", name ? name : "");
}
FW_API const char *FW_CALL fw_entity_name(FwEntity h) { Entity *e = get(h, "fw_entity_name"); return e ? e->name : ""; }
FW_API FwEntity FW_CALL fw_entity_find(const char *name)
{
    FW_CHECK_INIT(FW_NONE);
    if (!name || !*name) return FW_NONE;
    for (uint32_t h = fw__pool_next(&g_pool, 0); h; h = fw__pool_next(&g_pool, h)) { Entity *e = peek(h); if (e && !strcmp(e->name, name)) return h; }
    return FW_NONE;
}

FW_API void FW_CALL fw_entity_set_position(FwEntity h, float x, float y)
{
    Entity *e = get(h, "fw_entity_set_position");
    if (!e) return;
    e->x = x; e->y = y;
    for (int k = 0; k < PART_KINDS; k++) if (e->part[k] && k_parts[k].set_pos) k_parts[k].set_pos(e->part[k], x, y);
    if (!fw__fixed_on()) { e->end_x = e->prev_x = x; e->end_y = e->prev_y = y; }
    g_dirty = true;
}

FW_API void FW_CALL fw_entity_set_size(FwEntity h, float w, float hh)
{
    Entity *e = get(h, "fw_entity_set_size");
    if (e) { e->w = w > 0 ? w : 0; e->h = hh > 0 ? hh : 0; g_dirty = true; }
}

#define GETTER(fn, expr) FW_API float FW_CALL fn(FwEntity h) { Entity *e = get(h, #fn); if (!e) return 0; sync(e); return expr; }
GETTER(fw_entity_x, e->x)
GETTER(fw_entity_y, e->y)
GETTER(fw_entity_w, e->w)
GETTER(fw_entity_h, e->h)

FW_API float FW_CALL fw_entity_render_x(FwEntity h)
{
    Entity *e = get(h, "fw_entity_render_x");
    if (!e) return 0;
    if (e->part[PART_BODY]) return fw_body_render_x(e->part[PART_BODY]);
    return fw__fixed_on() ? e->prev_x + (e->end_x - e->prev_x) * fw_fixed_alpha() : e->x;
}
FW_API float FW_CALL fw_entity_render_y(FwEntity h)
{
    Entity *e = get(h, "fw_entity_render_y");
    if (!e) return 0;
    if (e->part[PART_BODY]) return fw_body_render_y(e->part[PART_BODY]);
    return fw__fixed_on() ? e->prev_y + (e->end_y - e->prev_y) * fw_fixed_alpha() : e->y;
}

FW_API void FW_CALL fw_entity_add_tag(FwEntity h, const char *tag)
{
    Entity *e = get(h, "fw_entity_add_tag");
    if (!e || !tag || !*tag) return;
    int32_t i = intern(g_tags, &g_ntags, MAX_TAGS, tag, true, "fw_entity_add_tag");
    if (i >= 0) e->tags |= 1ull << i;
}
FW_API void FW_CALL fw_entity_remove_tag(FwEntity h, const char *tag)
{
    Entity *e = get(h, "fw_entity_remove_tag");
    uint64_t m;
    if (e && tag && *tag && tag_mask(tag, &m)) e->tags &= ~m;
}
FW_API FwBool FW_CALL fw_entity_has_tag(FwEntity h, const char *tag)
{
    Entity *e = get(h, "fw_entity_has_tag");
    uint64_t m;
    return e && tag && *tag && tag_mask(tag, &m) && (e->tags & m);
}

static Prop *prop(Entity *e, const char *key, bool create, const char *fn)
{
    if (!key || !*key) { fw__set_error("%s: clave vacia", fn); return NULL; }
    int32_t k = intern(g_keys, &g_nkeys, MAX_KEYS, key, create, fn);
    if (k < 0) return NULL;
    for (int32_t i = 0; i < e->nprops; i++) if (e->props[i].key == k) return &e->props[i];
    if (!create) return NULL;
    if (e->nprops == e->capprops) {
        int32_t cap = e->capprops ? e->capprops * 2 : 4;
        Prop *p = realloc(e->props, (size_t)cap * sizeof *p);
        if (!p) { fw__set_error("%s: sin memoria", fn); return NULL; }
        e->props = p; e->capprops = cap;
    }
    e->props[e->nprops] = (Prop){ (int16_t)k, 0 };
    return &e->props[e->nprops++];
}

FW_API void   FW_CALL fw_entity_set(FwEntity h, const char *key, float v) { Entity *e = get(h, "fw_entity_set"); Prop *p = e ? prop(e, key, true, "fw_entity_set") : NULL; if (p) p->value = v; }
FW_API float  FW_CALL fw_entity_get(FwEntity h, const char *key) { Entity *e = get(h, "fw_entity_get"); Prop *p = e ? prop(e, key, false, "fw_entity_get") : NULL; return p ? p->value : 0.0f; }
FW_API FwBool FW_CALL fw_entity_has(FwEntity h, const char *key) { Entity *e = get(h, "fw_entity_has"); return e && prop(e, key, false, "fw_entity_has") != NULL; }
FW_API float  FW_CALL fw_entity_add(FwEntity h, const char *key, float amount)
{
    Entity *e = get(h, "fw_entity_add");
    Prop *p = e ? prop(e, key, true, "fw_entity_add") : NULL;
    if (!p) return 0;
    p->value += amount;
    return p->value;
}

static void attach(FwEntity h, int kind, uint32_t part, const char *fn)
{
    Entity *e = get(h, fn);
    if (!e) return;
    if (e->part[kind] && e->part[kind] != part) k_parts[kind].release(e->part[kind]);   /* reemplaza: la vieja se libera */
    e->part[kind] = part;
    if (part && k_parts[kind].set_pos && !k_parts[kind].get_pos) k_parts[kind].set_pos(part, e->x, e->y);
    if (part && k_parts[kind].follow) k_parts[kind].follow(part, e);
    sync(e);
    e->end_x = e->prev_x = e->x; e->end_y = e->prev_y = e->y;
    g_dirty = true;
}
FW_API void FW_CALL fw_entity_attach_body(FwEntity h, FwBody b)        { attach(h, PART_BODY, b, "fw_entity_attach_body"); }
FW_API void FW_CALL fw_entity_attach_anim(FwEntity h, FwAnimator a)    { attach(h, PART_ANIM, a, "fw_entity_attach_anim"); }
FW_API void FW_CALL fw_entity_attach_emitter(FwEntity h, FwEmitter em) { attach(h, PART_EMITTER, em, "fw_entity_attach_emitter"); }
FW_API FwBody     FW_CALL fw_entity_body(FwEntity h)    { Entity *e = get(h, "fw_entity_body");    return e ? e->part[PART_BODY] : FW_NONE; }
FW_API FwAnimator FW_CALL fw_entity_anim(FwEntity h)    { Entity *e = get(h, "fw_entity_anim");    return e ? e->part[PART_ANIM] : FW_NONE; }
FW_API FwEmitter  FW_CALL fw_entity_emitter(FwEntity h) { Entity *e = get(h, "fw_entity_emitter"); return e ? e->part[PART_EMITTER] : FW_NONE; }

FW_API FwEntity FW_CALL fw_entity_next(FwEntity after, const char *tag)
{
    FW_CHECK_INIT(FW_NONE);
    uint64_t m;
    if (!tag_mask(tag, &m)) return FW_NONE;
    for (uint32_t h = fw__pool_next(&g_pool, after); h; h = fw__pool_next(&g_pool, h)) {
        Entity *e = peek(h);
        if (e && matches(e, m)) return h;
    }
    return FW_NONE;
}

/* ---- Consultas por zona ------------------------------------------------------------ */
static void rebuild(void)
{
    if (!g_dirty && g_built_frame == fw_frame_count()) return;
    fw__spatial_clear(g_grid, g_cell);
    for (uint32_t h = fw__pool_next(&g_pool, 0); h; h = fw__pool_next(&g_pool, h)) {
        Entity *e = peek(h);
        if (!e) continue;
        sync(e);
        fw__spatial_insert(g_grid, h, e->x, e->y, e->w, e->h);
    }
    g_built_frame = fw_frame_count();
    g_dirty = false;
}

typedef struct { uint64_t mask; float x0, y0, x1, y1; bool circle; float cx, cy, r2; } Query;

static void collect(uint32_t h, void *ud)
{
    const Query *q = ud;
    Entity *e = peek(h);
    if (!e || e->stamp == g_stamp || !matches(e, q->mask) || g_nres == MAX_RESULTS) return;
    e->stamp = g_stamp;
    if (!(e->x <= q->x1 && q->x0 <= e->x + e->w && e->y <= q->y1 && q->y0 <= e->y + e->h)) return;
    float d2 = 0;
    if (q->circle) {                              /* punto de la caja mas cercano al centro */
        float px = q->cx < e->x ? e->x : q->cx > e->x + e->w ? e->x + e->w : q->cx;
        float py = q->cy < e->y ? e->y : q->cy > e->y + e->h ? e->y + e->h : q->cy;
        d2 = (px - q->cx) * (px - q->cx) + (py - q->cy) * (py - q->cy);
        if (d2 > q->r2) return;
    }
    g_res[g_nres] = h; g_dist[g_nres] = d2; g_nres++;
}

static int32_t run_query(Query *q)
{
    g_nres = 0;
    if (++g_stamp == 0) {                         /* dio la vuelta: limpiar marcas */
        for (uint32_t h = fw__pool_next(&g_pool, 0); h; h = fw__pool_next(&g_pool, h)) { Entity *e = fw__pool_get(&g_pool, h); if (e) e->stamp = 0; }
        g_stamp = 1;
    }
    rebuild();
    fw__spatial_query(g_grid, q->x0, q->y0, q->x1, q->y1, collect, q);
    if (q->circle)                                /* de cerca a lejos (insercion: suelen ser pocas) */
        for (int32_t i = 1; i < g_nres; i++) {
            FwEntity h = g_res[i]; float d = g_dist[i]; int32_t j = i - 1;
            while (j >= 0 && g_dist[j] > d) { g_res[j + 1] = g_res[j]; g_dist[j + 1] = g_dist[j]; j--; }
            g_res[j + 1] = h; g_dist[j + 1] = d;
        }
    return g_nres;
}

FW_API int32_t FW_CALL fw_entity_query_rect(float x, float y, float w, float h, const char *tag)
{
    FW_CHECK_INIT(0);
    Query q = { 0 };
    if (!tag_mask(tag, &q.mask)) { g_nres = 0; return 0; }
    if (w < 0) { x += w; w = -w; }                /* recuadro arrastrado hacia atras */
    if (h < 0) { y += h; h = -h; }
    q.x0 = x; q.y0 = y; q.x1 = x + w; q.y1 = y + h;
    return run_query(&q);
}

FW_API int32_t FW_CALL fw_entity_query_radius(float x, float y, float r, const char *tag)
{
    FW_CHECK_INIT(0);
    Query q = { 0 };
    if (!tag_mask(tag, &q.mask) || r < 0) { g_nres = 0; return 0; }
    q.x0 = x - r; q.y0 = y - r; q.x1 = x + r; q.y1 = y + r;
    q.circle = true; q.cx = x; q.cy = y; q.r2 = r * r;
    return run_query(&q);
}

FW_API FwEntity FW_CALL fw_entity_query_result(int32_t i)
{
    FW_CHECK_INIT(FW_NONE);
    return i >= 0 && i < g_nres ? g_res[i] : FW_NONE;
}

FW_API FwEntity FW_CALL fw_entity_nearest(float x, float y, const char *tag, float max_distance)
{
    FW_CHECK_INIT(FW_NONE);
    return fw_entity_query_radius(x, y, max_distance, tag) > 0 ? g_res[0] : FW_NONE;
}

FW_API void FW_CALL fw_entity_set_cell_size(float px)
{
    FW_CHECK_INIT_VOID();
    if (px >= 4) { g_cell = px; g_dirty = true; }
}

/* ---- Partidas ---------------------------------------------------------------------- *
 * Se guarda lo que es de la entidad: nombre, lugar, tamano, etiquetas y valores.
 * Cuerpo, animacion y emisor NO (son recursos del juego): al cargar, el juego
 * los vuelve a poner segun las etiquetas (fw_entity_next(0, "enemigo")...). */
FW_API int32_t FW_CALL fw_entity_to_data(FwData data, const char *path, const char *tag)
{
    FW_CHECK_INIT(0);
    if (!path || !*path) { fw__set_error("fw_entity_to_data: falta el camino"); return 0; }
    fw_data_set_list(data, path);
    if (fw_data_type(data, path) != FW_DATA_LIST) return 0;
    uint64_t m = 0;
    if (tag && *tag && !tag_mask(tag, &m)) return 0;                   /* etiqueta que nadie tiene */
    char k[400];
    int32_t n = 0;
    for (uint32_t h = fw__pool_next(&g_pool, 0); h; h = fw__pool_next(&g_pool, h)) {
        Entity *e = peek(h);
        if (!e || !matches(e, m)) continue;
        sync(e);
        #define K(fmt, ...) (snprintf(k, sizeof k, "%s[%d]" fmt, path, (int)n, __VA_ARGS__), k)
        fw_data_set_text(data, K(".name%s", ""), e->name);
        fw_data_set_number(data, K(".x%s", ""), e->x);
        fw_data_set_number(data, K(".y%s", ""), e->y);
        fw_data_set_number(data, K(".w%s", ""), e->w);
        fw_data_set_number(data, K(".h%s", ""), e->h);
        fw_data_set_list(data, K(".tags%s", ""));
        for (int32_t t = 0; t < g_ntags; t++)
            if (e->tags & (1ull << t)) fw_data_set_text(data, K(".tags[]%s", ""), g_tags[t]);
        fw_data_set_object(data, K(".values%s", ""));
        for (int32_t p = 0; p < e->nprops; p++)
            fw_data_set_number(data, K(".values.%s", g_keys[e->props[p].key]), e->props[p].value);
        #undef K
        n++;
    }
    return n;
}

FW_API int32_t FW_CALL fw_entity_from_data(FwData data, const char *path)
{
    FW_CHECK_INIT(0);
    if (!path || !*path || fw_data_type(data, path) != FW_DATA_LIST) {
        fw__set_error("fw_entity_from_data: no hay una lista en '%s'", path ? path : "");
        return 0;
    }
    char k[400], vk[800];
    int32_t made = 0;
    for (int32_t i = 0, n = fw_data_count(data, path); i < n; i++) {
        #define K(fmt, ...) (snprintf(k, sizeof k, "%s[%d]" fmt, path, (int)i, __VA_ARGS__), k)
        FwEntity en = fw_entity_create((float)fw_data_get_number(data, K(".x%s", ""), 0), (float)fw_data_get_number(data, K(".y%s", ""), 0),
                                       (float)fw_data_get_number(data, K(".w%s", ""), 0), (float)fw_data_get_number(data, K(".h%s", ""), 0));
        if (!en) break;
        made++;
        const char *name = fw_data_get_text(data, K(".name%s", ""), "");
        if (name[0]) fw_entity_set_name(en, name);
        for (int32_t t = 0, nt = fw_data_count(data, K(".tags%s", "")); t < nt; t++)
            fw_entity_add_tag(en, fw_data_get_text(data, K(".tags[%d]", (int)t), ""));
        K(".values%s", "");
        for (int32_t v = 0, nv = fw_data_count(data, k); v < nv; v++) {
            const char *key = fw_data_key(data, k, v);
            snprintf(vk, sizeof vk, "%s.%s", k, key);
            fw_entity_set(en, key, (float)fw_data_get_number(data, vk, 0));
            K(".values%s", "");                                       /* (fw_data_key puede reusar su texto) */
        }
        #undef K
    }
    return made;
}
