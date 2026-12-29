/* fw_water.c - Reflejos en el agua sobre una capa del tamano de la pantalla.
 *
 * begin: el destino pasa a la capa (vacia). Lo que se dibuja ahi usa la camara
 * normal. end: las casillas que NO son agua se borran (rectangulos sin mezcla,
 * transparentes), la capa se dibuja fila por fila corrida por una onda
 * anclada al mundo, y encima van las ondas y los brillos. */
#include "fw_internal.h"
#include "fw_grid_shape.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MAX_RIPPLES 48
#define CHARS_LEN   32

typedef struct { float x, y, t; } Ripple;

static struct {
    FwGrid  grid;
    char    chars[CHARS_LEN];
    FwColor color;
    float   amp, len, speed, shimmer, time;
    void   *layer;
    int32_t lw, lh;
    bool    capturing;
    Ripple  rip[MAX_RIPPLES];
    int32_t next_rip;
    uint32_t rng;
} WT;

#define B (fw__ctx.backend)

static uint32_t next_rand(void) { WT.rng ^= WT.rng << 13; WT.rng ^= WT.rng >> 17; WT.rng ^= WT.rng << 5; return WT.rng; }

static void defaults(void)
{
    WT.color = 0x3C5068B4u;
    WT.amp = 1; WT.len = 9; WT.speed = 3; WT.shimmer = 0.3f;
}

static bool water_init(void) { memset(&WT, 0, sizeof WT); defaults(); WT.rng = 0x1B873593u; return true; }
static void water_shutdown(void)
{
    if (B && WT.layer) B->render->texture_free(B->self, WT.layer);
    memset(&WT, 0, sizeof WT);
}
static void water_begin_frame(void)
{
    float dt = fw_delta();
    WT.time += dt;
    for (int32_t i = 0; i < MAX_RIPPLES; i++) if (WT.rip[i].t > 0) WT.rip[i].t -= dt;
}
static void water_debug_text(char *out, size_t size) { snprintf(out, size, "agua: %s", WT.grid ? "si" : "no"); }

const FwSubsystem fw__water_subsystem = {
    .name = "water",
    .init = water_init,
    .shutdown = water_shutdown,
    .begin_frame = water_begin_frame,
    .debug_text = water_debug_text,
};

/* ---- Casillas -------------------------------------------------------------- */
static bool cell_box(float *ox, float *oy, float *cw, float *ch)
{
    if (!WT.grid || !fw_grid_inside(WT.grid, 0, 0)) return false;
    float x0 = fw_grid_cell_x(WT.grid, 0, 0), y0 = fw_grid_cell_y(WT.grid, 0, 0);
    *cw = fw_grid_cols(WT.grid) > 1 ? fw_grid_cell_x(WT.grid, 1, 0) - x0 : 1;
    *ch = fw_grid_rows(WT.grid) > 1 ? fw_grid_cell_y(WT.grid, 0, 1) - y0 : 1;
    *ox = x0 - *cw / 2; *oy = y0 - *ch / 2;
    return *cw > 0 && *ch > 0;
}

static bool is_water(int32_t col, int32_t row)
{
    return fw_grid_inside(WT.grid, col, row) && fw_grid_is(WT.grid, col, row, WT.chars);
}

FW_API FwBool FW_CALL fw_water_setup(FwGrid grid, const char *chars)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!grid) { WT.grid = 0; return FW_TRUE; }
    if (!fw__grid_peek(grid)) { fw__set_error("fw_water_setup: mapa invalido (%u)", (unsigned)grid); return FW_FALSE; }
    if (!chars || !*chars || strlen(chars) >= CHARS_LEN) { fw__set_error("fw_water_setup: faltan los valores de agua"); return FW_FALSE; }
    if (fw_grid_shape(grid) != FW_GRID_SQUARE) { fw__set_error("fw_water_setup: solo mapas cuadrados"); return FW_FALSE; }
    WT.grid = grid;
    snprintf(WT.chars, sizeof WT.chars, "%s", chars);
    memset(WT.rip, 0, sizeof WT.rip);
    return FW_TRUE;
}

FW_API void FW_CALL fw_water_set_color(FwColor color) { FW_CHECK_INIT_VOID(); WT.color = color; }
FW_API void FW_CALL fw_water_set_waves(float amplitude, float wavelength, float speed)
{
    FW_CHECK_INIT_VOID();
    if (amplitude < 0 || wavelength <= 0) { fw__set_error("fw_water_set_waves: amplitud >= 0 y largo > 0"); return; }
    WT.amp = amplitude; WT.len = wavelength; WT.speed = speed;
}
FW_API void FW_CALL fw_water_set_shimmer(float amount) { FW_CHECK_INIT_VOID(); WT.shimmer = amount < 0 ? 0 : amount > 1 ? 1 : amount; }

