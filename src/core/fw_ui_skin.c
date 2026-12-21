/* fw_ui_skin.c - Aspecto por defecto de la interfaz: rectangulos planos. */
#include "fw_ui_skin.h"
#include <string.h>

float fw__ui_text_w(const FwUiStyle *s, const char *t)
{
    return s->font ? (float)fw_text_width(s->font, t) : 8.0f * (float)strlen(t);
}
float fw__ui_text_h(const FwUiStyle *s) { return s->font ? (float)fw_text_height(s->font) : 8.0f; }
void fw__ui_text(const FwUiStyle *s, const char *t, float x, float y, FwColor c)
{
    if (s->font) fw_draw_text(s->font, t, x, y, c);
    else fw_draw_debug_text(t, x, y, c);
}

static float mid_y(const FwUiStyle *s, FwUiRect r) { return r.y + (r.h - fw__ui_text_h(s)) * 0.5f; }

static void box(const FwUiStyle *s, FwUiRect r, FwUiLook l)
{
    fw_fill_rect(r.x, r.y, r.w, r.h, l.hot || l.active ? s->color[FW_UI_COLOR_HOVER] : s->color[FW_UI_COLOR_WIDGET]);
    if (l.focus) {
        fw_draw_rect(r.x - 1, r.y - 1, r.w + 2, r.h + 2, s->color[FW_UI_COLOR_FOCUS]);
        fw_draw_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_FOCUS]);
    }
}

static void panel(const FwUiStyle *s, FwUiRect r, const char *title)
{
    fw_fill_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_PANEL]);
    fw_draw_rect(r.x, r.y, r.w, r.h, s->color[FW_UI_COLOR_WIDGET]);
    if (title && *title) {
        float th = fw__ui_text_h(s) + s->pad * 2;
        fw_fill_rect(r.x, r.y, r.w, th, s->color[FW_UI_COLOR_WIDGET]);
        fw__ui_text(s, title, r.x + (r.w - fw__ui_text_w(s, title)) * 0.5f, r.y + s->pad, s->color[FW_UI_COLOR_TEXT]);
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

const FwUiSkin fw__ui_default_skin = {
    .panel = panel, .label = label, .separator = separator, .progress = progress,
    .button = button, .checkbox = checkbox, .slider = slider, .choice = choice, .text_field = text_field,
};
