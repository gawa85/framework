/* fw_text.c - Subsistema de texto: fuentes TTF y fuente de debug.
 * El texto se dibuja en coordenadas de pantalla (la camara no lo afecta):
 * esta pensado para menus, puntajes y HUD.
 * Atajo: font = FW_NONE usa la fuente incorporada 8x8 (sin archivos).   */
#include "fw_internal.h"
#include "fw_handles.h"
#include <stdlib.h>
#include <string.h>

#define DEBUG_GLYPH 8

/* Lo que el nucleo sabe de cada fuente (el backend tiene la suya en native) */
typedef struct FontEntry {
    void   *native;
    float   size;                       /* el que pidio el juego (sin la escala de fw_access) */
    int32_t direction;                  /* FW_TEXT_AUTO / LTR / RTL */
} FontEntry;

/* fuente -> respaldo (para soltarlos al liberar cualquiera de las dos) */
#define MAX_LINKS 64
typedef struct { FwFont font, fallback; } FallbackLink;

static FwPool       g_fonts;
static float        g_scale = 1;        /* tamano de letra (fw_access_set_text_scale) */
static FallbackLink g_links[MAX_LINKS];
static int32_t      g_link_count;

#define B (fw__ctx.backend)
#define FONTS (fw__ctx.backend->font)
#define MAX_RUNS 64

static void free_font(void *p)
{
    FontEntry *e = p;
    if (FONTS) FONTS->free(B->self, e->native);
    free(e);
}

static bool text_init(void)     { fw__pool_init(&g_fonts); g_link_count = 0; g_scale = 1; return true; }

static void resize(void *item, void *ud)
{
    (void)ud;
    FontEntry *e = item;
    FONTS->set_size(B->self, e->native, e->size * g_scale);
}

void fw__text_set_scale(float scale)
{
    if (scale == g_scale) return;
    g_scale = scale;
    if (FONTS && FONTS->set_size) fw__pool_each(&g_fonts, resize, NULL);
}
static void text_shutdown(void) { fw__pool_clear(&g_fonts, free_font); g_link_count = 0; }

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
        f = bytes ? FONTS->load_memory(B->self, bytes, size, size_px * g_scale) : NULL;   /* se queda con bytes */
    } else {
        f = FONTS->load(B->self, path, size_px * g_scale);
    }
    if (!f) return FW_NONE;
    FontEntry *e = calloc(1, sizeof *e);
    FwFont h = e ? fw__pool_add(&g_fonts, e) : 0;
    if (e) { e->native = f; e->size = size_px; }
    if (!h) {
        if (e) free_font(e);
        else FONTS->free(B->self, f);
        fw__set_error("fw_font_load: sin memoria");
    }
    return h;
}

FW_API void FW_CALL fw_font_free(FwFont font)
{
    FW_CHECK_INIT_VOID();
    FontEntry *e = fw__pool_get(&g_fonts, font);
    if (!e) return;
    /* soltar los respaldos donde aparece (como fuente o como respaldo) */
    for (int32_t i = g_link_count - 1; i >= 0; i--) {
        if (g_links[i].font != font && g_links[i].fallback != font) continue;
        FontEntry *a = fw__pool_get(&g_fonts, g_links[i].font);
        FontEntry *b = fw__pool_get(&g_fonts, g_links[i].fallback);
        if (a && b && FONTS->remove_fallback) FONTS->remove_fallback(B->self, a->native, b->native);
        g_links[i] = g_links[--g_link_count];
    }
    fw__pool_remove(&g_fonts, font);
    free_font(e);
}

/* Desde from, siguiendo respaldos, se llega a to? */
static bool reaches(FwFont from, FwFont to)
{
    if (from == to) return true;
    for (int32_t i = 0; i < g_link_count; i++)
        if (g_links[i].font == from && reaches(g_links[i].fallback, to)) return true;
    return false;
}

FW_API FwBool FW_CALL fw_font_add_fallback(FwFont font, FwFont fallback)
{
    FW_CHECK_INIT(FW_FALSE);
    FontEntry *a = fw__pool_get(&g_fonts, font);
    FontEntry *b = fw__pool_get(&g_fonts, fallback);
    if (!a || !b) { fw__set_error("fw_font_add_fallback: fuente invalida"); return FW_FALSE; }
    if (font == fallback) { fw__set_error("fw_font_add_fallback: una fuente no es su propio respaldo"); return FW_FALSE; }
    if (!FONTS->add_fallback) { fw__set_error("fw_font_add_fallback: el backend no tiene respaldos"); return FW_FALSE; }
    if (g_link_count >= MAX_LINKS) { fw__set_error("fw_font_add_fallback: demasiados respaldos"); return FW_FALSE; }
    for (int32_t i = 0; i < g_link_count; i++)
        if (g_links[i].font == font && g_links[i].fallback == fallback) return FW_TRUE;   /* ya estaba */
    if (reaches(fallback, font)) { fw__set_error("fw_font_add_fallback: harian un circulo"); return FW_FALSE; }
    if (!FONTS->add_fallback(B->self, a->native, b->native)) return FW_FALSE;
    g_links[g_link_count].font = font;
    g_links[g_link_count].fallback = fallback;
    g_link_count++;
    return FW_TRUE;
}

FW_API void FW_CALL fw_font_remove_fallback(FwFont font, FwFont fallback)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; i < g_link_count; i++) {
        if (g_links[i].font != font || g_links[i].fallback != fallback) continue;
        FontEntry *a = fw__pool_get(&g_fonts, font);
        FontEntry *b = fw__pool_get(&g_fonts, fallback);
        if (a && b && FONTS->remove_fallback) FONTS->remove_fallback(B->self, a->native, b->native);
        g_links[i] = g_links[--g_link_count];
        return;
    }
}

