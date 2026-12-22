/* fw_production.c - Recursos, catalogo, requisitos y colas (ver fw_production.h).
 * SOLID: no sabe de edificios, unidades ni dibujo; el juego decide que hace
 * con lo que termina. Los recursos estan en un FwData (la partida). */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN   32
#define COST_LEN   128
#define NEEDS_LEN  128
#define MAX_QUEUE  32

typedef struct { char name[NAME_LEN]; float seconds; char cost[COST_LEN]; char needs[NEEDS_LEN]; } Item;
typedef struct { char name[NAME_LEN]; int32_t count; } Unlock;
typedef struct {
    int32_t id;
    char    items[MAX_QUEUE][NAME_LEN];
    char    paid[MAX_QUEUE][COST_LEN];     /* lo cobrado (por si el costo cambia despues) */
    int32_t n;
    float   t, speed;
} Queue;
typedef struct { char name[NAME_LEN]; int32_t queue; } Done;

typedef struct {
    FwData  store;
    bool    own_store;
    Item   *items;
    int32_t nitems, capitems;
    Unlock *unlocks;
    int32_t nunlocks, capunlocks;
    Queue  *queues;
    int32_t nqueues, capqueues;
    Done   *done;
    int32_t ndone, capdone, idone;
    int32_t limit;
    char    poll_name[NAME_LEN];
    int32_t poll_queue;
    char    missing[160];
} Prod;

static FwPool g_pool;

static void free_prod(void *p)
{
    Prod *pr = p;
    if (pr->own_store) fw_data_free(pr->store);
    free(pr->items);
    free(pr->unlocks);
    free(pr->queues);
    free(pr->done);
    free(pr);
}

