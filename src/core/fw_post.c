/* fw_post.c - Retoque final: vineta tramada, grano, tinte y destellos.
 *
 * Todo se dibuja en coordenadas de pantalla (logicas) con el contrato
 * FwRenderApi, como fw_light: la vineta es una textura del tamano de la
 * pantalla que se rehace solo cuando cambia algo; el grano, una textura chica
 * de ruido que se repite corrida a un lugar distinto cada frame.
 *
 * El tramado (Bayer 4x4) reparte cada escalon de oscuridad en un patron de
 * puntos: con pocos escalones parece una paleta de pocos colores, el sello
 * del pixel art. */
#include "fw_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GRAIN 64

static const uint8_t BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

static struct {
    float   vignette, inner, grain;
    FwColor vcolor, tint, flash;
    int32_t steps;
    float   flash_t, flash_total;
    bool    drawn;                  /* ya se aplico este frame */
    void   *vtex, *gtex;
    int32_t vw, vh;
    float   built_strength, built_inner;
    FwColor built_color;
    int32_t built_steps;
    uint32_t rng;
} P;

#define B (fw__ctx.backend)

static void free_tex(void **t) { if (*t) { B->render->texture_free(B->self, *t); *t = NULL; } }

static void defaults(void)
{
    P.vignette = 0; P.inner = 0.35f; P.grain = 0;
    P.vcolor = 0x000000FF; P.tint = 0xFFFFFFFF; P.flash = 0;
    P.steps = 4; P.flash_t = P.flash_total = 0;
}

static bool post_init(void) { memset(&P, 0, sizeof P); defaults(); P.rng = 0x9E3779B9u; return true; }
static void post_shutdown(void) { if (B) { free_tex(&P.vtex); free_tex(&P.gtex); } memset(&P, 0, sizeof P); }
static void post_begin_frame(void)
{
    P.drawn = false;
    if (P.flash_t > 0) { P.flash_t -= fw_delta(); if (P.flash_t < 0) P.flash_t = 0; }
}
static void post_end_frame(void) { if (!P.drawn) fw_post_draw(); }
static void post_debug_text(char *out, size_t size)
{
    snprintf(out, size, "post: vineta %.2f grano %.2f", (double)P.vignette, (double)P.grain);
}

const FwSubsystem fw__post_subsystem = {
    .name = "post",
    .init = post_init,
    .shutdown = post_shutdown,
    .begin_frame = post_begin_frame,
    .end_frame = post_end_frame,
    .debug_text = post_debug_text,
};

static uint32_t next_rand(void) { P.rng ^= P.rng << 13; P.rng ^= P.rng >> 17; P.rng ^= P.rng << 5; return P.rng; }

/* ---- API ------------------------------------------------------------------------ */
static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

FW_API void FW_CALL fw_post_set_vignette(float strength, FwColor color)
{
    FW_CHECK_INIT_VOID();
    P.vignette = clamp01(strength);
    P.vcolor = color | 0xFF;
}
FW_API void FW_CALL fw_post_set_vignette_size(float inner) { FW_CHECK_INIT_VOID(); P.inner = clamp01(inner); }
FW_API void FW_CALL fw_post_set_dither(int32_t steps)
{
    FW_CHECK_INIT_VOID();
    if (steps < 0 || steps > 64) { fw__set_error("fw_post_set_dither: escalones entre 0 y 64 (%d)", (int)steps); return; }
    P.steps = steps;
}
FW_API void FW_CALL fw_post_set_grain(float amount) { FW_CHECK_INIT_VOID(); P.grain = clamp01(amount); }
FW_API void FW_CALL fw_post_set_tint(FwColor color) { FW_CHECK_INIT_VOID(); P.tint = color | 0xFF; }
FW_API void FW_CALL fw_post_flash(FwColor color, float seconds)
{
    FW_CHECK_INIT_VOID();
    if (seconds <= 0) { fw__set_error("fw_post_flash: la duracion tiene que ser positiva"); return; }
    uint32_t alpha = (uint32_t)((float)(color & 0xFF) * fw__access_flashes() + 0.5f);   /* accesibilidad */
    P.flash = (color & 0xFFFFFF00u) | alpha;
    P.flash_t = P.flash_total = seconds;
}
FW_API FwBool FW_CALL fw_post_is_flashing(void) { FW_CHECK_INIT(FW_FALSE); return P.flash_t > 0 ? FW_TRUE : FW_FALSE; }
FW_API void FW_CALL fw_post_reset(void) { FW_CHECK_INIT_VOID(); defaults(); }

