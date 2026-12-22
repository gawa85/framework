/* fw_world.c - Zonas con memoria: mapa, entidades y marcas por zona en un FwData (fw_world.h). */
#include "fw_internal.h"
#include "fw_handles.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN 32
enum { FADE_NONE, FADE_OUT, FADE_IN };

typedef struct { char name[NAME_LEN]; int32_t col, row; } Spawn;
typedef struct { int32_t col, row; char to[NAME_LEN], spawn[NAME_LEN]; } Link;

typedef struct {
    char    name[NAME_LEN];
    char   *map;
    Spawn  *spawns;
    int32_t nspawns, capspawns;
    Link   *links;
    int32_t nlinks, caplinks;
} Zone;

typedef struct {
    FwData  data;
    bool    own;
    Zone   *zones;
    int32_t nzones, capzones;
    int32_t current;                    /* -1: ninguna */
    FwGrid  grid;
    char    tag[NAME_LEN];
    int32_t spawn_col, spawn_row;
    bool    first, entered, pending;
    int32_t phase;                      /* fundido */
    float   t, fade;
    FwColor color;
    int32_t next_zone;
    char    next_spawn[NAME_LEN];
} World;

static FwPool g_pool;

static void free_world(void *p)
{
    World *w = p;
    if (w->grid) fw_grid_free(w->grid);
    for (int32_t i = 0; i < w->nzones; i++) {
        free(w->zones[i].map);
        free(w->zones[i].spawns);
        free(w->zones[i].links);
    }
    free(w->zones);
    if (w->own) fw_data_free(w->data);
    free(w);
}

static bool grow(void **arr, int32_t *cap, int32_t need, size_t size)
{
    if (need <= *cap) return true;
    int32_t c = *cap ? *cap * 2 : 4;
    while (c < need) c *= 2;
    void *n = realloc(*arr, (size_t)c * size);
    if (!n) return false;
    *arr = n;
    *cap = c;
    return true;
}

static bool name_ok(const char *s, const char *fn)
{
    bool ok = s && *s && strlen(s) < NAME_LEN;
    for (const char *c = s; ok && *c; c++) ok = isalnum((unsigned char)*c) || *c == '_';
    if (!ok) fw__set_error("%s: el nombre '%s' va con letras, numeros y _ (hasta %d)", fn, s ? s : "", NAME_LEN - 1);
    return ok;
}

/* "world.zones.<zona>.<campo>" */
static void zpath(char *out, size_t size, const char *zone, const char *field)
{
    snprintf(out, size, "world.zones.%s%s%s", zone, *field ? "." : "", field);
}

static int32_t find_zone(const World *w, const char *name)
{
    if (!name) return -1;
    for (int32_t i = 0; i < w->nzones; i++)
        if (strcmp(w->zones[i].name, name) == 0) return i;
    return -1;
}

/* ---- Entrar y salir ------------------------------------------------------------------ */
static void destroy_zone_entities(World *w)
{
    if (!w->tag[0]) return;
    FwEntity e = fw_entity_next(FW_NONE, w->tag);
    while (e) {
        FwEntity next = fw_entity_next(e, w->tag);
        fw_entity_destroy(e);
        e = next;
    }
}

/* Pasa la zona actual al FwData (sin cerrarla) */
static void store(World *w)
{
    if (w->current < 0) return;
    char k[128];
    const char *zone = w->zones[w->current].name;
    zpath(k, sizeof k, zone, "map");
    if (w->grid) fw_grid_to_data(w->grid, w->data, k);
    if (w->tag[0]) {
        zpath(k, sizeof k, zone, "entities");
        fw_entity_to_data(w->data, k, w->tag);
    }
    fw_data_set_text(w->data, "world.current", zone);
}

static void close_zone(World *w, bool keep)
{
    if (keep) store(w);
    destroy_zone_entities(w);
    if (w->grid) fw_grid_free(w->grid);
    w->grid = FW_NONE;
    w->current = -1;
}

