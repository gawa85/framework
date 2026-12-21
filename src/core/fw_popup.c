/* fw_popup.c - Textos flotantes: se mueven solos y se dibujan con fw_popup_draw.
 * Cada texto se "hornea" una vez (letra blanca con borde) en su propia
 * textura: despues se dibuja de un solo golpe, con color, transparencia y
 * tamano (los criticos crecen). Solo usa la API publica de texto y texturas. */
#include "fw_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MAX_POPUPS 256

typedef struct { float x, y, vx, vy, age, scale; FwColor color; char text[32]; FwTexture tex; } Popup;

static struct {
    Popup   p[MAX_POPUPS];
    int32_t n;
    FwFont  font;
    float   duration, rise, spread, gravity;
} P;

static void drop(Popup *q) { if (q->tex) { fw_texture_free(q->tex); q->tex = FW_NONE; } }

static bool pop_init(void) { memset(&P, 0, sizeof P); P.duration = 0.9f; P.rise = 70; P.spread = 30; P.gravity = 140; return true; }
static void pop_shutdown(void) { memset(&P, 0, sizeof P); }       /* las texturas las libera su modulo */
static void pop_begin_frame(void)
{
    float dt = fw_delta();
    int32_t k = 0;
    for (int32_t i = 0; i < P.n; i++) {
        Popup *q = &P.p[i];
        q->age += dt;
        if (q->age >= P.duration) { drop(q); continue; }
        q->vy += P.gravity * dt;
        q->x += q->vx * dt;
        q->y += q->vy * dt;
        P.p[k++] = *q;
    }
    P.n = k;
}
static void pop_debug_text(char *out, size_t size) { snprintf(out, size, "textos flotantes: %d", (int)P.n); }

const FwSubsystem fw__popup_subsystem = {
    .name = "popup",
    .init = pop_init,
    .shutdown = pop_shutdown,
    .begin_frame = pop_begin_frame,
    .debug_text = pop_debug_text,
};

/* Letra blanca con borde negro en una textura (el color va despues, con tint). */
static void bake(Popup *q)
{
    if (q->tex || fw_sort_is_active()) return;      /* ordenando: se dibuja sin hornear */
    int32_t w = fw_text_width(P.font, q->text) + 2, h = fw_text_height(P.font) + 2;
    q->tex = fw_texture_create(w, h);
    if (!q->tex) return;
    fw_texture_set_filter(q->tex, FW_FILTER_NEAREST);
    bool cam = fw__cam_active();
    fw__cam_set_active(false);
    fw_target_set(q->tex);
    fw_clear(0x00000000);
    for (int32_t oy = 0; oy <= 2; oy++)
        for (int32_t ox = 0; ox <= 2; ox++)
            if (ox != 1 || oy != 1) fw_draw_text(P.font, q->text, (float)ox, (float)oy, FW_BLACK);
    fw_draw_text(P.font, q->text, 1, 1, FW_WHITE);
    fw_target_set(FW_NONE);
    fw__cam_set_active(cam);
}

FW_API void FW_CALL fw_popup_add_ex(float x, float y, const char *text, FwColor color, float scale)
{
    FW_CHECK_INIT_VOID();
    if (!text || !*text) return;
    if (P.n == MAX_POPUPS) { drop(&P.p[0]); memmove(P.p, P.p + 1, (MAX_POPUPS - 1) * sizeof *P.p); }   /* se va el mas viejo */
    else P.n++;
    Popup *q = &P.p[P.n - 1];
    memset(q, 0, sizeof *q);
    q->x = x; q->y = y; q->color = color; q->scale = scale > 0 ? scale : 1;
    q->vx = fw_random_float(-P.spread, P.spread);
    q->vy = -P.rise * (q->scale > 1 ? 1.2f : 1);
    snprintf(q->text, sizeof q->text, "%s", text);
    bake(q);
}

FW_API void FW_CALL fw_popup_add(float x, float y, const char *text, FwColor color) { fw_popup_add_ex(x, y, text, color, 1); }
FW_API void FW_CALL fw_popup_clear(void) { FW_CHECK_INIT_VOID(); for (int32_t i = 0; i < P.n; i++) drop(&P.p[i]); P.n = 0; }
FW_API int32_t FW_CALL fw_popup_count(void) { FW_CHECK_INIT(0); return P.n; }
FW_API void FW_CALL fw_popup_set_font(FwFont font) { FW_CHECK_INIT_VOID(); P.font = font; }
FW_API void FW_CALL fw_popup_set_motion(float duration, float rise, float spread, float gravity)
{
    FW_CHECK_INIT_VOID();
    P.duration = duration > 0.05f ? duration : 0.05f;
    P.rise = rise; P.spread = spread < 0 ? -spread : spread; P.gravity = gravity;
}

FW_API void FW_CALL fw_popup_draw(void)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; i < P.n; i++) {
        Popup *q = &P.p[i];
        bake(q);
        float t = q->age / P.duration;
        float alpha = t < 0.6f ? 1 : 1 - (t - 0.6f) / 0.4f;
        float s = q->scale * (q->scale > 1 && t < 0.15f ? 1 + (0.15f - t) * 4 : 1);   /* golpe al aparecer */
        FwColor color = (q->color & 0xFFFFFF00u) | (uint32_t)((float)(q->color & 0xFF) * alpha);
        if (!q->tex) {                                  /* sin textura: texto comun */
            fw_draw_text(P.font, q->text, q->x - (float)fw_text_width(P.font, q->text) / 2, q->y, color);
            continue;
        }
        float w = (float)fw_texture_width(q->tex) * s, h = (float)fw_texture_height(q->tex) * s;
        fw_draw_texture_ex(q->tex, 0, 0, 0, 0, q->x - w / 2, q->y - h / 2, w, h, 0, 0, 0, FW_FLIP_NONE, color);
    }
}
