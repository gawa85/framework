/* fw_prompt.c - Iconos de botones segun el mando (fw_prompt.h).
 * Lee las asignaciones de fw_action como texto ("k44 p0 a1+") y dibuja con
 * figuras; no guarda imagenes. La familia del mando la dice el backend
 * (pad_type, opcional); sin eso los mandos se ven como uno generico. */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define B (fw__ctx.backend)

static struct {
    int32_t device, forced_device, forced_style, last_pad;
    bool    changed;
    float   mouse_moved;
    FwFont  font;
} P;

static bool pr_init(void) { memset(&P, 0, sizeof P); P.forced_device = P.forced_style = -1; return true; }
static void pr_begin_frame(void) { P.changed = false; }

static void use(int32_t device)
{
    if (P.device == device) return;
    P.device = device;
    P.changed = true;
}

static void pr_on_event(const FwEvent *ev)
{
    switch (ev->type) {
    case FW_EV_KEY:
    case FW_EV_MOUSE_BUTTON:
        if (ev->b) use(FW_DEVICE_KEYBOARD);
        break;
    case FW_EV_MOUSE_WHEEL:
        use(FW_DEVICE_KEYBOARD);
        break;
    case FW_EV_MOUSE_MOVE:
        P.mouse_moved += 1;                           /* un temblor del mouse no cuenta */
        if (P.mouse_moved >= 3) { use(FW_DEVICE_KEYBOARD); P.mouse_moved = 0; }
        break;
    case FW_EV_PAD_BUTTON:
        if (ev->c) { P.last_pad = ev->a; use(FW_DEVICE_PAD); P.mouse_moved = 0; }
        break;
    case FW_EV_PAD_AXIS:
        if (ev->fx > 0.5f || ev->fx < -0.5f) { P.last_pad = ev->a; use(FW_DEVICE_PAD); P.mouse_moved = 0; }
        break;
    default:
        break;
    }
}

const FwSubsystem fw__prompt_subsystem = {
    .name = "prompt",
    .init = pr_init,
    .begin_frame = pr_begin_frame,
    .on_event = pr_on_event,
};

/* ---- Estado ------------------------------------------------------------------ */
FW_API int32_t FW_CALL fw_input_device(void)         { FW_CHECK_INIT(0); return P.device; }
FW_API FwBool  FW_CALL fw_input_device_changed(void) { FW_CHECK_INIT(FW_FALSE); return P.changed; }
FW_API int32_t FW_CALL fw_input_last_pad(void)       { FW_CHECK_INIT(0); return P.last_pad; }

FW_API int32_t FW_CALL fw_pad_style(int32_t pad)
{
    FW_CHECK_INIT(0);
    if (!B->platform->pad_type || pad < 0) return FW_PAD_STYLE_GENERIC;
    return B->platform->pad_type(B->self, pad);
}

FW_API void FW_CALL fw_prompt_set_device(int32_t device)
{
    FW_CHECK_INIT_VOID();
    P.forced_device = device == FW_DEVICE_KEYBOARD || device == FW_DEVICE_PAD ? device : -1;
}

FW_API void FW_CALL fw_prompt_set_pad_style(int32_t style)
{
    FW_CHECK_INIT_VOID();
    P.forced_style = style >= FW_PAD_STYLE_GENERIC && style <= FW_PAD_STYLE_NINTENDO ? style : -1;
}

FW_API int32_t FW_CALL fw_prompt_device(void) { FW_CHECK_INIT(0); return P.forced_device >= 0 ? P.forced_device : P.device; }

FW_API int32_t FW_CALL fw_prompt_pad_style(void)
{
    FW_CHECK_INIT(0);
    return P.forced_style >= 0 ? P.forced_style : fw_pad_style(P.last_pad);
}

FW_API void FW_CALL fw_prompt_set_font(FwFont font) { FW_CHECK_INIT_VOID(); P.font = font; }

/* ---- Que asignacion mostrar ---------------------------------------------------- */
typedef struct { char kind; int32_t code, mod; int dir; } Bind;

static bool pick(const char *action, Bind *out)
{
    const char *text = fw_action_get_bindings(action);
    bool pad = fw_prompt_device() == FW_DEVICE_PAD;
    Bind first = { 0 }, best = { 0 };
    for (const char *p = text; *p; ) {
        while (*p == ' ') p++;
        if (!*p) break;
        Bind b = { *p++, 0, 0, 0 };
        char *end;
        b.code = (int32_t)strtol(p, &end, 10);
        p = end;
        if (*p == '+' || *p == '-') { b.dir = *p == '+' ? 1 : -1; p++; }
        if (*p == ':') { b.mod = (int32_t)strtol(p + 1, &end, 10); p = end; }
        while (*p && *p != ' ') p++;
        if (!first.kind) first = b;
        bool of_pad = b.kind == 'p' || b.kind == 'a';
        if (!best.kind && of_pad == pad) best = b;
    }
    *out = best.kind ? best : first;
    return out->kind != 0;
}