/* Abre la zona: lo guardado si ya se visito, si no el mapa original */
static bool open_zone(World *w, int32_t index, const char *spawn, const char *fn)
{
    Zone *z = &w->zones[index];
    char k[128];
    zpath(k, sizeof k, z->name, "visited");
    w->first = !fw_data_get_bool(w->data, k, FW_FALSE);
    zpath(k, sizeof k, z->name, "map");
    FwGrid g = fw_data_has(w->data, k) ? fw_grid_from_data(w->data, k) : fw_grid_load(z->map);
    if (!g) { fw__set_error("%s: no se pudo abrir el mapa de '%s' (%s)", fn, z->name, z->map); return false; }
    w->grid = g;
    w->current = index;
    zpath(k, sizeof k, z->name, "visited");
    fw_data_set_bool(w->data, k, FW_TRUE);
    fw_data_set_text(w->data, "world.current", z->name);
    zpath(k, sizeof k, z->name, "entities");
    if (w->tag[0] && fw_data_type(w->data, k) == FW_DATA_LIST) fw_entity_from_data(w->data, k);
    w->spawn_col = w->spawn_row = -1;
    if (spawn && *spawn) {
        int32_t i = 0;
        while (i < z->nspawns && strcmp(z->spawns[i].name, spawn) != 0) i++;
        if (i == z->nspawns) fw__set_error("%s: la zona '%s' no tiene el punto '%s'", fn, z->name, spawn);
        else { w->spawn_col = z->spawns[i].col; w->spawn_row = z->spawns[i].row; }
    }
    return true;
}

static bool switch_to(World *w, int32_t index, const char *spawn, const char *fn)
{
    close_zone(w, true);
    return open_zone(w, index, spawn, fn);
}

/* ---- Subsistema ---------------------------------------------------------------------- */
static void tick(void *item, void *ud)
{
    (void)ud;
    World *w = item;
    float dt = fw_delta_unscaled(), half = w->fade * 0.5f;
    bool switched = false;
    if (w->phase != FADE_NONE) w->t += dt;
    if (w->phase == FADE_OUT && w->t >= half) {
        switched = switch_to(w, w->next_zone, w->next_spawn, "fw_world_go");
        w->phase = FADE_IN;
        w->t = 0;
    } else if (w->phase == FADE_IN && w->t >= half) {
        w->phase = FADE_NONE;
    }
    w->entered = w->pending || switched;
    w->pending = false;
}

static void draw_fade(void *item, void *ud)
{
    (void)ud;
    World *w = item;
    if (w->phase == FADE_NONE || w->fade <= 0) return;
    float k = w->t / (w->fade * 0.5f);
    fw__draw_fade(w->phase == FADE_OUT ? k : 1.0f - k, w->color);
}

static bool wd_init(void) { fw__pool_init(&g_pool); return true; }
static void wd_shutdown(void) { fw__pool_clear(&g_pool, free_world); }
static void wd_begin_frame(void) { fw__pool_each(&g_pool, tick, NULL); }
static void wd_end_frame(void) { fw__pool_each(&g_pool, draw_fade, NULL); }
static void wd_debug_text(char *out, size_t size)
{
    snprintf(out, size, "zonas: %u mundos", (unsigned)fw__pool_live_count(&g_pool));
}

const FwSubsystem fw__world_subsystem = {
    .name = "world",
    .init = wd_init,
    .shutdown = wd_shutdown,
    .begin_frame = wd_begin_frame,
    .end_frame = wd_end_frame,
    .debug_text = wd_debug_text,
};

static World *get(FwWorld h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    World *w = fw__pool_get(&g_pool, h);
    if (!w) fw__set_error("%s: mundo invalido (%u)", fn, (unsigned)h);
    return w;
}

