/* fw_action.c - Acciones con nombre sobre la API publica de entrada.
 *
 * SOLID: cada tipo de asignacion es una ESTRATEGIA (funcion en k_sample):
 * agregar un tipo nuevo (p. ej. tactil) = una funcion y una fila, sin tocar
 * el resto (abierto/cerrado). Solo usa fw_is_key_down, fw_pad_axis... (la
 * API publica), nunca el backend (inversion de dependencias).            */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ACTIONS  64
#define MAX_BINDINGS 8
#define NAME_LEN     32
#define PADS         4

enum { B_KEY, B_MOUSE, B_PAD, B_AXIS, B_WHEEL, B_MOUSE_MOD, B_KINDS };

typedef struct { int32_t kind, code; float dir; int32_t mod; } Binding;
typedef struct {
    char    name[NAME_LEN];
    Binding b[MAX_BINDINGS];
    int32_t n;
    float   value;
    bool    down, prev;
    float   held, held_before;     /* segundos apretada (ahora y el frame anterior) */
    float   last_hold;             /* cuanto duro la ultima vez, al soltarla */
    double  press_at, press_before;  /* cuando se apreto (fw_time) esta vez y la anterior */
} Action;

static Action  A[MAX_ACTIONS];
static int32_t g_count;
static int32_t g_listen = -1;      /* accion esperando una tecla nueva */

static void listen_step(void);

/* ---- Estrategias: cuanto esta "apretada" cada asignacion (0..1) ---------- */
static float sample_key(const Binding *b)   { return fw_is_key_down(b->code) ? 1.0f : 0.0f; }
static float sample_mouse(const Binding *b) { return fw_is_mouse_down(b->code) ? 1.0f : 0.0f; }
static float sample_pad(const Binding *b)
{
    for (int p = 0; p < PADS; p++) if (fw_is_pad_down(p, b->code)) return 1.0f;
    return 0.0f;
}
static float sample_axis(const Binding *b)
{
    float best = 0;
    for (int p = 0; p < PADS; p++) {
        float v = fw_pad_axis(p, b->code) * b->dir;
        if (v > best) best = v;
    }
    return best;
}
static float sample_wheel(const Binding *b) { return fw_mouse_wheel() * b->dir > 0 ? 1.0f : 0.0f; }   /* un frame por muesca */
static float sample_mouse_mod(const Binding *b)
{
    return fw_is_mouse_down(b->code) && fw_is_key_down(b->mod) ? 1.0f : 0.0f;
}
static float (*const k_sample[B_KINDS])(const Binding *) = {
    sample_key, sample_mouse, sample_pad, sample_axis, sample_wheel, sample_mouse_mod
};

static void act_after_events(void)
{
    int32_t caught = -1;
    if (g_listen >= 0) { caught = g_listen; listen_step(); if (g_listen >= 0) caught = -1; }
    for (int32_t i = 0; i < g_count; i++) {
        Action *a = &A[i];
        float v = 0;
        for (int32_t k = 0; k < a->n; k++) {
            float s = k_sample[a->b[k].kind](&a->b[k]);
            if (s > v) v = s;
        }
        a->prev = a->down;
        a->value = v;
        a->down = v >= 0.5f;
        if (i == caught) a->prev = a->down;          /* la tecla recien asignada no cuenta como apretada */
        a->held_before = a->held;
        if (a->down && !a->prev) {                     /* recien apretada */
            a->press_before = a->press_at;
            a->press_at = fw_time();
            a->held = 0;
        } else if (a->down) {
            a->held += fw_delta_unscaled();
        } else if (a->prev) {                          /* recien soltada */
            a->last_hold = a->held;
            a->held = a->held_before = 0;
        }
    }
}

static bool act_init(void) { memset(A, 0, sizeof A); g_count = 0; g_listen = -1; return true; }

static void act_debug_text(char *out, size_t size)
{
    int32_t on = 0;
    for (int32_t i = 0; i < g_count; i++) on += A[i].down;
    snprintf(out, size, "acciones: %d (%d apretadas)", (int)g_count, (int)on);
}

const FwSubsystem fw__action_subsystem = {
    .name = "action",
    .init = act_init,
    .after_events = act_after_events,
    .debug_text = act_debug_text,
};