/* ---- Nombres -------------------------------------------------------------------- */
static const char *face_name(int32_t style, int32_t button)
{
    static const char *xbox[4] = { "A", "B", "X", "Y" };
    static const char *ps[4] = { "Cruz", "Circulo", "Cuadrado", "Triangulo" };
    static const char *nin[4] = { "B", "A", "Y", "X" };
    if (style == FW_PAD_STYLE_PLAYSTATION) return ps[button];
    if (style == FW_PAD_STYLE_NINTENDO) return nin[button];
    return xbox[button];
}

static const char *pad_name(int32_t style, int32_t button)
{
    static const char *other[4][15] = {
        { 0, 0, 0, 0, "Back", "Guia", "Start", "LS", "RS", "LB", "RB", "Arriba", "Abajo", "Izq.", "Der." },
        { 0, 0, 0, 0, "View", "Xbox", "Menu", "LS", "RS", "LB", "RB", "Arriba", "Abajo", "Izq.", "Der." },
        { 0, 0, 0, 0, "Create", "PS", "Options", "L3", "R3", "L1", "R1", "Arriba", "Abajo", "Izq.", "Der." },
        { 0, 0, 0, 0, "-", "Home", "+", "LS", "RS", "L", "R", "Arriba", "Abajo", "Izq.", "Der." },
    };
    if (button >= 0 && button < 4) return face_name(style, button);
    if (button >= 4 && button < 15) return other[style][button];
    return "?";
}

static const char *trigger_name(int32_t style, int32_t axis)
{
    static const char *t[4][2] = { { "LT", "RT" }, { "LT", "RT" }, { "L2", "R2" }, { "ZL", "ZR" } };
    return t[style][axis == FW_AXIS_TRIGGER_R];
}

FW_API const char *FW_CALL fw_prompt_label(const char *action)
{
    FW_CHECK_INIT("");
    static char out[48];
    Bind b;
    if (!pick(action, &b)) return "";
    int32_t style = fw_prompt_pad_style();
    switch (b.kind) {
    case 'p': return pad_name(style, b.code);
    case 'a':
        if (b.code >= FW_AXIS_TRIGGER_L) return trigger_name(style, b.code);
        snprintf(out, sizeof out, "Stick %s", b.code < 2 ? "izq." : "der.");
        return out;
    default: {
        const char *list = fw_action_get_bindings(action);
        int32_t index = 0;                                   /* el mismo indice en la lista */
        char want[24];
        snprintf(want, sizeof want, "%c%d", b.kind, (int)b.code);
        for (const char *p = list; *p; index++) {
            while (*p == ' ') p++;
            if (!strncmp(p, want, strlen(want))) break;
            while (*p && *p != ' ') p++;
        }
        return fw_action_binding_name(action, index);
    }
    }
}

/* ---- Dibujo ----------------------------------------------------------------------- */
static float text_w(const char *s) { return (float)fw_text_width(P.font, s); }

static void centered(const char *s, float cx, float cy, FwColor c)
{
    float w = text_w(s), h = (float)fw_text_height(P.font);
    fw_draw_text(P.font, s, (float)(int)(cx - w / 2 + 0.5f), (float)(int)(cy - h / 2 + 0.5f), c);
}

static void cap(float x, float y, float w, float h, FwColor fill, FwColor border)
{
    fw_fill_rect(x + 1, y, w - 2, h, border);
    fw_fill_rect(x, y + 1, w, h - 2, border);
    fw_fill_rect(x + 1, y + 1, w - 2, h - 2, fill);
}

static float label_cap(const char *label, float x, float y, float s, FwColor fill, FwColor border, FwColor ink)
{
    float w = text_w(label) + s * 0.5f;
    if (w < s) w = s;
    w = (float)(int)(w + 0.5f);
    cap(x, y, w, s, fill, border);
    centered(label, x + w / 2, y + s / 2, ink);
    return w;
}

static void thick_line(float x1, float y1, float x2, float y2, FwColor c)
{
    fw_draw_line(x1, y1, x2, y2, c);
    fw_draw_line(x1 + 1, y1, x2 + 1, y2, c);
}