static bool pr_init(void) { fw__pool_init(&g_pool); return true; }
static void pr_shutdown(void) { fw__pool_clear(&g_pool, free_prod); }
static void pr_debug_text(char *out, size_t size) { snprintf(out, size, "producciones: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__production_subsystem = {
    .name = "production",
    .init = pr_init,
    .shutdown = pr_shutdown,
    .debug_text = pr_debug_text,
};

static Prod *get(FwProduction h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Prod *p = fw__pool_get(&g_pool, h);
    if (!p) fw__set_error("%s: produccion invalida (%u)", fn, (unsigned)h);
    return p;
}

/* Crece un arreglo de a el doble; false sin memoria */
static bool grow(void **arr, int32_t *cap, int32_t need, size_t size)
{
    if (need <= *cap) return true;
    int32_t c = *cap ? *cap * 2 : 8;
    while (c < need) c *= 2;
    void *p = realloc(*arr, (size_t)c * size);
    if (!p) return false;
    *arr = p;
    *cap = c;
    return true;
}

FW_API FwProduction FW_CALL fw_production_create(FwData store)
{
    FW_CHECK_INIT(FW_NONE);
    Prod *p = calloc(1, sizeof *p);
    if (!p) { fw__set_error("fw_production_create: sin memoria"); return FW_NONE; }
    p->store = store;
    if (!store) {
        p->store = fw_data_create();
        p->own_store = true;
    }
    p->limit = 5;
    FwProduction h = fw__pool_add(&g_pool, p);
    if (!h) { free_prod(p); fw__set_error("fw_production_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_production_free(FwProduction h)
{
    FW_CHECK_INIT_VOID();
    Prod *p = fw__pool_remove(&g_pool, h);
    if (p) free_prod(p);
}

/* ---- Recursos ----------------------------------------------------------------------- */
static bool valid_name(const char *name) { return name && *name && strlen(name) < NAME_LEN && !strpbrk(name, ".[],:"); }

static double res_get(const Prod *p, const char *name)
{
    char path[NAME_LEN + 16];
    snprintf(path, sizeof path, "resources.%s", name);
    return fw_data_get_number(p->store, path, 0);
}

static void res_set(Prod *p, const char *name, double v)
{
    char path[NAME_LEN + 16];
    snprintf(path, sizeof path, "resources.%s", name);
    fw_data_set_number(p->store, path, v);
}

FW_API void FW_CALL fw_production_set_resource(FwProduction h, const char *name, float amount)
{
    Prod *p = get(h, "fw_production_set_resource");
    if (!p) return;
    if (!valid_name(name)) { fw__set_error("fw_production_set_resource: nombre invalido"); return; }
    res_set(p, name, amount);
}

FW_API float FW_CALL fw_production_resource(FwProduction h, const char *name)
{
    Prod *p = get(h, "fw_production_resource");
    return p && valid_name(name) ? (float)res_get(p, name) : 0;
}

FW_API void FW_CALL fw_production_add_resource(FwProduction h, const char *name, float amount)
{
    Prod *p = get(h, "fw_production_add_resource");
    if (!p) return;
    if (!valid_name(name)) { fw__set_error("fw_production_add_resource: nombre invalido"); return; }
    res_set(p, name, res_get(p, name) + amount);
}

/* Recorre "oro:50,acero:20": llama fn(nombre, cantidad); false si esta mal escrito */
typedef bool (*CostFn)(Prod *p, const char *name, double amount, void *ud);

static bool each_cost(Prod *p, const char *cost, CostFn fn, void *ud)
{
    const char *s = cost ? cost : "";
    while (*s) {
        while (*s == ' ' || *s == ',') s++;
        if (!*s) break;
        char name[NAME_LEN];
        size_t n = 0;
        while (*s && *s != ':' && *s != ',' && n + 1 < sizeof name) { if (*s != ' ') name[n++] = *s; s++; }
        name[n] = 0;
        if (*s != ':' || !n) return false;
        s++;
        double amount = 0, scale = 0;                  /* a mano: sin depender del idioma del sistema */
        bool negative = *s == '-', digits = false;
        if (negative) s++;
        for (; (*s >= '0' && *s <= '9') || (*s == '.' && scale == 0); s++) {
            if (*s == '.') { scale = 1; continue; }
            digits = true;
            if (scale > 0) { scale /= 10; amount += (*s - '0') * scale; }
            else amount = amount * 10 + (*s - '0');
        }
        if (!digits) return false;
        if (negative) amount = -amount;
        while (*s == ' ') s++;
        if (*s && *s != ',') return false;
        if (fn && !fn(p, name, amount, ud)) return false;
    }
    return true;
}

static bool check_one(Prod *p, const char *name, double amount, void *ud)
{
    double have = res_get(p, name);
    if (have + 1e-6 >= amount) return true;
    if (ud) snprintf((char *)ud, 160, "falta %s: %g", name, ceil(amount - have - 1e-6));
    return false;
}

static bool pay_one(Prod *p, const char *name, double amount, void *ud) { (void)ud; res_set(p, name, res_get(p, name) - amount); return true; }
static bool refund_one(Prod *p, const char *name, double amount, void *ud) { (void)ud; res_set(p, name, res_get(p, name) + amount); return true; }

FW_API FwBool FW_CALL fw_production_can_afford(FwProduction h, const char *cost)
{
    Prod *p = get(h, "fw_production_can_afford");
    if (!p) return FW_FALSE;
    if (!each_cost(p, cost, NULL, NULL)) { fw__set_error("fw_production_can_afford: costo mal escrito '%s' (ej: \"oro:50,comida:1\")", cost); return FW_FALSE; }
    return each_cost(p, cost, check_one, NULL);
}

FW_API FwBool FW_CALL fw_production_pay(FwProduction h, const char *cost)
{
    if (!fw_production_can_afford(h, cost)) return FW_FALSE;
    each_cost(fw__pool_get(&g_pool, h), cost, pay_one, NULL);
    return FW_TRUE;
}

/* ---- Catalogo ------------------------------------------------------------------------- */
static Item *find_item(Prod *p, const char *name)
{
    for (int32_t i = 0; i < p->nitems; i++) if (!strcmp(p->items[i].name, name)) return &p->items[i];
    return NULL;
}

FW_API void FW_CALL fw_production_define(FwProduction h, const char *item, float seconds, const char *cost)
{
    Prod *p = get(h, "fw_production_define");
    if (!p) return;
    if (!valid_name(item)) { fw__set_error("fw_production_define: nombre invalido"); return; }
    if (seconds < 0 || !each_cost(p, cost, NULL, NULL) || (cost && strlen(cost) >= COST_LEN)) {
        fw__set_error("fw_production_define: tiempo o costo invalido para '%s' (costo como \"oro:50,comida:1\")", item);
        return;
    }
    Item *it = find_item(p, item);
    if (!it) {
        if (!grow((void **)&p->items, &p->capitems, p->nitems + 1, sizeof *p->items)) { fw__set_error("fw_production_define: sin memoria"); return; }
        it = &p->items[p->nitems++];
        memset(it, 0, sizeof *it);
        snprintf(it->name, sizeof it->name, "%s", item);
    }
    it->seconds = seconds;
    snprintf(it->cost, sizeof it->cost, "%s", cost ? cost : "");
}

FW_API void FW_CALL fw_production_require(FwProduction h, const char *item, const char *needs)
{
    Prod *p = get(h, "fw_production_require");
    if (!p) return;
    Item *it = item ? find_item(p, item) : NULL;
    if (!it) { fw__set_error("fw_production_require: no hay un item '%s' (fw_production_define primero)", item ? item : ""); return; }
    if (needs && strlen(needs) >= NEEDS_LEN) { fw__set_error("fw_production_require: lista muy larga"); return; }
    snprintf(it->needs, sizeof it->needs, "%s", needs ? needs : "");
}

static Unlock *find_unlock(Prod *p, const char *name)
{
    for (int32_t i = 0; i < p->nunlocks; i++) if (!strcmp(p->unlocks[i].name, name)) return &p->unlocks[i];
    return NULL;
}

static void change_unlock(Prod *p, const char *name, int32_t delta, const char *fn)
{
    if (!valid_name(name)) { fw__set_error("%s: nombre invalido", fn); return; }
    Unlock *u = find_unlock(p, name);
    if (!u) {
        if (delta < 0) return;
        if (!grow((void **)&p->unlocks, &p->capunlocks, p->nunlocks + 1, sizeof *p->unlocks)) { fw__set_error("%s: sin memoria", fn); return; }
        u = &p->unlocks[p->nunlocks++];
        snprintf(u->name, sizeof u->name, "%s", name);
        u->count = 0;
    }
    u->count += delta;
    if (u->count < 0) u->count = 0;
}

FW_API void FW_CALL fw_production_unlock(FwProduction h, const char *name) { Prod *p = get(h, "fw_production_unlock"); if (p) change_unlock(p, name, 1, "fw_production_unlock"); }
FW_API void FW_CALL fw_production_lock(FwProduction h, const char *name) { Prod *p = get(h, "fw_production_lock"); if (p) change_unlock(p, name, -1, "fw_production_lock"); }

FW_API int32_t FW_CALL fw_production_unlocked(FwProduction h, const char *name)
{
    Prod *p = get(h, "fw_production_unlocked");
    Unlock *u = p && name ? find_unlock(p, name) : NULL;
    return u ? u->count : 0;
}

/* Primer requisito que falta (en out); true si estan todos */
static bool needs_met(Prod *p, const Item *it, char *out, size_t size)
{
    const char *s = it->needs;
    while (*s) {
        while (*s == ' ' || *s == ',') s++;
        if (!*s) break;
        char name[NAME_LEN];
        size_t n = 0;
        while (*s && *s != ',' && n + 1 < sizeof name) { if (*s != ' ') name[n++] = *s; s++; }
        name[n] = 0;
        Unlock *u = find_unlock(p, name);
        if (!u || u->count <= 0) {
            if (out) snprintf(out, size, "requiere %s", name);
            return false;
        }
    }
    return true;
}

FW_API const char *FW_CALL fw_production_missing(FwProduction h, const char *item)
{
    Prod *p = get(h, "fw_production_missing");
    if (!p) return "";
    p->missing[0] = 0;
    Item *it = item ? find_item(p, item) : NULL;
    if (!it) { snprintf(p->missing, sizeof p->missing, "no existe %s", item ? item : ""); return p->missing; }
    if (!needs_met(p, it, p->missing, sizeof p->missing)) return p->missing;
    each_cost(p, it->cost, check_one, p->missing);
    return p->missing;
}

FW_API FwBool FW_CALL fw_production_can_build(FwProduction h, const char *item)
{
    const char *why = fw_production_missing(h, item);
    return fw__pool_get(&g_pool, h) && why[0] == 0;
}

FW_API float FW_CALL fw_production_time(FwProduction h, const char *item)
{
    Prod *p = get(h, "fw_production_time");
    Item *it = p && item ? find_item(p, item) : NULL;
    return it ? it->seconds : 0;
}

FW_API const char *FW_CALL fw_production_cost(FwProduction h, const char *item)
{
    Prod *p = get(h, "fw_production_cost");
    Item *it = p && item ? find_item(p, item) : NULL;
    return it ? it->cost : "";
}

/* ---- Colas ---------------------------------------------------------------------------- */
static Queue *find_queue(Prod *p, int32_t id, bool create)
{
    for (int32_t i = 0; i < p->nqueues; i++) if (p->queues[i].id == id) return &p->queues[i];
    if (!create) return NULL;
    if (!grow((void **)&p->queues, &p->capqueues, p->nqueues + 1, sizeof *p->queues)) return NULL;
    Queue *q = &p->queues[p->nqueues++];
    memset(q, 0, sizeof *q);
    q->id = id;
    q->speed = 1;
    return q;
}

FW_API void FW_CALL fw_production_set_queue_limit(FwProduction h, int32_t limit)
{
    Prod *p = get(h, "fw_production_set_queue_limit");
    if (p) p->limit = limit < 1 ? 1 : (limit > MAX_QUEUE ? MAX_QUEUE : limit);
}

FW_API FwBool FW_CALL fw_production_enqueue(FwProduction h, int32_t queue, const char *item)
{
    Prod *p = get(h, "fw_production_enqueue");
    if (!p) return FW_FALSE;
    Item *it = item ? find_item(p, item) : NULL;
    if (!it) { fw__set_error("fw_production_enqueue: no hay un item '%s'", item ? item : ""); return FW_FALSE; }
    Queue *q = find_queue(p, queue, true);
    if (!q) { fw__set_error("fw_production_enqueue: sin memoria"); return FW_FALSE; }
    if (q->n >= p->limit) return FW_FALSE;                   /* cola llena: no es un error */
    if (!needs_met(p, it, NULL, 0) || !each_cost(p, it->cost, check_one, NULL)) return FW_FALSE;
    each_cost(p, it->cost, pay_one, NULL);
    snprintf(q->items[q->n], NAME_LEN, "%s", it->name);
    snprintf(q->paid[q->n], COST_LEN, "%s", it->cost);
    q->n++;
    return FW_TRUE;
}

static void remove_at(Queue *q, int32_t index)
{
    for (int32_t i = index; i + 1 < q->n; i++) {
        memcpy(q->items[i], q->items[i + 1], NAME_LEN);
        memcpy(q->paid[i], q->paid[i + 1], COST_LEN);
    }
    q->n--;
    if (index == 0) q->t = 0;
}

FW_API void FW_CALL fw_production_cancel(FwProduction h, int32_t queue, int32_t index)
{
    Prod *p = get(h, "fw_production_cancel");
    Queue *q = p ? find_queue(p, queue, false) : NULL;
    if (!q || index < 0 || index >= q->n) return;
    each_cost(p, q->paid[index], refund_one, NULL);
    remove_at(q, index);
}

FW_API void FW_CALL fw_production_clear_queue(FwProduction h, int32_t queue, FwBool refund)
{
    Prod *p = get(h, "fw_production_clear_queue");
    Queue *q = p ? find_queue(p, queue, false) : NULL;
    if (!q) return;
    while (q->n) {
        if (refund) each_cost(p, q->paid[0], refund_one, NULL);
        remove_at(q, 0);
    }
}

FW_API int32_t FW_CALL fw_production_queue_count(FwProduction h, int32_t queue)
{
    Prod *p = get(h, "fw_production_queue_count");
    Queue *q = p ? find_queue(p, queue, false) : NULL;
    return q ? q->n : 0;
}

FW_API const char *FW_CALL fw_production_queue_item(FwProduction h, int32_t queue, int32_t index)
{
    Prod *p = get(h, "fw_production_queue_item");
    Queue *q = p ? find_queue(p, queue, false) : NULL;
    return q && index >= 0 && index < q->n ? q->items[index] : "";
}

FW_API float FW_CALL fw_production_progress(FwProduction h, int32_t queue)
{
    Prod *p = get(h, "fw_production_progress");
    Queue *q = p ? find_queue(p, queue, false) : NULL;
    if (!q || q->n == 0) return 0;
    Item *it = find_item(p, q->items[0]);
    float total = it ? it->seconds : 0;
    return total > 0 ? fminf(1.0f, q->t / total) : 1.0f;
}

FW_API void FW_CALL fw_production_set_speed(FwProduction h, int32_t queue, float multiplier)
{
    Prod *p = get(h, "fw_production_set_speed");
    Queue *q = p ? find_queue(p, queue, true) : NULL;
    if (q) q->speed = multiplier < 0 ? 0 : multiplier;
}

/* ---- Tiempo ----------------------------------------------------------------------------- */
FW_API void FW_CALL fw_production_update(FwProduction h, float dt)
{
    Prod *p = get(h, "fw_production_update");
    if (!p || dt <= 0) return;
    if (p->idone >= p->ndone) { p->ndone = 0; p->idone = 0; }   /* ya se leyeron todos */
    for (int32_t i = 0; i < p->nqueues; i++) {
        Queue *q = &p->queues[i];
        float left = dt * q->speed;
        while (q->n > 0 && left > 0) {                          /* con dt grande pueden salir varios */
            Item *it = find_item(p, q->items[0]);
            float total = it ? it->seconds : 0;
            float need = total - q->t;
            if (left < need) { q->t += left; break; }
            left -= need > 0 ? need : 0;
            if (!grow((void **)&p->done, &p->capdone, p->ndone + 1, sizeof *p->done)) { fw__set_error("fw_production_update: sin memoria"); return; }
            snprintf(p->done[p->ndone].name, NAME_LEN, "%s", q->items[0]);
            p->done[p->ndone].queue = q->id;
            p->ndone++;
            remove_at(q, 0);
        }
    }
}

FW_API const char *FW_CALL fw_production_poll(FwProduction h)
{
    Prod *p = get(h, "fw_production_poll");
    if (!p || p->idone >= p->ndone) return "";
    snprintf(p->poll_name, sizeof p->poll_name, "%s", p->done[p->idone].name);
    p->poll_queue = p->done[p->idone].queue;
    p->idone++;
    return p->poll_name;
}

FW_API int32_t FW_CALL fw_production_poll_queue(FwProduction h)
{
    Prod *p = get(h, "fw_production_poll_queue");
    return p ? p->poll_queue : 0;
}

/* ---- Partidas ---------------------------------------------------------------------------- *
 * { "unlocked": {"fabrica": 2}, "queues": [{"id": 7, "time": 1.5, "speed": 1,
 *   "items": ["soldado", ...], "paid": ["oro:50", ...]}], "resources": {...} si son propios } */
FW_API FwBool FW_CALL fw_production_to_data(FwProduction h, FwData data, const char *path)
{
    Prod *p = get(h, "fw_production_to_data");
    if (!p) return FW_FALSE;
    char root[200], k[400];
    snprintf(root, sizeof root, "%s%s", path ? path : "", path && *path ? "." : "");
    snprintf(k, sizeof k, "%sunlocked", root);
    fw_data_set_object(data, k);
    for (int32_t i = 0; i < p->nunlocks; i++) {
        snprintf(k, sizeof k, "%sunlocked.%s", root, p->unlocks[i].name);
        fw_data_set_number(data, k, p->unlocks[i].count);
    }
    snprintf(k, sizeof k, "%squeues", root);
    fw_data_set_list(data, k);
    int32_t out = 0;
    for (int32_t i = 0; i < p->nqueues; i++) {
        const Queue *q = &p->queues[i];
        if (q->n == 0 && q->speed == 1) continue;
        snprintf(k, sizeof k, "%squeues[%d].id", root, (int)out);
        fw_data_set_number(data, k, q->id);
        snprintf(k, sizeof k, "%squeues[%d].time", root, (int)out);
        fw_data_set_number(data, k, q->t);
        snprintf(k, sizeof k, "%squeues[%d].speed", root, (int)out);
        fw_data_set_number(data, k, q->speed);
        for (int32_t j = 0; j < q->n; j++) {
            snprintf(k, sizeof k, "%squeues[%d].items[]", root, (int)out);
            fw_data_set_text(data, k, q->items[j]);
            snprintf(k, sizeof k, "%squeues[%d].paid[]", root, (int)out);
            fw_data_set_text(data, k, q->paid[j]);
        }
        out++;
    }
    if (p->own_store) {
        snprintf(k, sizeof k, "%sresources", root);
        if (fw_data_has(p->store, "resources")) fw_data_copy(data, k, p->store, "resources");
    }
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_production_from_data(FwProduction h, FwData data, const char *path)
{
    Prod *p = get(h, "fw_production_from_data");
    if (!p) return FW_FALSE;
    char root[200], k[400];
    snprintf(root, sizeof root, "%s%s", path ? path : "", path && *path ? "." : "");
    snprintf(k, sizeof k, "%sunlocked", root);
    if (!fw_data_has(data, k)) { fw__set_error("fw_production_from_data: no hay una produccion en '%s'", path ? path : ""); return FW_FALSE; }
    p->nunlocks = 0;
    p->nqueues = 0;
    p->ndone = p->idone = 0;
    int32_t nu = fw_data_count(data, k);
    for (int32_t i = 0; i < nu; i++) {
        char name[NAME_LEN];
        snprintf(name, sizeof name, "%s", fw_data_key(data, k, i));
        char kk[460];
        snprintf(kk, sizeof kk, "%s[%d]", k, (int)i);
        int32_t count = (int32_t)fw_data_get_number(data, kk, 0);
        for (int32_t c = 0; c < count; c++) change_unlock(p, name, 1, "fw_production_from_data");
    }
    snprintf(k, sizeof k, "%squeues", root);
    int32_t nq = fw_data_count(data, k);
    for (int32_t i = 0; i < nq; i++) {
        char kk[460];
        snprintf(kk, sizeof kk, "%s[%d].id", k, (int)i);
        Queue *q = find_queue(p, (int32_t)fw_data_get_number(data, kk, 0), true);
        if (!q) { fw__set_error("fw_production_from_data: sin memoria"); return FW_FALSE; }
        snprintf(kk, sizeof kk, "%s[%d].time", k, (int)i);
        q->t = (float)fw_data_get_number(data, kk, 0);
        snprintf(kk, sizeof kk, "%s[%d].speed", k, (int)i);
        q->speed = (float)fw_data_get_number(data, kk, 1);
        snprintf(kk, sizeof kk, "%s[%d].items", k, (int)i);
        int32_t ni = fw_data_count(data, kk);
        for (int32_t j = 0; j < ni && j < MAX_QUEUE; j++) {
            char ki[500];
            snprintf(ki, sizeof ki, "%s[%d].items[%d]", k, (int)i, (int)j);
            snprintf(q->items[j], NAME_LEN, "%s", fw_data_get_text(data, ki, ""));
            snprintf(ki, sizeof ki, "%s[%d].paid[%d]", k, (int)i, (int)j);
            snprintf(q->paid[j], COST_LEN, "%s", fw_data_get_text(data, ki, ""));
            q->n = j + 1;
        }
    }
    if (p->own_store) {
        snprintf(k, sizeof k, "%sresources", root);
        if (fw_data_has(data, k)) fw_data_copy(p->store, "resources", data, k);
    }
    return FW_TRUE;
}
