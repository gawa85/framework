/* fw_matter.c - Materiales, estados y leyes naturales (ver fw_matter.h). */
#include "fw_internal.h"
#include "fw_handles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAMES     96      /* propiedades, estados y causas: un solo diccionario */
#define MAX_MATERIALS 48
#define NAME_LEN      32

typedef struct {
    char  name[NAME_LEN];
    float prop[MAX_NAMES];
} Material;

typedef struct { int16_t cause, state, by; bool inv; float rate; } Rule;
typedef struct { int16_t blocker, state; } Block;
typedef struct { int16_t prop, state, by; bool inv; float factor; } Change;
typedef struct { int16_t state, cause; float rate; } Spread;
typedef struct { int16_t state; char stat[NAME_LEN]; float percent; } StatEffect;          /* a las casillas vecinas */
typedef struct { int16_t material, state; float level; int32_t to; } Transform;

typedef struct {
    bool  alive;
    int   material;
    int   col, row;              /* la casilla del mapa (-1: no es una casilla) */
    float now[MAX_NAMES];
    float before[MAX_NAMES];     /* antes del ultimo update (para rose / fell) */
    float exposed[MAX_NAMES];    /* lo del ambiente, hasta el proximo update */
} Thing;

typedef struct {
    uint32_t handle;
    char     names[MAX_NAMES][NAME_LEN];
    int      name_count;
    Material materials[MAX_MATERIALS];
    int      material_count;
    Rule    *rules;   int rule_count, rule_cap;
    Block   *blocks;  int block_count, block_cap;
    Change  *changes; int change_count, change_cap;
    float    fade[MAX_NAMES];
    Thing   *things;  int thing_count, thing_cap;
    /* el mapa */
    int16_t  letter_material[256];   /* -1: esa letra no es de ningun material */
    FwGrid   grid;
    int      cols, rows;
    int32_t *cell_thing;             /* cols * rows: la cosa de cada casilla (0 ninguna) */
    Spread  *spreads;    int spread_count, spread_cap;
    Transform *transforms; int transform_count, transform_cap;
    float    wind_x, wind_y;
    StatEffect *stat_effects; int stat_count, stat_cap;
} Matter;

static FwPool g_pool;

static Matter *get(FwMatter h, const char *who)
{
    Matter *m = fw__pool_get(&g_pool, h);
    if (!m) fw__set_error("%s: materia invalida (%u)", who, (unsigned)h);
    return m;
}

/* Indice del nombre; con create, lo agrega si no esta. -1 si no esta o no entra. */
static int name_index(Matter *m, const char *name, bool create, const char *who)
{
    if (!name || !name[0]) return -1;
    for (int i = 0; i < m->name_count; i++)
        if (strcmp(m->names[i], name) == 0) return i;
    if (!create) return -1;
    if (m->name_count >= MAX_NAMES || strlen(name) >= NAME_LEN) {
        fw__set_error("%s: no entra el nombre '%s'", who, name);
        return -1;
    }
    snprintf(m->names[m->name_count], NAME_LEN, "%s", name);
    return m->name_count++;
}

static int material_index(Matter *m, const char *name, bool create, const char *who)
{
    if (!name || !name[0]) return -1;
    for (int i = 0; i < m->material_count; i++)
        if (strcmp(m->materials[i].name, name) == 0) return i;
    if (!create) return -1;
    if (m->material_count >= MAX_MATERIALS || strlen(name) >= NAME_LEN) {
        fw__set_error("%s: no entra el material '%s'", who, name);
        return -1;
    }
    Material *mat = &m->materials[m->material_count];
    memset(mat, 0, sizeof *mat);
    snprintf(mat->name, NAME_LEN, "%s", name);
    return m->material_count++;
}

static Thing *thing_get(Matter *m, int32_t thing, const char *who)
{
    if (thing >= 1 && thing <= m->thing_count && m->things[thing - 1].alive) return &m->things[thing - 1];
    fw__set_error("%s: cosa invalida (%d)", who, (int)thing);
    return NULL;
}

static bool grow(void **items, int *cap, int count, size_t size)
{
    if (count < *cap) return true;
    int n = *cap ? *cap * 2 : 16;
    void *p = realloc(*items, (size_t)n * size);
    if (!p) return false;
    *items = p;
    *cap = n;
    return true;
}

/* "!insulate" -> indice de insulate e inv = true */
static int16_t by_index(Matter *m, const char *by, bool *inv, const char *who)
{
    *inv = false;
    if (!by || !by[0]) return -1;
    if (by[0] == '!') { *inv = true; by++; }
    return (int16_t)name_index(m, by, true, who);
}

static float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

/* La propiedad ya cambiada por los estados de la cosa */
static float value_of(const Matter *m, const Thing *t, int prop)
{
    if (prop < 0) return 0;
    const Material *mat = &m->materials[t->material];
    float v = mat->prop[prop];
    for (int i = 0; i < m->change_count; i++) {
        const Change *c = &m->changes[i];
        if (c->prop != prop) continue;
        float f = c->factor * t->now[c->state];
        if (c->by >= 0) f *= c->inv ? 1 - mat->prop[c->by] : mat->prop[c->by];
        v *= 1 + f;
    }
    return v < 0 ? 0 : v;
}

FW_API FwMatter FW_CALL fw_matter_create(void)
{
    FW_CHECK_INIT(0);
    Matter *m = calloc(1, sizeof *m);
    if (!m) return 0;
    for (int i = 0; i < 256; i++) m->letter_material[i] = -1;
    m->handle = fw__pool_add(&g_pool, m);
    if (!m->handle) { free(m); return 0; }
    return m->handle;
}