FW_API FwBool FW_CALL fw_water_is_at(float x, float y)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!WT.grid) return FW_FALSE;
    return is_water(fw_grid_col_at(WT.grid, x, y), fw_grid_row_at(WT.grid, x, y)) ? FW_TRUE : FW_FALSE;
}

FW_API void FW_CALL fw_water_ripple(float x, float y)
{
    FW_CHECK_INIT_VOID();
    WT.rip[WT.next_rip] = (Ripple){ x, y, 0.9f };
    WT.next_rip = (WT.next_rip + 1) % MAX_RIPPLES;
}

/* ---- Capa -------------------------------------------------------------------- */
FW_API void FW_CALL fw_water_begin(void)
{
    FW_CHECK_INIT_VOID();
    if (WT.capturing) { fw__set_error("fw_water_begin: ya estaba abierto"); return; }
    int32_t w = fw_screen_width(), h = fw_screen_height();
    if (w <= 0 || h <= 0) return;
    if (fw_sort_is_active()) fw_sort_end();
    FW_BEFORE_DRAW();
    if (!WT.layer || WT.lw != w || WT.lh != h) {
        if (WT.layer) B->render->texture_free(B->self, WT.layer);
        WT.layer = B->render->texture_create(B->self, w, h);
        if (!WT.layer) { fw__set_error("fw_water_begin: no se pudo crear la capa"); return; }
        B->render->texture_filter(B->self, WT.layer, FW_FILTER_NEAREST);
        WT.lw = w; WT.lh = h;
    }
    B->render->set_target(B->self, WT.layer);
    B->render->clear(B->self, 0x00000000);
    WT.capturing = true;
}

FW_API void FW_CALL fw_water_reflect(FwTexture tex, float sx, float sy, float sw, float sh,
                                     float x, float y, float w, float h, int32_t flip, FwColor tint)
{
    FW_CHECK_INIT_VOID();
    if (!WT.capturing) { fw__set_error("fw_water_reflect: falta fw_water_begin"); return; }
    fw_draw_texture_ex(tex, sx, sy, sw, sh, x, y + h, w, h, 0, 0, 0, flip ^ FW_FLIP_V, tint);
}

bool fw__anim_region(FwAnimator h, bool feet, int32_t extra_flip, FwTexture *tex,
                     float *sx, float *sy, float *sw, float *sh, float *dx, float *dy, int32_t *flip);
void fw__anim_look(FwAnimator h, FwColor *tint, float *scale);
int32_t fw__anim_layers(FwAnimator h, FwAnimator *out, FwColor *tints, int32_t max);

/* El cuadro actual del animador, espejado hacia abajo desde (x, y): su origen
 * (los pies), aunque el cuadro venga recortado */
FW_API void FW_CALL fw_water_reflect_anim(FwAnimator anim, float x, float y)
{
    FW_CHECK_INIT_VOID();
    if (!WT.capturing) { fw__set_error("fw_water_reflect_anim: falta fw_water_begin"); return; }
    FwTexture tex;
    float sx, sy, sw, sh, dx, dy, scale;
    int32_t fl;
    FwColor tint;
    FwAnimator capas[17];
    FwColor tintes[17];
    int32_t n = fw__anim_layers(anim, capas, tintes, 17);   /* con sus capas pegadas */
    for (int32_t i = 0; i < n; i++) {
        if (!fw__anim_region(capas[i], false, FW_FLIP_NONE, &tex, &sx, &sy, &sw, &sh, &dx, &dy, &fl)) continue;
        fw__anim_look(capas[i], &tint, &scale);
        float alto = sh * scale;
        fw_draw_texture_ex(tex, sx, sy, sw, sh, x + dx, y - dy - alto, sw * scale, alto, 0, 0, 0,
                           fl ^ FW_FLIP_V, tintes[i]);
    }
}

/* Rectangulo del mundo a pantalla (sin rotacion de camara) */
static void world_rect(float x, float y, float w, float h, float out[4])
{
    float x2 = x + w, y2 = y + h;
    fw__cam_apply(&x, &y);
    fw__cam_apply(&x2, &y2);
    out[0] = floorf(x); out[1] = floorf(y); out[2] = ceilf(x2) - out[0]; out[3] = ceilf(y2) - out[1];
}

