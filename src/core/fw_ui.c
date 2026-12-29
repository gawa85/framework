/* fw_ui.c - Logica de la interfaz en modo inmediato: acomodo, foco y valores.
 *
 * SOLID:
 *  - el aspecto lo dibuja un FwUiSkin (fw_ui_skin.c): logica y dibujo separados
 *  - la navegacion usa ACCIONES (fw_action), no teclas: el juego las reasigna
 *  - solo usa la API publica de entrada, graficos y texto
 * Identidad de un control = su orden dentro del frame (como en todo modo
 * inmediato): si el menu no cambia de forma, el foco se mantiene.
 */
#include "fw_ui_skin.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MAX_PANELS  16
#define MAX_SCROLLS 32
#define TEXT_MAX    256
#define TIP_MAX     512
#define TIP_DELAY   0.4f
#define BAR_W       6.0f

typedef struct { uint32_t key; float off, content; } Scroll;
typedef struct { uint32_t key; FwUiRect r; } PanelRect;

static const FwUiSkin *const k_skin = &fw__ui_default_skin;

static struct {
    FwUiStyle style;
    bool      bound;                   /* acciones de navegacion asignadas */
    /* entrada del frame */
    int32_t   nav_dy, nav_dx;
    bool      accept, mouse_moved;
    float     mx, my;
    /* controles */
    int32_t   count, prev_count;       /* controles que reciben foco */
    int32_t   focus, active;
    bool      show_focus;
    bool      hovered, prev_hovered;
    /* edicion de texto */
    int32_t   editing;
    int64_t   edit_frame;
    char      edit[TEXT_MAX];
    char      ret[4][TEXT_MAX];
    int32_t   ret_i;
    /* panel actual */
    bool      open;
    float     px, py, pw, cy;
    uint32_t  pkey;
    int32_t   ncols, col;
    float     row_y, row_h;
    struct { uint32_t key; float h; } heights[MAX_PANELS];
    /* ultimo rectangulo acomodado (para fw_ui_tooltip) */
    int32_t   rect_id;
    FwUiRect  last_r;
    bool      last_valid;
    /* carteles */
    int32_t   tip_id;
    uint32_t  tip_panel;
    float     tip_time;
    bool      tip_seen, tip_on;
    char      tip[TIP_MAX];
    /* ventanas y orden: la ultima dibujada bajo el mouse recibe los clics */
    struct { uint32_t key; float x, y; bool moved; } wins[MAX_PANELS];
    uint32_t  drag_key;
    float     drag_dx, drag_dy;
    PanelRect panels[MAX_PANELS], prev_panels[MAX_PANELS];
    int32_t   npanels, nprev_panels;
    uint32_t  top_key;
    /* scroll */
    Scroll    scrolls[MAX_SCROLLS];
    bool      in_scroll;
    FwUiRect  sc_r;
    Scroll   *sc;
    float     sc_outer_cy, sc_px, sc_pw, sc_off;   /* sc_off: con el que se acomodo el contenido */
    uint32_t  bar_drag;
    float     bar_grab;
    /* lista con foco: se queda con arriba/abajo mientras pueda moverse */
    int32_t   cap_id, list_nav;
    bool      cap_up, cap_down;
} U;

static const FwColor k_colors[FW_UI_COLOR_COUNT] = {
    0x1B1F2CE6u, 0xF0F0F0FFu, 0x39415AFFu, 0x4E5A7CFFu, 0x5FB4FFFFu, 0xFFD24AFFu,
};

static bool ui_init(void)
{
    memset(&U, 0, sizeof U);
    memcpy(U.style.color, k_colors, sizeof k_colors);
    U.style.pad = 4; U.style.gap = 4;
    U.focus = U.active = U.editing = -1;
    U.cap_id = U.tip_id = -1;
    return true;
}

/* Al final del frame: el cartel arriba de todo */
static void ui_end_frame(void)
{
    if (!U.tip_on) return;
    U.tip_on = false;
    bool cam = fw__cam_active();
    fw__cam_set_active(false);
    fw_clip_reset();
    float wrap = 220, sw = (float)fw_screen_width(), sh = (float)fw_screen_height();
    /* ancho real: el renglon mas largo (si entra en uno, el ancho del texto) */
    bool rich = fw__rich_has_tags(U.tip);
    float tw = rich ? (float)fw_rich_width(U.style.font, U.tip, 0) : fw__ui_text_w(&U.style, U.tip);
    if (!strchr(U.tip, '\n') && tw < wrap) wrap = tw + 1;
    if (rich && tw < wrap) wrap = tw + 1;
    float h = (rich ? (float)fw_rich_height(U.style.font, U.tip, wrap) : (float)fw_text_wrap_height(U.style.font, U.tip, wrap))
              + U.style.pad * 2;
    float w = wrap + U.style.pad * 2;
    float x = U.mx + 12, y = U.my + 14;
    if (x + w > sw) x = sw - w;
    if (y + h > sh) y = U.my - h - 4;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    k_skin->tooltip(&U.style, (FwUiRect){ x, y, w, h }, U.tip, wrap);
    fw__cam_set_active(cam);
}

