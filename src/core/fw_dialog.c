/* fw_dialog.c - Conversaciones: nodos, opciones, condiciones y acciones (fw_dialog.h).
 * Solo la logica: la caja y la entrada estan en fw_dialog_ui.c. */
#include "fw_internal.h"
#include "fw_handles.h"
#include "fw_dialog_internal.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FwPool g_pool;

/* ---- Memoria ---------------------------------------------------------------------- */
static char *dup_text(const char *s)
{
    if (!s) s = "";
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

static void free_node(Node *n)
{
    free(n->speaker); free(n->text); free(n->actions);
    for (int32_t i = 0; i < n->nchoices; i++) {
        free(n->choices[i].text); free(n->choices[i].to);
        free(n->choices[i].condition); free(n->choices[i].actions);
    }
    for (int32_t i = 0; i < n->nnext; i++) { free(n->next[i].to); free(n->next[i].condition); }
    free(n->choices); free(n->next);
    memset(n, 0, sizeof *n);
}

static void free_dialog(void *p)
{
    Dialog *d = p;
    for (int32_t i = 0; i < d->nnodes; i++) free_node(&d->nodes[i]);
    free(d->nodes);
    free(d->full);
    if (d->own_vars) fw_data_free(d->vars);
    free(d);
}

static bool grow(void **arr, int32_t *cap, int32_t need, size_t size)
{
    if (need <= *cap) return true;
    int32_t c = *cap ? *cap * 2 : 8;
    while (c < need) c *= 2;
    void *n = realloc(*arr, (size_t)c * size);
    if (!n) return false;
    *arr = n;
    *cap = c;
    return true;
}

/* ---- Subsistema ------------------------------------------------------------------- */
static void tick(void *item, void *ud)
{
    Dialog *d = item;
    if (d->current < 0 || d->speed <= 0) return;
    d->shown += d->speed * *(float *)ud;
}

static bool dl_init(void) { fw__pool_init(&g_pool); fw__dialog_ui_reset(); return true; }
static void dl_shutdown(void) { fw__pool_clear(&g_pool, free_dialog); }
static void dl_begin_frame(void) { float dt = fw_delta(); fw__pool_each(&g_pool, tick, &dt); }
static void dl_debug_text(char *out, size_t size) { snprintf(out, size, "dialogos: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__dialog_subsystem = {
    .name = "dialog",
    .init = dl_init,
    .shutdown = dl_shutdown,
    .begin_frame = dl_begin_frame,
    .debug_text = dl_debug_text,
};

Dialog *fw__dialog_get(FwDialog h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Dialog *d = fw__pool_get(&g_pool, h);
    if (!d) fw__set_error("%s: dialogo invalido (%u)", fn, (unsigned)h);
    return d;
}

FW_API FwDialog FW_CALL fw_dialog_create(void)
{
    FW_CHECK_INIT(FW_NONE);
    Dialog *d = calloc(1, sizeof *d);
    if (!d) { fw__set_error("fw_dialog_create: sin memoria"); return FW_NONE; }
    d->vars = fw_data_create();
    d->own_vars = true;
    d->current = -1;
    d->speed = 45;
    FwDialog h = fw__pool_add(&g_pool, d);
    if (!h) { free_dialog(d); fw__set_error("fw_dialog_create: demasiados"); }
    return h;
}

FW_API void FW_CALL fw_dialog_free(FwDialog dialog)
{
    if (!fw__ctx.initialized) return;
    Dialog *d = fw__pool_remove(&g_pool, dialog);
    if (d) free_dialog(d);
}

/* ---- Expresiones ------------------------------------------------------------------ *
 * Un analizador chico, sin memoria dinamica. 'apply' en false solo revisa
 * que este bien escrito (fw_dialog_check_all).                                       */
typedef enum { V_NONE, V_NUM, V_TEXT, V_BOOL } VKind;
typedef struct { VKind kind; double num; char text[128]; } Value;

typedef struct {
    Dialog     *d;
    const char *s, *start;
    bool        ok;
    char        error[96];
} Parser;

static void fail(Parser *p, const char *why)
{
    if (!p->ok) return;
    p->ok = false;
    snprintf(p->error, sizeof p->error, "%s (en la letra %d)", why, (int)(p->s - p->start) + 1);
}

static void spaces(Parser *p) { while (*p->s == ' ' || *p->s == '\t' || *p->s == '\n' || *p->s == '\r') p->s++; }

static bool eat(Parser *p, const char *op)
{
    spaces(p);
    size_t n = strlen(op);
    if (strncmp(p->s, op, n) != 0) return false;
    p->s += n;
    return true;
}

static bool name_char(char c) { return isalnum((unsigned char)c) || c == '_' || c == '.' || c == '[' || c == ']'; }

/* Un nombre de variable (camino de FwData) */
static bool read_name(Parser *p, char *out, size_t size)
{
    spaces(p);
    size_t n = 0;
    if (!(isalpha((unsigned char)*p->s) || *p->s == '_')) return false;
    while (name_char(*p->s)) {
        if (n + 1 < size) out[n++] = *p->s;
        p->s++;
    }
    out[n] = 0;
    return true;
}

static void read_variable(Dialog *d, const char *name, Value *v)
{
    switch (fw_data_type(d->vars, name)) {
    case FW_DATA_NUMBER: v->kind = V_NUM; v->num = fw_data_get_number(d->vars, name, 0); break;
    case FW_DATA_BOOL:   v->kind = V_BOOL; v->num = fw_data_get_bool(d->vars, name, FW_FALSE) ? 1 : 0; break;
    case FW_DATA_TEXT:   v->kind = V_TEXT; snprintf(v->text, sizeof v->text, "%s", fw_data_get_text(d->vars, name, "")); break;
    default:             v->kind = V_NONE; v->num = 0; v->text[0] = 0; break;
    }
}

/* numero | 'texto' | true | false | variable */
static void value(Parser *p, Value *v)
{
    spaces(p);
    memset(v, 0, sizeof *v);
    const char *c = p->s;
    if (*c == '\'' || *c == '"') {
        char quote = *c++;
        size_t n = 0;
        while (*c && *c != quote) { if (n + 1 < sizeof v->text) v->text[n++] = *c; c++; }
        if (*c != quote) { fail(p, "falta cerrar las comillas"); return; }
        v->text[n] = 0;
        v->kind = V_TEXT;
        p->s = c + 1;
        return;
    }
    if (isdigit((unsigned char)*c) || ((*c == '-' || *c == '.') && isdigit((unsigned char)c[1]))) {
        char *end;
        v->num = strtod(c, &end);
        v->kind = V_NUM;
        p->s = end;
        return;
    }
    char name[96];
    if (!read_name(p, name, sizeof name)) { fail(p, "se esperaba un valor"); return; }
    if (strcmp(name, "true") == 0)  { v->kind = V_BOOL; v->num = 1; return; }
    if (strcmp(name, "false") == 0) { v->kind = V_BOOL; v->num = 0; return; }
    read_variable(p->d, name, v);
}

static bool truthy(const Value *v)
{
    if (v->kind == V_TEXT) return v->text[0] != 0;
    return v->num != 0;
}

static int compare(const Value *a, const Value *b)
{
    bool text = a->kind == V_TEXT || b->kind == V_TEXT;
    if (!text) return (a->num > b->num) - (a->num < b->num);
    return strcmp(a->kind == V_TEXT ? a->text : "", b->kind == V_TEXT ? b->text : "");
}

static bool or_expr(Parser *p);

static bool unary(Parser *p)
{
    if (eat(p, "!") ) return !unary(p);
    if (eat(p, "(")) {
        bool r = or_expr(p);
        if (!eat(p, ")")) fail(p, "falta cerrar el parentesis");
        return r;
    }
    Value a, b;
    value(p, &a);
    static const char *const OPS[] = { "==", "!=", "<=", ">=", "<", ">" };
    for (int i = 0; i < 6; i++) {
        if (!eat(p, OPS[i])) continue;
        value(p, &b);
        int c = compare(&a, &b);
        switch (i) {
        case 0: return c == 0;
        case 1: return c != 0;
        case 2: return c <= 0;
        case 3: return c >= 0;
        case 4: return c < 0;
        default: return c > 0;
        }
    }
    return truthy(&a);
}

static bool and_expr(Parser *p)
{
    bool r = unary(p);
    while (eat(p, "&&")) { bool b = unary(p); r = r && b; }
    return r;
}

static bool or_expr(Parser *p)
{
    bool r = and_expr(p);
    while (eat(p, "||")) { bool b = and_expr(p); r = r || b; }
    return r;
}

/* Evalua una condicion. Vacia = se cumple. Mal escrita = no se cumple (y avisa). */
static bool test(Dialog *d, const char *cond, char *error, size_t size)
{
    if (!cond || !*cond) return true;
    Parser p = { d, cond, cond, true, "" };
    bool r = or_expr(&p);
    spaces(&p);
    if (p.ok && *p.s) fail(&p, "sobra texto");
    if (!p.ok) {
        if (error) snprintf(error, size, "condicion '%s': %s", cond, p.error);
        return false;
    }
    return r;
}

static void push_event(Dialog *d, const char *name)
{
    if (d->nevents == DIALOG_MAX_EVENTS) return;
    int32_t at = (d->first_event + d->nevents) % DIALOG_MAX_EVENTS;
    snprintf(d->events[at], sizeof d->events[at], "%s", name);
    d->nevents++;
}

/* Ejecuta (o solo revisa, si !apply) acciones separadas con ; */
static bool run(Dialog *d, const char *actions, bool apply, char *error, size_t size)
{
    if (!actions || !*actions) return true;
    Parser p = { d, actions, actions, true, "" };
    while (p.ok) {
        spaces(&p);
        if (!*p.s) break;
        if (*p.s == ';') { p.s++; continue; }
        char name[96];
        if (!read_name(&p, name, sizeof name)) { fail(&p, "se esperaba una variable o 'emit'"); break; }
        if (strcmp(name, "emit") == 0) {
            char event[DIALOG_EVENT_LEN];
            if (!read_name(&p, event, sizeof event)) { fail(&p, "falta el nombre del evento"); break; }
            if (apply) push_event(d, event);
        } else if (eat(&p, "+=") || eat(&p, "-=")) {
            bool minus = p.s[-2] == '-';
            Value v;
            value(&p, &v);
            if (p.ok && v.kind != V_NUM) fail(&p, "+= y -= van con numeros");
            if (p.ok && apply) {
                double now = fw_data_get_number(d->vars, name, 0);
                fw_data_set_number(d->vars, name, minus ? now - v.num : now + v.num);
            }
        } else if (eat(&p, "=")) {
            Value v;
            value(&p, &v);
            if (p.ok && apply) {
                if (v.kind == V_TEXT)      fw_data_set_text(d->vars, name, v.text);
                else if (v.kind == V_BOOL) fw_data_set_bool(d->vars, name, v.num != 0);
                else if (v.kind == V_NUM)  fw_data_set_number(d->vars, name, v.num);
                else                       fw_data_remove(d->vars, name);
            }
        } else {
            fail(&p, "se esperaba =, += o -=");
        }
        spaces(&p);
        if (p.ok && *p.s && *p.s != ';') fail(&p, "falta ';' entre acciones");
    }
    if (!p.ok && error) snprintf(error, size, "acciones '%s': %s", actions, p.error);
    return p.ok;
}

/* {x} -> valor de x */
static char *interpolate(Dialog *d, const char *text)
{
    size_t cap = strlen(text) + 64, n = 0;
    char *out = malloc(cap);
    if (!out) return NULL;
    for (const char *c = text; *c; ) {
        char piece[160];
        const char *add = NULL;
        size_t len = 0;
        const char *close = *c == '{' ? strchr(c, '}') : NULL;
        if (close && close - c - 1 < 96) {
            char name[96];
            memcpy(name, c + 1, (size_t)(close - c - 1));
            name[close - c - 1] = 0;
            Value v;
            read_variable(d, name, &v);
            if (v.kind == V_TEXT)      snprintf(piece, sizeof piece, "%s", v.text);
            else if (v.kind == V_BOOL) snprintf(piece, sizeof piece, "%s", v.num ? "si" : "no");
            else                       snprintf(piece, sizeof piece, "%.10g", v.num);
            add = piece;
            len = strlen(piece);
            c = close + 1;
        } else {
            add = c;
            len = 1;
            c++;
        }
        if (n + len + 1 > cap) {
            cap = (n + len + 1) * 2;
            char *bigger = realloc(out, cap);
            if (!bigger) { free(out); return NULL; }
            out = bigger;
        }
        memcpy(out + n, add, len);
        n += len;
    }
    out[n] = 0;
    return out;
}

/* ---- Contenido -------------------------------------------------------------------- */
static int32_t find(const Dialog *d, const char *id)
{
    if (!id) return -1;
    for (int32_t i = 0; i < d->nnodes; i++)
        if (strcmp(d->nodes[i].id, id) == 0) return i;
    return -1;
}

static Node *node_for(Dialog *d, const char *id, const char *fn)
{
    int32_t i = find(d, id);
    if (i < 0) fw__set_error("%s: no hay un nodo '%s'", fn, id ? id : "");
    return i < 0 ? NULL : &d->nodes[i];
}

FW_API void FW_CALL fw_dialog_add_node(FwDialog dialog, const char *node, const char *speaker,
                                       const char *text)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_add_node");
    if (!d) return;
    if (!node || !*node || strlen(node) >= DIALOG_ID_LEN) {
        fw__set_error("fw_dialog_add_node: nombre de nodo vacio o de mas de %d letras", DIALOG_ID_LEN - 1);
        return;
    }
    int32_t i = find(d, node);
    if (i >= 0) {
        if (d->current == i) d->current = -1;      /* lo cambian mientras se muestra */
        free_node(&d->nodes[i]);
    } else {
        if (!grow((void **)&d->nodes, &d->capnodes, d->nnodes + 1, sizeof *d->nodes)) { fw__set_error("fw_dialog_add_node: sin memoria"); return; }
        i = d->nnodes++;
        memset(&d->nodes[i], 0, sizeof d->nodes[i]);
    }
    Node *n = &d->nodes[i];
    snprintf(n->id, sizeof n->id, "%s", node);
    n->speaker = dup_text(speaker);
    n->text = dup_text(text);
    n->actions = dup_text("");
}

FW_API void FW_CALL fw_dialog_add_choice(FwDialog dialog, const char *node, const char *text,
                                         const char *to, const char *condition, const char *actions)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_add_choice");
    Node *n = d ? node_for(d, node, "fw_dialog_add_choice") : NULL;
    if (!n) return;
    if (!grow((void **)&n->choices, &n->capchoices, n->nchoices + 1, sizeof *n->choices)) { fw__set_error("fw_dialog_add_choice: sin memoria"); return; }
    Choice *c = &n->choices[n->nchoices++];
    c->text = dup_text(text);
    c->to = dup_text(to);
    c->condition = dup_text(condition);
    c->actions = dup_text(actions);
}

