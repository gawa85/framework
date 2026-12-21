/* fw_particles.c - Emisores de particulas (handles), actualizados por fw. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_PARTICLES 8192
#define DEG (3.14159265358979f / 180.0f)

typedef struct {
    float x, y, vx, vy, age, life;
} Particle;

typedef struct Emitter {
    float     x, y, area_w, area_h, rate, acc;
    float     angle, spread, speed_min, speed_max, life_min, life_max;
    float     size0, size1, gx, gy;
    FwColor   c0, c1;
    FwTexture tex;
    bool      additive;
    Particle *p;
    int32_t   count, cap;
} Emitter;

static FwPool g_pool;

static void destroy_em(void *item) { Emitter *e = item; free(e->p); free(e); }

static void spawn(Emitter *e, int32_t n)
{
    if (n <= 0) return;
    if (e->count + n > MAX_PARTICLES) n = MAX_PARTICLES - e->count;
    if (e->count + n > e->cap) {
        int32_t cap = e->cap ? e->cap : 64;
        while (cap < e->count + n) cap *= 2;
        Particle *np = realloc(e->p, (size_t)cap * sizeof *np);
        if (!np) return;
        e->p = np; e->cap = cap;
    }
    for (int32_t i = 0; i < n; i++) {
        Particle *p = &e->p[e->count++];
        float a = (e->angle + fw_random_float(-0.5f, 0.5f) * e->spread) * DEG;
        float v = fw_random_float(e->speed_min, e->speed_max);
        p->x = e->x + fw_random_float(-0.5f, 0.5f) * e->area_w;
        p->y = e->y + fw_random_float(-0.5f, 0.5f) * e->area_h;
        p->vx = cosf(a) * v;
        p->vy = sinf(a) * v;
        p->age = 0;
        p->life = fw_random_float(e->life_min, e->life_max);
        if (p->life <= 0) p->life = 0.01f;
    }
}

static void update(void *item, void *ud)
{
    (void)ud;
    Emitter *e = item;
    float dt = fw_delta();
    if (e->rate > 0) {
        e->acc += e->rate * dt;
        int32_t n = (int32_t)e->acc;
        e->acc -= (float)n;
        spawn(e, n);
    }
    for (int32_t i = 0; i < e->count;) {
        Particle *p = &e->p[i];
        p->age += dt;
        if (p->age >= p->life) { *p = e->p[--e->count]; continue; }   /* quitar: swap con el ultimo */
        p->vx += e->gx * dt;
        p->vy += e->gy * dt;
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        i++;
    }
}

static void count_p(void *item, void *ud) { *(int32_t *)ud += ((Emitter *)item)->count; }
static void part_debug_text(char *out, size_t size)
{
    int32_t total = 0;
    fw__pool_each(&g_pool, count_p, &total);
    snprintf(out, size, "particulas: %d en %u emisores", (int)total, (unsigned)fw__pool_live_count(&g_pool));
}

static bool part_init(void) { fw__pool_init(&g_pool); return true; }
static void part_shutdown(void) { fw__pool_clear(&g_pool, destroy_em); }
static void part_begin_frame(void) { fw__pool_each(&g_pool, update, NULL); }

const FwSubsystem fw__particles_subsystem = {
    .name = "particles",
    .init = part_init,
    .shutdown = part_shutdown,
    .begin_frame = part_begin_frame,
    .debug_text = part_debug_text,
};

static Emitter *get(FwEmitter h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Emitter *e = fw__pool_get(&g_pool, h);
    if (!e) fw__set_error("%s: emisor invalido (%u)", fn, (unsigned)h);
    return e;
}

static void preset(Emitter *e, int32_t kind)
{
    *e = (Emitter){ .angle = 0, .spread = 360, .speed_min = 20, .speed_max = 60,
                    .life_min = 0.5f, .life_max = 1.0f, .size0 = 3, .size1 = 0,
                    .c0 = 0xFFFFFFFFu, .c1 = 0xFFFFFF00u };
    switch (kind) {
    case FW_PARTICLES_EXPLOSION:
        e->speed_min = 40; e->speed_max = 160; e->life_min = 0.3f; e->life_max = 0.8f;
        e->size0 = 5; e->size1 = 1; e->c0 = 0xFFE070FFu; e->c1 = 0xD0200000u;
        e->gy = 80; e->additive = true;
        break;
    case FW_PARTICLES_SMOKE:
        e->angle = 270; e->spread = 40; e->speed_min = 8; e->speed_max = 25;
        e->life_min = 1.2f; e->life_max = 2.2f; e->size0 = 3; e->size1 = 10;
        e->c0 = 0x909098A0u; e->c1 = 0x60606800u; e->rate = 12; e->area_w = 6;
        break;
    case FW_PARTICLES_FIRE:
        e->angle = 270; e->spread = 30; e->speed_min = 15; e->speed_max = 45;
        e->life_min = 0.35f; e->life_max = 0.8f; e->size0 = 5; e->size1 = 1;
        e->c0 = 0xFFC040FFu; e->c1 = 0xFF200000u; e->rate = 70; e->area_w = 10; e->area_h = 2;
        e->gy = -20; e->additive = true;
        break;
    case FW_PARTICLES_SPARKLE:
        e->speed_min = 5; e->speed_max = 25; e->life_min = 0.25f; e->life_max = 0.6f;
        e->size0 = 2; e->size1 = 0; e->c0 = 0xFFFFFFFFu; e->c1 = 0xFFE04000u; e->additive = true;
        break;
    case FW_PARTICLES_SNOW:
        e->angle = 90; e->spread = 30; e->speed_min = 10; e->speed_max = 30;
        e->life_min = 4; e->life_max = 7; e->size0 = 2; e->size1 = 2;
        e->c0 = 0xFFFFFFE0u; e->c1 = 0xFFFFFF00u; e->rate = 25; e->area_w = 320; e->gx = 6;
        break;
    default:
        break;
    }
}