static Action *find(const char *name, bool create, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    if (!name || !*name) { fw__set_error("%s: accion sin nombre", fn); return NULL; }
    for (int32_t i = 0; i < g_count; i++) if (!strcmp(A[i].name, name)) return &A[i];
    if (!create) return NULL;
    if (g_count == MAX_ACTIONS) { fw__set_error("%s: demasiadas acciones (max %d)", fn, MAX_ACTIONS); return NULL; }
    if (strlen(name) >= NAME_LEN) { fw__set_error("%s: nombre demasiado largo '%s'", fn, name); return NULL; }
    Action *a = &A[g_count++];
    memset(a, 0, sizeof *a);
    strcpy(a->name, name);
    return a;
}

static void bind_mod(const char *name, int32_t kind, int32_t code, float dir, int32_t mod, const char *fn)
{
    Action *a = find(name, true, fn);
    if (!a) return;
    for (int32_t k = 0; k < a->n; k++)                 /* repetida: no se duplica */
        if (a->b[k].kind == kind && a->b[k].code == code && a->b[k].dir == dir && a->b[k].mod == mod) return;
    if (a->n == MAX_BINDINGS) { fw__set_error("%s: '%s' ya tiene %d asignaciones", fn, name, MAX_BINDINGS); return; }
    a->b[a->n++] = (Binding){ kind, code, dir, mod };
}

static void bind(const char *name, int32_t kind, int32_t code, float dir, const char *fn)
{
    bind_mod(name, kind, code, dir, 0, fn);
}

FW_API void FW_CALL fw_action_bind_key(const char *n, int32_t key)       { bind(n, B_KEY, key, 0, "fw_action_bind_key"); }
FW_API void FW_CALL fw_action_bind_mouse(const char *n, int32_t button)  { bind(n, B_MOUSE, button, 0, "fw_action_bind_mouse"); }
FW_API void FW_CALL fw_action_bind_pad(const char *n, int32_t button)    { bind(n, B_PAD, button, 0, "fw_action_bind_pad"); }
FW_API void FW_CALL fw_action_bind_axis(const char *n, int32_t axis, float direction)
{
    bind(n, B_AXIS, axis, direction < 0 ? -1.0f : 1.0f, "fw_action_bind_axis");
}

FW_API void FW_CALL fw_action_bind_wheel(const char *n, float direction)
{
    bind(n, B_WHEEL, 0, direction < 0 ? -1.0f : 1.0f, "fw_action_bind_wheel");
}

FW_API void FW_CALL fw_action_bind_mouse_mod(const char *n, int32_t button, int32_t modifier_key)
{
    bind_mod(n, B_MOUSE_MOD, button, 0, modifier_key, "fw_action_bind_mouse_mod");
}

FW_API void FW_CALL fw_action_clear(const char *name)
{
    Action *a = find(name, false, "fw_action_clear");
    if (a) { a->n = 0; a->value = 0; a->down = a->prev = false; }
}

FW_API int32_t FW_CALL fw_action_binding_count(const char *name) { Action *a = find(name, false, "fw_action_binding_count"); return a ? a->n : 0; }

/* Una accion que no existe simplemente nunca esta apretada (sin error: es comun preguntar antes de asignar). */
FW_API FwBool FW_CALL fw_action_down(const char *n)     { Action *a = find(n, false, "fw_action_down");     return a && a->down; }
FW_API FwBool FW_CALL fw_action_pressed(const char *n)  { Action *a = find(n, false, "fw_action_pressed");  return a && a->down && !a->prev; }
FW_API FwBool FW_CALL fw_action_released(const char *n) { Action *a = find(n, false, "fw_action_released"); return a && !a->down && a->prev; }
FW_API float  FW_CALL fw_action_value(const char *n)    { Action *a = find(n, false, "fw_action_value");    return a ? a->value : 0.0f; }

/* ---- Tiempos: tocar, mantener, doble ------------------------------------------- */
FW_API float FW_CALL fw_action_held_time(const char *n)
{
    Action *a = find(n, false, "fw_action_held_time");
    return a && a->down ? a->held : 0.0f;
}