FW_API void FW_CALL fw_dialog_add_next(FwDialog dialog, const char *node, const char *to, const char *condition)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_add_next");
    Node *n = d ? node_for(d, node, "fw_dialog_add_next") : NULL;
    if (!n) return;
    if (!grow((void **)&n->next, &n->capnext, n->nnext + 1, sizeof *n->next)) { fw__set_error("fw_dialog_add_next: sin memoria"); return; }
    Jump *j = &n->next[n->nnext++];
    j->to = dup_text(to);
    j->condition = dup_text(condition);
}

FW_API void FW_CALL fw_dialog_set_actions(FwDialog dialog, const char *node, const char *actions)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_set_actions");
    Node *n = d ? node_for(d, node, "fw_dialog_set_actions") : NULL;
    if (!n) return;
    free(n->actions);
    n->actions = dup_text(actions);
}

FW_API FwBool FW_CALL fw_dialog_has_node(FwDialog dialog, const char *node)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_has_node");
    return d && find(d, node) >= 0;
}

FW_API FwBool FW_CALL fw_dialog_load(FwDialog dialog, FwData data, const char *path)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_load");
    if (!d) return FW_FALSE;
    if (!path) path = "";
    if (fw_data_type(data, path) != FW_DATA_OBJECT) {
        fw__set_error("fw_dialog_load: en '%s' no hay un objeto con nodos", path);
        return FW_FALSE;
    }
    char base[256], k[400], ids[DIALOG_ID_LEN];
    snprintf(base, sizeof base, "%s%s", path, *path ? "." : "");
    for (int32_t i = 0, n = fw_data_count(data, path); i < n; i++) {
        snprintf(ids, sizeof ids, "%s", fw_data_key(data, path, i));
        const char *id = ids;
        #define FIELD(name) (snprintf(k, sizeof k, "%s%s.%s", base, id, name), k)
        char speaker[128];
        snprintf(speaker, sizeof speaker, "%s", fw_data_get_text(data, FIELD("speaker"), ""));
        fw_dialog_add_node(dialog, id, speaker, fw_data_get_text(data, FIELD("text"), ""));
        if (!fw_dialog_has_node(dialog, id)) return FW_FALSE;
        fw_dialog_set_actions(dialog, id, fw_data_get_text(data, FIELD("do"), ""));
        FIELD("next");
        if (fw_data_type(data, k) == FW_DATA_TEXT) fw_dialog_add_next(dialog, id, fw_data_get_text(data, k, ""), "");
        for (int32_t j = 0, m = fw_data_type(data, k) == FW_DATA_LIST ? fw_data_count(data, k) : 0; j < m; j++) {
            char to[128], cond[512];
            snprintf(k, sizeof k, "%s%s.next[%d].to", base, id, (int)j);  snprintf(to, sizeof to, "%s", fw_data_get_text(data, k, ""));
            snprintf(k, sizeof k, "%s%s.next[%d].if", base, id, (int)j);  snprintf(cond, sizeof cond, "%s", fw_data_get_text(data, k, ""));
            fw_dialog_add_next(dialog, id, to, cond);
            FIELD("next");
        }
        FIELD("choices");
        for (int32_t j = 0, m = fw_data_count(data, k); j < m; j++) {
            char text[512], to[128], cond[512], actions[512];
            snprintf(k, sizeof k, "%s%s.choices[%d].text", base, id, (int)j); snprintf(text, sizeof text, "%s", fw_data_get_text(data, k, ""));
            snprintf(k, sizeof k, "%s%s.choices[%d].to", base, id, (int)j);   snprintf(to, sizeof to, "%s", fw_data_get_text(data, k, ""));
            snprintf(k, sizeof k, "%s%s.choices[%d].if", base, id, (int)j);   snprintf(cond, sizeof cond, "%s", fw_data_get_text(data, k, ""));
            snprintf(k, sizeof k, "%s%s.choices[%d].do", base, id, (int)j);   snprintf(actions, sizeof actions, "%s", fw_data_get_text(data, k, ""));
            fw_dialog_add_choice(dialog, id, text, to, cond, actions);
            FIELD("choices");
        }
        #undef FIELD
    }
    return FW_TRUE;
}