static void destroy(void *p)
{
    Matter *m = p;
    if (!m) return;
    free(m->rules);
    free(m->blocks);
    free(m->changes);
    free(m->things);
    free(m->cell_thing);
    free(m->spreads);
    free(m->transforms);
    free(m->stat_effects);
    free(m);
}

FW_API void FW_CALL fw_matter_free(FwMatter h)
{
    FW_CHECK_INIT_VOID();
    destroy(fw__pool_remove(&g_pool, h));
}

FW_API void FW_CALL fw_matter_clear(FwMatter h)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_clear");
    if (!m) return;
    m->rule_count = m->block_count = m->change_count = 0;
    m->spread_count = m->transform_count = m->stat_count = 0;
    memset(m->fade, 0, sizeof m->fade);
    for (int i = 0; i < m->material_count; i++)            /* los nombres quedan: las cosas los usan */
        memset(m->materials[i].prop, 0, sizeof m->materials[i].prop);
}

FW_API void FW_CALL fw_matter_set_property(FwMatter h, const char *material, const char *property, float value)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_set_property");
    if (!m) return;
    int mat = material_index(m, material, true, "fw_matter_set_property");
    int p = name_index(m, property, true, "fw_matter_set_property");
    if (mat >= 0 && p >= 0) m->materials[mat].prop[p] = value;
}

FW_API float FW_CALL fw_matter_property(FwMatter h, const char *material, const char *property)
{
    FW_CHECK_INIT(0);
    Matter *m = get(h, "fw_matter_property");
    if (!m) return 0;
    int mat = material_index(m, material, false, "fw_matter_property");
    int p = name_index(m, property, false, "fw_matter_property");
    return (mat >= 0 && p >= 0) ? m->materials[mat].prop[p] : 0;
}

FW_API void FW_CALL fw_matter_add_rule(FwMatter h, const char *cause, const char *state, float rate,
                                       const char *by_property)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_add_rule");
    if (!m) return;
    Rule r = { 0 };
    r.cause = (int16_t)name_index(m, cause, true, "fw_matter_add_rule");
    r.state = (int16_t)name_index(m, state, true, "fw_matter_add_rule");
    r.by = by_index(m, by_property, &r.inv, "fw_matter_add_rule");
    r.rate = rate;
    if (r.cause < 0 || r.state < 0) return;
    if (!grow((void **)&m->rules, &m->rule_cap, m->rule_count, sizeof r)) return;
    m->rules[m->rule_count++] = r;
}

FW_API void FW_CALL fw_matter_add_block(FwMatter h, const char *blocker, const char *state)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_add_block");
    if (!m) return;
    Block b;
    b.blocker = (int16_t)name_index(m, blocker, true, "fw_matter_add_block");
    b.state = (int16_t)name_index(m, state, true, "fw_matter_add_block");
    if (b.blocker < 0 || b.state < 0) return;
    if (!grow((void **)&m->blocks, &m->block_cap, m->block_count, sizeof b)) return;
    m->blocks[m->block_count++] = b;
}

FW_API void FW_CALL fw_matter_add_change(FwMatter h, const char *property, const char *state, float factor,
                                         const char *by_property)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_add_change");
    if (!m) return;
    Change c = { 0 };
    c.prop = (int16_t)name_index(m, property, true, "fw_matter_add_change");
    c.state = (int16_t)name_index(m, state, true, "fw_matter_add_change");
    c.by = by_index(m, by_property, &c.inv, "fw_matter_add_change");
    c.factor = factor;
    if (c.prop < 0 || c.state < 0) return;
    if (!grow((void **)&m->changes, &m->change_cap, m->change_count, sizeof c)) return;
    m->changes[m->change_count++] = c;
}

FW_API void FW_CALL fw_matter_set_fade(FwMatter h, const char *state, float per_second)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_set_fade");
    if (!m) return;
    int s = name_index(m, state, true, "fw_matter_set_fade");
    if (s >= 0) m->fade[s] = per_second < 0 ? 0 : per_second;
}

/* ---- cosas ---- */

FW_API int32_t FW_CALL fw_matter_thing(FwMatter h, const char *material)
{
    FW_CHECK_INIT(0);
    Matter *m = get(h, "fw_matter_thing");
    if (!m) return 0;
    int mat = material_index(m, material, false, "fw_matter_thing");
    if (mat < 0) {
        fw__set_error("fw_matter_thing: no hay material '%s'", material ? material : "");
        return 0;
    }
    int slot = -1;
    for (int i = 0; i < m->thing_count; i++)
        if (!m->things[i].alive) { slot = i; break; }
    if (slot < 0) {
        if (!grow((void **)&m->things, &m->thing_cap, m->thing_count, sizeof(Thing))) return 0;
        slot = m->thing_count++;
    }
    Thing *t = &m->things[slot];
    memset(t, 0, sizeof *t);
    t->alive = true;
    t->material = mat;
    t->col = t->row = -1;
    return slot + 1;
}

FW_API void FW_CALL fw_matter_remove(FwMatter h, int32_t thing)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_remove");
    if (!m) return;
    Thing *t = thing_get(m, thing, "fw_matter_remove");
    if (!t) return;
    if (t->col >= 0 && m->cell_thing) m->cell_thing[t->row * m->cols + t->col] = 0;
    t->alive = false;
}

FW_API const char *FW_CALL fw_matter_material(FwMatter h, int32_t thing)
{
    FW_CHECK_INIT("");
    Matter *m = fw__pool_get(&g_pool, h);
    if (!m || thing < 1 || thing > m->thing_count || !m->things[thing - 1].alive) return "";
    return m->materials[m->things[thing - 1].material].name;
}

