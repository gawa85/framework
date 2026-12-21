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

#define MAX_PANELS 16
#define TEXT_MAX   256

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
    return true;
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
    U.nav_dx = U.nav_dy = 0; U.accept = false;
    if (U.editing >= 0 || U.prev_count == 0) return;      /* escribiendo o sin menu: no navega */
    U.nav_dy = (fw_action_pressed("ui_abajo") ? 1 : 0) - (fw_action_pressed("ui_arriba") ? 1 : 0);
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

/* ---- Acomodo ------------------------------------------------------------------ */
static float row_h(void) { return fw__ui_text_h(&U.style) + U.style.pad * 2; }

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
    return r;
}

static bool inside(FwUiRect r) { return U.mx >= r.x && U.mx < r.x + r.w && U.my >= r.y && U.my < r.y + r.h; }

FW_API void FW_CALL fw_ui_begin(const char *title, float x, float y, float width)
{
    FW_CHECK_INIT_VOID();
    if (U.open) fw_ui_end();
    U.open = true;
    fw__iso_flush();
    U.pkey = hash(title) ^ (uint32_t)(x * 31) ^ (uint32_t)(width * 7);
    float h = *panel_height(U.pkey);
    if (width <= 0) width = 160;
    if (x < 0) x = ((float)fw_screen_width() - width) * 0.5f;
    if (y < 0) y = ((float)fw_screen_height() - h) * 0.5f;
    U.px = x; U.py = y; U.pw = width;
    U.ncols = 1; U.col = 0;
    U.cy = y + U.style.pad;
    fw__cam_set_active(false);                          /* la interfaz va en pantalla */
    if (h > 0) k_skin->panel(&U.style, (FwUiRect){ x, y, width, h }, title);
    if (title && *title) U.cy += row_h();
    if (U.mx >= x && U.mx < x + width && U.my >= y && U.my < y + h) U.hovered = true;
}

FW_API void FW_CALL fw_ui_end(void)
{
    if (!need_open("fw_ui_end")) return;
    end_row();
    *panel_height(U.pkey) = U.cy - U.style.gap + U.style.pad - U.py;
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

FW_API FwBool FW_CALL fw_ui_button(const char *text)
{
    if (!need_open("fw_ui_button")) return FW_FALSE;
    Ctl c = control(row_h());
    k_skin->button(&U.style, c.r, text ? text : "", c.look);
    return c.clicked || c.accepted;
}

FW_API FwBool FW_CALL fw_ui_checkbox(const char *text, FwBool value)
{
    if (!need_open("fw_ui_checkbox")) return value;
    Ctl c = control(row_h());
    bool on = value != 0;
    if (c.clicked || c.accepted) on = !on;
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

/* ---- Estado -------------------------------------------------------------------- */
FW_API FwBool  FW_CALL fw_ui_is_hovered(void) { return U.hovered || U.prev_hovered; }
FW_API FwBool  FW_CALL fw_ui_is_editing(void) { return U.editing >= 0; }
FW_API int32_t FW_CALL fw_ui_focus(void) { return U.focus; }
FW_API void    FW_CALL fw_ui_set_focus(int32_t i) { U.focus = i; U.show_focus = i >= 0; }
