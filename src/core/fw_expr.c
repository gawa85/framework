/* fw_expr.c - INTERNO. Condiciones y acciones en texto sobre las variables de
 * un FwData: las usan fw_dialog (opciones, "if"/"do") y fw_brain (cuando
 * cambiar de estado). Un solo analizador para todos (ver fw_expr.h).      */
#include "fw_internal.h"
#include "fw_expr.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- Expresiones ------------------------------------------------------------------ *
 * Un analizador chico, sin memoria dinamica. 'apply' en false solo revisa
 * que este bien escrito (fw_dialog_check_all).                                       */
typedef enum { V_NONE, V_NUM, V_TEXT, V_BOOL } VKind;
typedef struct { VKind kind; double num; char text[128]; } Value;

typedef struct {
    FwData      vars;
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

static void read_variable(FwData vars, const char *name, Value *v)
{
    switch (fw_data_type(vars, name)) {
    case FW_DATA_NUMBER: v->kind = V_NUM; v->num = fw_data_get_number(vars, name, 0); break;
    case FW_DATA_BOOL:   v->kind = V_BOOL; v->num = fw_data_get_bool(vars, name, FW_FALSE) ? 1 : 0; break;
    case FW_DATA_TEXT:   v->kind = V_TEXT; snprintf(v->text, sizeof v->text, "%s", fw_data_get_text(vars, name, "")); break;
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
    read_variable(p->vars, name, v);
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
bool fw__expr_test(FwData vars, const char *cond, char *error, size_t size)
{
    if (!cond || !*cond) return true;
    Parser p = { vars, cond, cond, true, "" };
    bool r = or_expr(&p);
    spaces(&p);
    if (p.ok && *p.s) fail(&p, "sobra texto");
    if (!p.ok) {
        if (error) snprintf(error, size, "condicion '%s': %s", cond, p.error);
        return false;
    }
    return r;
}

/* Ejecuta (o solo revisa, si !apply) acciones separadas con ; */
bool fw__expr_run(FwData vars, const char *actions, bool apply, FwExprEmit emit, void *userdata,
                 char *error, size_t size)
{
    if (!actions || !*actions) return true;
    Parser p = { vars, actions, actions, true, "" };
    while (p.ok) {
        spaces(&p);
        if (!*p.s) break;
        if (*p.s == ';') { p.s++; continue; }
        char name[96];
        if (!read_name(&p, name, sizeof name)) { fail(&p, "se esperaba una variable o 'emit'"); break; }
        if (strcmp(name, "emit") == 0) {
            char event[64];
            if (!read_name(&p, event, sizeof event)) { fail(&p, "falta el nombre del evento"); break; }
            if (apply && emit) emit(userdata, event);
        } else if (eat(&p, "+=") || eat(&p, "-=")) {
            bool minus = p.s[-2] == '-';
            Value v;
            value(&p, &v);
            if (p.ok && v.kind != V_NUM) fail(&p, "+= y -= van con numeros");
            if (p.ok && apply) {
                double now = fw_data_get_number(vars, name, 0);
                fw_data_set_number(vars, name, minus ? now - v.num : now + v.num);
            }
        } else if (eat(&p, "=")) {
            Value v;
            value(&p, &v);
            if (p.ok && apply) {
                if (v.kind == V_TEXT)      fw_data_set_text(vars, name, v.text);
                else if (v.kind == V_BOOL) fw_data_set_bool(vars, name, v.num != 0);
                else if (v.kind == V_NUM)  fw_data_set_number(vars, name, v.num);
                else                       fw_data_remove(vars, name);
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


void fw__expr_format(FwData vars, const char *name, char *out, size_t size)
{
    Value v;
    read_variable(vars, name, &v);
    if (v.kind == V_TEXT)      snprintf(out, size, "%s", v.text);
    else if (v.kind == V_BOOL) snprintf(out, size, "%s", v.num ? "si" : "no");
    else                       snprintf(out, size, "%.10g", v.num);
}
