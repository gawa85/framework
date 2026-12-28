/* fw_sort.c - Orden de dibujo por profundidad.
 *
 * SOLID (decorador + sustitucion de Liskov): mientras esta activo, el backend
 * de dibujo se reemplaza por un GRABADOR que cumple el mismo contrato
 * (FwRenderApi / FwFontApi) pero en vez de dibujar anota cada llamada con la
 * profundidad actual. Al cerrar, reproduce todo ordenado sobre el backend
 * real. Ni las funciones de dibujo ni los backends saben que esto existe.
 * Las llamadas llegan ya transformadas por la camara: grabar es seguro
 * aunque la camara cambie en el medio.
 */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { C_LINES, C_POINTS, C_RECT, C_TRIS, C_TEX, C_DTEXT, C_FONT, C_FONT_RUN };

typedef struct {
    int32_t kind, blend, seq;
    float   depth;
    int32_t clip[4]; FwBool clip_on;
    FwColor color;
    int32_t off, count;                 /* floats en el arena (o caracteres en el de texto) */
    void   *ptr;                        /* textura o fuente */
    float   src[4], dst[4], ox, oy, angle;
    int32_t flip;
    bool    has_src;
} Cmd;

static struct {
    bool              on;
    float             depth;
    const FwRenderApi *real;
    const FwFontApi   *real_font;
    FwRenderApi       rec;
    FwFontApi         rec_font;
    int32_t           blend, clip[4]; FwBool clip_on;    /* estado que el nucleo cree tener */
    Cmd   *cmd; int32_t n, cap;
    float *f;   int32_t nf, capf;
    char  *t;   int32_t nt, capt;
    int32_t last_count;
} S;

#define SELF (fw__ctx.backend->self)

static bool grow(void **p, int32_t *cap, int32_t need, size_t item)
{
    if (need <= *cap) return true;
    int32_t c = *cap ? *cap : 64;
    while (c < need) c *= 2;
    void *np = realloc(*p, (size_t)c * item);
    if (!np) return false;
    *p = np; *cap = c;
    return true;
}

static Cmd *push(int32_t kind, FwColor c)
{
    if (!grow((void **)&S.cmd, &S.cap, S.n + 1, sizeof *S.cmd)) return NULL;
    Cmd *k = &S.cmd[S.n];
    memset(k, 0, sizeof *k);
    k->kind = kind; k->color = c; k->depth = S.depth; k->seq = S.n; k->blend = S.blend;
    memcpy(k->clip, S.clip, sizeof S.clip); k->clip_on = S.clip_on;
    S.n++;
    return k;
}

static int32_t store_f(const float *v, int32_t n)
{
    if (!grow((void **)&S.f, &S.capf, S.nf + n, sizeof *S.f)) return -1;
    memcpy(S.f + S.nf, v, (size_t)n * sizeof *v);
    S.nf += n;
    return S.nf - n;
}

static int32_t store_t(const char *s)
{
    int32_t len = (int32_t)strlen(s) + 1;
    if (!grow((void **)&S.t, &S.capt, S.nt + len, 1)) return -1;
    memcpy(S.t + S.nt, s, (size_t)len);
    S.nt += len;
    return S.nt - len;
}

/* ---- El grabador (mismo contrato que el backend) ------------------------------ */
static void r_blend(void *self, int32_t mode) { (void)self; S.blend = mode; }
static void r_clip(void *self, int32_t x, int32_t y, int32_t w, int32_t h, FwBool on)
{
    (void)self;
    S.clip[0] = x; S.clip[1] = y; S.clip[2] = w; S.clip[3] = h; S.clip_on = on;
}
static void r_verts(int32_t kind, const float *xy, int32_t count, FwColor c)
{
    int32_t off = store_f(xy, count * 2);
    Cmd *k = off >= 0 ? push(kind, c) : NULL;
    if (k) { k->off = off; k->count = count; }
}
static void r_lines(void *self, const float *xy, int32_t n, FwColor c)  { (void)self; r_verts(C_LINES, xy, n, c); }
static void r_points(void *self, const float *xy, int32_t n, FwColor c) { (void)self; r_verts(C_POINTS, xy, n, c); }
static void r_tris(void *self, const float *xy, int32_t n, FwColor c)   { (void)self; r_verts(C_TRIS, xy, n, c); }
static void r_rect(void *self, float x, float y, float w, float h, FwColor c)
{
    (void)self;
    Cmd *k = push(C_RECT, c);
    if (k) { k->dst[0] = x; k->dst[1] = y; k->dst[2] = w; k->dst[3] = h; }
}
static void r_tex(void *self, void *tex, const float src[4], const float dst[4], float ox, float oy, float angle, int32_t flip, FwColor tint)
{
    (void)self;
    Cmd *k = push(C_TEX, tint);
    if (!k) return;
    k->ptr = tex; k->ox = ox; k->oy = oy; k->angle = angle; k->flip = flip;
    if (src) { memcpy(k->src, src, sizeof k->src); k->has_src = true; }
    memcpy(k->dst, dst, sizeof k->dst);
}
static void r_dtext(void *self, const char *text, float x, float y, FwColor c)
{
    (void)self;
    int32_t off = store_t(text);
    Cmd *k = off >= 0 ? push(C_DTEXT, c) : NULL;
    if (k) { k->off = off; k->dst[0] = x; k->dst[1] = y; }
}
static void r_font(void *self, void *font, const char *text, float x, float y, FwColor c)
{
    (void)self;
    int32_t off = store_t(text);
    Cmd *k = off >= 0 ? push(C_FONT, c) : NULL;
    if (k) { k->off = off; k->ptr = font; k->dst[0] = x; k->dst[1] = y; }
}

