/* fw_ui_skin.c - Aspecto por defecto de la interfaz: rectangulos planos. */
#include <math.h>
#include "fw_ui_skin.h"
#include <string.h>

float fw__ui_text_w(const FwUiStyle *s, const char *t)
{
    return s->font ? (float)fw_text_width(s->font, t) : 8.0f * (float)strlen(t);
}
float fw__ui_text_h(const FwUiStyle *s) { return s->font ? (float)fw_text_height(s->font) : 8.0f; }
void fw__ui_text(const FwUiStyle *s, const char *t, float x, float y, FwColor c)
{
    x = floorf(x);                               /* en medio pixel la letra se ve corrida */
    y = floorf(y);
    if (s->font) fw_draw_text(s->font, t, x, y, c);
    else fw_draw_debug_text(t, x, y, c);
}

static float mid_y(const FwUiStyle *s, FwUiRect r) { return r.y + (r.h - fw__ui_text_h(s)) * 0.5f; }

/* Fondo: imagen nine-slice si hay, si no color plano */
static bool has_image(const FwUiStyle *s, int slot) { return s->image[slot].tex != FW_NONE; }
static void bg(const FwUiStyle *s, int slot, FwUiRect r, FwColor flat)
{
    const FwUiImage *im = &s->image[slot];
    if (im->tex) fw_draw_nine_slice(im->tex, im->sx, im->sy, im->sw, im->sh, im->border, r.x, r.y, r.w, r.h, FW_WHITE);
    else fw_fill_rect(r.x, r.y, r.w, r.h, flat);
}

static void box(const FwUiStyle *s, FwUiRect r, FwUiLook l)
{
    bool lit = l.hot || l.active;
    if (lit && has_image(s, FW_UI_IMAGE_HOVER)) bg(s, FW_UI_IMAGE_HOVER, r, 0);
    else bg(s, FW_UI_IMAGE_WIDGET, r, lit ? s->color[FW_UI_COLOR_HOVER] : s->color[FW_UI_COLOR_WIDGET]);
    if (l.focus) {
        fw_draw_rect(r.x - 1, r.y - 1, r.w + 2, r.h + 2, s->color[FW_UI_COLOR_FOCUS]);
        fw_draw_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_FOCUS]);
    }
}

static void panel(const FwUiStyle *s, FwUiRect r, const char *title)
{
    bool img = has_image(s, FW_UI_IMAGE_PANEL);
    bg(s, FW_UI_IMAGE_PANEL, r, s->color[FW_UI_COLOR_PANEL]);
    if (!img) fw_draw_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_WIDGET]);
    if (title && *title) {
        float th = fw__ui_text_h(s) + s->pad * 2, in = fw__ui_inset(s);
        if (img) fw_fill_rect(r.x + in + s->pad, r.y + in + th, r.w - (in + s->pad) * 2, 1, s->color[FW_UI_COLOR_WIDGET]);
        else fw_fill_rect(r.x, r.y, r.w, th, s->color[FW_UI_COLOR_WIDGET]);
        fw__ui_text(s, title, r.x + (r.w - fw__ui_text_w(s, title)) * 0.5f, r.y + in + s->pad, s->color[FW_UI_COLOR_TEXT]);
    }
}

static void label(const FwUiStyle *s, FwUiRect r, const char *t) { fw__ui_text(s, t, r.x, mid_y(s, r), s->color[FW_UI_COLOR_TEXT]); }

static void separator(const FwUiStyle *s, FwUiRect r)
{
    fw_fill_rect(r.x, r.y + r.h * 0.5f, r.w, 1, s->color[FW_UI_COLOR_WIDGET]);
}

static void progress(const FwUiStyle *s, FwUiRect r, float t)
{
    fw_fill_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_WIDGET]);
    fw_fill_rect(r.x + 1, r.y + 1, (r.w - 2) * t, r.h - 2, s->color[FW_UI_COLOR_ACCENT]);
}

static void button(const FwUiStyle *s, FwUiRect r, const char *t, FwUiLook l)
{
    box(s, r, l);
    float dy = l.active ? 1.0f : 0.0f;
    fw__ui_text(s, t, r.x + (r.w - fw__ui_text_w(s, t)) * 0.5f, mid_y(s, r) + dy, s->color[FW_UI_COLOR_TEXT]);
}