FW_API void FW_CALL fw_matter_expose(FwMatter h, int32_t thing, const char *cause, float intensity)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_expose");
    if (!m) return;
    Thing *t = thing_get(m, thing, "fw_matter_expose");
    int c = name_index(m, cause, true, "fw_matter_expose");
    if (t && c >= 0 && intensity > t->exposed[c]) t->exposed[c] = intensity;
}

/* only < 0: todas las reglas (con lo expuesto y los estados); si no, solo las de esa causa */
static void apply_rules(Matter *m, Thing *t, float dt, int only, float intensity)
{
    float delta[MAX_NAMES] = { 0 };
    for (int i = 0; i < m->rule_count; i++) {
        const Rule *r = &m->rules[i];
        if (only >= 0 && r->cause != only) continue;
        float amount = intensity;
        if (only < 0) {          /* lo de afuera, lo que ya tiene, o lo que es (el agua moja siempre) */
            amount = t->exposed[r->cause] > t->now[r->cause] ? t->exposed[r->cause] : t->now[r->cause];
            float own = m->materials[t->material].prop[r->cause];
            if (own > amount) amount = own;
        }
        if (amount <= 0) continue;
        float k = r->rate * amount * dt;
        if (r->by >= 0) {
            float v = value_of(m, t, r->by);
            k *= r->inv ? (v < 1 ? 1 - v : 0) : v;
        }
        delta[r->state] += k;
    }
    for (int i = 0; i < m->block_count; i++) {
        const Block *b = &m->blocks[i];
        if (delta[b->state] > 0) delta[b->state] *= 1 - clamp01(t->now[b->blocker]);
    }
    for (int s = 0; s < m->name_count; s++) {
        t->before[s] = t->now[s];
        if (only >= 0) {
            t->now[s] = clamp01(t->now[s] + delta[s]);
            continue;
        }
        t->now[s] = clamp01(t->now[s] + delta[s] - m->fade[s] * dt);
        t->exposed[s] = 0;
    }
}

FW_API void FW_CALL fw_matter_hit(FwMatter h, int32_t thing, const char *cause, float intensity)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_hit");
    if (!m) return;
    Thing *t = thing_get(m, thing, "fw_matter_hit");
    int c = name_index(m, cause, true, "fw_matter_hit");
    if (t && c >= 0 && intensity > 0) apply_rules(m, t, 1, c, intensity);
}

static int32_t cell_at(const Matter *m, int col, int row)
{
    if (!m->cell_thing || col < 0 || row < 0 || col >= m->cols || row >= m->rows) return 0;
    return m->cell_thing[row * m->cols + col];
}

/* Lo que tiene una casilla (fuego) alcanza a las 4 vecinas; el viento empuja */
static void spread_cells(Matter *m)
{
    static const int DC[4] = { 1, -1, 0, 0 }, DR[4] = { 0, 0, 1, -1 };
    for (int s = 0; s < m->spread_count; s++) {
        const Spread *sp = &m->spreads[s];
        for (int i = 0; i < m->thing_count; i++) {
            Thing *t = &m->things[i];
            if (!t->alive || t->col < 0 || t->now[sp->state] <= 0) continue;
            for (int k = 0; k < 4; k++) {
                int32_t n = cell_at(m, t->col + DC[k], t->row + DR[k]);
                if (!n) continue;
                float wind = 1 + DC[k] * m->wind_x + DR[k] * m->wind_y;
                float v = t->now[sp->state] * sp->rate * (wind > 0 ? wind : 0);
                Thing *o = &m->things[n - 1];
                if (v > o->exposed[sp->cause]) o->exposed[sp->cause] = v;
            }
        }
    }
}

/* Sin nada encima ni nada que hacer, no se calcula (casi todo el mapa, casi siempre) */
static bool awake(const Matter *m, const Thing *t, const bool *self_cause)
{
    if (self_cause[t->material]) return true;
    for (int s = 0; s < m->name_count; s++)
        if (t->now[s] > 0 || t->exposed[s] > 0) return true;
    return false;
}

static int32_t new_thing_at(Matter *m, int material, int col, int row);

/* La enredadera quemada es ceniza; el puente quemado, agua */
static void transform_cells(Matter *m)
{
    if (!m->transform_count || !m->cell_thing) return;
    for (int i = 0; i < m->cols * m->rows; i++) {
        int32_t id = m->cell_thing[i];
        if (!id) continue;
        Thing *t = &m->things[id - 1];
        for (int k = 0; k < m->transform_count; k++) {
            const Transform *tr = &m->transforms[k];
            if (tr->material != t->material || t->now[tr->state] < tr->level) continue;
            int col = t->col, row = t->row;
            t->alive = false;
            m->cell_thing[i] = 0;
            fw_grid_set(m->grid, col, row, tr->to);
            int mat = (tr->to >= 0 && tr->to < 256) ? m->letter_material[tr->to] : -1;
            if (mat >= 0) m->cell_thing[i] = new_thing_at(m, mat, col, row);
            break;
        }
    }
}

FW_API void FW_CALL fw_matter_update(FwMatter h, float dt)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_update");
    if (!m || dt <= 0) return;
    if (m->grid && fw_grid_cols(m->grid) != m->cols) {        /* el mapa ya no existe */
        free(m->cell_thing);
        m->cell_thing = NULL;
        m->grid = 0;
    }
    spread_cells(m);
    bool self_cause[MAX_MATERIALS] = { false };
    for (int k = 0; k < m->material_count; k++)
        for (int i = 0; i < m->rule_count; i++)
            if (m->materials[k].prop[m->rules[i].cause] > 0) self_cause[k] = true;
    for (int i = 0; i < m->thing_count; i++) {
        Thing *t = &m->things[i];
        if (!t->alive) continue;
        if (awake(m, t, self_cause)) {
            apply_rules(m, t, dt, -1, 0);
            continue;
        }
        memcpy(t->before, t->now, sizeof t->before);
    }
    transform_cells(m);
}