FW_API int32_t FW_CALL fw_dialog_check_all(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_check_all");
    if (!d) return 0;
    int32_t problems = 0;
    char first[400] = "", why[240];
    #define PROBLEM(...) do { if (!problems++) snprintf(first, sizeof first, __VA_ARGS__); } while (0)
    for (int32_t i = 0; i < d->nnodes; i++) {
        const Node *n = &d->nodes[i];
        why[0] = 0;
        if (!run(d, n->actions, false, why, sizeof why)) PROBLEM("nodo '%s': %s", n->id, why);
        for (int32_t j = 0; j < n->nnext; j++) {
            if (*n->next[j].to && find(d, n->next[j].to) < 0) PROBLEM("nodo '%s': sigue en '%s', que no existe", n->id, n->next[j].to);
            why[0] = 0;
            test(d, n->next[j].condition, why, sizeof why);
            if (why[0]) PROBLEM("nodo '%s': %s", n->id, why);
        }
        for (int32_t j = 0; j < n->nchoices; j++) {
            const Choice *c = &n->choices[j];
            if (*c->to && find(d, c->to) < 0) PROBLEM("nodo '%s', opcion %d: va a '%s', que no existe", n->id, (int)j + 1, c->to);
            why[0] = 0;
            test(d, c->condition, why, sizeof why);
            if (why[0]) PROBLEM("nodo '%s', opcion %d: %s", n->id, (int)j + 1, why);
            why[0] = 0;
            if (!run(d, c->actions, false, why, sizeof why)) PROBLEM("nodo '%s', opcion %d: %s", n->id, (int)j + 1, why);
        }
    }
    #undef PROBLEM
    if (problems) fw__set_error("fw_dialog_check_all: %s", first);
    return problems;
}

