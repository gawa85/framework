/* fw_data.c - Arbol JSON con caminos ("a.b[2].c"), lector y escritor.
 * SOLID: este modulo solo sabe de datos; leer y escribir archivos lo hace
 * la API publica de archivos (fw_file_read_text / fw_file_write_text). */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DEPTH 64

typedef struct Node {
    int32_t       type;
    double        num;
    char         *str;                 /* texto */
    struct Node **kids;                /* lista u objeto */
    char        **keys;                /* solo objeto */
    int32_t       n, cap;
} Node;

typedef struct Data { Node *root; char *text; } Data;

static FwPool g_pool;
static char   g_ret[4][512];
static int    g_ret_i;

/* ---- Nodos -------------------------------------------------------------------- */
static Node *node_new(int32_t type) { Node *n = calloc(1, sizeof *n); if (n) n->type = type; return n; }

static void node_clear(Node *n)
{
    for (int32_t i = 0; i < n->n; i++) { node_clear(n->kids[i]); free(n->kids[i]); if (n->keys) free(n->keys[i]); }
    free(n->kids); free(n->keys); free(n->str);
    n->kids = NULL; n->keys = NULL; n->str = NULL; n->n = n->cap = 0;
}
static void node_free(Node *n) { if (n) { node_clear(n); free(n); } }

static char *dupstr(const char *s, size_t len)
{
    char *d = malloc(len + 1);
    if (d) { memcpy(d, s, len); d[len] = '\0'; }
    return d;
}

static bool add_child(Node *p, char *key, Node *c)
{
    if (p->n == p->cap) {
        int32_t cap = p->cap ? p->cap * 2 : 4;
        Node **k = realloc(p->kids, (size_t)cap * sizeof *k);
        if (!k) return false;
        p->kids = k;
        if (p->type == FW_DATA_OBJECT) {
            char **ks = realloc(p->keys, (size_t)cap * sizeof *ks);
            if (!ks) return false;
            p->keys = ks;
        }
        p->cap = cap;
    }
    p->kids[p->n] = c;
    if (p->type == FW_DATA_OBJECT) p->keys[p->n] = key;
    p->n++;
    return true;
}

/* Copia profunda de src dentro de dst (que queda con el mismo tipo y contenido) */
static bool node_copy_into(Node *dst, const Node *src)
{
    node_clear(dst);
    dst->type = src->type;
    dst->num = src->num;
    if (src->str && !(dst->str = dupstr(src->str, strlen(src->str)))) return false;
    for (int32_t i = 0; i < src->n; i++) {
        Node *c = node_new(FW_DATA_NULL);
        char *key = src->type == FW_DATA_OBJECT ? dupstr(src->keys[i], strlen(src->keys[i])) : NULL;
        if (!c || (src->type == FW_DATA_OBJECT && !key) || !node_copy_into(c, src->kids[i]) || !add_child(dst, key, c)) {
            node_free(c);
            free(key);
            return false;
        }
    }
    return true;
}

static int32_t find_key(const Node *o, const char *k, size_t len)
{
    for (int32_t i = 0; i < o->n; i++) if (strlen(o->keys[i]) == len && !memcmp(o->keys[i], k, len)) return i;
    return -1;
}

/* ---- Caminos -------------------------------------------------------------------- *
 * Recorre "a.b[2].c". Con create: crea objetos/listas que falten; "[]" agrega.
 * Devuelve el nodo final (o NULL); en parent e index deja donde esta colgado.  */