static float face(int32_t style, int32_t button, float x, float y, float s)
{
    static const FwColor xbox[4] = { FW_RGBA(96, 180, 70, 255), FW_RGBA(210, 60, 50, 255),
                                     FW_RGBA(60, 120, 220, 255), FW_RGBA(230, 190, 40, 255) };
    static const FwColor ps[4] = { FW_RGBA(120, 170, 240, 255), FW_RGBA(235, 85, 85, 255),
                                   FW_RGBA(230, 130, 200, 255), FW_RGBA(80, 200, 150, 255) };
    float r = s / 2, cx = x + r, cy = y + r;
    if (style == FW_PAD_STYLE_PLAYSTATION) {
        fw_fill_circle(cx, cy, r, FW_RGBA(36, 36, 44, 255));
        float k = s * 0.24f;
        FwColor c = ps[button];
        if (button == 0) {
            thick_line(cx - k, cy - k, cx + k, cy + k, c);
            thick_line(cx - k, cy + k, cx + k, cy - k, c);
        } else if (button == 1) {
            fw_draw_circle(cx, cy, k, c);
            fw_draw_circle(cx, cy, k - 1, c);
        } else if (button == 2) {
            fw_draw_rect(cx - k, cy - k, k * 2, k * 2, c);
            fw_draw_rect(cx - k + 1, cy - k + 1, k * 2 - 2, k * 2 - 2, c);
        } else {
            thick_line(cx, cy - k, cx + k, cy + k * 0.8f, c);
            thick_line(cx + k, cy + k * 0.8f, cx - k, cy + k * 0.8f, c);
            thick_line(cx - k, cy + k * 0.8f, cx, cy - k, c);
        }
        return s;
    }
    FwColor fill = style == FW_PAD_STYLE_XBOX ? xbox[button] :
                   style == FW_PAD_STYLE_NINTENDO ? FW_RGBA(64, 64, 70, 255) : FW_RGBA(92, 92, 100, 255);
    fw_fill_circle(cx, cy, r, fill);
    centered(face_name(style, button), cx, cy, FW_WHITE);
    return s;
}

static float dpad(int32_t button, float x, float y, float s)
{
    float t = s / 3;
    FwColor arm = FW_RGBA(80, 80, 88, 255), lit = FW_RGBA(240, 240, 240, 255);
    fw_fill_rect(x + t, y, t, s, arm);
    fw_fill_rect(x, y + t, s, t, arm);
    if (button == FW_PAD_DPAD_UP) fw_fill_rect(x + t, y, t, t, lit);
    if (button == FW_PAD_DPAD_DOWN) fw_fill_rect(x + t, y + 2 * t, t, t, lit);
    if (button == FW_PAD_DPAD_LEFT) fw_fill_rect(x, y + t, t, t, lit);
    if (button == FW_PAD_DPAD_RIGHT) fw_fill_rect(x + 2 * t, y + t, t, t, lit);
    return s;
}

static float stick(const char *label, float x, float y, float s, float dx, float dy)
{
    float r = s / 2, cx = x + r, cy = y + r;
    fw_fill_circle(cx, cy, r, FW_RGBA(60, 60, 68, 255));
    fw_draw_circle(cx, cy, r - 1, FW_RGBA(150, 150, 160, 255));
    if (dx || dy) fw_fill_circle(cx + dx * r * 0.5f, cy + dy * r * 0.5f, r * 0.3f, FW_WHITE);
    else centered(label, cx, cy, FW_WHITE);
    return s;
}

FW_API float FW_CALL fw_prompt_draw_pad_button(int32_t button, float x, float y, float s)
{
    FW_CHECK_INIT(0);
    int32_t style = fw_prompt_pad_style();
    if (button >= 0 && button < 4) return face(style, button, x, y, s);
    if (button >= FW_PAD_DPAD_UP && button <= FW_PAD_DPAD_RIGHT) return dpad(button, x, y, s);
    if (button == FW_PAD_LSTICK || button == FW_PAD_RSTICK)
        return stick(button == FW_PAD_LSTICK ? "L" : "R", x, y, s, 0, 0);
    return label_cap(pad_name(style, button), x, y, s, FW_RGBA(60, 60, 68, 255),
                     FW_RGBA(150, 150, 160, 255), FW_WHITE);
}

static float arrow_key(int32_t key, float x, float y, float s)
{
    cap(x, y, s, s, FW_RGBA(228, 226, 218, 255), FW_RGBA(110, 108, 104, 255));
    float cx = x + s / 2, cy = y + s / 2, k = s * 0.25f;
    FwColor c = FW_RGBA(40, 40, 44, 255);
    if (key == FW_KEY_UP) fw_fill_triangle(cx, cy - k, cx + k, cy + k * 0.7f, cx - k, cy + k * 0.7f, c);
    if (key == FW_KEY_DOWN) fw_fill_triangle(cx - k, cy - k * 0.7f, cx + k, cy - k * 0.7f, cx, cy + k, c);
    if (key == FW_KEY_LEFT) fw_fill_triangle(cx - k, cy, cx + k * 0.7f, cy - k, cx + k * 0.7f, cy + k, c);
    if (key == FW_KEY_RIGHT) fw_fill_triangle(cx - k * 0.7f, cy - k, cx + k, cy, cx - k * 0.7f, cy + k, c);
    return s;
}