/* ---- Variables -------------------------------------------------------------------- */
FW_API FwData FW_CALL fw_dialog_variables(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_variables");
    return d ? d->vars : FW_NONE;
}

FW_API void FW_CALL fw_dialog_set_variables(FwDialog dialog, FwData variables)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_set_variables");
    if (!d) return;
    if (fw_data_type(variables, "") == FW_DATA_NONE) { fw__set_error("fw_dialog_set_variables: datos invalidos"); return; }
    if (d->own_vars) fw_data_free(d->vars);
    d->vars = variables;
    d->own_vars = false;
}

FW_API FwBool FW_CALL fw_dialog_test(FwDialog dialog, const char *condition)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_test");
    if (!d) return FW_FALSE;
    char why[240] = "";
    bool r = test(d, condition, why, sizeof why);
    if (why[0]) fw__set_error("fw_dialog_test: %s", why);
    return r;
}

FW_API void FW_CALL fw_dialog_run(FwDialog dialog, const char *actions)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_run");
    if (!d) return;
    char why[240] = "";
    if (!run(d, actions, false, why, sizeof why)) { fw__set_error("fw_dialog_run: %s", why); return; }
    run(d, actions, true, NULL, 0);
}

/* ---- Conversacion ----------------------------------------------------------------- */
static void report(const char *where, const char *why)
{
    if (why[0]) fw__set_error("fw_dialog: nodo '%s': %s", where, why);
}

