/* fw_stats.c - Estadisticas con modificadores por fuente (fw_stats.h). */
#include "fw_internal.h"
#include "fw_handles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_MAX_LEN 32

typedef struct { char name[NAME_MAX_LEN]; float value; } Base;
typedef struct {
    char  source[NAME_MAX_LEN], stat[NAME_MAX_LEN];
    float add, percent, time;           /* time 0: para siempre */
    bool  timed;
} Mod;

typedef struct {
    Base   *bases;
    int32_t nbases, capbases;
    Mod    *mods;
    int32_t nmods, capmods;
} Stats;

static FwPool g_pool;

static void free_stats(void *p) { Stats *s = p; free(s->bases); free(s->mods); free(s); }

static void tick(void *item, void *ud)
{
    Stats *s = item;
    float dt = *(float *)ud;
    for (int32_t i = s->nmods - 1; i >= 0; i--) {
        Mod *m = &s->mods[i];
        if (!m->timed) continue;
        m->time -= dt;
        if (m->time <= 0) s->mods[i] = s->mods[--s->nmods];   /* se termino */
    }
}

static bool st_init(void) { fw__pool_init(&g_pool); return true; }
static void st_shutdown(void) { fw__pool_clear(&g_pool, free_stats); }
static void st_begin_frame(void) { float dt = fw_delta(); fw__pool_each(&g_pool, tick, &dt); }
static void st_debug_text(char *out, size_t size) { snprintf(out, size, "estadisticas: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__stats_subsystem = {
    .name = "stats",
    .init = st_init,
    .shutdown = st_shutdown,
    .begin_frame = st_begin_frame,
    .debug_text = st_debug_text,
};

static Stats *get(FwStats h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Stats *s = fw__pool_get(&g_pool, h);
    if (!s) fw__set_error("%s: estadisticas invalidas (%u)", fn, (unsigned)h);
    return s;
}

static bool name_ok(const char *name, const char *fn)
{
    if (name && *name && strlen(name) < NAME_MAX_LEN) return true;
    fw__set_error("%s: nombre vacio o de mas de %d letras", fn, NAME_MAX_LEN - 1);
    return false;
}

static void copy_name(char *dst, const char *src) { snprintf(dst, NAME_MAX_LEN, "%s", src); }

static bool grow(void **arr, int32_t *cap, int32_t need, size_t size)
{
    if (need <= *cap) return true;
    int32_t c = *cap ? *cap * 2 : 8;
    while (c < need) c *= 2;
    void *n = realloc(*arr, (size_t)c * size);
    if (!n) return false;
    *arr = n;
    *cap = c;
    return true;
}

FW_API FwStats FW_CALL fw_stats_create(void)
{
    FW_CHECK_INIT(FW_NONE);
    Stats *s = calloc(1, sizeof *s);
    if (!s) { fw__set_error("fw_stats_create: sin memoria"); return FW_NONE; }
    FwStats h = fw__pool_add(&g_pool, s);
    if (!h) { free(s); fw__set_error("fw_stats_create: demasiadas"); }
    return h;
}

FW_API void FW_CALL fw_stats_free(FwStats stats)
{
    if (!fw__ctx.initialized) return;
    Stats *s = fw__pool_remove(&g_pool, stats);
    if (s) free_stats(s);
}

static Base *find_base(Stats *s, const char *stat)
{
    for (int32_t i = 0; i < s->nbases; i++)
        if (strcmp(s->bases[i].name, stat) == 0) return &s->bases[i];
    return NULL;
}

FW_API void FW_CALL fw_stats_set_base(FwStats stats, const char *stat, float value)
{
    Stats *s = get(stats, "fw_stats_set_base");
    if (!s || !name_ok(stat, "fw_stats_set_base")) return;
    Base *b = find_base(s, stat);
    if (!b) {
        if (!grow((void **)&s->bases, &s->capbases, s->nbases + 1, sizeof *s->bases)) { fw__set_error("fw_stats_set_base: sin memoria"); return; }
        b = &s->bases[s->nbases++];
        copy_name(b->name, stat);
    }
    b->value = value;
}

FW_API float FW_CALL fw_stats_base(FwStats stats, const char *stat)
{
    Stats *s = get(stats, "fw_stats_base");
    Base *b = s && stat ? find_base(s, stat) : NULL;
    return b ? b->value : 0;
}

FW_API float FW_CALL fw_stats_get(FwStats stats, const char *stat)
{
    Stats *s = get(stats, "fw_stats_get");
    if (!s || !stat) return 0;
    Base *b = find_base(s, stat);
    float add = b ? b->value : 0, percent = 0;
    for (int32_t i = 0; i < s->nmods; i++) {
        if (strcmp(s->mods[i].stat, stat) != 0) continue;
        add += s->mods[i].add;
        percent += s->mods[i].percent;
    }
    return add * (1 + percent);
}

FW_API void FW_CALL fw_stats_add(FwStats stats, const char *source, const char *stat,
                                 float add, float percent, float seconds)
{
    Stats *s = get(stats, "fw_stats_add");
    if (!s || !name_ok(source, "fw_stats_add") || !name_ok(stat, "fw_stats_add")) return;
    if (seconds < 0) { fw__set_error("fw_stats_add: segundos negativos"); return; }
    Mod *m = NULL;
    for (int32_t i = 0; i < s->nmods && !m; i++)
        if (strcmp(s->mods[i].source, source) == 0 && strcmp(s->mods[i].stat, stat) == 0) m = &s->mods[i];
    if (!m) {
        if (!grow((void **)&s->mods, &s->capmods, s->nmods + 1, sizeof *s->mods)) { fw__set_error("fw_stats_add: sin memoria"); return; }
        m = &s->mods[s->nmods++];
        copy_name(m->source, source);
        copy_name(m->stat, stat);
    }
    m->add = add;
    m->percent = percent;
    m->time = seconds;
    m->timed = seconds > 0;
}

FW_API void FW_CALL fw_stats_remove(FwStats stats, const char *source)
{
    Stats *s = get(stats, "fw_stats_remove");
    if (!s || !source) return;
    for (int32_t i = s->nmods - 1; i >= 0; i--)
        if (strcmp(s->mods[i].source, source) == 0) s->mods[i] = s->mods[--s->nmods];
}

FW_API FwBool FW_CALL fw_stats_has(FwStats stats, const char *source)
{
    Stats *s = get(stats, "fw_stats_has");
    if (!s || !source) return FW_FALSE;
    for (int32_t i = 0; i < s->nmods; i++)
        if (strcmp(s->mods[i].source, source) == 0) return FW_TRUE;
    return FW_FALSE;
}

FW_API float FW_CALL fw_stats_time_left(FwStats stats, const char *source)
{
    Stats *s = get(stats, "fw_stats_time_left");
    float left = 0;
    if (!s || !source) return 0;
    for (int32_t i = 0; i < s->nmods; i++)
        if (s->mods[i].timed && strcmp(s->mods[i].source, source) == 0 && s->mods[i].time > left) left = s->mods[i].time;
    return left;
}

/* Fuentes distintas, en el orden en que aparecen */
static bool first_of_source(const Stats *s, int32_t i)
{
    for (int32_t k = 0; k < i; k++)
        if (strcmp(s->mods[k].source, s->mods[i].source) == 0) return false;
    return true;
}

FW_API int32_t FW_CALL fw_stats_source_count(FwStats stats)
{
    Stats *s = get(stats, "fw_stats_source_count");
    int32_t n = 0;
    if (s) for (int32_t i = 0; i < s->nmods; i++) n += first_of_source(s, i);
    return n;
}

FW_API const char *FW_CALL fw_stats_source_name(FwStats stats, int32_t index)
{
    Stats *s = get(stats, "fw_stats_source_name");
    if (!s) return "";
    for (int32_t i = 0, n = 0; i < s->nmods; i++) {
        if (!first_of_source(s, i)) continue;
        if (n++ == index) return s->mods[i].source;
    }
    return "";
}

/* ---- Partidas ------------------------------------------------------------------- */
FW_API FwBool FW_CALL fw_stats_to_data(FwStats stats, FwData data, const char *path)
{
    Stats *s = get(stats, "fw_stats_to_data");
    if (!s) return FW_FALSE;
    if (!path || !*path) { fw__set_error("fw_stats_to_data: falta el camino"); return FW_FALSE; }
    char k[400];
    fw_data_set_object(data, path);
    if (fw_data_type(data, path) != FW_DATA_OBJECT) return FW_FALSE;
    snprintf(k, sizeof k, "%s.base", path);
    fw_data_set_object(data, k);
    for (int32_t i = 0; i < s->nbases; i++) {
        snprintf(k, sizeof k, "%s.base.%s", path, s->bases[i].name);
        fw_data_set_number(data, k, s->bases[i].value);
    }
    snprintf(k, sizeof k, "%s.mods", path);
    fw_data_set_list(data, k);
    for (int32_t i = 0; i < s->nmods; i++) {
        const Mod *m = &s->mods[i];
        snprintf(k, sizeof k, "%s.mods[%d].source", path, (int)i);  fw_data_set_text(data, k, m->source);
        snprintf(k, sizeof k, "%s.mods[%d].stat", path, (int)i);    fw_data_set_text(data, k, m->stat);
        snprintf(k, sizeof k, "%s.mods[%d].add", path, (int)i);     fw_data_set_number(data, k, m->add);
        snprintf(k, sizeof k, "%s.mods[%d].percent", path, (int)i); fw_data_set_number(data, k, m->percent);
        snprintf(k, sizeof k, "%s.mods[%d].seconds", path, (int)i); fw_data_set_number(data, k, m->timed ? m->time : 0);
    }
    return FW_TRUE;
}

/* Reemplaza todo lo que tenia por lo guardado */
FW_API FwBool FW_CALL fw_stats_from_data(FwStats stats, FwData data, const char *path)
{
    Stats *s = get(stats, "fw_stats_from_data");
    if (!s) return FW_FALSE;
    if (!path || !*path || fw_data_type(data, path) != FW_DATA_OBJECT) { fw__set_error("fw_stats_from_data: no hay estadisticas en '%s'", path ? path : ""); return FW_FALSE; }
    char base[400], k[480];                 /* k: base + ".clave" o "[n].campo" */
    s->nbases = s->nmods = 0;
    snprintf(base, sizeof base, "%s.base", path);
    for (int32_t i = 0, n = fw_data_count(data, base); i < n; i++) {
        const char *name = fw_data_key(data, base, i);
        if (!name || !*name || strlen(name) >= NAME_MAX_LEN) continue;
        char copia[NAME_MAX_LEN];
        copy_name(copia, name);
        snprintf(k, sizeof k, "%s.%s", base, copia);
        fw_stats_set_base(stats, copia, (float)fw_data_get_number(data, k, 0));
    }
    snprintf(base, sizeof base, "%s.mods", path);
    for (int32_t i = 0, n = fw_data_count(data, base); i < n; i++) {
        char source[NAME_MAX_LEN], stat[NAME_MAX_LEN];
        snprintf(k, sizeof k, "%s[%d].source", base, (int)i);  copy_name(source, fw_data_get_text(data, k, ""));
        snprintf(k, sizeof k, "%s[%d].stat", base, (int)i);    copy_name(stat, fw_data_get_text(data, k, ""));
        snprintf(k, sizeof k, "%s[%d].add", base, (int)i);     float add = (float)fw_data_get_number(data, k, 0);
        snprintf(k, sizeof k, "%s[%d].percent", base, (int)i); float percent = (float)fw_data_get_number(data, k, 0);
        snprintf(k, sizeof k, "%s[%d].seconds", base, (int)i); float seconds = (float)fw_data_get_number(data, k, 0);
        if (*source && *stat) fw_stats_add(stats, source, stat, add, percent, seconds > 0 ? seconds : 0);
    }
    return FW_TRUE;
}