static void bind_defaults(void)
{
    static const struct { const char *a; int32_t key, pad; } k[] = {
        { "ui_arriba", FW_KEY_UP, FW_PAD_DPAD_UP },       { "ui_abajo", FW_KEY_DOWN, FW_PAD_DPAD_DOWN },
        { "ui_izquierda", FW_KEY_LEFT, FW_PAD_DPAD_LEFT }, { "ui_derecha", FW_KEY_RIGHT, FW_PAD_DPAD_RIGHT },
        { "ui_aceptar", FW_KEY_ENTER, FW_PAD_A },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; i++)
        if (fw_action_binding_count(k[i].a) == 0) { fw_action_bind_key(k[i].a, k[i].key); fw_action_bind_pad(k[i].a, k[i].pad); }
    fw_action_bind_key("ui_aceptar", FW_KEY_SPACE);
    fw_action_bind_key("ui_aceptar", FW_KEY_KP_ENTER);
    fw_clear_error();
    U.bound = true;
}

/* Se corre despues de las acciones (orden de la tabla): lee la navegacion del frame */
static void ui_after_events(void)
{
    if (!U.bound) bind_defaults();
    U.prev_count = U.count; U.count = 0;
    U.prev_hovered = U.hovered; U.hovered = false;
    float mx = fw_mouse_x(), my = fw_mouse_y();
    U.mouse_moved = mx != U.mx || my != U.my;
    U.mx = mx; U.my = my;
    if (!fw_is_mouse_down(FW_MOUSE_LEFT) && !fw_was_mouse_released(FW_MOUSE_LEFT)) U.active = -1;
    if (!fw_is_mouse_down(FW_MOUSE_LEFT)) { U.drag_key = 0; U.bar_drag = 0; }
    /* panel de arriba bajo el mouse = el ultimo dibujado que lo contiene */
    memcpy(U.prev_panels, U.panels, sizeof U.panels);
    U.nprev_panels = U.npanels; U.npanels = 0;
    U.top_key = 0;
    for (int32_t i = 0; i < U.nprev_panels; i++) {
        FwUiRect r = U.prev_panels[i].r;
        if (mx >= r.x && mx < r.x + r.w && my >= r.y && my < r.y + r.h) U.top_key = U.prev_panels[i].key;
    }
    U.rect_id = 0; U.last_valid = false;
    if (!U.tip_seen) { U.tip_id = -1; U.tip_time = 0; }
    U.tip_seen = false;
    int32_t cap = U.cap_id;
    U.cap_id = -1; U.list_nav = 0;
    U.nav_dx = U.nav_dy = 0; U.accept = false;
    if (U.editing >= 0 || U.prev_count == 0) return;      /* escribiendo o sin menu: no navega */
    U.nav_dy = (fw_action_pressed("ui_abajo") ? 1 : 0) - (fw_action_pressed("ui_arriba") ? 1 : 0);
    if (U.show_focus && cap >= 0 && U.focus == cap && ((U.nav_dy < 0 && U.cap_up) || (U.nav_dy > 0 && U.cap_down))) {
        U.list_nav = U.nav_dy;                            /* la lista se mueve por dentro */
        U.nav_dy = 0;
    }
    U.nav_dx = (fw_action_pressed("ui_derecha") ? 1 : 0) - (fw_action_pressed("ui_izquierda") ? 1 : 0);
    U.accept = fw_action_pressed("ui_aceptar");
    if (U.nav_dy || U.nav_dx || U.accept) {
        if (!U.show_focus || U.focus < 0 || U.focus >= U.prev_count) {   /* primera vez: elegir el primero */
            U.focus = U.focus >= 0 && U.focus < U.prev_count ? U.focus : 0;
            if (!U.show_focus) U.nav_dy = 0;
        } else if (U.nav_dy) {
            U.focus = (U.focus + U.nav_dy + U.prev_count) % U.prev_count;
        }
        U.show_focus = true;
    }
    if (U.mouse_moved) U.show_focus = false;
}

