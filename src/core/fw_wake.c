/* fw_wake.c - Quien piensa segun la distancia al jugador (ver fw_wake.h).
 * Las cosas se guardan en un arreglo por id (los ids de un juego son
 * chicos y seguidos: los indices de su lista de enemigos). */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ID    1000000
#define MAX_FOCUS 16
#define MARGEN    1.1f             /* para salir de un estado hay que alejarse un 10 % mas */

typedef struct {
    float   x, y;
    float   acc;                   /* tiempo juntado desde que penso la ultima vez */
    float   dt;                    /* el que toca simular en este frame */
    float   alert;                 /* segundos despierto del todo */
    int8_t  used, always, level, changed, thinks;
} Thing;

typedef struct {
    uint32_t handle;
    float    near_d, far_d;
    int32_t  interval;
    uint32_t frame;
    Thing   *t;
    int32_t  cap;                  /* lugares en t (ids 0..cap-1) */
    float    fx[MAX_FOCUS], fy[MAX_FOCUS];
    int32_t  nfocus;
    float    last_x, last_y;       /* para dibujar */
} Wake;

static FwPool g_pool;

static Wake *get(FwWake h, const char *who)
{
    Wake *w = fw__pool_get(&g_pool, h);
    if (!w) fw__set_error("%s: despertar invalido (%u)", who, (unsigned)h);
    return w;
}

/* el lugar de id, creandolo si hace falta (NULL si el id no sirve) */
static Thing *slot(Wake *w, int32_t id, bool create, const char *who)
{
    if (id < 0 || id >= MAX_ID) { fw__set_error("%s: id fuera de rango (%d)", who, (int)id); return NULL; }
    if (id >= w->cap) {
        if (!create) return NULL;
        int32_t cap = w->cap ? w->cap : 64;
        while (cap <= id) cap *= 2;
        Thing *t = realloc(w->t, (size_t)cap * sizeof *t);
        if (!t) { fw__set_error("%s: sin memoria", who); return NULL; }
        memset(t + w->cap, 0, (size_t)(cap - w->cap) * sizeof *t);
        w->t = t;
        w->cap = cap;
    }
    Thing *t = &w->t[id];
    if (!t->used && !create) return NULL;
    return t;
}

static void set_distances(Wake *w, float near_d, float far_d)
{
    w->near_d = near_d > 0 ? near_d : 0;
    w->far_d = far_d > w->near_d ? far_d : w->near_d;
}

FW_API FwWake FW_CALL fw_wake_create(float near_distance, float far_distance)
{
    FW_CHECK_INIT(0);
    Wake *w = calloc(1, sizeof *w);
    if (!w) return 0;
    set_distances(w, near_distance, far_distance);
    w->interval = 4;
    w->handle = fw__pool_add(&g_pool, w);
    if (!w->handle) { free(w); return 0; }
    return w->handle;
}

static void destroy(void *p) { Wake *w = p; free(w->t); free(w); }

FW_API void FW_CALL fw_wake_free(FwWake h)
{
    FW_CHECK_INIT_VOID();
    Wake *w = fw__pool_remove(&g_pool, h);
    if (w) destroy(w);
}

FW_API void FW_CALL fw_wake_set_distances(FwWake h, float near_distance, float far_distance)
{
    FW_CHECK_INIT_VOID();
    Wake *w = get(h, "fw_wake_set_distances");
    if (w) set_distances(w, near_distance, far_distance);
}

FW_API void FW_CALL fw_wake_set_interval(FwWake h, int32_t frames)
{
    FW_CHECK_INIT_VOID();
    Wake *w = get(h, "fw_wake_set_interval");
    if (w) w->interval = frames < 1 ? 1 : (frames > 60 ? 60 : frames);
}

FW_API void FW_CALL fw_wake_set(FwWake h, int32_t id, float x, float y)
{
    FW_CHECK_INIT_VOID();
    Wake *w = get(h, "fw_wake_set");
    if (!w) return;
    Thing *t = slot(w, id, true, "fw_wake_set");
    if (!t) return;
    t->used = 1;
    t->x = x;
    t->y = y;
}

FW_API void FW_CALL fw_wake_remove(FwWake h, int32_t id)
{
    FW_CHECK_INIT_VOID();
    Wake *w = get(h, "fw_wake_remove");
    if (!w) return;
    Thing *t = slot(w, id, false, "fw_wake_remove");
    if (t) memset(t, 0, sizeof *t);
}

FW_API void FW_CALL fw_wake_clear(FwWake h)
{
    FW_CHECK_INIT_VOID();
    Wake *w = get(h, "fw_wake_clear");
    if (w && w->t) memset(w->t, 0, (size_t)w->cap * sizeof *w->t);
}

FW_API void FW_CALL fw_wake_set_always(FwWake h, int32_t id, FwBool always)
{
    FW_CHECK_INIT_VOID();
    Wake *w = get(h, "fw_wake_set_always");
    if (!w) return;
    Thing *t = slot(w, id, true, "fw_wake_set_always");
    if (!t) return;
    t->used = 1;
    t->always = always ? 1 : 0;
}

FW_API void FW_CALL fw_wake_alert(FwWake h, int32_t id, float seconds)
{
    FW_CHECK_INIT_VOID();
    Wake *w = get(h, "fw_wake_alert");
    if (!w) return;
    Thing *t = slot(w, id, false, "fw_wake_alert");
    if (!t) { fw__set_error("fw_wake_alert: %d no esta (fw_wake_set primero)", (int)id); return; }
    if (seconds > t->alert) t->alert = seconds;
}