static Node *walk(Node *root, const char *path, bool create, Node **parent, int32_t *index, const char *fn)
{
    Node *cur = root, *par = NULL;
    int32_t idx = -1;
    const char *p = path ? path : "";
    while (*p) {
        if (*p == '.') { p++; continue; }
        Node *next;
        if (*p == '[') {                                 /* indice */
            p++;
            bool append = *p == ']';
            long i = append ? -1 : strtol(p, (char **)&p, 10);
            if (*p != ']') { fw__set_error("%s: camino invalido '%s'", fn, path); return NULL; }
            p++;
            if (cur->type == FW_DATA_OBJECT && !append) {   /* en un objeto: la clave numero i */
                if (i < 0 || i >= cur->n) {
                    if (create) fw__set_error("%s: el objeto no tiene la clave numero %ld en '%s'", fn, i, path);
                    return NULL;
                }
                par = cur;
                idx = (int32_t)i;
                cur = cur->kids[i];
                continue;
            }
            if (cur->type != FW_DATA_LIST) {
                if (!create) return NULL;
                node_clear(cur); cur->type = FW_DATA_LIST;
            }
            if (append || i == cur->n) {
                if (!create) return NULL;
                Node *c = node_new(FW_DATA_NULL);
                if (!c || !add_child(cur, NULL, c)) { node_free(c); return NULL; }
                i = cur->n - 1;
            }
            if (i < 0 || i >= cur->n) { if (create) fw__set_error("%s: indice fuera de la lista en '%s'", fn, path); return NULL; }
            next = cur->kids[i];
            idx = (int32_t)i;
        } else {                                         /* clave */
            const char *e = p;
            while (*e && *e != '.' && *e != '[') e++;
            size_t len = (size_t)(e - p);
            if (cur->type != FW_DATA_OBJECT) {
                if (!create) return NULL;
                node_clear(cur); cur->type = FW_DATA_OBJECT;
            }
            int32_t k = find_key(cur, p, len);
            if (k < 0) {
                if (!create) return NULL;
                Node *c = node_new(FW_DATA_NULL);
                char *key = dupstr(p, len);
                if (!c || !key || !add_child(cur, key, c)) { node_free(c); free(key); return NULL; }
                k = cur->n - 1;
            }
            next = cur->kids[k];
            idx = k;
            p = e;
        }
        par = cur;
        cur = next;
    }
    if (parent) *parent = par;
    if (index) *index = idx;
    return cur;
}

/* ---- Lector JSON ------------------------------------------------------------------ */
typedef struct { const char *s, *start; int depth; bool fail; } Rd;

static void rd_error(Rd *r, const char *what)
{
    if (r->fail) return;
    r->fail = true;
    int line = 1, col = 1;
    for (const char *q = r->start; q < r->s; q++) { if (*q == '\n') { line++; col = 1; } else col++; }
    fw__set_error("JSON invalido en linea %d, columna %d: %s", line, col, what);
}

static void skip_ws(Rd *r)
{
    for (;;) {
        while (*r->s == ' ' || *r->s == '\t' || *r->s == '\n' || *r->s == '\r') r->s++;
        if (r->s[0] == '/' && r->s[1] == '/') { while (*r->s && *r->s != '\n') r->s++; continue; }   /* comentarios: comodos para contenido */
        break;
    }
}

static void put_utf8(char **o, unsigned cp)
{
    if (cp < 0x80) *(*o)++ = (char)cp;
    else if (cp < 0x800) { *(*o)++ = (char)(0xC0 | (cp >> 6)); *(*o)++ = (char)(0x80 | (cp & 0x3F)); }
    else if (cp < 0x10000) { *(*o)++ = (char)(0xE0 | (cp >> 12)); *(*o)++ = (char)(0x80 | ((cp >> 6) & 0x3F)); *(*o)++ = (char)(0x80 | (cp & 0x3F)); }
    else { *(*o)++ = (char)(0xF0 | (cp >> 18)); *(*o)++ = (char)(0x80 | ((cp >> 12) & 0x3F)); *(*o)++ = (char)(0x80 | ((cp >> 6) & 0x3F)); *(*o)++ = (char)(0x80 | (cp & 0x3F)); }
}