static Zone *zone_for(World *w, const char *zone, const char *fn)
{
    int32_t i = find_zone(w, zone);
    if (i < 0) fw__set_error("%s: no hay una zona '%s'", fn, zone ? zone : "");
    return i < 0 ? NULL : &w->zones[i];
}

/* ---- API ------------------------------------------------------------------------------ */
FW_API FwWorld FW_CALL fw_world_create(FwData state)
{
    FW_CHECK_INIT(FW_NONE);
    World *w = calloc(1, sizeof *w);
    if (!w) { fw__set_error("fw_world_create: sin memoria"); return FW_NONE; }
    w->own = state == FW_NONE;
    w->data = w->own ? fw_data_create() : state;
    w->current = -1;
    w->spawn_col = w->spawn_row = -1;
    w->fade = 0.5f;
    w->color = 0x000000FFu;
    if (fw_data_type(w->data, "") == FW_DATA_NONE) { free_world(w); fw__set_error("fw_world_create: datos invalidos"); return FW_NONE; }
    FwWorld h = fw__pool_add(&g_pool, w);
    if (!h) { free_world(w); fw__set_error("fw_world_create: demasiados"); }
    return h;
}

FW_API void FW_CALL fw_world_free(FwWorld world)
{
    if (!fw__ctx.initialized) return;
    World *w = fw__pool_remove(&g_pool, world);
    if (!w) return;
    destroy_zone_entities(w);
    free_world(w);
}

FW_API FwData FW_CALL fw_world_data(FwWorld world)
{
    World *w = get(world, "fw_world_data");
    return w ? w->data : FW_NONE;
}

FW_API void FW_CALL fw_world_add_zone(FwWorld world, const char *zone, const char *map_path)
{
    World *w = get(world, "fw_world_add_zone");
    if (!w || !name_ok(zone, "fw_world_add_zone")) return;
    int32_t i = find_zone(w, zone);
    if (i < 0) {
        if (!grow((void **)&w->zones, &w->capzones, w->nzones + 1, sizeof *w->zones)) { fw__set_error("fw_world_add_zone: sin memoria"); return; }
        i = w->nzones++;
        memset(&w->zones[i], 0, sizeof w->zones[i]);
        snprintf(w->zones[i].name, NAME_LEN, "%s", zone);
    }
    char *copy = malloc(strlen(map_path ? map_path : "") + 1);
    if (!copy) { fw__set_error("fw_world_add_zone: sin memoria"); return; }
    strcpy(copy, map_path ? map_path : "");
    free(w->zones[i].map);
    w->zones[i].map = copy;
}

FW_API void FW_CALL fw_world_add_spawn(FwWorld world, const char *zone, const char *spawn, int32_t col, int32_t row)
{
    World *w = get(world, "fw_world_add_spawn");
    Zone *z = w ? zone_for(w, zone, "fw_world_add_spawn") : NULL;
    if (!z || !name_ok(spawn, "fw_world_add_spawn")) return;
    int32_t i = 0;
    while (i < z->nspawns && strcmp(z->spawns[i].name, spawn) != 0) i++;
    if (i == z->nspawns) {
        if (!grow((void **)&z->spawns, &z->capspawns, z->nspawns + 1, sizeof *z->spawns)) { fw__set_error("fw_world_add_spawn: sin memoria"); return; }
        z->nspawns++;
        snprintf(z->spawns[i].name, NAME_LEN, "%s", spawn);
    }
    z->spawns[i].col = col;
    z->spawns[i].row = row;
}