FW_API void FW_CALL fw_wake_add_focus(FwWake h, float x, float y)
{
    FW_CHECK_INIT_VOID();
    Wake *w = get(h, "fw_wake_add_focus");
    if (!w) return;
    if (w->nfocus >= MAX_FOCUS - 1) { fw__set_error("fw_wake_add_focus: hasta %d puntos", MAX_FOCUS - 1); return; }
    w->fx[w->nfocus] = x;
    w->fy[w->nfocus] = y;
    w->nfocus++;
}

/* el estado que le toca, con margen para salir del que tiene */
static int8_t level_for(const Wake *w, const Thing *t, float d2)
{
    if (t->always || t->alert > 0) return FW_WAKE_AWAKE;
    float cerca = w->near_d * (t->level == FW_WAKE_AWAKE ? MARGEN : 1);
    float lejos = w->far_d * (t->level >= FW_WAKE_DROWSY ? MARGEN : 1);
    if (d2 < cerca * cerca) return FW_WAKE_AWAKE;
    if (d2 < lejos * lejos) return FW_WAKE_DROWSY;
    return FW_WAKE_ASLEEP;
}

FW_API void FW_CALL fw_wake_update(FwWake h, float x, float y, float dt)
{
    FW_CHECK_INIT_VOID();
    Wake *w = get(h, "fw_wake_update");
    if (!w) return;
    if (dt < 0) dt = 0;
    w->fx[w->nfocus] = x;
    w->fy[w->nfocus] = y;
    int32_t focos = w->nfocus + 1;
    w->nfocus = 0;
    w->last_x = x;
    w->last_y = y;
    w->frame++;
    for (int32_t id = 0; id < w->cap; id++) {
        Thing *t = &w->t[id];
        if (!t->used) continue;
        float d2 = INFINITY;
        for (int32_t k = 0; k < focos; k++) {
            float dx = t->x - w->fx[k], dy = t->y - w->fy[k];
            if (dx * dx + dy * dy < d2) d2 = dx * dx + dy * dy;
        }
        int8_t antes = t->level;
        t->level = level_for(w, t, d2);
        t->changed = t->level != antes;
        if (t->alert > 0) t->alert = t->alert > dt ? t->alert - dt : 0;
        t->dt = 0;
        t->thinks = 0;
        if (t->level == FW_WAKE_ASLEEP) {               /* dormido no pasa el tiempo */
            t->acc = 0;
            continue;
        }
        t->acc += dt;
        bool toca = t->level == FW_WAKE_AWAKE ||
                    (w->frame + (uint32_t)id) % (uint32_t)w->interval == 0;
        if (toca) {
            t->thinks = 1;
            t->dt = t->acc;
            t->acc = 0;
        }
    }
}

static const Thing *peek(FwWake h, int32_t id, const char *who)
{
    Wake *w = get(h, who);
    if (!w || id < 0 || id >= w->cap || !w->t[id].used) return NULL;
    return &w->t[id];
}

FW_API FwBool FW_CALL fw_wake_thinks(FwWake h, int32_t id)
{
    FW_CHECK_INIT(FW_FALSE);
    const Thing *t = peek(h, id, "fw_wake_thinks");
    return t && t->thinks ? FW_TRUE : FW_FALSE;
}

FW_API float FW_CALL fw_wake_dt(FwWake h, int32_t id)
{
    FW_CHECK_INIT(0);
    const Thing *t = peek(h, id, "fw_wake_dt");
    return t ? t->dt : 0;
}

FW_API int32_t FW_CALL fw_wake_level(FwWake h, int32_t id)
{
    FW_CHECK_INIT(-1);
    const Thing *t = peek(h, id, "fw_wake_level");
    return t ? t->level : -1;
}

FW_API FwBool FW_CALL fw_wake_changed(FwWake h, int32_t id)
{
    FW_CHECK_INIT(FW_FALSE);
    const Thing *t = peek(h, id, "fw_wake_changed");
    return t && t->changed ? FW_TRUE : FW_FALSE;
}

FW_API int32_t FW_CALL fw_wake_count(FwWake h, int32_t level)
{
    FW_CHECK_INIT(0);
    Wake *w = get(h, "fw_wake_count");
    if (!w) return 0;
    int32_t n = 0;
    for (int32_t id = 0; id < w->cap; id++)
        if (w->t[id].used && w->t[id].level == level) n++;
    return n;
}

FW_API void FW_CALL fw_wake_draw_debug(FwWake h)
{
    FW_CHECK_INIT_VOID();
    Wake *w = get(h, "fw_wake_draw_debug");
    if (!w) return;
    fw_draw_circle(w->last_x, w->last_y, w->near_d, fw_rgba(120, 230, 120, 160));
    fw_draw_circle(w->last_x, w->last_y, w->far_d, fw_rgba(230, 200, 90, 120));
    static const FwColor colores[3] = { 0x5A5A6AFF, 0xE6C85AFF, 0x78E678FF };
    for (int32_t id = 0; id < w->cap; id++) {
        const Thing *t = &w->t[id];
        if (!t->used) continue;
        fw_fill_rect(t->x - 1, t->y - 1, 3, 3, colores[t->level]);
        if (t->thinks) fw_draw_rect(t->x - 3, t->y - 3, 7, 7, colores[t->level]);
    }
}

static void free_all(void *p) { destroy(p); }
static bool wake_init(void) { fw__pool_init(&g_pool); return true; }
static void wake_shutdown(void) { fw__pool_clear(&g_pool, free_all); }

const FwSubsystem fw__wake_subsystem = { .name = "wake", .init = wake_init, .shutdown = wake_shutdown };