/* ---- golpes y atributos ---- */

static float named(Matter *m, const Thing *t, const char *name)
{
    int p = name_index(m, name, false, "");
    return p >= 0 ? value_of(m, t, p) : 0;
}

static float state_named(Matter *m, const Thing *t, const char *name)
{
    int s = name_index(m, name, false, "");
    return s >= 0 ? t->now[s] : 0;
}

static float clamp_to(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

FW_API float FW_CALL fw_matter_strike(FwMatter h, int32_t target, int32_t weapon, float force, int32_t kind)
{
    FW_CHECK_INIT(0);
    Matter *m = get(h, "fw_matter_strike");
    if (!m) return 0;
    Thing *t = thing_get(m, target, "fw_matter_strike");
    Thing *w = weapon ? thing_get(m, weapon, "fw_matter_strike") : NULL;
    if (!t || (weapon && !w) || force <= 0) return 0;
    if (kind < FW_STRIKE_CUT || kind > FW_STRIKE_PIERCE) {
        fw__set_error("fw_matter_strike: tipo de golpe invalido (%d)", (int)kind);
        return 0;
    }
    float th = named(m, t, "hardness");
    float tb = named(m, t, "brittle");
    float wh = w ? named(m, w, "hardness") : 0.2f;               /* sin arma: la mano */
    float edge = 1 - 0.7f * (w ? state_named(m, w, "dull") : 0);
    float eff, resist, wear;
    if (kind == FW_STRIKE_BLUNT) {
        eff = 0.5f + 2 * tb;                                       /* lo quebradizo estalla */
        resist = 0.2f + 6 * th * th * th * (1 - tb);             /* la piedra aguanta mucho */
        wear = 0.01f + 0.05f * clamp_to(th - wh, 0, 1);
    } else {
        float margin = kind == FW_STRIKE_CUT ? 0.2f : 0.4f;
        eff = clamp_to(wh - th + margin, 0, 1) * edge * (kind == FW_STRIKE_CUT ? 1 : 0.6f);
        resist = 0.2f + 2 * th;
        wear = 0.1f * clamp_to(th - wh + 0.3f, 0, 1) * (kind == FW_STRIKE_CUT ? 1 : 0.5f);
    }
    int broken = name_index(m, "broken", true, "fw_matter_strike");
    if (broken < 0) return 0;
    float before = t->now[broken];
    t->now[broken] = clamp01(before + 0.25f * force * eff / resist);
    if (w) {
        bool living = named(m, w, "living") > 0;
        int s = name_index(m, living ? "bleeding" : "dull", true, "fw_matter_strike");
        if (s >= 0) w->now[s] = clamp01(w->now[s] + force * wear);
    }
    return t->now[broken] - before;
}

FW_API void FW_CALL fw_matter_add_stat_effect(FwMatter h, const char *state, const char *stat, float percent)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_add_stat_effect");
    if (!m || !stat || !stat[0] || strlen(stat) >= NAME_LEN) return;
    StatEffect e;
    e.state = (int16_t)name_index(m, state, true, "fw_matter_add_stat_effect");
    snprintf(e.stat, NAME_LEN, "%s", stat);
    e.percent = percent;
    if (e.state < 0) return;
    if (!grow((void **)&m->stat_effects, &m->stat_cap, m->stat_count, sizeof e)) return;
    m->stat_effects[m->stat_count++] = e;
}

FW_API void FW_CALL fw_matter_apply_stats(FwMatter h, int32_t thing, FwStats stats)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_apply_stats");
    if (!m) return;
    Thing *t = thing_get(m, thing, "fw_matter_apply_stats");
    if (!t) return;
    for (int i = 0; i < m->stat_count; i++) {
        const char *stat = m->stat_effects[i].stat;
        bool first = true;                                 /* cada atributo una vez, con todo sumado */
        for (int j = 0; j < i; j++)
            if (strcmp(m->stat_effects[j].stat, stat) == 0) first = false;
        if (!first) continue;
        float sum = 0;
        for (int j = i; j < m->stat_count; j++)
            if (strcmp(m->stat_effects[j].stat, stat) == 0)
                sum += m->stat_effects[j].percent * t->now[m->stat_effects[j].state];
        if (sum < -1) sum = -1;
        fw_stats_add(stats, "matter", stat, 0, sum, 0);
    }
}

/* ---- el mapa ---- */

static int32_t new_thing_at(Matter *m, int material, int col, int row)
{
    int slot = -1;
    for (int i = 0; i < m->thing_count; i++)
        if (!m->things[i].alive) { slot = i; break; }
    if (slot < 0) {
        if (!grow((void **)&m->things, &m->thing_cap, m->thing_count, sizeof(Thing))) return 0;
        slot = m->thing_count++;
    }
    Thing *t = &m->things[slot];
    memset(t, 0, sizeof *t);
    t->alive = true;
    t->material = material;
    t->col = col;
    t->row = row;
    return slot + 1;
}

static void detach(Matter *m)
{
    for (int i = 0; i < m->thing_count; i++)
        if (m->things[i].col >= 0) m->things[i].alive = false;
    free(m->cell_thing);
    m->cell_thing = NULL;
    m->grid = 0;
    m->cols = m->rows = 0;
}