static void ui_debug_text(char *out, size_t size)
{
    snprintf(out, size, "ui: %d controles, foco %d%s", (int)U.prev_count, (int)U.focus, U.editing >= 0 ? " (escribiendo)" : "");
}

const FwSubsystem fw__ui_subsystem = {
    .name = "ui",
    .init = ui_init,
    .after_events = ui_after_events,
    .end_frame = ui_end_frame,
    .debug_text = ui_debug_text,
};

/* ---- Aspecto ---------------------------------------------------------------- */
FW_API void FW_CALL fw_ui_set_font(FwFont font) { FW_CHECK_INIT_VOID(); U.style.font = font; }
FW_API void FW_CALL fw_ui_set_color(int32_t slot, FwColor c)
{
    FW_CHECK_INIT_VOID();
    if (slot < 0 || slot >= FW_UI_COLOR_COUNT) { fw__set_error("fw_ui_set_color: color invalido %d", (int)slot); return; }
    U.style.color[slot] = c;
}

FW_API void FW_CALL fw_ui_set_image(int32_t slot, FwTexture tex, float sx, float sy, float sw, float sh, float border)
{
    FW_CHECK_INIT_VOID();
    if (slot < 0 || slot >= FW_UI_IMAGE_COUNT) { fw__set_error("fw_ui_set_image: imagen invalida %d", (int)slot); return; }
    U.style.image[slot] = (FwUiImage){ tex, sx, sy, sw, sh, border < 0 ? 0 : border };
}

/* ---- Acomodo ------------------------------------------------------------------ */
static float row_h(void) { return fw__ui_text_h(&U.style) + U.style.pad * 2; }
FW_API float FW_CALL fw_ui_row_height(void) { FW_CHECK_INIT(0.0f); return row_h(); }

static uint32_t hash(const char *s)
{
    uint32_t h = 2166136261u;
    for (; s && *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
    return h;
}

static float *panel_height(uint32_t key)
{
    for (int i = 0; i < MAX_PANELS; i++) if (U.heights[i].key == key && U.heights[i].h > 0) return &U.heights[i].h;
    for (int i = 0; i < MAX_PANELS; i++) if (U.heights[i].h == 0) { U.heights[i].key = key; return &U.heights[i].h; }
    U.heights[key % MAX_PANELS].key = key;
    return &U.heights[key % MAX_PANELS].h;
}

static bool need_open(const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return false; }
    if (!U.open) { fw__set_error("%s: llama a fw_ui_begin antes", fn); return false; }
    return true;
}

static void end_row(void)
{
    if (U.ncols > 1 && U.col > 0) U.cy = U.row_y + U.row_h + U.style.gap;
    U.ncols = 1; U.col = 0;
}

static FwUiRect next_rect(float h)
{
    FwUiRect r;
    if (U.ncols > 1) {
        float w = (U.pw - U.style.pad * 2 - U.style.gap * (float)(U.ncols - 1)) / (float)U.ncols;
        r = (FwUiRect){ U.px + U.style.pad + (float)U.col * (w + U.style.gap), U.row_y, w, h };
        if (h > U.row_h) U.row_h = h;
        if (++U.col == U.ncols) end_row();
    } else {
        r = (FwUiRect){ U.px + U.style.pad, U.cy, U.pw - U.style.pad * 2, h };
        U.cy += h + U.style.gap;
    }
    U.last_r = r; U.last_valid = true; U.rect_id++;
    return r;
}

static bool in_rect(FwUiRect r, float x, float y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }

/* Mouse sobre r, visible (dentro del scroll) y en el panel de arriba */
static bool inside(FwUiRect r)
{
    if (!in_rect(r, U.mx, U.my)) return false;
    if (U.in_scroll && !in_rect(U.sc_r, U.mx, U.my)) return false;
    return U.top_key == 0 || U.top_key == U.pkey;
}

/* Recorte: dentro de una zona con scroll se combina con la zona */
static void clip_to(FwUiRect r)
{
    if (U.in_scroll) {
        float x0 = fmaxf(r.x, U.sc_r.x), y0 = fmaxf(r.y, U.sc_r.y);
        float x1 = fminf(r.x + r.w, U.sc_r.x + U.sc_r.w), y1 = fminf(r.y + r.h, U.sc_r.y + U.sc_r.h);
        r = (FwUiRect){ x0, y0, fmaxf(0, x1 - x0), fmaxf(0, y1 - y0) };
    }
    fw_clip_set((int32_t)floorf(r.x), (int32_t)floorf(r.y), (int32_t)ceilf(r.w), (int32_t)ceilf(r.h));
}
static void clip_restore(void) { if (U.in_scroll) clip_to(U.sc_r); else fw_clip_reset(); }

