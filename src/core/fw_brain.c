/* fw_brain.c - Maquinas de estados con condiciones en texto (fw_brain.h).
 * Las condiciones las evalua fw_expr.c, el mismo que usan los dialogos.  */
#include "fw_internal.h"
#include "fw_handles.h"
#include "fw_expr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN 32

typedef struct Transition {
    char  from[NAME_LEN], to[NAME_LEN];
    char *condition;
} Transition;

typedef struct Brain {
    char        state[NAME_LEN], previous[NAME_LEN];
    float       time;
    bool        entered;
    FwData      vars;
    Transition *list;
    int32_t     count, cap;
} Brain;

static FwPool g_brains;

static void free_brain(void *p)
{
    Brain *b = p;
    for (int32_t i = 0; i < b->count; i++) free(b->list[i].condition);
    free(b->list);
    fw_data_free(b->vars);
    free(b);
}

static bool br_init(void) { fw__pool_init(&g_brains); return true; }
static void br_shutdown(void) { fw__pool_clear(&g_brains, free_brain); }
static void br_debug_text(char *out, size_t size) { snprintf(out, size, "cerebros: %u", (unsigned)fw__pool_live_count(&g_brains)); }

const FwSubsystem fw__brain_subsystem = {
    .name = "brain",
    .init = br_init,
    .shutdown = br_shutdown,
    .debug_text = br_debug_text,
};

static Brain *get(FwBrain h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Brain *b = fw__pool_get(&g_brains, h);
    if (!b) fw__set_error("%s: cerebro invalido (%u)", fn, (unsigned)h);
    return b;
}

static bool good_name(const char *s, const char *fn)
{
    if (s && *s && strlen(s) < NAME_LEN) return true;
    fw__set_error("%s: nombre de estado vacio o de mas de %d letras", fn, NAME_LEN - 1);
    return false;
}

static void change(Brain *b, const char *state)
{
    snprintf(b->previous, sizeof b->previous, "%s", b->state);
    snprintf(b->state, sizeof b->state, "%s", state);
    b->time = 0;
    b->entered = true;
    fw_data_set_number(b->vars, "time", 0);
}

FW_API FwBrain FW_CALL fw_brain_create(const char *initial_state)
{
    FW_CHECK_INIT(FW_NONE);
    if (!good_name(initial_state, "fw_brain_create")) return FW_NONE;
    Brain *b = calloc(1, sizeof *b);
    if (!b) { fw__set_error("fw_brain_create: sin memoria"); return FW_NONE; }
    b->vars = fw_data_create();
    snprintf(b->state, sizeof b->state, "%s", initial_state);
    b->entered = true;                          /* el primer frame tambien "entra" */
    fw_data_set_number(b->vars, "time", 0);
    fw_data_set_number(b->vars, "random", 0);
    FwBrain h = fw__pool_add(&g_brains, b);
    if (!h) { free_brain(b); fw__set_error("fw_brain_create: demasiados"); }
    return h;
}

FW_API void FW_CALL fw_brain_free(FwBrain brain)
{
    if (!fw__ctx.initialized) return;
    Brain *b = fw__pool_remove(&g_brains, brain);
    if (b) free_brain(b);
}

FW_API FwBool FW_CALL fw_brain_add_transition(FwBrain brain, const char *from, const char *to,
                                              const char *condition)
{
    Brain *b = get(brain, "fw_brain_add_transition");
    if (!b || !good_name(from, "fw_brain_add_transition") || !good_name(to, "fw_brain_add_transition"))
        return FW_FALSE;
    char why[160] = "";
    FwData scratch = fw_data_create();           /* solo para ver si esta bien escrita */
    fw__expr_test(scratch, condition, why, sizeof why);
    fw_data_free(scratch);
    if (why[0]) { fw__set_error("fw_brain_add_transition: %s", why); return FW_FALSE; }
    if (b->count == b->cap) {
        int32_t cap = b->cap ? b->cap * 2 : 8;
        Transition *n = realloc(b->list, (size_t)cap * sizeof *n);
        if (!n) { fw__set_error("fw_brain_add_transition: sin memoria"); return FW_FALSE; }
        b->list = n;
        b->cap = cap;
    }
    Transition *t = &b->list[b->count];
    snprintf(t->from, sizeof t->from, "%s", from);
    snprintf(t->to, sizeof t->to, "%s", to);
    size_t len = condition ? strlen(condition) : 0;
    t->condition = malloc(len + 1);
    if (!t->condition) { fw__set_error("fw_brain_add_transition: sin memoria"); return FW_FALSE; }
    memcpy(t->condition, condition ? condition : "", len + 1);
    b->count++;
    return FW_TRUE;
}

FW_API void FW_CALL fw_brain_set_number(FwBrain brain, const char *name, double value)
{
    Brain *b = get(brain, "fw_brain_set_number");
    if (b && name) fw_data_set_number(b->vars, name, value);
}

FW_API void FW_CALL fw_brain_set_bool(FwBrain brain, const char *name, FwBool value)
{
    Brain *b = get(brain, "fw_brain_set_bool");
    if (b && name) fw_data_set_bool(b->vars, name, value);
}

FW_API double FW_CALL fw_brain_number(FwBrain brain, const char *name)
{
    Brain *b = get(brain, "fw_brain_number");
    if (!b || !name) return 0;
    if (fw_data_type(b->vars, name) == FW_DATA_BOOL) return fw_data_get_bool(b->vars, name, FW_FALSE) ? 1 : 0;
    return fw_data_get_number(b->vars, name, 0);
}

FW_API FwData FW_CALL fw_brain_data(FwBrain brain)
{
    Brain *b = get(brain, "fw_brain_data");
    return b ? b->vars : FW_NONE;
}

FW_API void FW_CALL fw_brain_update(FwBrain brain, float dt)
{
    Brain *b = get(brain, "fw_brain_update");
    if (!b) return;
    b->entered = false;
    b->time += dt > 0 ? dt : 0;
    fw_data_set_number(b->vars, "time", b->time);
    fw_data_set_number(b->vars, "random", fw_random_float(0, 1));
    for (int32_t i = 0; i < b->count; i++) {
        Transition *t = &b->list[i];
        bool any = strcmp(t->from, "*") == 0;
        if (!any && strcmp(t->from, b->state) != 0) continue;
        if (any && strcmp(t->to, b->state) == 0) continue;          /* ya esta ahi */
        if (!fw__expr_test(b->vars, t->condition, NULL, 0)) continue;
        change(b, t->to);
        return;
    }
}

FW_API void FW_CALL fw_brain_go(FwBrain brain, const char *state)
{
    Brain *b = get(brain, "fw_brain_go");
    if (b && good_name(state, "fw_brain_go")) change(b, state);
}

FW_API const char *FW_CALL fw_brain_state(FwBrain brain)
{
    Brain *b = get(brain, "fw_brain_state");
    return b ? b->state : "";
}

FW_API const char *FW_CALL fw_brain_previous(FwBrain brain)
{
    Brain *b = get(brain, "fw_brain_previous");
    return b ? b->previous : "";
}

FW_API FwBool FW_CALL fw_brain_is(FwBrain brain, const char *state)
{
    Brain *b = get(brain, "fw_brain_is");
    return b && state && strcmp(b->state, state) == 0;
}

FW_API FwBool FW_CALL fw_brain_entered(FwBrain brain)
{
    Brain *b = get(brain, "fw_brain_entered");
    return b && b->entered;
}

FW_API float FW_CALL fw_brain_time(FwBrain brain)
{
    Brain *b = get(brain, "fw_brain_time");
    return b ? b->time : 0.0f;
}