FW_API void FW_CALL fw_matter_set_cell(FwMatter h, const char *chars, const char *material)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_set_cell");
    if (!m || !chars) return;
    int mat = -1;
    if (material && material[0]) {
        mat = material_index(m, material, false, "fw_matter_set_cell");
        if (mat < 0) {
            fw__set_error("fw_matter_set_cell: no hay material '%s'", material);
            return;
        }
    }
    for (const unsigned char *ch = (const unsigned char *)chars; *ch; ch++) m->letter_material[*ch] = (int16_t)mat;
}

FW_API void FW_CALL fw_matter_attach(FwMatter h, FwGrid grid)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_attach");
    if (!m) return;
    detach(m);
    if (!grid) return;
    int cols = fw_grid_cols(grid), rows = fw_grid_rows(grid);
    if (cols <= 0 || rows <= 0) {
        fw__set_error("fw_matter_attach: mapa invalido");
        return;
    }
    m->cell_thing = calloc((size_t)cols * rows, sizeof *m->cell_thing);
    if (!m->cell_thing) return;
    m->grid = grid;
    m->cols = cols;
    m->rows = rows;
    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            int letter = fw_grid_get(grid, col, row);
            int mat = (letter >= 0 && letter < 256) ? m->letter_material[letter] : -1;
            if (mat >= 0) m->cell_thing[row * cols + col] = new_thing_at(m, mat, col, row);
        }
    }
}

FW_API int32_t FW_CALL fw_matter_cell(FwMatter h, int32_t col, int32_t row)
{
    FW_CHECK_INIT(0);
    Matter *m = get(h, "fw_matter_cell");
    return m ? cell_at(m, col, row) : 0;
}

FW_API void FW_CALL fw_matter_add_spread(FwMatter h, const char *state, const char *cause, float rate)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_add_spread");
    if (!m) return;
    Spread s;
    s.state = (int16_t)name_index(m, state, true, "fw_matter_add_spread");
    s.cause = (int16_t)name_index(m, cause, true, "fw_matter_add_spread");
    s.rate = rate;
    if (s.state < 0 || s.cause < 0) return;
    if (!grow((void **)&m->spreads, &m->spread_cap, m->spread_count, sizeof s)) return;
    m->spreads[m->spread_count++] = s;
}

FW_API void FW_CALL fw_matter_set_wind(FwMatter h, float dx, float dy)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_set_wind");
    if (!m) return;
    m->wind_x = dx;
    m->wind_y = dy;
}

FW_API void FW_CALL fw_matter_add_transform(FwMatter h, const char *material, const char *state, float level,
                                            const char *to)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_add_transform");
    if (!m) return;
    Transform tr;
    tr.material = (int16_t)material_index(m, material, false, "fw_matter_add_transform");
    tr.state = (int16_t)name_index(m, state, true, "fw_matter_add_transform");
    tr.level = level;
    tr.to = (to && to[0]) ? (unsigned char)to[0] : -1;
    if (tr.material < 0 || tr.state < 0 || tr.to < 0) {
        fw__set_error("fw_matter_add_transform: material o letra invalidos");
        return;
    }
    if (!grow((void **)&m->transforms, &m->transform_cap, m->transform_count, sizeof tr)) return;
    m->transforms[m->transform_count++] = tr;
}

FW_API void FW_CALL fw_matter_expose_all(FwMatter h, const char *cause, float intensity)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_expose_all");
    if (!m) return;
    int c = name_index(m, cause, true, "fw_matter_expose_all");
    if (c < 0) return;
    for (int i = 0; i < m->thing_count; i++) {
        Thing *t = &m->things[i];
        if (t->alive && intensity > t->exposed[c]) t->exposed[c] = intensity;
    }
}

FW_API int32_t FW_CALL fw_matter_hit_connected(FwMatter h, int32_t col, int32_t row, const char *cause,
                                               float intensity, const char *property, float min_value,
                                               float keep)
{
    FW_CHECK_INIT(0);
    Matter *m = get(h, "fw_matter_hit_connected");
    if (!m || !m->cell_thing) return 0;
    int p = name_index(m, property, false, "fw_matter_hit_connected");
    int c = name_index(m, cause, true, "fw_matter_hit_connected");
    int32_t first = cell_at(m, col, row);
    if (p < 0 || c < 0 || !first || value_of(m, &m->things[first - 1], p) < min_value) return 0;
    int n = m->cols * m->rows;
    int *queue = malloc((size_t)n * sizeof *queue);
    bool *seen = calloc((size_t)n, sizeof *seen);
    float *power = malloc((size_t)n * sizeof *power);     /* lo que llega a cada casilla */
    int count = 0;
    if (keep < 0) keep = 0;
    if (keep > 1) keep = 1;
    if (queue && seen && power) {
        power[row * m->cols + col] = intensity;
        int head = 0, tail = 0;
        queue[tail++] = row * m->cols + col;
        seen[row * m->cols + col] = true;
        while (head < tail) {
            int i = queue[head++];
            apply_rules(m, &m->things[m->cell_thing[i] - 1], 1, c, power[i]);
            count++;
            static const int DC[4] = { 1, -1, 0, 0 }, DR[4] = { 0, 0, 1, -1 };
            for (int k = 0; k < 4; k++) {
                int nc = i % m->cols + DC[k], nr = i / m->cols + DR[k];
                int32_t id = cell_at(m, nc, nr);
                if (!id || seen[nr * m->cols + nc]) continue;
                if (value_of(m, &m->things[id - 1], p) < min_value) continue;
                seen[nr * m->cols + nc] = true;
                power[nr * m->cols + nc] = power[i] * keep;
                queue[tail++] = nr * m->cols + nc;
            }
        }
    }
    free(queue);
    free(seen);
    free(power);
    return count;
}