static Scroll *scroll_get(uint32_t key)
{
    for (int i = 0; i < MAX_SCROLLS; i++) if (U.scrolls[i].key == key) return &U.scrolls[i];
    for (int i = 0; i < MAX_SCROLLS; i++) if (U.scrolls[i].key == 0) { U.scrolls[i].key = key; return &U.scrolls[i]; }
    Scroll *s = &U.scrolls[key % MAX_SCROLLS];
    *s = (Scroll){ key, 0, 0 };
    return s;
}

static void scroll_clamp(Scroll *s, float view)
{
    float max = s->content - view;
    if (s->off > max) s->off = max;
    if (s->off < 0) s->off = 0;
}

/* Rueda sobre r + barra a la derecha (arrastrable). Devuelve el ancho usado. */
static float scroll_input_and_bar(Scroll *s, FwUiRect r, float step)
{
    if (inside(r) && fw_mouse_wheel() != 0) s->off -= fw_mouse_wheel() * step;
    scroll_clamp(s, r.h);
    if (s->content <= r.h) return 0;
    FwUiRect track = { r.x + r.w - BAR_W, r.y, BAR_W, r.h };
    float th = fmaxf(12, r.h * r.h / s->content), span = s->content - r.h;
    FwUiRect thumb = { track.x, r.y + s->off / span * (r.h - th), BAR_W, th };
    if (inside(track) && fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
        U.bar_drag = s->key;
        U.bar_grab = in_rect(thumb, U.mx, U.my) ? U.my - thumb.y : th * 0.5f;
    }
    if (U.bar_drag == s->key && fw_is_mouse_down(FW_MOUSE_LEFT) && r.h > th) {
        s->off = (U.my - U.bar_grab - r.y) / (r.h - th) * span;
        scroll_clamp(s, r.h);
        thumb.y = r.y + s->off / span * (r.h - th);
    }
    if (inside(track)) U.hovered = true;
    k_skin->scrollbar(&U.style, track, thumb, U.bar_drag == s->key);
    return BAR_W;
}

/* Que se vea el rectangulo r dentro de la zona (para el foco con teclado) */
static void scroll_show(Scroll *s, FwUiRect view, float top, float h)
{
    if (top < view.y) s->off -= view.y - top;
    else if (top + h > view.y + view.h) s->off += top + h - (view.y + view.h);
}

static void open_panel(const char *title, float x, float y, float width, uint32_t key)
{
    if (U.open) fw_ui_end();
    U.open = true;
    fw__iso_flush();
    U.pkey = key;
    float h = *panel_height(U.pkey);
    if (width <= 0) width = 160;
    if (x < 0) x = ((float)fw_screen_width() - width) * 0.5f;
    if (y < 0) y = ((float)fw_screen_height() - h) * 0.5f;
    float in = fw__ui_inset(&U.style);                    /* marco de imagen: contenido mas adentro */
    U.px = x + in; U.py = y; U.pw = width - in * 2;
    U.ncols = 1; U.col = 0;
    U.cy = y + U.style.pad + in;
    fw__cam_set_active(false);                          /* la interfaz va en pantalla */
    if (h > 0) k_skin->panel(&U.style, (FwUiRect){ x, y, width, h }, title);
    if (title && *title) U.cy += row_h();
    if (U.mx >= x && U.mx < x + width && U.my >= y && U.my < y + h) U.hovered = true;
}

FW_API void FW_CALL fw_ui_begin(const char *title, float x, float y, float width)
{
    FW_CHECK_INIT_VOID();
    open_panel(title, x, y, width, hash(title) ^ (uint32_t)(x * 31) ^ (uint32_t)(width * 7));
}