static void checkbox(const FwUiStyle *s, FwUiRect r, const char *t, bool on, FwUiLook l)
{
    box(s, r, l);
    float b = r.h - s->pad * 2;
    fw_draw_rect(r.x + s->pad, r.y + s->pad, b, b, s->color[FW_UI_COLOR_TEXT]);
    if (on) fw_fill_rect(r.x + s->pad + 2, r.y + s->pad + 2, b - 4, b - 4, s->color[FW_UI_COLOR_ACCENT]);
    fw__ui_text(s, t, r.x + s->pad * 2 + b, mid_y(s, r), s->color[FW_UI_COLOR_TEXT]);
}

static void slider(const FwUiStyle *s, FwUiRect r, const char *t, float k, const char *value, FwUiLook l)
{
    box(s, r, l);
    fw_fill_rect(r.x + 1, r.y + 1, (r.w - 2) * k, r.h - 2, s->color[FW_UI_COLOR_ACCENT]);
    fw__ui_text(s, t, r.x + s->pad, mid_y(s, r), s->color[FW_UI_COLOR_TEXT]);
    fw__ui_text(s, value, r.x + r.w - s->pad - fw__ui_text_w(s, value), mid_y(s, r), s->color[FW_UI_COLOR_TEXT]);
}

static void choice(const FwUiStyle *s, FwUiRect r, const char *t, const char *opt, FwUiLook l)
{
    box(s, r, l);
    fw__ui_text(s, t, r.x + s->pad, mid_y(s, r), s->color[FW_UI_COLOR_TEXT]);
    float w = fw__ui_text_w(s, opt), right = r.x + r.w - s->pad;
    float ay = r.y + r.h * 0.5f, a = fw__ui_text_h(s) * 0.4f;
    fw_fill_triangle(right - a, ay - a, right, ay, right - a, ay + a, s->color[FW_UI_COLOR_ACCENT]);
    float lx = right - a * 2 - w - a * 2;
    fw_fill_triangle(lx + a, ay - a, lx, ay, lx + a, ay + a, s->color[FW_UI_COLOR_ACCENT]);
    fw__ui_text(s, opt, right - a * 2 - w, mid_y(s, r), s->color[FW_UI_COLOR_TEXT]);
}

static void text_field(const FwUiStyle *s, FwUiRect r, const char *lab, const char *t, bool editing, FwUiLook l)
{
    box(s, r, l);
    float lw = lab && *lab ? fw__ui_text_w(s, lab) + s->pad * 2 : 0;
    if (lw) fw__ui_text(s, lab, r.x + s->pad, mid_y(s, r), s->color[FW_UI_COLOR_TEXT]);
    FwUiRect f = { r.x + lw, r.y + 2, r.w - lw - 2, r.h - 4 };
    fw_fill_rect(f.x, f.y, f.w, f.h, s->color[FW_UI_COLOR_PANEL]);
    if (editing) fw_draw_rect(f.x, f.y, f.w, f.h, s->color[FW_UI_COLOR_ACCENT]);
    fw__ui_text(s, t, f.x + s->pad, mid_y(s, r), s->color[FW_UI_COLOR_TEXT]);
    if (editing && ((int)(fw_time() * 2) % 2 == 0)) {          /* cursor que titila */
        float cx = f.x + s->pad + fw__ui_text_w(s, t) + 1;
        fw_fill_rect(cx, mid_y(s, r), 2, fw__ui_text_h(s), s->color[FW_UI_COLOR_TEXT]);
    }
}

static void paragraph(const FwUiStyle *s, FwUiRect r, const char *t)
{
    fw_draw_text_wrapped(s->font, t, r.x, r.y, r.w, FW_ALIGN_LEFT, s->color[FW_UI_COLOR_TEXT]);
}

