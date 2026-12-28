/* fw_decal.c - Marcas persistentes en el piso, pintadas en una capa.
 *
 * La capa es una textura de destino (fw_texture_create) del tamano de la
 * zona: marcar es dibujar en ella con el backend (sin camara) y mostrarla es
 * un fw_draw_texture_ex con camara. Despues de marcar, el destino vuelve a la
 * pantalla (o al lienzo de FW_SCALE_PIXEL). */
#include "fw_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MAX_SIDE 8192

static struct {
    FwTexture layer;
    float     x, y, w, h;
    int32_t   count;
    uint32_t  rng;
} D;

#define B (fw__ctx.backend)

static bool decal_init(void) { memset(&D, 0, sizeof D); D.rng = 0x51ED270Bu; return true; }
static void decal_shutdown(void) { memset(&D, 0, sizeof D); }   /* la textura la libera fw_texture */
static void decal_debug_text(char *out, size_t size) { snprintf(out, size, "marcas: %d", (int)D.count); }

const FwSubsystem fw__decal_subsystem = {
    .name = "decal",
    .init = decal_init,
    .shutdown = decal_shutdown,
    .debug_text = decal_debug_text,
};

static uint32_t next_rand(void) { D.rng ^= D.rng << 13; D.rng ^= D.rng >> 17; D.rng ^= D.rng << 5; return D.rng; }
static float rand01(void) { return (float)(next_rand() >> 8) / 16777216.0f; }

static void *begin_paint(const char *fn)
{
    if (!D.layer) { fw__set_error("%s: falta fw_decal_setup", fn); return NULL; }
    void *native = fw__texture_native(D.layer);
    if (!native) { fw__set_error("%s: la capa ya no existe", fn); return NULL; }
    if (fw_sort_is_active()) fw_sort_end();       /* lo pendiente va a la pantalla, no a la capa */
    FW_BEFORE_DRAW();
    B->render->set_target(B->self, native);
    return native;
}

static void end_paint(void)
{
    B->render->set_target(B->self, fw__screen_target());
    B->render->set_blend(B->self, fw__blend_mode());
    D.count++;
}

FW_API FwBool FW_CALL fw_decal_setup(float x, float y, float width, float height)
{
    FW_CHECK_INIT(FW_FALSE);
    int32_t w = (int32_t)ceilf(width), h = (int32_t)ceilf(height);
    if (w <= 0 || h <= 0 || w > MAX_SIDE || h > MAX_SIDE) {
        fw__set_error("fw_decal_setup: tamano invalido (%d x %d, maximo %d)", (int)w, (int)h, MAX_SIDE);
        return FW_FALSE;
    }
    if (D.layer) fw_texture_free(D.layer);
    D.layer = fw_texture_create(w, h);
    if (!D.layer) return FW_FALSE;
    D.x = x; D.y = y; D.w = (float)w; D.h = (float)h;
    D.count = -1;                                   /* el borrado no cuenta */
    fw_decal_clear();
    return FW_TRUE;
}

FW_API void FW_CALL fw_decal_clear(void)
{
    FW_CHECK_INIT_VOID();
    if (!begin_paint("fw_decal_clear")) return;
    B->render->clear(B->self, 0x00000000);
    end_paint();
    D.count = 0;
}

/* Un manchon en el destino actual: pixeles mas densos en el centro, el borde
 * comido al azar y unas gotas alrededor (hasta 2.1 radios del centro) */