FW_API void FW_CALL fw_world_add_link(FwWorld world, const char *zone, int32_t col, int32_t row,
                                      const char *to_zone, const char *to_spawn)
{
    World *w = get(world, "fw_world_add_link");
    Zone *z = w ? zone_for(w, zone, "fw_world_add_link") : NULL;
    if (!z || !name_ok(to_zone, "fw_world_add_link")) return;
    if (to_spawn && *to_spawn && !name_ok(to_spawn, "fw_world_add_link")) return;
    if (!grow((void **)&z->links, &z->caplinks, z->nlinks + 1, sizeof *z->links)) { fw__set_error("fw_world_add_link: sin memoria"); return; }
    Link *l = &z->links[z->nlinks++];
    l->col = col;
    l->row = row;
    snprintf(l->to, NAME_LEN, "%s", to_zone);
    snprintf(l->spawn, NAME_LEN, "%s", to_spawn ? to_spawn : "");
}

FW_API FwBool FW_CALL fw_world_load(FwWorld world, FwData data, const char *path)
{
    World *w = get(world, "fw_world_load");
    if (!w) return FW_FALSE;
    if (!path) path = "";
    if (fw_data_type(data, path) != FW_DATA_OBJECT) { fw__set_error("fw_world_load: en '%s' no hay un objeto con zonas", path); return FW_FALSE; }
    char k[300], zone[NAME_LEN], name[NAME_LEN], to[NAME_LEN], spawn[NAME_LEN];
    const char *dot = *path ? "." : "";
    for (int32_t i = 0, n = fw_data_count(data, path); i < n; i++) {
        snprintf(zone, sizeof zone, "%s", fw_data_key(data, path, i));
        snprintf(k, sizeof k, "%s%s%s.map", path, dot, zone);
        fw_world_add_zone(world, zone, fw_data_get_text(data, k, ""));
        if (find_zone(w, zone) < 0) return FW_FALSE;
        snprintf(k, sizeof k, "%s%s%s.spawns", path, dot, zone);
        for (int32_t s = 0, ns = fw_data_count(data, k); s < ns; s++) {
            snprintf(k, sizeof k, "%s%s%s.spawns", path, dot, zone);
            snprintf(name, sizeof name, "%s", fw_data_key(data, k, s));
            snprintf(k, sizeof k, "%s%s%s.spawns.%s[0]", path, dot, zone, name);
            int32_t col = (int32_t)fw_data_get_number(data, k, 0);
            snprintf(k, sizeof k, "%s%s%s.spawns.%s[1]", path, dot, zone, name);
            fw_world_add_spawn(world, zone, name, col, (int32_t)fw_data_get_number(data, k, 0));
        }
        snprintf(k, sizeof k, "%s%s%s.links", path, dot, zone);
        for (int32_t l = 0, nl = fw_data_count(data, k); l < nl; l++) {
            snprintf(k, sizeof k, "%s%s%s.links[%d].at[0]", path, dot, zone, (int)l);
            int32_t col = (int32_t)fw_data_get_number(data, k, 0);
            snprintf(k, sizeof k, "%s%s%s.links[%d].at[1]", path, dot, zone, (int)l);
            int32_t row = (int32_t)fw_data_get_number(data, k, 0);
            snprintf(k, sizeof k, "%s%s%s.links[%d].to", path, dot, zone, (int)l);
            snprintf(to, sizeof to, "%s", fw_data_get_text(data, k, ""));
            snprintf(k, sizeof k, "%s%s%s.links[%d].spawn", path, dot, zone, (int)l);
            snprintf(spawn, sizeof spawn, "%s", fw_data_get_text(data, k, ""));
            fw_world_add_link(world, zone, col, row, to, spawn);
        }
    }
    /* los pasajes tienen que llevar a zonas y puntos que existan */
    for (int32_t i = 0; i < w->nzones; i++) {
        for (int32_t l = 0; l < w->zones[i].nlinks; l++) {
            const Link *link = &w->zones[i].links[l];
            int32_t to_index = find_zone(w, link->to);
            if (to_index < 0) { fw__set_error("fw_world_load: '%s' tiene un pasaje a '%s', que no existe", w->zones[i].name, link->to); return FW_FALSE; }
            const Zone *dest = &w->zones[to_index];
            int32_t s = 0;
            while (link->spawn[0] && s < dest->nspawns && strcmp(dest->spawns[s].name, link->spawn) != 0) s++;
            if (link->spawn[0] && s == dest->nspawns) { fw__set_error("fw_world_load: '%s' no tiene el punto '%s'", dest->name, link->spawn); return FW_FALSE; }
        }
    }
    return FW_TRUE;
}