FW_API FwBool FW_CALL fw_ui_window_begin(const char *title, float x, float y, float width)
{
    FW_CHECK_INIT(FW_FALSE);
    if (U.open) fw_ui_end();
    uint32_t key = hash(title) ^ 0x9E3779B9u;
    int32_t wi = -1;
    for (int32_t i = 0; i < MAX_PANELS && wi < 0; i++) if (U.wins[i].key == key) wi = i;
    for (int32_t i = 0; i < MAX_PANELS && wi < 0; i++) if (U.wins[i].key == 0) { wi = i; U.wins[i].key = key; U.wins[i].moved = false; }
    if (wi < 0) { wi = (int32_t)(key % MAX_PANELS); U.wins[wi].key = key; U.wins[wi].moved = false; }
    if (width <= 0) width = 160;
    float sw = (float)fw_screen_width(), sh = (float)fw_screen_height(), th = row_h();
    if (!U.wins[wi].moved) {                                   /* donde lo pidio el juego */
        float h = *panel_height(key);
        U.wins[wi].x = x < 0 ? (sw - width) * 0.5f : x;
        U.wins[wi].y = y < 0 ? (sh - h) * 0.5f : y;
    }
    float wx = U.wins[wi].x, wy = U.wins[wi].y, in = fw__ui_inset(&U.style);
    FwUiRect bar = { wx, wy, width - th - in, th + in }, close = { wx + width - th - in, wy + in, th, th };
    bool top = U.top_key == 0 || U.top_key == key;
    if (top && fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
        if (in_rect(close, U.mx, U.my)) return FW_FALSE;        /* cerrada */
        if (in_rect(bar, U.mx, U.my)) { U.drag_key = key; U.drag_dx = U.mx - wx; U.drag_dy = U.my - wy; }
    }
    if (U.drag_key == key && fw_is_mouse_down(FW_MOUSE_LEFT)) {
        wx = fminf(fmaxf(U.mx - U.drag_dx, th - width), sw - th);  /* que siempre quede de donde agarrarla */
        wy = fminf(fmaxf(U.my - U.drag_dy, 0), sh - th);
        U.wins[wi].x = wx; U.wins[wi].y = wy; U.wins[wi].moved = true;
        close.x = wx + width - th - in; close.y = wy + in;
    }
    open_panel(title && *title ? title : " ", wx, wy, width, key);
    k_skin->close_button(&U.style, close, (FwUiLook){ top && in_rect(close, U.mx, U.my), false, false });
    return FW_TRUE;
}

FW_API void FW_CALL fw_ui_end(void)
{
    if (!need_open("fw_ui_end")) return;
    if (U.in_scroll) fw_ui_scroll_end();
    end_row();
    float in = fw__ui_inset(&U.style);
    float h = U.cy - U.style.gap + U.style.pad + in - U.py;
    *panel_height(U.pkey) = h;
    if (U.npanels < MAX_PANELS) U.panels[U.npanels++] = (PanelRect){ U.pkey, { U.px - in, U.py, U.pw + in * 2, h } };
    U.open = false;
    fw__cam_resume();
}

FW_API void FW_CALL fw_ui_columns(int32_t n)
{
    if (!need_open("fw_ui_columns")) return;
    end_row();
    U.ncols = n < 1 ? 1 : n; U.col = 0; U.row_y = U.cy; U.row_h = 0;
}

FW_API void FW_CALL fw_ui_space(float px) { if (need_open("fw_ui_space")) { end_row(); U.cy += px; } }

/* ---- Controles ---------------------------------------------------------------- */
typedef struct { FwUiRect r; FwUiLook look; bool clicked, accepted; int32_t id; } Ctl;

/* Comun a todo lo que recibe foco: mouse, foco y "apretado" */
static Ctl control(float h)
{
    Ctl c = { .r = next_rect(h), .id = U.count++ };
    bool hot = inside(c.r);
    if (hot && U.mouse_moved && U.editing < 0) U.focus = c.id;
    if (hot && fw_was_mouse_pressed(FW_MOUSE_LEFT)) { U.active = c.id; U.focus = c.id; }
    c.clicked = hot && U.active == c.id && fw_was_mouse_released(FW_MOUSE_LEFT);
    c.accepted = U.focus == c.id && U.accept;
    c.look = (FwUiLook){ hot && U.editing < 0, U.show_focus && U.focus == c.id, U.active == c.id && fw_is_mouse_down(FW_MOUSE_LEFT) };
    if (hot) U.hovered = true;
    if (U.in_scroll && c.look.focus) scroll_show(U.sc, U.sc_r, c.r.y, c.r.h);   /* seguir al foco */
    return c;
}

FW_API void FW_CALL fw_ui_label(const char *text)
{
    if (!need_open("fw_ui_label")) return;
    k_skin->label(&U.style, next_rect(fw__ui_text_h(&U.style) + 2), text ? text : "");
}

FW_API void FW_CALL fw_ui_separator(void) { if (need_open("fw_ui_separator")) k_skin->separator(&U.style, next_rect(U.style.gap)); }

FW_API void FW_CALL fw_ui_progress(float v)
{
    if (!need_open("fw_ui_progress")) return;
    k_skin->progress(&U.style, next_rect(row_h() * 0.6f), v < 0 ? 0 : v > 1 ? 1 : v);
}

