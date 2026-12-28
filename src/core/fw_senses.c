/* fw_senses.c - Ver, oir, recordar y sospechar (fw_senses.h).
 *
 * La vista es un cono con el alcance y el angulo, y la linea hasta el
 * objetivo se recorre en el mapa (fw_grid_can_see) para que las paredes
 * tapen. Los ruidos viven dos frames (el que se hizo y el siguiente), asi
 * un ruido hecho despues del update de alguien igual le llega.           */
#include "fw_internal.h"
#include "fw_handles.h"
#include "fw_grid_shape.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NOISES 64
#define DEG 0.017453293f

typedef struct Senses {
    float  range, angle, hearing, near_radius, memory, rise, fall;
    FwGrid grid;
    char   opaque[32];
    bool   sees, heard;
    float  awareness;
    float  last_x, last_y, last_age;     /* last_age < 0: nunca */
} Senses;

typedef struct Noise { float x, y, radius; uint64_t frame; } Noise;

static FwPool   g_senses;
static Noise    g_noises[MAX_NOISES];
static int32_t  g_nnoises;
static uint64_t g_frame;

static void sn_begin_frame(void)
{
    g_frame++;
    for (int32_t i = 0; i < g_nnoises;)          /* los de hace mas de un frame se van */
        if (g_noises[i].frame + 1 < g_frame) g_noises[i] = g_noises[--g_nnoises];
        else i++;
}

static bool sn_init(void) { fw__pool_init(&g_senses); g_nnoises = 0; g_frame = 0; return true; }
static void sn_shutdown(void) { fw__pool_clear(&g_senses, free); g_nnoises = 0; }
static void sn_debug_text(char *out, size_t size)
{
    snprintf(out, size, "sentidos: %u, ruidos %d", (unsigned)fw__pool_live_count(&g_senses), (int)g_nnoises);
}

const FwSubsystem fw__senses_subsystem = {
    .name = "senses",
    .init = sn_init,
    .shutdown = sn_shutdown,
    .begin_frame = sn_begin_frame,
    .debug_text = sn_debug_text,
};

static Senses *get(FwSenses h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Senses *s = fw__pool_get(&g_senses, h);
    if (!s) fw__set_error("%s: sentidos invalidos (%u)", fn, (unsigned)h);
    return s;
}

FW_API FwSenses FW_CALL fw_senses_create(float view_range, float view_angle_deg, float hearing)
{
    FW_CHECK_INIT(FW_NONE);
    Senses *s = calloc(1, sizeof *s);
    if (!s) { fw__set_error("fw_senses_create: sin memoria"); return FW_NONE; }
    s->range = view_range > 0 ? view_range : 0;
    s->angle = view_angle_deg < 0 ? 0 : view_angle_deg > 360 ? 360 : view_angle_deg;
    s->hearing = hearing > 0 ? hearing : 0;
    s->memory = 8;
    s->rise = 1.5f;
    s->fall = 0.25f;
    s->last_age = -1;
    FwSenses h = fw__pool_add(&g_senses, s);
    if (!h) { free(s); fw__set_error("fw_senses_create: demasiados"); }
    return h;
}

FW_API void FW_CALL fw_senses_free(FwSenses senses)
{
    if (!fw__ctx.initialized) return;
    free(fw__pool_remove(&g_senses, senses));
}

FW_API void FW_CALL fw_senses_set_walls(FwSenses senses, FwGrid grid, const char *opaque)
{
    Senses *s = get(senses, "fw_senses_set_walls");
    if (!s) return;
    if (grid && !fw__grid_peek(grid)) { fw__set_error("fw_senses_set_walls: mapa invalido (%u)", (unsigned)grid); return; }
    s->grid = grid;
    snprintf(s->opaque, sizeof s->opaque, "%s", opaque ? opaque : "");
}

FW_API void FW_CALL fw_senses_set_near(FwSenses senses, float radius)
{
    Senses *s = get(senses, "fw_senses_set_near");
    if (s) s->near_radius = radius > 0 ? radius : 0;
}

FW_API void FW_CALL fw_senses_set_memory(FwSenses senses, float seconds)
{
    Senses *s = get(senses, "fw_senses_set_memory");
    if (s) s->memory = seconds > 0 ? seconds : 0;
}

FW_API void FW_CALL fw_senses_set_alert_speed(FwSenses senses, float rise, float fall)
{
    Senses *s = get(senses, "fw_senses_set_alert_speed");
    if (!s) return;
    s->rise = rise > 0 ? rise : 0;
    s->fall = fall > 0 ? fall : 0;
}

FW_API void FW_CALL fw_senses_set_view(FwSenses senses, float view_range, float view_angle_deg)
{
    Senses *s = get(senses, "fw_senses_set_view");
    if (!s) return;
    s->range = view_range > 0 ? view_range : 0;
    s->angle = view_angle_deg < 0 ? 0 : view_angle_deg > 360 ? 360 : view_angle_deg;
}

/* Las paredes tapan: la linea entre las dos casillas no cruza ninguna opaca */
static bool clear_line(const Senses *s, float x1, float y1, float x2, float y2)
{
    if (!s->grid || !s->opaque[0] || !fw__grid_peek(s->grid)) return true;
    return fw_grid_can_see(s->grid, fw_grid_col_at(s->grid, x1, y1), fw_grid_row_at(s->grid, x1, y1),
                           fw_grid_col_at(s->grid, x2, y2), fw_grid_row_at(s->grid, x2, y2), s->opaque);
}

static float angle_diff(float a, float b)
{
    float d = fmodf(b - a + 540.0f, 360.0f) - 180.0f;
    return fabsf(d);
}