FW_API FwEmitter FW_CALL fw_emitter_create(int32_t kind)
{
    FW_CHECK_INIT(FW_NONE);
    if (kind < FW_PARTICLES_BASIC || kind > FW_PARTICLES_SNOW) {
        fw__set_error("fw_emitter_create: preset desconocido (%d)", (int)kind);
        kind = FW_PARTICLES_BASIC;
    }
    Emitter *e = malloc(sizeof *e);
    if (!e) { fw__set_error("fw_emitter_create: sin memoria"); return FW_NONE; }
    preset(e, kind);
    FwEmitter h = fw__pool_add(&g_pool, e);
    if (!h) { destroy_em(e); fw__set_error("fw_emitter_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_emitter_free(FwEmitter h)
{
    FW_CHECK_INIT_VOID();
    Emitter *e = fw__pool_remove(&g_pool, h);
    if (e) destroy_em(e);
}

#define SETTER(name, args, body) \
    FW_API void FW_CALL fw_emitter_set_##name args { Emitter *e = get(h, "fw_emitter_set_" #name); if (e) { body; } }

SETTER(position,  (FwEmitter h, float x, float y),            e->x = x; e->y = y)
SETTER(area,      (FwEmitter h, float w, float hh),           e->area_w = w < 0 ? 0 : w; e->area_h = hh < 0 ? 0 : hh)
SETTER(rate,      (FwEmitter h, float per_second),            e->rate = per_second < 0 ? 0 : per_second)
SETTER(direction, (FwEmitter h, float angle, float spread),   e->angle = angle; e->spread = spread)
SETTER(speed,     (FwEmitter h, float mn, float mx),          e->speed_min = mn; e->speed_max = mx)
SETTER(life,      (FwEmitter h, float mn, float mx),          e->life_min = mn; e->life_max = mx)
SETTER(size,      (FwEmitter h, float s0, float s1),          e->size0 = s0; e->size1 = s1)
SETTER(colors,    (FwEmitter h, FwColor c0, FwColor c1),      e->c0 = c0; e->c1 = c1)
SETTER(gravity,   (FwEmitter h, float gx, float gy),          e->gx = gx; e->gy = gy)
SETTER(texture,   (FwEmitter h, FwTexture tex),               e->tex = tex)
SETTER(additive,  (FwEmitter h, FwBool additive),             e->additive = additive != 0)

FW_API void FW_CALL fw_emitter_burst(FwEmitter h, int32_t count)
{
    Emitter *e = get(h, "fw_emitter_burst");
    if (e) spawn(e, count);
}

FW_API void FW_CALL fw_emitter_clear(FwEmitter h)
{
    Emitter *e = get(h, "fw_emitter_clear");
    if (e) { e->count = 0; e->acc = 0; }
}

FW_API int32_t FW_CALL fw_emitter_count(FwEmitter h)
{
    Emitter *e = get(h, "fw_emitter_count");
    return e ? e->count : 0;
}

FW_API void FW_CALL fw_emitter_draw(FwEmitter h)
{
    Emitter *e = get(h, "fw_emitter_draw");
    if (!e || e->count == 0) return;
    int32_t old = fw__blend_mode();
    if (e->additive) fw_set_blend_mode(FW_BLEND_ADD);
    bool tex = e->tex && fw_texture_is_valid(e->tex);
    float tw = tex ? (float)fw_texture_width(e->tex) : 1, th = tex ? (float)fw_texture_height(e->tex) : 1;
    for (int32_t i = 0; i < e->count; i++) {
        const Particle *p = &e->p[i];
        float k = p->age / p->life;
        float s = e->size0 + (e->size1 - e->size0) * k;
        if (s <= 0.05f) continue;
        FwColor c = fw_color_lerp(e->c0, e->c1, k);
        if (tex) {
            float sc = s / (tw > th ? tw : th);
            fw_draw_texture_ex(e->tex, 0, 0, 0, 0, p->x - tw * sc * 0.5f, p->y - th * sc * 0.5f,
                               tw * sc, th * sc, 0, 0, 0, FW_FLIP_NONE, c);
        } else {
            fw_fill_rect(p->x - s * 0.5f, p->y - s * 0.5f, s, s, c);
        }
    }
    if (e->additive) fw_set_blend_mode(old);
}