/* Lectura en voz alta del control elegido con teclado o mando */
static void speak(const Ctl *c, const char *text, const char *state)
{
    if (!c->look.focus) return;
    char line[256];
    snprintf(line, sizeof line, "%s, %s", text ? text : "", state);
    fw__speech_focus(line);
}

FW_API FwBool FW_CALL fw_ui_button(const char *text)
{
    if (!need_open("fw_ui_button")) return FW_FALSE;
    Ctl c = control(row_h());
    speak(&c, text, "boton");
    k_skin->button(&U.style, c.r, text ? text : "", c.look);
    return c.clicked || c.accepted;
}

FW_API FwBool FW_CALL fw_ui_checkbox(const char *text, FwBool value)
{
    if (!need_open("fw_ui_checkbox")) return value;
    Ctl c = control(row_h());
    bool on = value != 0;
    if (c.clicked || c.accepted) on = !on;
    speak(&c, text, on ? "marcado" : "sin marcar");
    k_skin->checkbox(&U.style, c.r, text ? text : "", on, c.look);
    return on;
}

FW_API float FW_CALL fw_ui_slider(const char *text, float value, float min, float max)
{
    if (!need_open("fw_ui_slider")) return value;
    Ctl c = control(row_h());
    float span = max - min;
    if (span != 0) {
        if (U.active == c.id && fw_is_mouse_down(FW_MOUSE_LEFT))
            value = min + (U.mx - c.r.x) / c.r.w * span;
        if (U.focus == c.id && U.nav_dx) value += (float)U.nav_dx * span / 20.0f;
    }
    float lo = fminf(min, max), hi = fmaxf(min, max);
    value = value < lo ? lo : value > hi ? hi : value;
    char shown[32];
    if (fabsf(span) <= 1.0f) snprintf(shown, sizeof shown, "%d%%", (int)lroundf((value - min) / (span ? span : 1) * 100));
    else snprintf(shown, sizeof shown, "%g", (double)roundf(value * 10) / 10);
    speak(&c, text, shown);
    k_skin->slider(&U.style, c.r, text ? text : "", span ? (value - min) / span : 0, shown, c.look);
    return value;
}

/* opcion 'i' de "A|B|C" en 'out'; devuelve la cantidad de opciones */
static int32_t option(const char *opts, int32_t i, char *out, size_t size)
{
    int32_t n = 0;
    out[0] = '\0';
    for (const char *p = opts ? opts : ""; ; n++) {
        const char *e = strchr(p, '|');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (n == i) { if (len >= size) len = size - 1; memcpy(out, p, len); out[len] = '\0'; }
        if (!e) return n + 1;
        p = e + 1;
    }
}

FW_API int32_t FW_CALL fw_ui_choice(const char *text, int32_t index, const char *options)
{
    if (!need_open("fw_ui_choice")) return index;
    Ctl c = control(row_h());
    char buf[64];
    int32_t n = option(options, 0, buf, sizeof buf);
    int32_t step = U.focus == c.id ? U.nav_dx : 0;
    if (c.clicked) step = U.mx < c.r.x + c.r.w * 0.5f ? -1 : 1;
    if (c.accepted) step = 1;
    index = ((index + step) % n + n) % n;
    option(options, index, buf, sizeof buf);
    speak(&c, text, buf);
    k_skin->choice(&U.style, c.r, text ? text : "", buf, c.look);
    return index;
}

static void stop_editing(void) { U.editing = -1; fw_text_input_stop(); }

FW_API const char *FW_CALL fw_ui_text(const char *label, const char *value, int32_t max_chars)
{
    char *ret = U.ret[U.ret_i = (U.ret_i + 1) % 4];
    snprintf(ret, TEXT_MAX, "%s", value ? value : "");
    if (!need_open("fw_ui_text")) return ret;
    if (max_chars <= 0 || max_chars >= TEXT_MAX) max_chars = TEXT_MAX - 1;
    Ctl c = control(row_h());
    bool editing = U.editing == c.id;
    if (!editing && (c.clicked || c.accepted)) {           /* empezar a escribir */
        U.editing = c.id; U.edit_frame = fw_frame_count(); editing = true;
        snprintf(U.edit, sizeof U.edit, "%s", ret);
        fw_text_input_start();
    } else if (editing && fw_frame_count() > U.edit_frame) {
        const char *typed = fw_text_input_get();
        size_t len = strlen(U.edit);
        for (const char *p = typed; *p; p++) {
            size_t chars = 0;
            for (const char *q = U.edit; *q; q++) chars += ((uint8_t)*q & 0xC0) != 0x80;
            if (((uint8_t)*p & 0xC0) != 0x80 && (int32_t)chars >= max_chars) break;
            if (len + 1 < sizeof U.edit) { U.edit[len++] = *p; U.edit[len] = '\0'; }
        }
        if (fw_was_key_pressed(FW_KEY_BACKSPACE) && len > 0) {
            while (len > 0 && ((uint8_t)U.edit[len - 1] & 0xC0) == 0x80) len--;   /* UTF-8 entero */
            U.edit[len > 0 ? len - 1 : 0] = '\0';
        }
        bool click_out = fw_was_mouse_pressed(FW_MOUSE_LEFT) && !inside(c.r);
        snprintf(ret, TEXT_MAX, "%s", U.edit);              /* el valor se actualiza mientras se escribe */
        if (fw_was_key_pressed(FW_KEY_ENTER) || fw_was_key_pressed(FW_KEY_KP_ENTER) || fw_was_key_pressed(FW_KEY_ESCAPE)
            || fw_was_key_pressed(FW_KEY_TAB) || click_out) {
            stop_editing();
            editing = false;
        }
    }
    k_skin->text_field(&U.style, c.r, label ? label : "", editing ? U.edit : ret, editing, c.look);
    return ret;
}