static void paint_splat(float cx, float cy, float radius, FwColor color)
{
    const FwRenderApi *R = B->render;
    R->set_blend(B->self, FW_BLEND_ALPHA);
    int32_t r = (int32_t)ceilf(radius);
    uint32_t rgb = color & 0xFFFFFF00u, alpha = color & 0xFF;
    for (int32_t dy = -r; dy <= r; dy++)
        for (int32_t dx = -r; dx <= r; dx++) {
            float d = sqrtf((float)(dx * dx + dy * dy)) / radius;
            if (d > 1) continue;
            if (rand01() > 1.15f - d * d) continue;                    /* borde irregular */
            float shade = 0.75f + 0.25f * rand01();                     /* no todo del mismo tono */
            R->fill_rect(B->self, cx + (float)dx, cy + (float)dy, 1, 1, rgb | (uint32_t)((float)alpha * shade));
        }
    int32_t drops = 2 + (int32_t)(next_rand() % 5);
    for (int32_t i = 0; i < drops; i++) {
        float a = rand01() * 6.2831853f, dist = radius * (1.1f + rand01());
        float size = rand01() < 0.4f ? 2.0f : 1.0f;
        R->fill_rect(B->self, floorf(cx + cosf(a) * dist), floorf(cy + sinf(a) * dist), size, size, color);
    }
}

FW_API void FW_CALL fw_decal_splat(float x, float y, float radius, FwColor color)
{
    FW_CHECK_INIT_VOID();
    if (radius <= 0) { fw__set_error("fw_decal_splat: el radio tiene que ser positivo"); return; }
    if (radius > 64) radius = 64;
    if (!begin_paint("fw_decal_splat")) return;
    paint_splat(floorf(x - D.x), floorf(y - D.y), radius, color);
    end_paint();
}

/* Una mancha suelta en su propia textura (centrada), para ponerla donde la capa
 * del piso no llega: una pared, una columna, un objeto (con fw_sort, a su altura) */
FW_API FwTexture FW_CALL fw_decal_make(float radius, FwColor color)
{
    FW_CHECK_INIT(FW_NONE);
    if (radius <= 0 || radius > 64) { fw__set_error("fw_decal_make: radio entre 0 y 64"); return FW_NONE; }
    int32_t side = 2 * (int32_t)ceilf(radius * 2.2f) + 3;
    FwTexture tex = fw_texture_create(side, side);
    void *native = fw__texture_native(tex);
    if (!native) return FW_NONE;
    if (fw_sort_is_active()) fw_sort_end();
    FW_BEFORE_DRAW();
    B->render->set_target(B->self, native);
    B->render->clear(B->self, 0x00000000);
    paint_splat((float)(side / 2), (float)(side / 2), radius, color);
    B->render->set_target(B->self, fw__screen_target());
    B->render->set_blend(B->self, fw__blend_mode());
    return tex;
}

FW_API void FW_CALL fw_decal_stamp(FwTexture tex, float src_x, float src_y, float src_w, float src_h,
                                   float x, float y, float angle_deg, FwColor tint)
{
    FW_CHECK_INIT_VOID();
    void *native = fw__texture_native(tex);
    if (!native) { fw__set_error("fw_decal_stamp: textura invalida (%u)", (unsigned)tex); return; }
    if (src_w <= 0 || src_h <= 0) {
        src_x = src_y = 0;
        src_w = (float)fw_texture_width(tex);
        src_h = (float)fw_texture_height(tex);
    }
    if (!begin_paint("fw_decal_stamp")) return;
    float src[4] = { src_x, src_y, src_w, src_h };
    float dst[4] = { floorf(x - D.x - src_w / 2), floorf(y - D.y - src_h / 2), src_w, src_h };
    B->render->texture_blend(B->self, native, FW_BLEND_ALPHA);
    B->render->texture_draw(B->self, native, src, dst, src_w / 2, src_h / 2, angle_deg, FW_FLIP_NONE, tint);
    end_paint();
}

FW_API void FW_CALL fw_decal_draw(void)
{
    FW_CHECK_INIT_VOID();
    if (!D.layer) { fw__set_error("fw_decal_draw: falta fw_decal_setup"); return; }
    if (fw_sort_is_active()) fw_sort_depth(-1e30f);                   /* como el piso */
    fw_draw_texture_ex(D.layer, 0, 0, D.w, D.h, D.x, D.y, D.w, D.h, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

FW_API int32_t FW_CALL fw_decal_count(void) { FW_CHECK_INIT(0); return D.count; }