FW_API void FW_CALL fw_water_end(void)
{
    FW_CHECK_INIT_VOID();
    if (!WT.capturing) { fw__set_error("fw_water_end: falta fw_water_begin"); return; }
    WT.capturing = false;
    if (fw_sort_is_active()) fw_sort_end();
    FW_BEFORE_DRAW();
    const FwRenderApi *R = B->render;
    void *self = B->self;
    float ox, oy, cw, ch;
    bool grid = cell_box(&ox, &oy, &cw, &ch);
    float z = fw__cam_zoom();
    float wx0 = fw_screen_to_world_x(0, 0), wy0 = fw_screen_to_world_y(0, 0);
    float wx1 = fw_screen_to_world_x((float)WT.lw, (float)WT.lh), wy1 = fw_screen_to_world_y((float)WT.lw, (float)WT.lh);
    int32_t c0 = 0, c1 = -1, r0 = 0, r1 = -1;
    if (grid) {
        c0 = (int32_t)floorf((fminf(wx0, wx1) - ox) / cw) - 1; c1 = (int32_t)floorf((fmaxf(wx0, wx1) - ox) / cw) + 1;
        r0 = (int32_t)floorf((fminf(wy0, wy1) - oy) / ch) - 1; r1 = (int32_t)floorf((fmaxf(wy0, wy1) - oy) / ch) + 1;
    }

    /* 1) recortar: todo lo que no es agua queda transparente (corridas por fila) */
    R->set_blend(self, FW_BLEND_NONE);
    if (!grid) R->clear(self, 0x00000000);
    for (int32_t r = r0; r <= r1; r++)
        for (int32_t c = c0; c <= c1;) {
            if (is_water(c, r)) { c++; continue; }
            int32_t start = c;
            while (c <= c1 && !is_water(c, r)) c++;
            float box[4];
            world_rect(ox + (float)start * cw, oy + (float)r * ch, (float)(c - start) * cw, ch, box);
            R->fill_rect(self, box[0], box[1], box[2], box[3], 0x00000000);
        }
    R->set_target(self, fw__screen_target());

    /* 2) la capa, fila por fila, corrida por la onda (anclada al mundo) */
    if (grid) {
        R->texture_blend(self, WT.layer, FW_BLEND_ALPHA);
        float wy_top = fminf(wy0, wy1), per_row = (fmaxf(wy0, wy1) - wy_top) / (float)WT.lh;
        for (int32_t y = 0; y < WT.lh; y++) {
            float wy = wy_top + ((float)y + 0.5f) * per_row;
            float shift = roundf(WT.amp * z * sinf(wy / WT.len * 6.2831853f + WT.time * WT.speed));
            float src[4] = { 0, (float)y, (float)WT.lw, 1 };
            float dst[4] = { shift, (float)y, (float)WT.lw, 1 };
            R->texture_draw(self, WT.layer, src, dst, 0, 0, 0, FW_FLIP_NONE, WT.color);
        }
    }

    /* 3) ondas: elipses de pixeles que se abren y se apagan */
    R->set_blend(self, FW_BLEND_ALPHA);
    for (int32_t i = 0; i < MAX_RIPPLES; i++) {
        const Ripple *rp = &WT.rip[i];
        if (rp->t <= 0) continue;
        float k = 1 - rp->t / 0.9f, rad = 2 + 9 * k;
        FwColor c = 0xC8D8E800u | (uint32_t)(170 * (1 - k));
        for (int32_t a = 0; a < 20; a++) {
            float ang = (float)a / 20.0f * 6.2831853f;
            float px = rp->x + cosf(ang) * rad, py = rp->y + sinf(ang) * rad * 0.45f;
            if (!fw_water_is_at(px, py)) continue;
            fw__cam_apply(&px, &py);
            R->fill_rect(self, floorf(px), floorf(py), z < 1 ? 1 : floorf(z), z < 1 ? 1 : floorf(z), c);
        }
    }

    /* 4) brillos: pixeles claros que aparecen y desaparecen sobre el agua */
    if (grid && WT.shimmer > 0) {
        int32_t n = (int32_t)(WT.shimmer * 40.0f);
        for (int32_t i = 0; i < n; i++) {
            int32_t c = c0 + (int32_t)(next_rand() % (uint32_t)(c1 - c0 + 1));
            int32_t r = r0 + (int32_t)(next_rand() % (uint32_t)(r1 - r0 + 1));
            if (!is_water(c, r)) continue;
            float px = ox + ((float)c + (float)(next_rand() % 100) / 100.0f) * cw;
            float py = oy + ((float)r + (float)(next_rand() % 100) / 100.0f) * ch;
            fw__cam_apply(&px, &py);
            R->fill_rect(self, floorf(px), floorf(py), 2, 1, 0xDDE8F0A0u);
        }
    }
    R->set_blend(self, fw__blend_mode());
}