/* Las acciones mal escritas no se hacen a medias: primero se revisan */
static void run_checked(Dialog *d, const char *where, const char *actions)
{
    char why[240] = "";
    if (run(d, actions, false, why, sizeof why)) run(d, actions, true, NULL, 0);
    else report(where, why);
}

static void stop(Dialog *d)
{
    d->current = -1;
    d->nvisible = 0;
    free(d->full);
    d->full = NULL;
}

/* Entra a un nodo; los que no tienen texto ni opciones solo eligen camino */
static void enter(Dialog *d, const char *id)
{
    for (int hops = 0; hops < 64; hops++) {
        int32_t i = find(d, id);
        if (!id || !*id || i < 0) {
            if (id && *id) fw__set_error("fw_dialog: no hay un nodo '%s'", id);
            stop(d);
            return;
        }
        Node *n = &d->nodes[i];
        d->current = i;
        run_checked(d, n->id, n->actions);
        if (*n->text || n->nchoices) {
            char why[240];
            d->nvisible = 0;
            for (int32_t j = 0; j < n->nchoices && d->nvisible < DIALOG_MAX_CHOICES; j++) {
                why[0] = 0;
                if (test(d, n->choices[j].condition, why, sizeof why)) d->visible[d->nvisible++] = j;
                report(n->id, why);
            }
            free(d->full);
            d->full = interpolate(d, n->text);
            d->shown = 0;
            d->selected = 0;
            d->drawn = false;
            return;
        }
        id = fw__dialog_next_of(d, n);
    }
    fw__set_error("fw_dialog: los nodos se llaman en circulo sin mostrar nada");
    stop(d);
}