static unsigned hex4(Rd *r)
{
    unsigned v = 0;
    for (int i = 0; i < 4; i++) {
        char c = *r->s++;
        v <<= 4;
        if (c >= '0' && c <= '9') v |= (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f') v |= (unsigned)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v |= (unsigned)(c - 'A' + 10);
        else { rd_error(r, "\\u mal formado"); return 0; }
    }
    return v;
}

static char *read_string(Rd *r)
{
    r->s++;                                              /* comilla */
    const char *q = r->s;
    size_t max = 0;
    while (*q && *q != '"') { if (*q == '\\' && q[1]) q++; q++; max++; }
    if (*q != '"') { rd_error(r, "texto sin cerrar"); return NULL; }
    char *out = malloc(max * 4 + 1), *o = out;
    if (!out) { rd_error(r, "sin memoria"); return NULL; }
    while (*r->s != '"') {
        char c = *r->s++;
        if (c != '\\') { *o++ = c; continue; }
        c = *r->s++;
        switch (c) {
        case 'n': *o++ = '\n'; break;
        case 't': *o++ = '\t'; break;
        case 'r': *o++ = '\r'; break;
        case 'b': *o++ = '\b'; break;
        case 'f': *o++ = '\f'; break;
        case 'u': {
            unsigned cp = hex4(r);
            if (cp >= 0xD800 && cp < 0xDC00 && r->s[0] == '\\' && r->s[1] == 'u') {   /* par sustituto */
                r->s += 2;
                unsigned lo = hex4(r);
                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
            }
            put_utf8(&o, cp);
            break;
        }
        default: *o++ = c;                               /* \" \\ \/ */
        }
    }
    r->s++;
    *o = '\0';
    return out;
}

static Node *read_value(Rd *r);

static Node *read_container(Rd *r, bool object)
{
    if (++r->depth > MAX_DEPTH) { rd_error(r, "demasiado anidado"); return NULL; }
    Node *n = node_new(object ? FW_DATA_OBJECT : FW_DATA_LIST);
    r->s++;
    skip_ws(r);
    char close = object ? '}' : ']';
    if (*r->s == close) { r->s++; r->depth--; return n; }
    for (;;) {
        char *key = NULL;
        skip_ws(r);
        if (object) {
            if (*r->s != '"') { rd_error(r, "se esperaba una clave entre comillas"); break; }
            key = read_string(r);
            skip_ws(r);
            if (*r->s != ':') { free(key); rd_error(r, "falta ':'"); break; }
            r->s++;
        }
        Node *v = read_value(r);
        if (!v || !add_child(n, key, v)) { free(key); node_free(v); rd_error(r, "valor invalido"); break; }
        skip_ws(r);
        if (*r->s == ',') { r->s++; skip_ws(r); if (*r->s == close) { r->s++; break; } continue; }   /* coma final tolerada */
        if (*r->s == close) { r->s++; break; }
        rd_error(r, object ? "falta ',' o '}'" : "falta ',' o ']'");
        break;
    }
    r->depth--;
    if (r->fail) { node_free(n); return NULL; }
    return n;
}

static Node *read_value(Rd *r)
{
    skip_ws(r);
    char c = *r->s;
    if (c == '{') return read_container(r, true);
    if (c == '[') return read_container(r, false);
    if (c == '"') { char *s = read_string(r); if (!s) return NULL; Node *n = node_new(FW_DATA_TEXT); if (n) n->str = s; else free(s); return n; }
    if (!strncmp(r->s, "true", 4))  { r->s += 4; Node *n = node_new(FW_DATA_BOOL); if (n) n->num = 1; return n; }
    if (!strncmp(r->s, "false", 5)) { r->s += 5; return node_new(FW_DATA_BOOL); }
    if (!strncmp(r->s, "null", 4))  { r->s += 4; return node_new(FW_DATA_NULL); }
    if (c == '-' || (c >= '0' && c <= '9')) {
        char *end;
        double v = strtod(r->s, &end);
        if (end == r->s) { rd_error(r, "numero invalido"); return NULL; }
        r->s = end;
        Node *n = node_new(FW_DATA_NUMBER);
        if (n) n->num = v;
        return n;
    }
    rd_error(r, c ? "valor inesperado" : "termino antes de tiempo");
    return NULL;
}

/* ---- Escritor JSON ------------------------------------------------------------------- */
typedef struct { char *b; size_t n, cap; } Buf;

static void put(Buf *b, const char *s, size_t len)
{
    if (b->n + len + 1 > b->cap) {
        size_t cap = b->cap ? b->cap * 2 : 256;
        while (cap < b->n + len + 1) cap *= 2;
        char *nb = realloc(b->b, cap);
        if (!nb) return;
        b->b = nb; b->cap = cap;
    }
    memcpy(b->b + b->n, s, len);
    b->n += len;
    b->b[b->n] = '\0';
}
static void puts_(Buf *b, const char *s) { put(b, s, strlen(s)); }

static void put_string(Buf *b, const char *s)
{
    puts_(b, "\"");
    for (; *s; s++) {
        char e[8];
        switch (*s) {
        case '"': puts_(b, "\\\""); break;
        case '\\': puts_(b, "\\\\"); break;
        case '\n': puts_(b, "\\n"); break;
        case '\t': puts_(b, "\\t"); break;
        case '\r': puts_(b, "\\r"); break;
        default:
            if ((unsigned char)*s < 0x20) { snprintf(e, sizeof e, "\\u%04x", (unsigned char)*s); puts_(b, e); }
            else put(b, s, 1);
        }
    }
    puts_(b, "\"");
}

static void put_number(Buf *b, double v)
{
    char s[40];
    if (!isfinite(v)) { puts_(b, "null"); return; }
    if (v == floor(v) && fabs(v) < 1e15) snprintf(s, sizeof s, "%.0f", v);
    else {
        snprintf(s, sizeof s, "%.15g", v);
        if (strtod(s, NULL) != v) snprintf(s, sizeof s, "%.17g", v);
    }
    puts_(b, s);
}

static void indent(Buf *b, int d) { puts_(b, "\n"); for (int i = 0; i < d; i++) puts_(b, "  "); }

static void write_node(Buf *b, const Node *n, int d)
{
    switch (n->type) {
    case FW_DATA_BOOL:   puts_(b, n->num != 0 ? "true" : "false"); break;
    case FW_DATA_NUMBER: put_number(b, n->num); break;
    case FW_DATA_TEXT:   put_string(b, n->str ? n->str : ""); break;
    case FW_DATA_LIST:
    case FW_DATA_OBJECT: {
        bool obj = n->type == FW_DATA_OBJECT;
        if (n->n == 0) { puts_(b, obj ? "{}" : "[]"); break; }
        bool simple = !obj;                              /* listas de numeros/textos en una linea */
        for (int32_t i = 0; i < n->n && simple; i++) simple = n->kids[i]->type < FW_DATA_LIST;
        puts_(b, obj ? "{" : "[");
        for (int32_t i = 0; i < n->n; i++) {
            if (i) puts_(b, simple ? ", " : ",");
            if (!simple) indent(b, d + 1);
            if (obj) { put_string(b, n->keys[i]); puts_(b, ": "); }
            write_node(b, n->kids[i], d + 1);
        }
        if (!simple) indent(b, d);
        puts_(b, obj ? "}" : "]");
        break;
    }
    default: puts_(b, "null");
    }
}

/* ---- Subsistema ------------------------------------------------------------------------ */
static void free_data(void *item) { Data *d = item; node_free(d->root); free(d->text); free(d); }
static bool data_init(void) { fw__pool_init(&g_pool); return true; }
static void data_shutdown(void) { fw__pool_clear(&g_pool, free_data); }
static void data_debug_text(char *out, size_t size) { snprintf(out, size, "datos: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__data_subsystem = {
    .name = "data",
    .init = data_init,
    .shutdown = data_shutdown,
    .debug_text = data_debug_text,
};

static Data *get(FwData h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Data *d = fw__pool_get(&g_pool, h);
    if (!d) fw__set_error("%s: datos invalidos (%u)", fn, (unsigned)h);
    return d;
}

static FwData wrap(Node *root)
{
    Data *d = calloc(1, sizeof *d);
    if (!d || !root) { free(d); node_free(root); fw__set_error("fw_data: sin memoria"); return FW_NONE; }
    d->root = root;
    FwData h = fw__pool_add(&g_pool, d);
    if (!h) free_data(d);
    return h;
}

/* ---- API --------------------------------------------------------------------------------- */
FW_API FwData FW_CALL fw_data_create(void) { FW_CHECK_INIT(FW_NONE); return wrap(node_new(FW_DATA_OBJECT)); }

FW_API FwData FW_CALL fw_data_parse(const char *text)
{
    FW_CHECK_INIT(FW_NONE);
    if (!text) { fw__set_error("fw_data_parse: texto vacio"); return FW_NONE; }
    Rd r = { .s = text, .start = text };
    if (!strncmp(r.s, "\xEF\xBB\xBF", 3)) r.s += 3;       /* BOM de UTF-8 */
    Node *root = read_value(&r);
    skip_ws(&r);
    if (root && *r.s && !r.fail) rd_error(&r, "sobra texto al final");
    if (r.fail) { node_free(root); return FW_NONE; }
    return wrap(root);
}

FW_API FwData FW_CALL fw_data_load(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path || !fw_file_exists(path)) { fw__set_error("fw_data_load: no existe '%s'", path ? path : ""); return FW_NONE; }
    const char *text = fw_file_read_text(path);
    char *copy = dupstr(text, strlen(text));               /* fw_file_read_text se reusa en la proxima llamada */
    if (!copy) return FW_NONE;
    FwData d = fw_data_parse(copy);
    free(copy);
    if (!d) {
        char msg[512];
        snprintf(msg, sizeof msg, "%s", fw_last_error());
        fw__set_error("%s ('%s')", msg, path);
    }
    return d;
}

FW_API const char *FW_CALL fw_data_to_text(FwData h)
{
    Data *d = get(h, "fw_data_to_text");
    if (!d) return "";
    Buf b = { 0 };
    write_node(&b, d->root, 0);
    puts_(&b, "\n");
    free(d->text);
    d->text = b.b;
    return d->text ? d->text : "";
}

FW_API FwBool FW_CALL fw_data_save(FwData h, const char *path)
{
    if (!get(h, "fw_data_save")) return FW_FALSE;
    return fw_file_write_text(path, fw_data_to_text(h));
}

FW_API void FW_CALL fw_data_free(FwData h) { FW_CHECK_INIT_VOID(); Data *d = fw__pool_remove(&g_pool, h); if (d) free_data(d); }

static Node *for_set(FwData h, const char *path, const char *fn)
{
    Data *d = get(h, fn);
    if (!d) return NULL;
    if (!path || !*path) { fw__set_error("%s: camino vacio", fn); return NULL; }
    Node *n = walk(d->root, path, true, NULL, NULL, fn);
    if (n) node_clear(n);
    return n;
}

FW_API void FW_CALL fw_data_set_number(FwData h, const char *path, double v) { Node *n = for_set(h, path, "fw_data_set_number"); if (n) { n->type = FW_DATA_NUMBER; n->num = v; } }
FW_API void FW_CALL fw_data_set_bool(FwData h, const char *path, FwBool v)   { Node *n = for_set(h, path, "fw_data_set_bool");   if (n) { n->type = FW_DATA_BOOL; n->num = v != 0; } }
FW_API void FW_CALL fw_data_set_list(FwData h, const char *path)             { Node *n = for_set(h, path, "fw_data_set_list");   if (n) n->type = FW_DATA_LIST; }
FW_API void FW_CALL fw_data_set_object(FwData h, const char *path)           { Node *n = for_set(h, path, "fw_data_set_object"); if (n) n->type = FW_DATA_OBJECT; }
FW_API void FW_CALL fw_data_set_text(FwData h, const char *path, const char *v)
{
    Node *n = for_set(h, path, "fw_data_set_text");
    if (n) { n->type = FW_DATA_TEXT; n->str = dupstr(v ? v : "", strlen(v ? v : "")); }
}

FW_API void FW_CALL fw_data_remove(FwData h, const char *path)
{
    Data *d = get(h, "fw_data_remove");
    Node *parent = NULL;
    int32_t i = -1;
    if (!d || !walk(d->root, path, false, &parent, &i, "fw_data_remove") || !parent) return;
    node_free(parent->kids[i]);
    if (parent->keys) free(parent->keys[i]);
    for (int32_t k = i; k < parent->n - 1; k++) {
        parent->kids[k] = parent->kids[k + 1];
        if (parent->keys) parent->keys[k] = parent->keys[k + 1];
    }
    parent->n--;
}

static Node *find(FwData h, const char *path, const char *fn)
{
    Data *d = get(h, fn);
    return d ? walk(d->root, path, false, NULL, NULL, fn) : NULL;
}

FW_API double FW_CALL fw_data_get_number(FwData h, const char *path, double def)
{
    Node *n = find(h, path, "fw_data_get_number");
    return n && (n->type == FW_DATA_NUMBER || n->type == FW_DATA_BOOL) ? n->num : def;
}

FW_API const char *FW_CALL fw_data_get_text(FwData h, const char *path, const char *def)
{
    Node *n = find(h, path, "fw_data_get_text");
    if (n && n->type == FW_DATA_TEXT) return n->str;
    char *ret = g_ret[g_ret_i = (g_ret_i + 1) % 4];
    snprintf(ret, sizeof g_ret[0], "%s", def ? def : "");
    return ret;
}

FW_API FwBool FW_CALL fw_data_get_bool(FwData h, const char *path, FwBool def)
{
    Node *n = find(h, path, "fw_data_get_bool");
    return n && (n->type == FW_DATA_BOOL || n->type == FW_DATA_NUMBER) ? (n->num != 0) : def;
}

FW_API FwBool  FW_CALL fw_data_has(FwData h, const char *path)  { return find(h, path, "fw_data_has") != NULL; }
FW_API int32_t FW_CALL fw_data_type(FwData h, const char *path) { Node *n = find(h, path, "fw_data_type"); return n ? n->type : FW_DATA_NONE; }

FW_API int32_t FW_CALL fw_data_count(FwData h, const char *path)
{
    Node *n = find(h, path, "fw_data_count");
    return n && (n->type == FW_DATA_LIST || n->type == FW_DATA_OBJECT) ? n->n : 0;
}

FW_API const char *FW_CALL fw_data_key(FwData h, const char *path, int32_t i)
{
    Node *n = find(h, path, "fw_data_key");
    return n && n->type == FW_DATA_OBJECT && i >= 0 && i < n->n ? n->keys[i] : "";
}

/* Copia (profunda) lo que hay en from_path a to_path, reemplazando lo que habia.
 * "" es la raiz: fw_data_copy(estado, "", leida, "") carga una partida en el
 * mismo FwData que ya usan dialogos, misiones y zonas. */
FW_API FwBool FW_CALL fw_data_copy(FwData to, const char *to_path, FwData from, const char *from_path)
{
    Data *dt = get(to, "fw_data_copy");
    Data *ds = get(from, "fw_data_copy");
    if (!dt || !ds) return FW_FALSE;
    Node *src = walk(ds->root, from_path, false, NULL, NULL, "fw_data_copy");
    if (!src) { fw__set_error("fw_data_copy: no hay nada en '%s'", from_path ? from_path : ""); return FW_FALSE; }
    Node tmp = { 0 };                      /* copia aparte: from y to pueden ser el mismo */
    if (!node_copy_into(&tmp, src)) { node_clear(&tmp); fw__set_error("fw_data_copy: sin memoria"); return FW_FALSE; }
    Node *dst = (to_path && *to_path) ? walk(dt->root, to_path, true, NULL, NULL, "fw_data_copy") : dt->root;
    if (!dst) { node_clear(&tmp); return FW_FALSE; }
    node_clear(dst);
    *dst = tmp;                            /* se queda con los hijos de la copia */
    return FW_TRUE;
}