FW_API FwBool FW_CALL fw_action_held(const char *n, float seconds)
{
    Action *a = find(n, false, "fw_action_held");
    return a && a->down && a->held >= seconds && (a->held_before < seconds || !a->prev);
}

FW_API FwBool FW_CALL fw_action_tapped(const char *n, float max_seconds)
{
    Action *a = find(n, false, "fw_action_tapped");
    return a && !a->down && a->prev && a->last_hold < max_seconds;
}

FW_API FwBool FW_CALL fw_action_double(const char *n, float window_seconds)
{
    Action *a = find(n, false, "fw_action_double");
    return a && a->down && !a->prev && a->press_before > 0 && a->press_at - a->press_before <= window_seconds;
}

FW_API float FW_CALL fw_action_axis(const char *negative, const char *positive)
{
    return fw_action_value(positive) - fw_action_value(negative);
}

/* ---- Cambiar controles --------------------------------------------------- */
FW_API int32_t FW_CALL fw_action_count(void) { FW_CHECK_INIT(0); return g_count; }

FW_API const char *FW_CALL fw_action_name(int32_t index)
{
    FW_CHECK_INIT("");
    return index >= 0 && index < g_count ? A[index].name : "";
}

static const struct { int32_t key; const char *name; } k_keys[] = {
    { FW_KEY_ENTER, "Enter" }, { FW_KEY_ESCAPE, "Esc" }, { FW_KEY_BACKSPACE, "Borrar" },
    { FW_KEY_TAB, "Tab" }, { FW_KEY_SPACE, "Espacio" }, { FW_KEY_MINUS, "-" }, { FW_KEY_EQUALS, "=" },
    { FW_KEY_LEFTBRACKET, "[" }, { FW_KEY_RIGHTBRACKET, "]" }, { FW_KEY_BACKSLASH, "\\" },
    { FW_KEY_SEMICOLON, ";" }, { FW_KEY_APOSTROPHE, "'" }, { FW_KEY_GRAVE, "`" }, { FW_KEY_COMMA, "," },
    { FW_KEY_PERIOD, "." }, { FW_KEY_SLASH, "/" }, { FW_KEY_CAPSLOCK, "Bloq Mayus" },
    { FW_KEY_INSERT, "Insert" }, { FW_KEY_HOME, "Inicio" }, { FW_KEY_PAGEUP, "Re Pag" },
    { FW_KEY_DELETE, "Supr" }, { FW_KEY_END, "Fin" }, { FW_KEY_PAGEDOWN, "Av Pag" },
    { FW_KEY_RIGHT, "Derecha" }, { FW_KEY_LEFT, "Izquierda" }, { FW_KEY_DOWN, "Abajo" }, { FW_KEY_UP, "Arriba" },
    { FW_KEY_KP_DIVIDE, "Num /" }, { FW_KEY_KP_MULTIPLY, "Num *" }, { FW_KEY_KP_MINUS, "Num -" },
    { FW_KEY_KP_PLUS, "Num +" }, { FW_KEY_KP_ENTER, "Num Enter" },
    { FW_KEY_LCTRL, "Ctrl" }, { FW_KEY_LSHIFT, "Shift" }, { FW_KEY_LALT, "Alt" },
    { FW_KEY_RCTRL, "Ctrl der." }, { FW_KEY_RSHIFT, "Shift der." }, { FW_KEY_RALT, "Alt Gr" },
};

static char g_names[8][48];
static int  g_name_i;
static char *name_buf(void) { g_name_i = (g_name_i + 1) % 8; return g_names[g_name_i]; }

FW_API const char *FW_CALL fw_key_name(int32_t key)
{
    char *out = name_buf();
    if (key >= FW_KEY_A && key <= FW_KEY_Z) snprintf(out, 48, "%c", 'A' + (key - FW_KEY_A));
    else if (key >= FW_KEY_1 && key <= FW_KEY_9) snprintf(out, 48, "%c", '1' + (key - FW_KEY_1));
    else if (key == FW_KEY_0) snprintf(out, 48, "0");
    else if (key >= FW_KEY_F1 && key <= FW_KEY_F12) snprintf(out, 48, "F%d", key - FW_KEY_F1 + 1);
    else if (key >= FW_KEY_KP_1 && key <= FW_KEY_KP_9) snprintf(out, 48, "Num %d", key - FW_KEY_KP_1 + 1);
    else if (key == FW_KEY_KP_0) snprintf(out, 48, "Num 0");
    else {
        snprintf(out, 48, "Tecla %d", (int)key);
        for (size_t i = 0; i < sizeof k_keys / sizeof k_keys[0]; i++)
            if (k_keys[i].key == key) { snprintf(out, 48, "%s", k_keys[i].name); break; }
    }
    return out;
}