static void r_font_run(void *self, void *font, const char *text, float x, float y, FwColor c, FwBool rtl,
                       uint32_t script)
{
    (void)self;
    int32_t off = store_t(text);
    Cmd *k = off >= 0 ? push(C_FONT_RUN, c) : NULL;
    if (k) { k->off = off; k->ptr = font; k->dst[0] = x; k->dst[1] = y; k->flip = rtl; k->count = (int32_t)script; }
}

/* ---- Reproducir ordenado ------------------------------------------------------- */
static int by_depth(const void *a, const void *b)
{
    const Cmd *x = a, *y = b;
    if (x->depth != y->depth) return x->depth < y->depth ? -1 : 1;
    return x->seq - y->seq;                       /* misma profundidad: orden original */
}

static void replay(void)
{
    const FwRenderApi *R = S.real;
    void *self = SELF;
    qsort(S.cmd, (size_t)S.n, sizeof *S.cmd, by_depth);
    int32_t blend = -1, clip[4] = { 0 }; FwBool clip_on = -1;
    for (int32_t i = 0; i < S.n; i++) {
        const Cmd *k = &S.cmd[i];
        if (k->blend != blend) { R->set_blend(self, k->blend); blend = k->blend; }
        if (k->clip_on != clip_on || (k->clip_on && memcmp(k->clip, clip, sizeof clip))) {
            R->set_clip(self, k->clip[0], k->clip[1], k->clip[2], k->clip[3], k->clip_on);
            memcpy(clip, k->clip, sizeof clip); clip_on = k->clip_on;
        }
        switch (k->kind) {
        case C_LINES:  R->lines(self, S.f + k->off, k->count, k->color); break;
        case C_POINTS: R->points(self, S.f + k->off, k->count, k->color); break;
        case C_TRIS:   R->triangles(self, S.f + k->off, k->count, k->color); break;
        case C_RECT:   R->fill_rect(self, k->dst[0], k->dst[1], k->dst[2], k->dst[3], k->color); break;
        case C_TEX:    R->texture_draw(self, k->ptr, k->has_src ? k->src : NULL, k->dst, k->ox, k->oy, k->angle, k->flip, k->color); break;
        case C_DTEXT:  R->debug_text(self, S.t + k->off, k->dst[0], k->dst[1], k->color); break;
        case C_FONT:   if (S.real_font) S.real_font->draw(self, k->ptr, S.t + k->off, k->dst[0], k->dst[1], k->color); break;
        case C_FONT_RUN:
            S.real_font->draw_run(self, k->ptr, S.t + k->off, k->dst[0], k->dst[1], k->color, k->flip, (uint32_t)k->count);
            break;
        }
    }
    /* dejar el backend como el nucleo cree que esta */
    R->set_blend(self, S.blend);
    R->set_clip(self, S.clip[0], S.clip[1], S.clip[2], S.clip[3], S.clip_on);
}

static void stop(void)
{
    if (!S.on) return;
    FwBackend *b = fw__ctx.backend;
    b->render = S.real;
    b->font = S.real_font;
    S.on = false;
    replay();
    S.last_count = S.n;
    S.n = S.nf = S.nt = 0;
}

static bool sort_init(void) { memset(&S, 0, sizeof S); return true; }
static void sort_shutdown(void) { if (S.on) { fw__ctx.backend->render = S.real; fw__ctx.backend->font = S.real_font; } free(S.cmd); free(S.f); free(S.t); memset(&S, 0, sizeof S); }
static void sort_end_frame(void) { stop(); }
static void sort_debug_text(char *out, size_t size) { snprintf(out, size, "orden por profundidad: %d dibujos", (int)S.last_count); }

const FwSubsystem fw__sort_subsystem = {
    .name = "sort",
    .init = sort_init,
    .shutdown = sort_shutdown,
    .end_frame = sort_end_frame,
    .debug_text = sort_debug_text,
};

FW_API void FW_CALL fw_sort_begin(void)
{
    FW_CHECK_INIT_VOID();
    if (S.on) return;
    fw__iso_flush();                               /* lo isometrico pendiente va antes, como estaba */
    FwBackend *b = fw__ctx.backend;
    S.real = b->render;
    S.real_font = b->font;
    S.rec = *S.real;                               /* todo lo demas pasa directo */
    S.rec.set_blend = r_blend; S.rec.set_clip = r_clip;
    S.rec.lines = r_lines; S.rec.points = r_points; S.rec.triangles = r_tris;
    S.rec.fill_rect = r_rect; S.rec.texture_draw = r_tex; S.rec.debug_text = r_dtext;
    if (S.real_font) { S.rec_font = *S.real_font; S.rec_font.draw = r_font; if (S.real_font->draw_run) S.rec_font.draw_run = r_font_run; b->font = &S.rec_font; }
    b->render = &S.rec;
    S.blend = fw__blend_mode();
    S.clip_on = FW_FALSE;
    S.depth = 0;
    S.n = S.nf = S.nt = 0;
    S.on = true;
}

FW_API void   FW_CALL fw_sort_depth(float depth) { FW_CHECK_INIT_VOID(); S.depth = depth; }
FW_API void   FW_CALL fw_sort_end(void) { FW_CHECK_INIT_VOID(); fw__iso_flush(); stop(); }
FW_API FwBool FW_CALL fw_sort_is_active(void) { FW_CHECK_INIT(FW_FALSE); return S.on; }