/* ---- Texto largo, imagenes y listas ---------------------------------------------- */
static float content_w(void)
{
    if (U.ncols > 1) return (U.pw - U.style.pad * 2 - U.style.gap * (float)(U.ncols - 1)) / (float)U.ncols;
    return U.pw - U.style.pad * 2;
}

FW_API void FW_CALL fw_ui_paragraph(const char *text)
{
    if (!need_open("fw_ui_paragraph")) return;
    float w = content_w();
    FwUiRect r = next_rect((float)fw_text_wrap_height(U.style.font, text ? text : "", w));
    k_skin->paragraph(&U.style, r, text ? text : "");
}

FW_API void FW_CALL fw_ui_image(FwTexture tex, float sx, float sy, float sw, float sh, float w, float h)
{
    if (!need_open("fw_ui_image")) return;
    if (sw <= 0 || sh <= 0) { sx = sy = 0; sw = (float)fw_texture_width(tex); sh = (float)fw_texture_height(tex); }
    if (sw <= 0 || sh <= 0) return;
    if (w <= 0 && h <= 0) { w = sw; h = sh; }
    else if (w <= 0) w = sw * h / sh;
    else if (h <= 0) h = sh * w / sw;
    float avail = content_w();
    if (w > avail) { h *= avail / w; w = avail; }
    FwUiRect r = next_rect(h);
    k_skin->image(&U.style, (FwUiRect){ r.x + (r.w - w) * 0.5f, r.y, w, h }, tex, sx, sy, sw, sh);
}

FW_API FwBool FW_CALL fw_ui_button_image(FwTexture tex, float sx, float sy, float sw, float sh, const char *text)
{
    if (!need_open("fw_ui_button_image")) return FW_FALSE;
    if (sw <= 0 || sh <= 0) { sx = sy = 0; sw = (float)fw_texture_width(tex); sh = (float)fw_texture_height(tex); }
    Ctl c = control(row_h() + U.style.pad * 2);
    k_skin->button_image(&U.style, c.r, tex, sx, sy, sw, sh, text ? text : "", c.look);
    return c.clicked || c.accepted;
}

FW_API int32_t FW_CALL fw_ui_list(int32_t selected, const char *items, int32_t rows)
{
    if (!need_open("fw_ui_list")) return selected;
    if (rows < 1) rows = 1;
    char buf[128];
    int32_t n = items && *items ? option(items, -1, buf, sizeof buf) : 0;
    float rh = row_h();
    Ctl c = control(rh * (float)rows);
    Scroll *s = scroll_get(U.pkey * 31u + (uint32_t)c.id + 0x51ED27u);
    s->content = rh * (float)n;
    if (selected >= n) selected = n - 1;
    if (selected < -1) selected = -1;
    /* teclado: arriba/abajo dentro de la lista */
    bool moved = false;
    if (U.focus == c.id && U.show_focus && n > 0) {
        if (U.list_nav) { selected = selected < 0 ? 0 : selected + U.list_nav; moved = true; }
        if (selected >= n) selected = n - 1;
        if (selected < 0 && U.list_nav) selected = 0;
        U.cap_id = c.id; U.cap_up = selected > 0; U.cap_down = selected < n - 1;
    }
    k_skin->list_box(&U.style, c.r, c.look);
    float bar = scroll_input_and_bar(s, c.r, rh * 3);
    if (moved) { scroll_show(s, (FwUiRect){ 0, 0, c.r.w, c.r.h }, (float)selected * rh - s->off, rh); scroll_clamp(s, c.r.h); }
    FwUiRect body = { c.r.x, c.r.y, c.r.w - bar, c.r.h };
    int32_t hot_row = inside(body) ? (int32_t)floorf((U.my - c.r.y + s->off) / rh) : -1;
    if (hot_row >= n) hot_row = -1;
    if (hot_row >= 0 && fw_was_mouse_pressed(FW_MOUSE_LEFT) && U.bar_drag != s->key) selected = hot_row;
    clip_to(body);
    int32_t first = (int32_t)floorf(s->off / rh);
    for (int32_t i = first < 0 ? 0 : first; i < n && (float)i * rh - s->off < c.r.h; i++) {
        option(items, i, buf, sizeof buf);
        k_skin->list_row(&U.style, (FwUiRect){ body.x + 1, c.r.y + (float)i * rh - s->off, body.w - 2, rh }, buf, i == selected, i == hot_row);
    }
    clip_restore();
    return selected;
}