FW_API float FW_CALL fw_matter_state(FwMatter h, int32_t thing, const char *state)
{
    FW_CHECK_INIT(0);
    Matter *m = get(h, "fw_matter_state");
    if (!m) return 0;
    Thing *t = thing_get(m, thing, "fw_matter_state");
    int s = name_index(m, state, false, "fw_matter_state");
    return (t && s >= 0) ? t->now[s] : 0;
}

FW_API void FW_CALL fw_matter_set_state(FwMatter h, int32_t thing, const char *state, float value)
{
    FW_CHECK_INIT_VOID();
    Matter *m = get(h, "fw_matter_set_state");
    if (!m) return;
    Thing *t = thing_get(m, thing, "fw_matter_set_state");
    int s = name_index(m, state, true, "fw_matter_set_state");
    if (t && s >= 0) t->now[s] = clamp01(value);
}

FW_API FwBool FW_CALL fw_matter_rose(FwMatter h, int32_t thing, const char *state, float level)
{
    FW_CHECK_INIT(FW_FALSE);
    Matter *m = get(h, "fw_matter_rose");
    if (!m) return FW_FALSE;
    Thing *t = thing_get(m, thing, "fw_matter_rose");
    int s = name_index(m, state, false, "fw_matter_rose");
    return t && s >= 0 && t->before[s] < level && t->now[s] >= level;
}

FW_API FwBool FW_CALL fw_matter_fell(FwMatter h, int32_t thing, const char *state, float level)
{
    FW_CHECK_INIT(FW_FALSE);
    Matter *m = get(h, "fw_matter_fell");
    if (!m) return FW_FALSE;
    Thing *t = thing_get(m, thing, "fw_matter_fell");
    int s = name_index(m, state, false, "fw_matter_fell");
    return t && s >= 0 && t->before[s] >= level && t->now[s] < level;
}

FW_API float FW_CALL fw_matter_value(FwMatter h, int32_t thing, const char *property)
{
    FW_CHECK_INIT(0);
    Matter *m = get(h, "fw_matter_value");
    if (!m) return 0;
    Thing *t = thing_get(m, thing, "fw_matter_value");
    int p = name_index(m, property, false, "fw_matter_value");
    return (t && p >= 0) ? value_of(m, t, p) : 0;
}

/* ---- json ---- */

static const char *at(char *buf, size_t size, const char *base, const char *rest)
{
    snprintf(buf, size, "%s%s%s", base, (base[0] && rest[0] != '[') ? "." : "", rest);
    return buf;
}

static void text_at(FwData d, const char *path, char *out)
{
    snprintf(out, NAME_LEN + 1, "%s", fw_data_get_text(d, path, ""));
}

FW_API FwBool FW_CALL fw_matter_load(FwMatter h, FwData d, const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    Matter *m = get(h, "fw_matter_load");
    if (!m || !d) return FW_FALSE;
    const char *base = path ? path : "";
    char p[320], q[256], a[NAME_LEN + 1], b[NAME_LEN + 1], c[NAME_LEN + 1];

    int n = fw_data_count(d, at(p, sizeof p, base, "materials"));
    for (int i = 0; i < n; i++) {
        snprintf(a, sizeof a, "%s", fw_data_key(d, at(p, sizeof p, base, "materials"), i));
        snprintf(q, sizeof q, "materials.%s", a);
        int k = fw_data_count(d, at(p, sizeof p, base, q));
        if (material_index(m, a, true, "fw_matter_load") < 0) continue;
        for (int j = 0; j < k; j++) {
            snprintf(b, sizeof b, "%s", fw_data_key(d, at(p, sizeof p, base, q), j));
            char r[300];
            snprintf(r, sizeof r, "%s.%s", q, b);
            fw_matter_set_property(h, a, b, (float)fw_data_get_number(d, at(p, sizeof p, base, r), 0));
        }
    }
    n = fw_data_count(d, at(p, sizeof p, base, "rules"));
    for (int i = 0; i < n; i++) {
        snprintf(q, sizeof q, "rules[%d].cause", i);  text_at(d, at(p, sizeof p, base, q), a);
        snprintf(q, sizeof q, "rules[%d].state", i);  text_at(d, at(p, sizeof p, base, q), b);
        snprintf(q, sizeof q, "rules[%d].by", i);     text_at(d, at(p, sizeof p, base, q), c);
        snprintf(q, sizeof q, "rules[%d].rate", i);
        fw_matter_add_rule(h, a, b, (float)fw_data_get_number(d, at(p, sizeof p, base, q), 0), c);
    }
    n = fw_data_count(d, at(p, sizeof p, base, "blocks"));
    for (int i = 0; i < n; i++) {
        snprintf(q, sizeof q, "blocks[%d].blocker", i);  text_at(d, at(p, sizeof p, base, q), a);
        snprintf(q, sizeof q, "blocks[%d].state", i);    text_at(d, at(p, sizeof p, base, q), b);
        fw_matter_add_block(h, a, b);
    }
    n = fw_data_count(d, at(p, sizeof p, base, "changes"));
    for (int i = 0; i < n; i++) {
        snprintf(q, sizeof q, "changes[%d].property", i);  text_at(d, at(p, sizeof p, base, q), a);
        snprintf(q, sizeof q, "changes[%d].state", i);     text_at(d, at(p, sizeof p, base, q), b);
        snprintf(q, sizeof q, "changes[%d].by", i);        text_at(d, at(p, sizeof p, base, q), c);
        snprintf(q, sizeof q, "changes[%d].factor", i);
        fw_matter_add_change(h, a, b, (float)fw_data_get_number(d, at(p, sizeof p, base, q), 0), c);
    }
    n = fw_data_count(d, at(p, sizeof p, base, "fade"));
    for (int i = 0; i < n; i++) {
        snprintf(a, sizeof a, "%s", fw_data_key(d, at(p, sizeof p, base, "fade"), i));
        snprintf(q, sizeof q, "fade.%s", a);
        fw_matter_set_fade(h, a, (float)fw_data_get_number(d, at(p, sizeof p, base, q), 0));
    }
    return FW_TRUE;
}