/* Icono entrando en el rectangulo sin deformarse, centrado */
static void fit(FwTexture tex, float sx, float sy, float sw, float sh, FwUiRect r)
{
    if (sw <= 0 || sh <= 0) return;
    float k = r.w / sw < r.h / sh ? r.w / sw : r.h / sh;
    fw_draw_texture_ex(tex, sx, sy, sw, sh, r.x + (r.w - sw * k) * 0.5f, r.y + (r.h - sh * k) * 0.5f, sw * k, sh * k,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

static void image(const FwUiStyle *s, FwUiRect r, FwTexture tex, float sx, float sy, float sw, float sh)
{
    (void)s;
    fit(tex, sx, sy, sw, sh, r);
}

static void button_image(const FwUiStyle *s, FwUiRect r, FwTexture tex, float sx, float sy, float sw, float sh, const char *t, FwUiLook l)
{
    box(s, r, l);
    float dy = l.active ? 1.0f : 0.0f, icon = r.h - s->pad * 2;
    bool text = t && *t;
    float tw = text ? fw__ui_text_w(s, t) + s->pad : 0;
    float x0 = r.x + (r.w - icon - tw) * 0.5f;                       /* icono + texto, centrados */
    fit(tex, sx, sy, sw, sh, (FwUiRect){ x0, r.y + s->pad + dy, icon, icon });
    if (text) fw__ui_text(s, t, x0 + icon + s->pad, mid_y(s, r) + dy, s->color[FW_UI_COLOR_TEXT]);
}

static void list_box(const FwUiStyle *s, FwUiRect r, FwUiLook l)
{
    fw_fill_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_PANEL]);
    fw_draw_rect(r.x, r.y, r.w, r.h, l.focus ? s->color[FW_UI_COLOR_FOCUS] : s->color[FW_UI_COLOR_WIDGET]);
}

static void list_row(const FwUiStyle *s, FwUiRect r, const char *t, bool selected, bool hot)
{
    if (selected) fw_fill_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_ACCENT] & 0xFFFFFF90u);
    else if (hot) fw_fill_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_HOVER]);
    fw__ui_text(s, t, r.x + s->pad, mid_y(s, r), s->color[FW_UI_COLOR_TEXT]);
}

static void scroll_box(const FwUiStyle *s, FwUiRect r)
{
    fw_fill_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_PANEL]);
    fw_draw_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_WIDGET]);
}

static void scrollbar(const FwUiStyle *s, FwUiRect track, FwUiRect thumb, bool active)
{
    fw_fill_rect(track.x, track.y, track.w, track.h, s->color[FW_UI_COLOR_WIDGET]);
    fw_fill_rect(thumb.x + 1, thumb.y + 1, thumb.w - 2, thumb.h - 2, active ? s->color[FW_UI_COLOR_ACCENT] : s->color[FW_UI_COLOR_HOVER]);
}

static void close_button(const FwUiStyle *s, FwUiRect r, FwUiLook l)
{
    if (l.hot) fw_fill_rect(r.x, r.y, r.w, r.h, 0xC8323CFFu);
    float m = r.w * 0.3f;
    fw_draw_line(r.x + m, r.y + m, r.x + r.w - m, r.y + r.h - m, s->color[FW_UI_COLOR_TEXT]);
    fw_draw_line(r.x + r.w - m, r.y + m, r.x + m, r.y + r.h - m, s->color[FW_UI_COLOR_TEXT]);
}

static void tooltip(const FwUiStyle *s, FwUiRect r, const char *t, float wrap)
{
    fw_fill_rect(r.x, r.y, r.w, r.h, 0x0E0F16F0u);
    fw_draw_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_ACCENT]);
    if (fw__rich_has_tags(t)) fw_rich_draw(s->font, t, r.x + s->pad, r.y + s->pad, wrap, FW_ALIGN_LEFT, s->color[FW_UI_COLOR_TEXT]);
    else fw_draw_text_wrapped(s->font, t, r.x + s->pad, r.y + s->pad, wrap, FW_ALIGN_LEFT, s->color[FW_UI_COLOR_TEXT]);
}

const FwUiSkin fw__ui_default_skin = {
    .panel = panel, .label = label, .separator = separator, .progress = progress,
    .button = button, .checkbox = checkbox, .slider = slider, .choice = choice, .text_field = text_field,
    .paragraph = paragraph, .image = image, .button_image = button_image, .list_box = list_box, .list_row = list_row,
    .scroll_box = scroll_box, .scrollbar = scrollbar, .close_button = close_button, .tooltip = tooltip,
};