FW_API const char *FW_CALL fw_mouse_button_name(int32_t button)
{
    static const char *names[] = { "", "Clic izq.", "Clic medio", "Clic der.", "Mouse atras", "Mouse adelante" };
    if (button >= 1 && button <= 5) return names[button];
    char *out = name_buf();
    snprintf(out, 48, "Mouse %d", (int)button);
    return out;
}

FW_API const char *FW_CALL fw_pad_button_name(int32_t button)
{
    static const char *names[] = { "Pad A", "Pad B", "Pad X", "Pad Y", "Pad Back", "Pad Guia", "Pad Start",
                                   "Pad L3", "Pad R3", "Pad LB", "Pad RB", "Pad arriba", "Pad abajo",
                                   "Pad izquierda", "Pad derecha" };
    if (button >= 0 && button < (int32_t)(sizeof names / sizeof names[0])) return names[button];
    char *out = name_buf();
    snprintf(out, 48, "Pad %d", (int)button);
    return out;
}

FW_API const char *FW_CALL fw_action_binding_name(const char *action, int32_t index)
{
    Action *a = find(action, false, "fw_action_binding_name");
    if (!a || index < 0 || index >= a->n) return "";
    const Binding *b = &a->b[index];
    char *out;
    switch (b->kind) {
    case B_KEY:   return fw_key_name(b->code);
    case B_MOUSE: return fw_mouse_button_name(b->code);
    case B_PAD:   return fw_pad_button_name(b->code);
    case B_AXIS:
        out = name_buf();
        snprintf(out, 48, "Stick %s %s", b->code == FW_AXIS_LEFT_X || b->code == FW_AXIS_LEFT_Y ? "izq." :
                 b->code == FW_AXIS_RIGHT_X || b->code == FW_AXIS_RIGHT_Y ? "der." : "gatillo",
                 b->code == FW_AXIS_LEFT_X || b->code == FW_AXIS_RIGHT_X ? (b->dir > 0 ? "derecha" : "izquierda")
                 : b->code == FW_AXIS_LEFT_Y || b->code == FW_AXIS_RIGHT_Y ? (b->dir > 0 ? "abajo" : "arriba") : "");
        return out;
    case B_WHEEL: return b->dir > 0 ? "Rueda arriba" : "Rueda abajo";
    case B_MOUSE_MOD:
        out = name_buf();
        snprintf(out, 48, "%s+%s", fw_key_name(b->mod), fw_mouse_button_name(b->code));
        return out;
    default: return "";
    }
}

FW_API const char *FW_CALL fw_action_get_bindings(const char *action)
{
    static char out[4][160];
    static int oi;
    char *s = out[oi = (oi + 1) % 4];
    s[0] = 0;
    Action *a = find(action, false, "fw_action_get_bindings");
    if (!a) return s;
    size_t len = 0;
    for (int32_t k = 0; k < a->n && len < sizeof out[0] - 24; k++) {
        const Binding *b = &a->b[k];
        const char *sep = len ? " " : "";
        int w = 0;
        switch (b->kind) {
        case B_KEY:   w = snprintf(s + len, sizeof out[0] - len, "%sk%d", sep, (int)b->code); break;
        case B_MOUSE: w = snprintf(s + len, sizeof out[0] - len, "%sm%d", sep, (int)b->code); break;
        case B_PAD:   w = snprintf(s + len, sizeof out[0] - len, "%sp%d", sep, (int)b->code); break;
        case B_AXIS:  w = snprintf(s + len, sizeof out[0] - len, "%sa%d%c", sep, (int)b->code, b->dir > 0 ? '+' : '-'); break;
        case B_WHEEL: w = snprintf(s + len, sizeof out[0] - len, "%sw%c", sep, b->dir > 0 ? '+' : '-'); break;
        case B_MOUSE_MOD: w = snprintf(s + len, sizeof out[0] - len, "%sc%d:%d", sep, (int)b->code, (int)b->mod); break;
        default: break;
        }
        if (w > 0) len += (size_t)w;
    }
    return s;
}