/* ---- Zona con scroll ------------------------------------------------------------- */
FW_API void FW_CALL fw_ui_scroll_begin(float height)
{
    if (!need_open("fw_ui_scroll_begin")) return;
    if (U.in_scroll) { fw__set_error("fw_ui_scroll_begin: no se pueden anidar zonas con scroll"); return; }
    end_row();
    FwUiRect r = next_rect(height > 8 ? height : 8);
    Scroll *s = scroll_get(U.pkey * 31u + (uint32_t)U.rect_id + 0x5C011u);
    k_skin->scroll_box(&U.style, r);
    float bar = scroll_input_and_bar(s, r, row_h() * 3);
    if (inside(r)) U.hovered = true;
    U.sc = s; U.sc_r = r;
    U.sc_outer_cy = U.cy; U.sc_px = U.px; U.sc_pw = U.pw;
    U.in_scroll = true;
    U.px = r.x; U.pw = r.w - bar;
    U.sc_off = s->off;
    U.cy = r.y + U.style.pad - s->off;
    clip_to(r);
}

FW_API void FW_CALL fw_ui_scroll_to_bottom(void)
{
    if (!need_open("fw_ui_scroll_to_bottom")) return;
    if (!U.in_scroll) { fw__set_error("fw_ui_scroll_to_bottom: llama a fw_ui_scroll_begin antes"); return; }
    U.sc->off = 1e9f;                                     /* se acota al terminar */
}

FW_API void FW_CALL fw_ui_scroll_end(void)
{
    if (!need_open("fw_ui_scroll_end")) return;
    if (!U.in_scroll) { fw__set_error("fw_ui_scroll_end: no hay zona con scroll abierta"); return; }
    end_row();
    Scroll *s = U.sc;
    /* alto del contenido: desde el borde de arriba (corrido) hasta el ultimo control + margen */
    s->content = (U.cy - U.style.gap + U.style.pad) - (U.sc_r.y - U.sc_off);
    scroll_clamp(s, U.sc_r.h);
    U.in_scroll = false;
    fw_clip_reset();
    U.px = U.sc_px; U.pw = U.sc_pw; U.cy = U.sc_outer_cy;
    U.last_r = U.sc_r;
}

/* ---- Carteles ---------------------------------------------------------------------- */
FW_API void FW_CALL fw_tooltip(const char *text)
{
    FW_CHECK_INIT_VOID();
    if (!text || !*text) return;
    snprintf(U.tip, sizeof U.tip, "%s", text);
    U.tip_on = true;
}

FW_API void FW_CALL fw_ui_tooltip(const char *text)
{
    if (!need_open("fw_ui_tooltip")) return;
    if (!U.last_valid || !inside(U.last_r) || fw_is_mouse_down(FW_MOUSE_LEFT)) return;
    if (U.tip_id != U.rect_id || U.tip_panel != U.pkey) { U.tip_id = U.rect_id; U.tip_panel = U.pkey; U.tip_time = 0; }
    else U.tip_time += fw_delta();
    U.tip_seen = true;
    if (U.tip_time >= TIP_DELAY) fw_tooltip(text);
}

/* ---- Estado -------------------------------------------------------------------- */
FW_API FwBool  FW_CALL fw_ui_is_hovered(void) { return U.hovered || U.prev_hovered; }
FW_API FwBool  FW_CALL fw_ui_is_editing(void) { return U.editing >= 0; }
FW_API int32_t FW_CALL fw_ui_focus(void) { return U.focus; }
FW_API void    FW_CALL fw_ui_set_focus(int32_t i) { U.focus = i; U.show_focus = i >= 0; }