FW_API void FW_CALL fw_senses_update(FwSenses senses, float x, float y, float facing_deg,
                                     float target_x, float target_y, float dt)
{
    Senses *s = get(senses, "fw_senses_update");
    if (!s) return;
    if (dt < 0) dt = 0;
    float dx = target_x - x, dy = target_y - y;
    float dist = sqrtf(dx * dx + dy * dy);

    /* ver */
    bool in_cone = false;
    if (dist <= s->range) {
        float to = atan2f(dy, dx) / DEG;
        in_cone = dist < 0.001f || angle_diff(facing_deg, to) <= s->angle * 0.5f;
    }
    bool close = s->near_radius > 0 && dist <= s->near_radius;
    s->sees = (in_cone || close) && clear_line(s, x, y, target_x, target_y);

    /* oir: el ruido mas fuerte que llega */
    s->heard = false;
    float best = 0, hx = 0, hy = 0;
    if (s->hearing > 0)
        for (int32_t i = 0; i < g_nnoises; i++) {
            const Noise *n = &g_noises[i];
            float d = sqrtf((n->x - x) * (n->x - x) + (n->y - y) * (n->y - y));
            float reach = n->radius * s->hearing;
            if (d > reach) continue;
            float strength = 1.0f - d / reach;
            if (strength >= best) { best = strength; hx = n->x; hy = n->y; s->heard = true; }
        }

    /* sospechar: sube viendo (mas cerca, mas rapido), un ruido la empuja, baja sola */
    if (s->sees) {
        float closeness = s->range > 0 ? 1.0f - fminf(dist / s->range, 1.0f) : 1.0f;
        float speed = s->rise * (0.35f + 1.65f * closeness);
        if (close) speed = s->rise * 4;
        s->awareness += speed * dt;
    } else {
        s->awareness -= s->fall * dt;
    }
    if (s->heard) s->awareness = fmaxf(s->awareness, 0.5f * best + 0.25f);
    s->awareness = s->awareness < 0 ? 0 : s->awareness > 1 ? 1 : s->awareness;

    /* recordar */
    if (s->last_age >= 0) s->last_age += dt;
    if (s->sees) { s->last_x = target_x; s->last_y = target_y; s->last_age = 0; }
    else if (s->heard) { s->last_x = hx; s->last_y = hy; s->last_age = 0; }
}

FW_API FwBool FW_CALL fw_senses_sees(FwSenses senses) { Senses *s = get(senses, "fw_senses_sees"); return s && s->sees; }
FW_API FwBool FW_CALL fw_senses_heard(FwSenses senses) { Senses *s = get(senses, "fw_senses_heard"); return s && s->heard; }
FW_API float  FW_CALL fw_senses_awareness(FwSenses senses) { Senses *s = get(senses, "fw_senses_awareness"); return s ? s->awareness : 0.0f; }
FW_API FwBool FW_CALL fw_senses_alerted(FwSenses senses) { Senses *s = get(senses, "fw_senses_alerted"); return s && s->awareness >= 1.0f; }

FW_API FwBool FW_CALL fw_senses_remembers(FwSenses senses)
{
    Senses *s = get(senses, "fw_senses_remembers");
    return s && s->last_age >= 0 && s->last_age <= s->memory;
}

FW_API float FW_CALL fw_senses_last_x(FwSenses senses) { Senses *s = get(senses, "fw_senses_last_x"); return s ? s->last_x : 0.0f; }
FW_API float FW_CALL fw_senses_last_y(FwSenses senses) { Senses *s = get(senses, "fw_senses_last_y"); return s ? s->last_y : 0.0f; }
FW_API float FW_CALL fw_senses_last_age(FwSenses senses) { Senses *s = get(senses, "fw_senses_last_age"); return s ? s->last_age : -1.0f; }

FW_API void FW_CALL fw_senses_forget(FwSenses senses)
{
    Senses *s = get(senses, "fw_senses_forget");
    if (!s) return;
    s->last_age = -1;
    s->awareness = 0;
    s->sees = s->heard = false;
}

FW_API void FW_CALL fw_senses_noise(float x, float y, float radius)
{
    FW_CHECK_INIT_VOID();
    if (radius <= 0) return;
    if (g_nnoises == MAX_NOISES) {               /* lleno: reemplaza al mas viejo */
        int32_t old = 0;
        for (int32_t i = 1; i < g_nnoises; i++) if (g_noises[i].frame < g_noises[old].frame) old = i;
        g_noises[old] = g_noises[--g_nnoises];
    }
    g_noises[g_nnoises++] = (Noise){ x, y, radius, g_frame };
}

/* El cono en abanico; cada rayo se corta en la primera pared */
FW_API void FW_CALL fw_senses_draw(FwSenses senses, float x, float y, float facing_deg, FwColor color)
{
    Senses *s = get(senses, "fw_senses_draw");
    if (!s || s->range <= 0) return;
    int rays = 2 + (int)(s->angle / 6);
    float start = facing_deg - s->angle * 0.5f, step = s->angle / (rays - 1);
    float px = 0, py = 0;
    for (int i = 0; i < rays; i++) {
        float a = (start + step * i) * DEG, reach = s->range;
        for (float d = 4; d <= s->range; d += 4)
            if (!clear_line(s, x, y, x + cosf(a) * d, y + sinf(a) * d)) { reach = d; break; }
        float ex = x + cosf(a) * reach, ey = y + sinf(a) * reach;
        if (i > 0) fw_fill_triangle(x, y, px, py, ex, ey, color);
        px = ex;
        py = ey;
    }
    if (s->near_radius > 0) fw_draw_circle(x, y, s->near_radius, color | 0xFF);
}