/* ---- leyes de base ---- */

static const char *const PROPS[] = { "density", "hardness", "conduct", "flammable", "absorb", "rusts",
                                     "shine", "noise", "insulate", "brittle", "living", "dries" };
static const struct { const char *name; float v[12]; } MATERIALS[] = {
    /*                 dens  hard  cond  flam  abs   rust  shine noise insul brit  liv   dries */
    { "iron",           { 0.8f, 0.6f, 0.8f, 0,    0,    0.8f, 0.5f, 0.7f, 0.1f, 0.6f, 0,    1    } },
    { "steel",          { 0.8f, 0.8f, 0.8f, 0,    0,    0.4f, 0.7f, 0.7f, 0.1f, 0.3f, 0,    1    } },
    { "tempered_steel", { 0.8f, 0.9f, 0.8f, 0,    0,    0.15f,0.8f, 0.7f, 0.1f, 0.1f, 0,    1    } },
    { "bronze",         { 0.9f, 0.5f, 0.9f, 0,    0,    0.2f, 0.6f, 0.6f, 0.1f, 0.1f, 0,    1    } },
    { "silver",         { 1.0f, 0.4f, 1.0f, 0,    0,    0.3f, 0.9f, 0.5f, 0.1f, 0.1f, 0,    1    } },
    { "leather",        { 0.3f, 0.3f, 0.1f, 0.4f, 0.6f, 0,    0.1f, 0.2f, 0.5f, 0,    0,    0.3f } },
    { "cloth",          { 0.1f, 0.05f,0.05f,0.8f, 0.9f, 0,    0,    0,    0.7f, 0,    0,    0.2f } },
    { "wood",           { 0.2f, 0.4f, 0.05f,0.7f, 0.5f, 0,    0.1f, 0.3f, 0.4f, 0.2f, 0,    0.3f } },
    { "bone",           { 0.5f, 0.5f, 0.05f,0.1f, 0.2f, 0,    0.2f, 0.4f, 0.2f, 0.4f, 0,    0.6f } },
    { "stone",          { 0.9f, 0.9f, 0.2f, 0,    0.1f, 0,    0.1f, 0.5f, 0.3f, 0.1f, 0,    0.5f } },
    { "glass",          { 0.9f, 0.7f, 0,    0,    0,    0,    1.0f, 0.2f, 0.1f, 0.5f, 0,    1    } },
    { "flesh",          { 0.4f, 0.2f, 0.5f, 0.2f, 0.3f, 0,    0.1f, 0.3f, 0.2f, 0,    1,    0.5f } },
    { "grass",          { 0.1f, 0.05f,0.05f,0.9f, 0.5f, 0,    0,    0.1f, 0.2f, 0,    0,    0.6f } },
    { "vine",           { 0.2f, 0.2f, 0.05f,0.7f, 0.5f, 0,    0,    0.2f, 0.3f, 0.1f, 0,    0.3f } },
    { "water",          { 1.0f, 0,    0.6f, 0,    1,    0,    0.3f, 0.2f, 0.1f, 0,    0,    0    } },
};
static const struct { const char *cause, *state; float rate; const char *by; } RULES[] = {
    { "water", "wet", 3, "" },           { "rain", "wet", 0.4f, "" },
    { "wet", "wet", -0.08f, "dries" },   { "fire", "wet", -1, "dries" },
    { "hot", "wet", -0.3f, "dries" },    { "burning", "wet", -1, "dries" },
    { "blood", "bloody", 2, "" },        { "bleeding", "bloody", 0.5f, "" },
    { "water", "bloody", -2, "" },       { "rain", "bloody", -0.1f, "" },
    { "mud", "muddy", 2, "" },           { "water", "muddy", -2, "" },
    { "rain", "muddy", -0.1f, "" },      { "oil", "oiled", 2, "" },
    { "wet", "rust", 0.02f, "rusts" },   { "bloody", "rust", 0.04f, "rusts" },
    { "fire", "hot", 0.6f, "conduct" },  { "burning", "hot", 1, "" },
    { "lightning", "hot", 0.4f, "conduct" },
    { "water", "hot", -2, "" },          { "wet", "hot", -0.2f, "" },
    { "cold", "hot", -1, "" },
    { "fire", "burning", 1.5f, "flammable" },     { "burning", "burning", 0.3f, "flammable" },
    { "lightning", "burning", 0.6f, "flammable" },   { "water", "burning", -6, "" },
    { "rain", "burning", -1.5f, "" },
    { "cold", "chilled", 0.4f, "!insulate" },     { "wet", "chilled", 0.05f, "!insulate" },
    { "fire", "chilled", -1, "" },       { "hot", "chilled", -0.5f, "" },
    { "lightning", "shocked", 1, "conduct" },     { "shocked", "stunned", 4, "living" },
    { "poison", "poisoned", 0.6f, "living" },     { "poisoned", "confused", 0.08f, "living" },
    { "spores", "confused", 0.8f, "living" },     { "smoke", "confused", 0.15f, "living" },
    /* remedios: el agua y la tierra apagan, la tierra descarga, lo que se toma cura */
    { "ground", "burning", -2, "" },     { "mud", "burning", -4, "" },
    { "sand", "burning", -5, "" },       { "cold", "burning", -0.5f, "" },
    { "ground", "shocked", -4, "" },     { "water", "shocked", -2, "" },
    { "antidote", "poisoned", -3, "" },  { "antidote", "confused", -0.5f, "" },
    { "blessing", "poisoned", -1, "" },  { "blessing", "confused", -1, "" },
    { "fresh_air", "confused", -0.3f, "" },       { "rest", "confused", -0.5f, "" },
    { "rest", "stunned", -1, "" },       { "bandage", "bleeding", -3, "" },
    { "warmth", "chilled", -1, "" },     { "scrub", "rust", -0.3f, "" },
    /* lo que arde se consume; el agua quieta se congela con frio */
    { "burning", "charred", 0.12f, "" }, { "cold", "frozen", 0.3f, "water" },
    { "whetstone", "dull", -1, "" },     { "repair", "broken", -0.5f, "" },
    { "fire", "frozen", -2, "" },        { "hot", "frozen", -1, "" },
    { "scrub", "muddy", -2, "" },        { "scrub", "bloody", -2, "" },
};
static const struct { const char *blocker, *state; } BLOCKS[] = {
    { "oiled", "rust" }, { "wet", "burning" }, { "wet", "oiled" }, { "charred", "burning" },
};
static const struct { const char *prop, *state; float factor; const char *by; } CHANGES[] = {
    { "shine", "rust", -0.9f, "" },      { "shine", "muddy", -0.7f, "" },
    { "shine", "bloody", -0.5f, "" },    { "shine", "wet", 0.2f, "" },
    { "shine", "oiled", 0.15f, "" },
    { "hardness", "rust", -0.5f, "" },   { "hardness", "chilled", -0.6f, "brittle" },
    { "hardness", "hot", -0.3f, "" },
    { "conduct", "wet", 1, "" },         { "flammable", "oiled", 2, "" },
    { "density", "wet", 1, "absorb" },   { "density", "muddy", 0.3f, "" },
    { "noise", "oiled", -0.3f, "" },     { "noise", "muddy", -0.2f, "" },
    { "noise", "rust", 0.3f, "" },       { "insulate", "wet", -0.7f, "absorb" },
    { "flammable", "charred", -1, "" },  { "hardness", "charred", -0.9f, "" },
    { "shine", "charred", -0.8f, "" },  { "hardness", "broken", -0.3f, "" },
    { "brittle", "frozen", 1, "" },      { "hardness", "frozen", 0.5f, "water" },
};
static const struct { const char *state; float per_second; } FADES[] = {
    { "wet", 0.01f },     { "bloody", 0.002f }, { "muddy", 0.01f },   { "oiled", 0.005f },
    { "hot", 0.05f },     { "chilled", 0.03f }, { "burning", 0.15f }, { "shocked", 0.5f },
    { "stunned", 0.3f },  { "poisoned", 0.015f }, { "confused", 0.1f }, { "bleeding", 0.05f },
};

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

