/* fw_text_wrap.c - Texto en varios renglones (corte por palabras).
 * Responsabilidad unica: decidir donde corta cada renglon. Mide y dibuja
 * con la API publica de texto, asi sirve igual para TTF y la letra 8x8. */
#include "fw_internal.h"
#include <string.h>

#define LINE_MAX_BYTES 1024

typedef void (*LineFn)(const char *s, size_t len, int32_t index, void *ud);

static float width_of(FwFont font, const char *s, const char *e)
{
    char buf[LINE_MAX_BYTES];
    size_t n = (size_t)(e - s);
    if (n >= sizeof buf) n = sizeof buf - 1;
    memcpy(buf, s, n);
    buf[n] = '\0';
    return (float)fw_text_width(font, buf);
}

static bool fits(FwFont font, const char *s, const char *e, float max_w)
{
    if (max_w <= 0) return (size_t)(e - s) < LINE_MAX_BYTES - 1;      /* sin ancho: solo el limite del renglon */
    if ((size_t)(e - s) >= LINE_MAX_BYTES - 1) return false;
    return width_of(font, s, e) <= max_w;
}

/* Recorre los renglones; devuelve cuantos hay. */
static int32_t wrap(FwFont font, const char *text, float max_w, LineFn fn, void *ud)
{
    const char *p = text ? text : "";
    int32_t n = 0;
    for (;;) {
        const char *end = p;
        bool any = false;
        for (;;) {
            const char *w = end;
            while (*w == ' ') w++;
            const char *we = w;
            while (*we && *we != ' ' && *we != '\n') we++;
            if (we == w) break;                                   /* fin de renglon */
            if (fits(font, p, we, max_w)) { end = we; any = true; continue; }
            if (!any) {                                           /* palabra sola muy larga: por letras */
                end = w;
                for (const char *c = w; c < we;) {
                    const char *nx = c + 1;
                    while (nx < we && ((uint8_t)*nx & 0xC0) == 0x80) nx++;   /* letra UTF-8 entera */
                    if (end > w && !fits(font, p, nx, max_w)) break;
                    end = c = nx;
                }
            }
            break;
        }
        if (fn) fn(p, (size_t)(end - p), n, ud);
        n++;
        p = end;
        while (*p == ' ') p++;
        if (*p == '\n') p++;
        else if (!*p) break;
    }
    return n;
}

FW_API int32_t FW_CALL fw_text_line_height(FwFont font)
{
    FW_CHECK_INIT(0);
    int32_t h = fw_text_height(font);
    return h + (h / 4 > 2 ? h / 4 : 2);
}

FW_API int32_t FW_CALL fw_text_wrap_height(FwFont font, const char *text, float max_width)
{
    FW_CHECK_INIT(0);
    return wrap(font, text, max_width, NULL, NULL) * fw_text_line_height(font);
}

typedef struct { FwFont font; float x, y, w, lh; int32_t align; FwColor color; } DrawCtx;

static void draw_line(const char *s, size_t len, int32_t index, void *ud)
{
    const DrawCtx *d = ud;
    char buf[LINE_MAX_BYTES];
    if (len >= sizeof buf) len = sizeof buf - 1;
    memcpy(buf, s, len);
    buf[len] = '\0';
    float x = d->x;
    if (d->align != FW_ALIGN_LEFT && d->w > 0) {
        float lw = (float)fw_text_width(d->font, buf);
        x += d->align == FW_ALIGN_CENTER ? (d->w - lw) * 0.5f : d->w - lw;
    }
    fw_draw_text(d->font, buf, x, d->y + (float)index * d->lh, d->color);
}

FW_API int32_t FW_CALL fw_draw_text_wrapped(FwFont font, const char *text, float x, float y,
                                            float max_width, int32_t align, FwColor color)
{
    FW_CHECK_INIT(0);
    align = fw__text_resolve_align(font, text, align);           /* inicio / fin segun el idioma */
    DrawCtx d = { font, x, y, max_width, (float)fw_text_line_height(font), align, color };
    return wrap(font, text, max_width, draw_line, &d) * (int32_t)d.lh;
}