const char *fw__dialog_next_of(Dialog *d, const Node *n)
{
    char why[240];
    for (int32_t j = 0; j < n->nnext; j++) {
        why[0] = 0;
        bool ok = test(d, n->next[j].condition, why, sizeof why);
        report(n->id, why);
        if (ok) return n->next[j].to;
    }
    return "";
}

FW_API FwBool FW_CALL fw_dialog_start(FwDialog dialog, const char *node)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_start");
    if (!d) return FW_FALSE;
    if (find(d, node) < 0) { fw__set_error("fw_dialog_start: no hay un nodo '%s'", node ? node : ""); return FW_FALSE; }
    d->started_frame = fw_frame_count();
    enter(d, node);
    return d->current >= 0;
}

FW_API void FW_CALL fw_dialog_end(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_end");
    if (d) stop(d);
}

FW_API FwBool FW_CALL fw_dialog_is_active(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_is_active");
    return d && d->current >= 0;
}

FW_API const char *FW_CALL fw_dialog_node(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_node");
    return d && d->current >= 0 ? d->nodes[d->current].id : "";
}

FW_API const char *FW_CALL fw_dialog_speaker(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_speaker");
    return d && d->current >= 0 ? d->nodes[d->current].speaker : "";
}

FW_API const char *FW_CALL fw_dialog_text(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_text");
    return d && d->current >= 0 && d->full ? d->full : "";
}