FW_API void FW_CALL fw_matter_add_nature(FwMatter h)
{
    FW_CHECK_INIT_VOID();
    if (!get(h, "fw_matter_add_nature")) return;
    for (int i = 0; i < COUNT(MATERIALS); i++)
        for (int j = 0; j < COUNT(PROPS); j++)
            fw_matter_set_property(h, MATERIALS[i].name, PROPS[j], MATERIALS[i].v[j]);
    for (int i = 0; i < COUNT(RULES); i++)
        fw_matter_add_rule(h, RULES[i].cause, RULES[i].state, RULES[i].rate, RULES[i].by);
    for (int i = 0; i < COUNT(BLOCKS); i++)
        fw_matter_add_block(h, BLOCKS[i].blocker, BLOCKS[i].state);
    for (int i = 0; i < COUNT(CHANGES); i++)
        fw_matter_add_change(h, CHANGES[i].prop, CHANGES[i].state, CHANGES[i].factor, CHANGES[i].by);
    for (int i = 0; i < COUNT(FADES); i++)
        fw_matter_set_fade(h, FADES[i].state, FADES[i].per_second);
    fw_matter_set_property(h, "water", "water", 1);          /* el agua moja y apaga siempre */
    fw_matter_add_spread(h, "burning", "fire", 1);            /* el fuego pasa a la casilla de al lado */
    static const struct { const char *state, *stat; float percent; } STATS[] = {
        { "poisoned", "strength", -0.4f },  { "bleeding", "strength", -0.3f },
        { "chilled", "dexterity", -0.4f },  { "chilled", "speed", -0.3f },
        { "confused", "dexterity", -0.5f }, { "confused", "magic", -0.6f },
        { "shocked", "dexterity", -0.5f },  { "stunned", "speed", -1 },
        { "stunned", "dexterity", -1 },     { "burning", "dexterity", -0.3f },
        { "wet", "speed", -0.1f },          { "poisoned", "magic", -0.2f },
    };
    for (int i = 0; i < COUNT(STATS); i++)
        fw_matter_add_stat_effect(h, STATS[i].state, STATS[i].stat, STATS[i].percent);
}

static bool matter_init(void) { fw__pool_init(&g_pool); return true; }
static void matter_shutdown(void) { fw__pool_clear(&g_pool, destroy); }

const FwSubsystem fw__matter_subsystem = { .name = "matter", .init = matter_init, .shutdown = matter_shutdown };