FW_API int32_t FW_CALL fw_world_zone_count(FwWorld world)
{
    World *w = get(world, "fw_world_zone_count");
    return w ? w->nzones : 0;
}

FW_API const char *FW_CALL fw_world_zone_name(FwWorld world, int32_t index)
{
    World *w = get(world, "fw_world_zone_name");
    return w && index >= 0 && index < w->nzones ? w->zones[index].name : "";
}

FW_API FwBool FW_CALL fw_world_visited(FwWorld world, const char *zone)
{
    World *w = get(world, "fw_world_visited");
    if (!w || find_zone(w, zone) < 0) return FW_FALSE;
    char k[128];
    zpath(k, sizeof k, zone, "visited");
    return fw_data_get_bool(w->data, k, FW_FALSE);
}

FW_API void FW_CALL fw_world_set_entity_tag(FwWorld world, const char *tag)
{
    World *w = get(world, "fw_world_set_entity_tag");
    if (!w) return;
    if (tag && strlen(tag) >= NAME_LEN) { fw__set_error("fw_world_set_entity_tag: etiqueta muy larga"); return; }
    snprintf(w->tag, sizeof w->tag, "%s", tag ? tag : "");
}

FW_API FwBool FW_CALL fw_world_enter(FwWorld world, const char *zone, const char *spawn)
{
    World *w = get(world, "fw_world_enter");
    if (!w) return FW_FALSE;
    int32_t i = find_zone(w, zone);
    if (i < 0) { fw__set_error("fw_world_enter: no hay una zona '%s'", zone ? zone : ""); return FW_FALSE; }
    w->phase = FADE_NONE;
    if (!switch_to(w, i, spawn, "fw_world_enter")) return FW_FALSE;
    w->pending = true;
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_world_go(FwWorld world, const char *zone, const char *spawn)
{
    World *w = get(world, "fw_world_go");
    if (!w) return FW_FALSE;
    int32_t i = find_zone(w, zone);
    if (i < 0) { fw__set_error("fw_world_go: no hay una zona '%s'", zone ? zone : ""); return FW_FALSE; }
    if (w->phase == FADE_OUT) return FW_FALSE;              /* ya se esta yendo: gana el primero */
    if (w->fade <= 0) return fw_world_enter(world, zone, spawn);
    w->next_zone = i;
    snprintf(w->next_spawn, sizeof w->next_spawn, "%s", spawn ? spawn : "");
    w->phase = FADE_OUT;
    w->t = 0;
    return FW_TRUE;
}

FW_API void FW_CALL fw_world_set_fade(FwWorld world, float seconds, FwColor color)
{
    World *w = get(world, "fw_world_set_fade");
    if (!w) return;
    w->fade = seconds > 0 ? seconds : 0;
    w->color = color;
}

FW_API FwBool FW_CALL fw_world_changing(FwWorld world)
{
    World *w = get(world, "fw_world_changing");
    return w && w->phase != FADE_NONE;
}

FW_API FwBool FW_CALL fw_world_entered(FwWorld world)
{
    World *w = get(world, "fw_world_entered");
    return w && w->entered;
}

FW_API FwBool FW_CALL fw_world_first_visit(FwWorld world)
{
    World *w = get(world, "fw_world_first_visit");
    return w && w->current >= 0 && w->first;
}

FW_API const char *FW_CALL fw_world_zone(FwWorld world)
{
    World *w = get(world, "fw_world_zone");
    return w && w->current >= 0 ? w->zones[w->current].name : "";
}

FW_API FwGrid FW_CALL fw_world_grid(FwWorld world)
{
    World *w = get(world, "fw_world_grid");
    return w ? w->grid : FW_NONE;
}

FW_API int32_t FW_CALL fw_world_spawn_col(FwWorld world)
{
    World *w = get(world, "fw_world_spawn_col");
    return w ? w->spawn_col : -1;
}

FW_API int32_t FW_CALL fw_world_spawn_row(FwWorld world)
{
    World *w = get(world, "fw_world_spawn_row");
    return w ? w->spawn_row : -1;
}

static const Link *link_at(const World *w, int32_t col, int32_t row)
{
    if (w->current < 0) return NULL;
    const Zone *z = &w->zones[w->current];
    for (int32_t i = 0; i < z->nlinks; i++)
        if (z->links[i].col == col && z->links[i].row == row) return &z->links[i];
    return NULL;
}

FW_API const char *FW_CALL fw_world_link_to(FwWorld world, int32_t col, int32_t row)
{
    World *w = get(world, "fw_world_link_to");
    const Link *l = w ? link_at(w, col, row) : NULL;
    return l ? l->to : "";
}

FW_API FwBool FW_CALL fw_world_take_link(FwWorld world, int32_t col, int32_t row)
{
    World *w = get(world, "fw_world_take_link");
    const Link *l = w ? link_at(w, col, row) : NULL;
    if (!l || w->phase != FADE_NONE) return FW_FALSE;
    char to[NAME_LEN], spawn[NAME_LEN];
    snprintf(to, sizeof to, "%s", l->to);
    snprintf(spawn, sizeof spawn, "%s", l->spawn);
    return fw_world_go(world, to, spawn);
}

static bool mark_path(World *w, const char *key, char *out, size_t size, const char *fn)
{
    if (w->current < 0) { fw__set_error("%s: no hay una zona abierta", fn); return false; }
    if (!name_ok(key, fn)) return false;
    char field[NAME_LEN + 8];
    snprintf(field, sizeof field, "marks.%s", key);
    zpath(out, size, w->zones[w->current].name, field);
    return true;
}

FW_API void FW_CALL fw_world_mark(FwWorld world, const char *key)
{
    World *w = get(world, "fw_world_mark");
    char k[128];
    if (w && mark_path(w, key, k, sizeof k, "fw_world_mark")) fw_data_set_bool(w->data, k, FW_TRUE);
}

FW_API void FW_CALL fw_world_unmark(FwWorld world, const char *key)
{
    World *w = get(world, "fw_world_unmark");
    char k[128];
    if (w && mark_path(w, key, k, sizeof k, "fw_world_unmark")) fw_data_remove(w->data, k);
}

FW_API FwBool FW_CALL fw_world_is_marked(FwWorld world, const char *key)
{
    World *w = get(world, "fw_world_is_marked");
    char k[128];
    return w && mark_path(w, key, k, sizeof k, "fw_world_is_marked") && fw_data_get_bool(w->data, k, FW_FALSE);
}

FW_API void FW_CALL fw_world_store(FwWorld world)
{
    World *w = get(world, "fw_world_store");
    if (w) store(w);
}

FW_API FwBool FW_CALL fw_world_restore(FwWorld world)
{
    World *w = get(world, "fw_world_restore");
    if (!w) return FW_FALSE;
    char zone[NAME_LEN];
    snprintf(zone, sizeof zone, "%s", fw_data_get_text(w->data, "world.current", ""));
    int32_t i = find_zone(w, zone);
    if (i < 0) { fw__set_error("fw_world_restore: los datos no dicen una zona conocida ('%s')", zone); return FW_FALSE; }
    w->phase = FADE_NONE;
    close_zone(w, false);                  /* lo de ahora se descarta: manda lo cargado */
    if (!open_zone(w, i, "", "fw_world_restore")) return FW_FALSE;
    w->pending = true;
    return FW_TRUE;
}