FW_API float FW_CALL fw_prompt_draw_key(int32_t key, float x, float y, float s)
{
    FW_CHECK_INIT(0);
    if (key == FW_KEY_UP || key == FW_KEY_DOWN || key == FW_KEY_LEFT || key == FW_KEY_RIGHT)
        return arrow_key(key, x, y, s);
    return label_cap(fw_key_name(key), x, y, s, FW_RGBA(228, 226, 218, 255), FW_RGBA(110, 108, 104, 255),
                     FW_RGBA(40, 40, 44, 255));
}

static float mouse(int32_t button, float x, float y, float s, int wheel)
{
    float w = (float)(int)(s * 0.75f + 0.5f), half = (float)(int)(w / 2);
    FwColor body = FW_RGBA(228, 226, 218, 255), edge = FW_RGBA(110, 108, 104, 255), lit = FW_RGBA(240, 150, 60, 255);
    cap(x, y, w, s, body, edge);
    if (button == FW_MOUSE_LEFT) fw_fill_rect(x + 1, y + 1, half - 1, s * 0.45f, lit);
    if (button == FW_MOUSE_RIGHT) fw_fill_rect(x + half, y + 1, w - half - 1, s * 0.45f, lit);
    fw_draw_line(x + half, y + 1, x + half, y + s * 0.45f, edge);
    if (button == FW_MOUSE_MIDDLE || wheel) fw_fill_rect(x + half - 1, y + 2, 3, s * 0.3f, lit);
    return w;
}

FW_API float FW_CALL fw_prompt_draw(const char *action, float x, float y, float s)
{
    FW_CHECK_INIT(0);
    Bind b;
    if (!pick(action, &b)) return 0;
    int32_t style = fw_prompt_pad_style();
    switch (b.kind) {
    case 'k': return fw_prompt_draw_key(b.code, x, y, s);
    case 'm': return mouse(b.code, x, y, s, 0);
    case 'w': return mouse(0, x, y, s, 1);
    case 'c': {
        float w = fw_prompt_draw_key(b.mod, x, y, s);
        return w + 2 + mouse(b.code, x + w + 2, y, s, 0);
    }
    case 'p': return fw_prompt_draw_pad_button(b.code, x, y, s);
    case 'a':
        if (b.code >= FW_AXIS_TRIGGER_L)
            return label_cap(trigger_name(style, b.code), x, y, s, FW_RGBA(60, 60, 68, 255),
                             FW_RGBA(150, 150, 160, 255), FW_WHITE);
        return stick(b.code < 2 ? "L" : "R", x, y, s,
                     b.code % 2 == 0 ? (float)b.dir : 0, b.code % 2 == 1 ? (float)b.dir : 0);
    default: return 0;
    }
}

/* ---- Texto con iconos: "{saltar} Saltar" ---------------------------------------- */
static float run_text(const char *text, float x, float y, FwColor color, bool draw)
{
    float h = (float)fw_text_height(P.font), s = h + 4, at = x;
    char buf[256], name[64];
    const char *p = text ? text : "";
    while (*p) {
        size_t n = 0;
        while (*p && *p != '{' && n < sizeof buf - 1) buf[n++] = *p++;
        buf[n] = 0;
        if (n) {
            if (draw) fw_draw_text(P.font, buf, at, y, color);
            at += text_w(buf);
        }
        if (*p != '{') continue;
        const char *end = strchr(p, '}');
        if (!end) { if (draw) fw_draw_text(P.font, p, at, y, color); at += text_w(p); break; }
        size_t len = (size_t)(end - p - 1);
        if (len >= sizeof name) len = sizeof name - 1;
        memcpy(name, p + 1, len);
        name[len] = 0;
        p = end + 1;
        if (draw) at += fw_prompt_draw(name, at, y - 2, s);
        else at += fw_prompt_draw(name, -10000, -10000, s);  /* medir: lo mismo, fuera de vista */
    }
    return at - x;
}

FW_API float FW_CALL fw_prompt_text(const char *text, float x, float y, FwColor color)
{
    FW_CHECK_INIT(0);
    return run_text(text, x, y, color, true);
}

FW_API float FW_CALL fw_prompt_text_width(const char *text)
{
    FW_CHECK_INIT(0);
    return run_text(text, 0, 0, 0, false);
}