FW_API void FW_CALL fw_font_set_direction(FwFont font, int32_t direction)
{
    FW_CHECK_INIT_VOID();
    FontEntry *e = fw__pool_get(&g_fonts, font);
    if (!e) { fw__set_error("fw_font_set_direction: fuente invalida (%u)", (unsigned)font); return; }
    if (direction < FW_TEXT_AUTO || direction > FW_TEXT_RTL) direction = FW_TEXT_AUTO;
    e->direction = direction;
}

FW_API int32_t FW_CALL fw_font_direction(FwFont font)
{
    FW_CHECK_INIT(FW_TEXT_AUTO);
    FontEntry *e = fw__pool_get(&g_fonts, font);
    return e ? e->direction : FW_TEXT_AUTO;
}

/* Devuelve la fuente; NULL = usar la de debug. *ok = 0 si el handle es invalido. */
static FontEntry *resolve(FwFont font, const char *fn, int *ok)
{
    *ok = 1;
    if (font == FW_NONE) return NULL;
    FontEntry *f = fw__pool_get(&g_fonts, font);
    if (!f) { fw__set_error("%s: fuente invalida (%u)", fn, (unsigned)font); *ok = 0; }
    return f;
}

/* Hace falta partir en tramos? (solo con letras RTL o direccion forzada a RTL) */
static bool needs_bidi(const FontEntry *f, const char *text)
{
    if (!FONTS->draw_run || !FONTS->measure_run) return false;
    return f->direction == FW_TEXT_RTL || fw__bidi_has_rtl(text);
}

/* Recorre los tramos en orden visual: mide cada uno y, si draw, lo dibuja.
 * Devuelve el ancho total. */
static int32_t each_run(FontEntry *f, const char *text, bool draw, float x, float y, FwColor color)
{
    FwBidiRun runs[MAX_RUNS];
    int32_t n = fw__bidi_runs(text, f->direction, runs, MAX_RUNS), total = 0;
    char piece[1024];
    for (int32_t i = 0; i < n; i++) {
        int32_t len = runs[i].len < (int32_t)sizeof piece - 1 ? runs[i].len : (int32_t)sizeof piece - 1;
        memcpy(piece, text + runs[i].start, (size_t)len);
        piece[len] = '\0';
        FwBool rtl = (runs[i].level & 1) ? FW_TRUE : FW_FALSE;
        int32_t w = 0, h = 0;
        FONTS->measure_run(B->self, f->native, piece, rtl, runs[i].script, &w, &h);
        if (draw) FONTS->draw_run(B->self, f->native, piece, x + (float)total, y, color, rtl, runs[i].script);
        total += w;
    }
    return total;
}

int32_t fw__text_resolve_align(FwFont font, const char *text, int32_t align)
{
    if (align != FW_ALIGN_START && align != FW_ALIGN_END) return align;
    int32_t dir = FW_TEXT_AUTO;
    if (font != FW_NONE) {
        FontEntry *f = fw__pool_get(&g_fonts, font);
        if (f) dir = f->direction;
    }
    if (dir == FW_TEXT_AUTO) dir = fw_text_direction(text);
    bool rtl = dir == FW_TEXT_RTL;
    if (align == FW_ALIGN_START) return rtl ? FW_ALIGN_RIGHT : FW_ALIGN_LEFT;
    return rtl ? FW_ALIGN_LEFT : FW_ALIGN_RIGHT;
}

FW_API int32_t FW_CALL fw_text_width(FwFont font, const char *text)
{
    FW_CHECK_INIT(0);
    int ok;
    FontEntry *f = resolve(font, __func__, &ok);
    if (!ok || !text) return 0;
    if (!f) return utf8_len(text) * DEBUG_GLYPH;
    if (needs_bidi(f, text)) return each_run(f, text, false, 0, 0, 0);
    int32_t w, h;
    FONTS->measure(B->self, f->native, text, &w, &h);
    return w;
}

FW_API int32_t FW_CALL fw_text_height(FwFont font)
{
    FW_CHECK_INIT(0);
    int ok;
    FontEntry *f = resolve(font, __func__, &ok);
    if (!ok) return 0;
    return f ? FONTS->line_height(B->self, f->native) : DEBUG_GLYPH;
}

FW_API void FW_CALL fw_draw_text(FwFont font, const char *text, float x, float y, FwColor color)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    int ok;
    FontEntry *f = resolve(font, __func__, &ok);
    if (!ok || !text) return;
    fw__cam_apply(&x, &y);          /* la posicion sigue a la camara (el tamano no se escala) */
    if (!f) B->render->debug_text(B->self, text, x, y, color);
    else if (needs_bidi(f, text)) each_run(f, text, true, x, y, color);
    else FONTS->draw(B->self, f->native, text, x, y, color);
}

FW_API void FW_CALL fw_draw_text_aligned(FwFont font, const char *text, float x, float y,
                                         int32_t align, FwColor color)
{
    FW_CHECK_INIT_VOID();
    if (!text) return;
    align = fw__text_resolve_align(font, text, align);
    if (align == FW_ALIGN_CENTER)     x -= (float)fw_text_width(font, text) * 0.5f;
    else if (align == FW_ALIGN_RIGHT) x -= (float)fw_text_width(font, text);
    fw_draw_text(font, text, x, y, color);
}
