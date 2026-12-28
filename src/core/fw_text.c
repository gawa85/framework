/* fw_text.c - Subsistema de texto: fuentes TTF y fuente de debug.
 * El texto se dibuja en coordenadas de pantalla (la camara no lo afecta):
 * esta pensado para menus, puntajes y HUD.
 * Atajo: font = FW_NONE usa la fuente incorporada 8x8 (sin archivos).   */
#include "fw_internal.h"
#include "fw_handles.h"

#define DEBUG_GLYPH 8

static FwPool g_fonts;

#define B (fw__ctx.backend)
#define FONTS (fw__ctx.backend->font)

static void free_font(void *f) { FONTS->free(B->self, f); }

static bool text_init(void)     { fw__pool_init(&g_fonts); return true; }
static void text_shutdown(void) { if (FONTS) fw__pool_clear(&g_fonts, free_font); else fw__pool_clear(&g_fonts, NULL); }

const FwSubsystem fw__text_subsystem = {
    .name = "text",
    .init = text_init,
    .shutdown = text_shutdown,
};

/* Cantidad de caracteres de un string UTF-8 (no de bytes). */
static int32_t utf8_len(const char *s)
{
    int32_t n = 0;
    for (; *s; s++) if (((unsigned char)*s & 0xC0) != 0x80) n++;
    return n;
}

FW_API FwFont FW_CALL fw_font_load(const char *path, float size_px)
{
    FW_CHECK_INIT(FW_NONE);
    if (!FONTS) { fw__set_error("fw_font_load: este backend no soporta fuentes"); return FW_NONE; }
    if (!path) { fw__set_error("fw_font_load: ruta vacia"); return FW_NONE; }
    if (size_px <= 0) { fw__set_error("fw_font_load: tamano invalido"); return FW_NONE; }
    void *f;
    if (fw__file_in_pack(path) && FONTS->load_memory) {
        size_t size = 0;
        void *bytes = fw__file_load(path, &size);
        f = bytes ? FONTS->load_memory(B->self, bytes, size, size_px) : NULL;   /* se queda con bytes */
    } else {
        f = FONTS->load(B->self, path, size_px);
    }
    if (!f) return FW_NONE;
    FwFont h = fw__pool_add(&g_fonts, f);
    if (!h) { free_font(f); fw__set_error("fw_font_load: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_font_free(FwFont font)
{
    FW_CHECK_INIT_VOID();
    void *f = fw__pool_remove(&g_fonts, font);
    if (f) free_font(f);
}

/* Devuelve la fuente nativa; NULL = usar la de debug. *ok = 0 si el handle es invalido. */
static void *resolve(FwFont font, const char *fn, int *ok)
{
    *ok = 1;
    if (font == FW_NONE) return NULL;
    void *f = fw__pool_get(&g_fonts, font);
    if (!f) { fw__set_error("%s: fuente invalida (%u)", fn, (unsigned)font); *ok = 0; }
    return f;
}

FW_API int32_t FW_CALL fw_text_width(FwFont font, const char *text)
{
    FW_CHECK_INIT(0);
    int ok;
    void *f = resolve(font, __func__, &ok);
    if (!ok || !text) return 0;
    if (!f) return utf8_len(text) * DEBUG_GLYPH;
    int32_t w, h;
    FONTS->measure(B->self, f, text, &w, &h);
    return w;
}

FW_API int32_t FW_CALL fw_text_height(FwFont font)
{
    FW_CHECK_INIT(0);
    int ok;
    void *f = resolve(font, __func__, &ok);
    if (!ok) return 0;
    return f ? FONTS->line_height(B->self, f) : DEBUG_GLYPH;
}

FW_API void FW_CALL fw_draw_text(FwFont font, const char *text, float x, float y, FwColor color)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    int ok;
    void *f = resolve(font, __func__, &ok);
    if (!ok || !text) return;
    fw__cam_apply(&x, &y);          /* la posicion sigue a la camara (el tamano no se escala) */
    if (f) FONTS->draw(B->self, f, text, x, y, color);
    else   B->render->debug_text(B->self, text, x, y, color);
}

FW_API void FW_CALL fw_draw_text_aligned(FwFont font, const char *text, float x, float y,
                                         int32_t align, FwColor color)
{
    FW_CHECK_INIT_VOID();
    if (!text) return;
    if (align == FW_ALIGN_CENTER)     x -= (float)fw_text_width(font, text) * 0.5f;
    else if (align == FW_ALIGN_RIGHT) x -= (float)fw_text_width(font, text);
    fw_draw_text(font, text, x, y, color);
}