/* ---- Texturas ----------------------------------------------------------------- */
static bool build_vignette(int32_t w, int32_t h)
{
    if (P.vtex && P.vw == w && P.vh == h && P.built_strength == P.vignette && P.built_inner == P.inner &&
        P.built_color == P.vcolor && P.built_steps == P.steps)
        return true;
    free_tex(&P.vtex);
    uint32_t *px = malloc((size_t)w * (size_t)h * sizeof *px);
    if (!px) return false;
    uint32_t rgb = P.vcolor & 0xFFFFFF00u;
    float cx = (float)w / 2, cy = (float)h / 2;
    for (int32_t y = 0; y < h; y++)
        for (int32_t x = 0; x < w; x++) {
            float dx = ((float)x + 0.5f - cx) / cx, dy = ((float)y + 0.5f - cy) / cy;
            float d = sqrtf(dx * dx + dy * dy) / 1.41421356f;          /* 0 centro .. 1 esquina */
            float t = clamp01((d - P.inner) / (1 - P.inner + 1e-4f));
            float a = t * t * (3 - 2 * t) * P.vignette;
            if (P.steps > 0) {                                          /* escalones con tramado */
                float level = a * (float)P.steps;
                float threshold = ((float)BAYER[y & 3][x & 3] + 0.5f) / 16.0f;
                a = (floorf(level) + (level - floorf(level) > threshold ? 1.0f : 0.0f)) / (float)P.steps;
            }
            px[(size_t)y * (size_t)w + (size_t)x] = rgb | (uint32_t)(clamp01(a) * 255.0f + 0.5f);
        }
    P.vtex = B->render->texture_from_pixels(B->self, w, h, px);
    free(px);
    if (!P.vtex) return false;
    B->render->texture_filter(B->self, P.vtex, FW_FILTER_NEAREST);
    P.vw = w; P.vh = h;
    P.built_strength = P.vignette; P.built_inner = P.inner; P.built_color = P.vcolor; P.built_steps = P.steps;
    return true;
}

static bool build_grain(void)
{
    if (P.gtex) return true;
    uint32_t *px = malloc((size_t)GRAIN * GRAIN * sizeof *px);
    if (!px) return false;
    uint32_t seed = 0x2545F491u;
    for (int32_t i = 0; i < GRAIN * GRAIN; i++) {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        uint32_t v = (seed >> 8) & 0xFF;                   /* claro u oscuro, con su fuerza */
        uint32_t c = v < 128 ? 0x00000000u : 0xFFFFFF00u;
        uint32_t a = v < 128 ? (127 - v) * 2 : (v - 128) * 2;
        px[i] = c | a;
    }
    P.gtex = B->render->texture_from_pixels(B->self, GRAIN, GRAIN, px);
    free(px);
    if (!P.gtex) return false;
    B->render->texture_filter(B->self, P.gtex, FW_FILTER_NEAREST);
    return true;
}

/* ---- Dibujo ------------------------------------------------------------------- */
FW_API void FW_CALL fw_post_draw(void)
{
    FW_CHECK_INIT_VOID();
    if (fw_sort_is_active()) fw_sort_end();
    FW_BEFORE_DRAW();
    P.drawn = true;
    const FwRenderApi *R = B->render;
    void *self = B->self;
    int32_t w = fw_screen_width(), h = fw_screen_height();
    if (w <= 0 || h <= 0) return;
    float all[4] = { 0, 0, (float)w, (float)h };

    if (P.tint != 0xFFFFFFFF) {
        R->set_blend(self, FW_BLEND_MUL);
        R->fill_rect(self, 0, 0, (float)w, (float)h, P.tint);
    }
    if (P.vignette > 0 && build_vignette(w, h)) {
        R->texture_blend(self, P.vtex, FW_BLEND_ALPHA);
        R->texture_draw(self, P.vtex, all, all, 0, 0, 0, FW_FLIP_NONE, 0xFFFFFFFF);
    }
    if (P.grain > 0 && build_grain()) {
        float ox = -(float)(next_rand() % GRAIN), oy = -(float)(next_rand() % GRAIN);
        uint32_t alpha = (uint32_t)(P.grain * 255.0f + 0.5f);
        float src[4] = { 0, 0, GRAIN, GRAIN };
        R->texture_blend(self, P.gtex, FW_BLEND_ALPHA);
        for (float y = oy; y < (float)h; y += GRAIN)
            for (float x = ox; x < (float)w; x += GRAIN) {
                float dst[4] = { x, y, GRAIN, GRAIN };
                R->texture_draw(self, P.gtex, src, dst, 0, 0, 0, FW_FLIP_NONE, 0xFFFFFF00u | alpha);
            }
    }
    if (P.flash_t > 0 && P.flash_total > 0) {
        float k = P.flash_t / P.flash_total;
        uint32_t a = (uint32_t)((float)(P.flash & 0xFF) * k + 0.5f);
        R->set_blend(self, FW_BLEND_ALPHA);
        R->fill_rect(self, 0, 0, (float)w, (float)h, (P.flash & 0xFFFFFF00u) | a);
    }
    R->set_blend(self, fw__blend_mode());
}