FW_API int32_t FW_CALL fw_dialog_choice_count(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_choice_count");
    return d && d->current >= 0 ? d->nvisible : 0;
}

FW_API const char *FW_CALL fw_dialog_choice_text(FwDialog dialog, int32_t index)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_choice_text");
    if (!d || d->current < 0 || index < 0 || index >= d->nvisible) return "";
    char *t = interpolate(d, d->nodes[d->current].choices[d->visible[index]].text);
    snprintf(d->choice_text, sizeof d->choice_text, "%s", t ? t : "");
    free(t);
    return d->choice_text;
}

FW_API FwBool FW_CALL fw_dialog_choose(FwDialog dialog, int32_t index)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_choose");
    if (!d || d->current < 0) return FW_FALSE;
    if (index < 0 || index >= d->nvisible) { fw__set_error("fw_dialog_choose: no hay opcion %d", (int)index); return FW_FALSE; }
    Node *n = &d->nodes[d->current];
    Choice *c = &n->choices[d->visible[index]];
    char to[DIALOG_ID_LEN];
    snprintf(to, sizeof to, "%s", c->to);              /* las acciones no cambian nodos, pero por las dudas */
    run_checked(d, n->id, c->actions);
    if (*to) enter(d, to);
    else stop(d);
    return FW_TRUE;
}

static int32_t letters(const char *s)
{
    int32_t n = 0;
    for (; *s; s++) if (((unsigned char)*s & 0xC0) != 0x80) n++;
    return n;
}

FW_API FwBool FW_CALL fw_dialog_is_typing(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_is_typing");
    if (!d || d->current < 0 || !d->full || d->speed <= 0) return FW_FALSE;
    return d->shown < (float)letters(d->full);
}

FW_API FwBool FW_CALL fw_dialog_advance(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_advance");
    if (!d || d->current < 0) return FW_FALSE;
    if (fw_dialog_is_typing(dialog)) { d->shown = 1e9f; return FW_TRUE; }
    if (d->nvisible > 0) return FW_TRUE;                /* tiene que elegir */
    enter(d, fw__dialog_next_of(d, &d->nodes[d->current]));
    return d->current >= 0;
}

FW_API const char *FW_CALL fw_dialog_next_event(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_next_event");
    if (!d || !d->nevents) return "";
    snprintf(d->event_out, sizeof d->event_out, "%s", d->events[d->first_event]);
    d->first_event = (d->first_event + 1) % DIALOG_MAX_EVENTS;
    d->nevents--;
    return d->event_out;
}

FW_API void FW_CALL fw_dialog_set_speed(FwDialog dialog, float letters_per_second)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_set_speed");
    if (d) d->speed = letters_per_second > 0 ? letters_per_second : 0;
}

FW_API const char *FW_CALL fw_dialog_visible_text(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_visible_text");
    if (!d || d->current < 0 || !d->full) return "";
    if (d->speed <= 0) return d->full;
    int32_t want = (int32_t)d->shown, count = 0;
    size_t i = 0, n = 0;
    for (; d->full[i]; i++) {
        if (((unsigned char)d->full[i] & 0xC0) != 0x80 && count++ == want) break;
        if (n + 1 < sizeof d->visible_text) d->visible_text[n++] = d->full[i];
    }
    d->visible_text[n] = 0;
    return d->visible_text;
}
