/* fw_action.c - Acciones con nombre sobre la API publica de entrada.
 *
 * SOLID: cada tipo de asignacion es una ESTRATEGIA (funcion en k_sample):
 * agregar un tipo nuevo (p. ej. tactil) = una funcion y una fila, sin tocar
 * el resto (abierto/cerrado). Solo usa fw_is_key_down, fw_pad_axis... (la
 * API publica), nunca el backend (inversion de dependencias).            */
#include "fw_internal.h"
#include <stdio.h>
#include <string.h>

#define MAX_ACTIONS  64
#define MAX_BINDINGS 8
#define NAME_LEN     32
#define PADS         4

enum { B_KEY, B_MOUSE, B_PAD, B_AXIS, B_KINDS };

typedef struct { int32_t kind, code; float dir; } Binding;
typedef struct {
    char    name[NAME_LEN];
    Binding b[MAX_BINDINGS];
    int32_t n;
    float   value;
    bool    down, prev;
} Action;

static Action  A[MAX_ACTIONS];
static int32_t g_count;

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
static float (*const k_sample[B_KINDS])(const Binding *) = { sample_key, sample_mouse, sample_pad, sample_axis };

static void act_after_events(void)
{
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
    }
}

static bool act_init(void) { memset(A, 0, sizeof A); g_count = 0; return true; }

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

static void bind(const char *name, int32_t kind, int32_t code, float dir, const char *fn)
{
    Action *a = find(name, true, fn);
    if (!a) return;
    for (int32_t k = 0; k < a->n; k++)                 /* repetida: no se duplica */
        if (a->b[k].kind == kind && a->b[k].code == code && a->b[k].dir == dir) return;
    if (a->n == MAX_BINDINGS) { fw__set_error("%s: '%s' ya tiene %d asignaciones", fn, name, MAX_BINDINGS); return; }
    a->b[a->n++] = (Binding){ kind, code, dir };
}

FW_API void FW_CALL fw_action_bind_key(const char *n, int32_t key)       { bind(n, B_KEY, key, 0, "fw_action_bind_key"); }
FW_API void FW_CALL fw_action_bind_mouse(const char *n, int32_t button)  { bind(n, B_MOUSE, button, 0, "fw_action_bind_mouse"); }
FW_API void FW_CALL fw_action_bind_pad(const char *n, int32_t button)    { bind(n, B_PAD, button, 0, "fw_action_bind_pad"); }
FW_API void FW_CALL fw_action_bind_axis(const char *n, int32_t axis, float direction)
{
    bind(n, B_AXIS, axis, direction < 0 ? -1.0f : 1.0f, "fw_action_bind_axis");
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

FW_API float FW_CALL fw_action_axis(const char *negative, const char *positive)
{
    return fw_action_value(positive) - fw_action_value(negative);
}