FW_API FwBool FW_CALL fw_action_set_bindings(const char *action, const char *text)
{
    if (!find(action, true, "fw_action_set_bindings")) return FW_FALSE;
    Binding got[MAX_BINDINGS];
    int32_t n = 0;
    const char *p = text ? text : "";
    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;
        if (n == MAX_BINDINGS) { fw__set_error("fw_action_set_bindings: mas de %d", MAX_BINDINGS); return FW_FALSE; }
        char kind = *p++;
        char *end = (char *)p;
        long code = 0, mod = 0;
        float dir = 0;
        if (kind != 'w') { code = strtol(p, &end, 10); if (end == p) goto bad; }
        if (kind == 'a' || kind == 'w') {
            if (*end != '+' && *end != '-') goto bad;
            dir = *end == '+' ? 1.0f : -1.0f;
            end++;
        }
        if (kind == 'c') {
            if (*end != ':') goto bad;
            const char *q = end + 1;
            mod = strtol(q, &end, 10);
            if (end == q) goto bad;
        }
        int32_t k = kind == 'k' ? B_KEY : kind == 'm' ? B_MOUSE : kind == 'p' ? B_PAD : kind == 'a' ? B_AXIS
                  : kind == 'w' ? B_WHEEL : kind == 'c' ? B_MOUSE_MOD : -1;
        if (k < 0 || (*end && *end != ' ')) goto bad;
        got[n++] = (Binding){ k, (int32_t)code, dir, (int32_t)mod };
        p = end;
    }
    Action *a = find(action, false, "fw_action_set_bindings");
    memcpy(a->b, got, sizeof(Binding) * (size_t)n);
    a->n = n;
    return FW_TRUE;
bad:
    fw__set_error("fw_action_set_bindings: no entiendo '%s'", text);
    return FW_FALSE;
}

FW_API void FW_CALL fw_action_listen(const char *action)
{
    Action *a = find(action, false, "fw_action_listen");
    if (!a) { if (fw__ctx.initialized) fw__set_error("fw_action_listen: no existe la accion '%s'", action ? action : ""); return; }
    g_listen = (int32_t)(a - A);
}

FW_API const char *FW_CALL fw_action_listening(void)
{
    FW_CHECK_INIT("");
    return g_listen >= 0 ? A[g_listen].name : "";
}

FW_API void FW_CALL fw_action_listen_cancel(void) { g_listen = -1; }

/* Saca las asignaciones de una familia (teclado/mouse o joystick) y pone la nueva */
static void replace_family(Action *a, bool pad, Binding nb)
{
    int32_t w = 0;
    for (int32_t k = 0; k < a->n; k++) {
        bool is_pad = a->b[k].kind == B_PAD || a->b[k].kind == B_AXIS;
        if (is_pad != pad) a->b[w++] = a->b[k];
    }
    a->n = w;
    if (a->n < MAX_BINDINGS) a->b[a->n++] = nb;
}

static void listen_step(void)
{
    Action *a = &A[g_listen];
    int32_t key = fw_last_key_pressed();
    if (key == FW_KEY_ESCAPE) { g_listen = -1; return; }
    if (key != FW_KEY_UNKNOWN) { replace_family(a, false, (Binding){ B_KEY, key, 0, 0 }); g_listen = -1; return; }
    for (int32_t m = FW_MOUSE_LEFT; m <= FW_MOUSE_X2; m++)
        if (fw_was_mouse_pressed(m)) { replace_family(a, false, (Binding){ B_MOUSE, m, 0, 0 }); g_listen = -1; return; }
    for (int32_t p = 0; p < PADS; p++)
        for (int32_t btn = 0; btn <= FW_PAD_DPAD_RIGHT; btn++)
            if (fw_was_pad_pressed(p, btn)) { replace_family(a, true, (Binding){ B_PAD, btn, 0, 0 }); g_listen = -1; return; }
}
