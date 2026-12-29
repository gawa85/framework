/* fw_inventory.c - Modelo: objetos con tamano y tipo, inventarios por
 * casillas y el objeto que esta en la mano. No sabe de mouse ni de dibujo
 * (eso es fw_inventory_ui.c). */
#include "fw_inventory_internal.h"
#include <stdio.h>
#include "fw_handles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROP_NAME 24
#define PROP_MAX  32
typedef struct { char name[PROP_NAME]; float value; } Prop;
typedef struct { Prop list[PROP_MAX]; int32_t n; char *label; } Props;   /* de un objeto */
typedef struct { uint8_t cols, rows, kind, set; float dur, dur_max; Props *props; } ItemDef;   /* dur_max 0: no se gasta */

static FwPool   g_pool;
static ItemDef *g_items;              /* por numero de objeto */
static Held     g_held;

static void free_inv(void *p) { Inv *v = p; free(v->cells); free(v->list); free(v); }
static bool inv_init(void) { fw__pool_init(&g_pool); g_items = NULL; memset(&g_held, 0, sizeof g_held); return true; }
static void free_props(ItemDef *d)
{
    if (!d->props) return;
    free(d->props->label);
    free(d->props);
    d->props = NULL;
}

static void inv_shutdown(void)
{
    fw__pool_clear(&g_pool, free_inv);
    for (int32_t i = 0; g_items && i < FW_ITEM_MAX; i++) free_props(&g_items[i]);
    free(g_items);
    g_items = NULL;
    memset(&g_held, 0, sizeof g_held);
}
static void inv_debug_text(char *out, size_t size) { snprintf(out, size, "inventarios: %u (mano: %d)", (unsigned)fw__pool_live_count(&g_pool), (int)g_held.item); }

const FwSubsystem fw__inventory_subsystem = {
    .name = "inventory",
    .init = inv_init,
    .shutdown = inv_shutdown,
    .debug_text = inv_debug_text,
};

Held *fw__inv_held(void) { return &g_held; }

Inv *fw__inv_get(FwInventory h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Inv *v = fw__pool_get(&g_pool, h);
    if (!v) fw__set_error("%s: inventario invalido (%u)", fn, (unsigned)h);
    return v;
}

/* ---- Objetos ---------------------------------------------------------------- */
static bool valid_item(int32_t item, const char *fn)
{
    if (item > 0 && item < FW_ITEM_MAX) return true;
    fw__set_error("%s: objeto invalido (%d), va de 1 a %d", fn, (int)item, FW_ITEM_MAX - 1);
    return false;
}

static ItemDef *def(int32_t item, bool create)
{
    if (!g_items) {
        if (!create) return NULL;
        g_items = calloc(FW_ITEM_MAX, sizeof *g_items);
        if (!g_items) return NULL;
    }
    return &g_items[item];
}

int32_t fw__item_cols(int32_t item) { ItemDef *d = item > 0 && item < FW_ITEM_MAX ? def(item, false) : NULL; return d && d->set ? d->cols : 1; }
int32_t fw__item_rows(int32_t item) { ItemDef *d = item > 0 && item < FW_ITEM_MAX ? def(item, false) : NULL; return d && d->set ? d->rows : 1; }

FW_API void FW_CALL fw_item_set_size(int32_t item, int32_t cols, int32_t rows)
{
    FW_CHECK_INIT_VOID();
    if (!valid_item(item, "fw_item_set_size")) return;
    if (cols < 1 || rows < 1 || cols > 16 || rows > 16) { fw__set_error("fw_item_set_size: tamano invalido (%dx%d)", (int)cols, (int)rows); return; }
    ItemDef *d = def(item, true);
    if (!d) { fw__set_error("fw_item_set_size: sin memoria"); return; }
    d->cols = (uint8_t)cols; d->rows = (uint8_t)rows;
    if (!d->set) d->kind = 0;
    d->set = 1;
}

FW_API void FW_CALL fw_item_set_kind(int32_t item, int32_t kind)
{
    FW_CHECK_INIT_VOID();
    if (!valid_item(item, "fw_item_set_kind")) return;
    if (kind < 0 || kind > 31) { fw__set_error("fw_item_set_kind: tipo invalido (%d), va de 0 a 31", (int)kind); return; }
    ItemDef *d = def(item, true);
    if (!d) return;
    if (!d->set) { d->cols = d->rows = 1; d->set = 1; }
    d->kind = (uint8_t)kind;
}

FW_API int32_t FW_CALL fw_item_cols(int32_t item) { FW_CHECK_INIT(1); return fw__item_cols(item); }
FW_API int32_t FW_CALL fw_item_rows(int32_t item) { FW_CHECK_INIT(1); return fw__item_rows(item); }
FW_API int32_t FW_CALL fw_item_kind(int32_t item)
{
    FW_CHECK_INIT(0);
    ItemDef *d = item > 0 && item < FW_ITEM_MAX ? def(item, false) : NULL;
    return d && d->set ? d->kind : 0;
}

/* ---- Durabilidad ------------------------------------------------------------- */
static ItemDef *item_with_def(int32_t item, const char *fn)
{
    if (!valid_item(item, fn)) return NULL;
    ItemDef *d = def(item, true);
    if (!d) { fw__set_error("%s: sin memoria", fn); return NULL; }
    if (!d->set) { d->cols = d->rows = 1; d->set = 1; }
    return d;
}

static ItemDef *peek_def(int32_t item)
{
    ItemDef *d = item > 0 && item < FW_ITEM_MAX ? def(item, false) : NULL;
    return d && d->set ? d : NULL;
}

FW_API void FW_CALL fw_item_set_durability(int32_t item, float max)
{
    FW_CHECK_INIT_VOID();
    ItemDef *d = item_with_def(item, "fw_item_set_durability");
    if (!d) return;
    d->dur_max = max > 0 ? max : 0;
    d->dur = d->dur_max;
}

FW_API void FW_CALL fw_item_set_durability_left(int32_t item, float left)
{
    FW_CHECK_INIT_VOID();
    ItemDef *d = item_with_def(item, "fw_item_set_durability_left");
    if (!d) return;
    if (d->dur_max <= 0) { fw__set_error("fw_item_set_durability_left: %d no se gasta (fw_item_set_durability)", (int)item); return; }
    d->dur = left < 0 ? 0 : (left > d->dur_max ? d->dur_max : left);
}

FW_API float FW_CALL fw_item_durability(int32_t item)
{
    FW_CHECK_INIT(0);
    ItemDef *d = peek_def(item);
    return d ? d->dur : 0;
}

FW_API float FW_CALL fw_item_max_durability(int32_t item)
{
    FW_CHECK_INIT(0);
    ItemDef *d = peek_def(item);
    return d ? d->dur_max : 0;
}

FW_API float FW_CALL fw_item_condition(int32_t item)
{
    FW_CHECK_INIT(1);
    ItemDef *d = peek_def(item);
    return d && d->dur_max > 0 ? d->dur / d->dur_max : 1;
}

FW_API FwBool FW_CALL fw_item_is_broken(int32_t item)
{
    FW_CHECK_INIT(FW_FALSE);
    ItemDef *d = peek_def(item);
    return d && d->dur_max > 0 && d->dur <= 0 ? FW_TRUE : FW_FALSE;
}

FW_API FwBool FW_CALL fw_item_wear(int32_t item, float amount)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!valid_item(item, "fw_item_wear")) return FW_FALSE;
    ItemDef *d = peek_def(item);
    if (!d || d->dur_max <= 0 || d->dur <= 0 || amount <= 0) return FW_FALSE;
    d->dur -= amount;
    if (d->dur > 0) return FW_FALSE;
    d->dur = 0;
    return FW_TRUE;                                      /* se rompio ahora */
}

FW_API float FW_CALL fw_item_repair(int32_t item, float amount)
{
    FW_CHECK_INIT(0);
    if (!valid_item(item, "fw_item_repair")) return 0;
    ItemDef *d = peek_def(item);
    if (!d || d->dur_max <= 0) return 0;
    float antes = d->dur;
    d->dur = amount <= 0 || d->dur + amount > d->dur_max ? d->dur_max : d->dur + amount;
    return d->dur - antes;
}

/* ---- Inventarios ------------------------------------------------------------- */
FW_API FwInventory FW_CALL fw_inv_create(int32_t cols, int32_t rows)
{
    FW_CHECK_INIT(FW_NONE);
    if (cols < 1 || rows < 1 || cols > 256 || rows > 256) { fw__set_error("fw_inv_create: tamano invalido (%dx%d)", (int)cols, (int)rows); return FW_NONE; }
    Inv *v = calloc(1, sizeof *v);
    if (v) { v->cells = calloc((size_t)cols * rows, sizeof *v->cells); v->list = calloc((size_t)cols * rows, sizeof *v->list); }
    if (!v || !v->cells || !v->list) { if (v) free_inv(v); fw__set_error("fw_inv_create: sin memoria"); return FW_NONE; }
    v->cols = cols; v->rows = rows; v->cell = 16; v->accept = 0xFFFFFFFFu;
    FwInventory h = fw__pool_add(&g_pool, v);
    if (!h) { free_inv(v); fw__set_error("fw_inv_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_inv_free(FwInventory h)
{
    FW_CHECK_INIT_VOID();
    Inv *v = fw__pool_remove(&g_pool, h);
    if (v) free_inv(v);
    if (g_held.from == h) g_held.from = FW_NONE;
}

FW_API void FW_CALL fw_inv_set_layout(FwInventory h, float x, float y, float cell)
{
    Inv *v = fw__inv_get(h, "fw_inv_set_layout");
    if (v) { v->x = x; v->y = y; v->cell = cell > 1 ? cell : 1; }
}
FW_API void FW_CALL fw_inv_set_single(FwInventory h, FwBool on) { Inv *v = fw__inv_get(h, "fw_inv_set_single"); if (v) v->single = on != 0; }
FW_API void FW_CALL fw_inv_set_accept(FwInventory h, uint32_t kinds) { Inv *v = fw__inv_get(h, "fw_inv_set_accept"); if (v) v->accept = kinds; }

void fw__inv_footprint(const Inv *v, int32_t item, int32_t *w, int32_t *h)
{
    *w = v->single ? 1 : fw__item_cols(item);
    *h = v->single ? 1 : fw__item_rows(item);
}

int32_t fw__inv_find(const Inv *v, int32_t item, int32_t *col, int32_t *row)
{
    for (int32_t i = 0; i < v->cols * v->rows; i++)
        if (v->cells[i] == item) { if (col) *col = i % v->cols; if (row) *row = i / v->cols; return 1; }
    return 0;
}

int32_t fw__inv_try(const Inv *v, int32_t item, int32_t col, int32_t row, int32_t *other)
{
    *other = 0;
    if (item <= 0 || !(v->accept & (1u << fw_item_kind(item)))) return FW_INV_REJECTED;
    int32_t w, h;
    fw__inv_footprint(v, item, &w, &h);
    if (col < 0 || row < 0 || col + w > v->cols || row + h > v->rows) return FW_INV_REJECTED;
    for (int32_t r = row; r < row + h; r++)
        for (int32_t c = col; c < col + w; c++) {
            int32_t o = v->cells[r * v->cols + c];
            if (!o || o == item) continue;
            if (*other && *other != o) return FW_INV_REJECTED;     /* tapa dos objetos */
            *other = o;
        }
    return *other ? FW_INV_SWAPPED : FW_INV_PLACED;
}

bool fw__inv_take(Inv *v, int32_t item)
{
    bool found = false;
    for (int32_t i = 0; i < v->cols * v->rows; i++) if (v->cells[i] == item) { v->cells[i] = 0; found = true; }
    for (int32_t i = 0; i < v->n; i++)
        if (v->list[i] == item) { memmove(v->list + i, v->list + i + 1, (size_t)(v->n - i - 1) * sizeof *v->list); v->n--; break; }
    return found;
}

bool fw__inv_put(Inv *v, int32_t item, int32_t col, int32_t row)
{
    int32_t other;
    if (fw__inv_try(v, item, col, row, &other) != FW_INV_PLACED) return false;
    fw__inv_take(v, item);                                  /* si ya estaba, se mueve */
    int32_t w, h;
    fw__inv_footprint(v, item, &w, &h);
    for (int32_t r = row; r < row + h; r++)
        for (int32_t c = col; c < col + w; c++) v->cells[r * v->cols + c] = item;
    v->list[v->n++] = item;
    return true;
}

FW_API FwBool FW_CALL fw_inv_place(FwInventory h, int32_t item, int32_t col, int32_t row)
{
    Inv *v = fw__inv_get(h, "fw_inv_place");
    return v && valid_item(item, "fw_inv_place") && fw__inv_put(v, item, col, row);
}

FW_API FwBool FW_CALL fw_inv_can_place(FwInventory h, int32_t item, int32_t col, int32_t row)
{
    Inv *v = fw__inv_get(h, "fw_inv_can_place");
    int32_t other;
    return v && fw__inv_try(v, item, col, row, &other) == FW_INV_PLACED;
}

FW_API FwBool FW_CALL fw_inv_add(FwInventory h, int32_t item)
{
    Inv *v = fw__inv_get(h, "fw_inv_add");
    if (!v || !valid_item(item, "fw_inv_add")) return FW_FALSE;
    /* columna por columna, de arriba a abajo (asi se llena como en Diablo) */
    for (int32_t c = 0; c < v->cols; c++)
        for (int32_t r = 0; r < v->rows; r++)
            if (fw__inv_put(v, item, c, r)) return FW_TRUE;
    return FW_FALSE;
}

FW_API FwBool FW_CALL fw_inv_remove(FwInventory h, int32_t item) { Inv *v = fw__inv_get(h, "fw_inv_remove"); return v && fw__inv_take(v, item); }
FW_API void FW_CALL fw_inv_clear(FwInventory h)
{
    Inv *v = fw__inv_get(h, "fw_inv_clear");
    if (v) { memset(v->cells, 0, (size_t)v->cols * v->rows * sizeof *v->cells); v->n = 0; }
}
FW_API FwBool  FW_CALL fw_inv_contains(FwInventory h, int32_t item) { Inv *v = fw__inv_get(h, "fw_inv_contains"); return v && item > 0 && fw__inv_find(v, item, NULL, NULL); }
FW_API int32_t FW_CALL fw_inv_item_at(FwInventory h, int32_t c, int32_t r)
{
    Inv *v = fw__inv_get(h, "fw_inv_item_at");
    return v && c >= 0 && r >= 0 && c < v->cols && r < v->rows ? v->cells[r * v->cols + c] : 0;
}
FW_API int32_t FW_CALL fw_inv_count(FwInventory h) { Inv *v = fw__inv_get(h, "fw_inv_count"); return v ? v->n : 0; }
FW_API int32_t FW_CALL fw_inv_item(FwInventory h, int32_t i) { Inv *v = fw__inv_get(h, "fw_inv_item"); return v && i >= 0 && i < v->n ? v->list[i] : 0; }
FW_API int32_t FW_CALL fw_inv_item_col(FwInventory h, int32_t item) { Inv *v = fw__inv_get(h, "fw_inv_item_col"); int32_t c = -1; if (v) fw__inv_find(v, item, &c, NULL); return c; }
FW_API int32_t FW_CALL fw_inv_item_row(FwInventory h, int32_t item) { Inv *v = fw__inv_get(h, "fw_inv_item_row"); int32_t r = -1; if (v) fw__inv_find(v, item, NULL, &r); return r; }

/* ---- La mano ------------------------------------------------------------------ */
FW_API int32_t FW_CALL fw_inv_held(void) { FW_CHECK_INIT(0); return g_held.item; }

FW_API void FW_CALL fw_inv_hold(int32_t item)
{
    FW_CHECK_INIT_VOID();
    if (!valid_item(item, "fw_inv_hold")) return;
    g_held.item = item; g_held.fx = g_held.fy = 0.5f; g_held.from = FW_NONE;
    if (g_held.cell <= 0) g_held.cell = 16;
}

FW_API int32_t FW_CALL fw_inv_release(void)
{
    FW_CHECK_INIT(0);
    int32_t item = g_held.item;
    g_held.item = 0;
    g_held.from = FW_NONE;
    return item;
}

FW_API FwBool FW_CALL fw_inv_return_held(void)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!g_held.item || !g_held.from) return FW_FALSE;
    Inv *v = fw__pool_get(&g_pool, g_held.from);
    if (!v || !fw__inv_put(v, g_held.item, g_held.from_col, g_held.from_row)) return FW_FALSE;
    g_held.item = 0;
    g_held.from = FW_NONE;
    return FW_TRUE;
}

/* ==== Propiedades ============================================================ */
static Props *props_of(int32_t item, bool create, const char *fn)
{
    if (!valid_item(item, fn)) return NULL;
    ItemDef *d = def(item, create);
    if (!d) return NULL;
    if (!d->props && create) {
        d->props = calloc(1, sizeof *d->props);
        if (!d->props) { fw__set_error("%s: sin memoria", fn); return NULL; }
        if (!d->set) { d->cols = d->rows = 1; d->set = 1; }
    }
    return d->props;
}

static int32_t find_prop(const Props *p, const char *name)
{
    for (int32_t i = 0; p && name && i < p->n; i++)
        if (strcmp(p->list[i].name, name) == 0) return i;
    return -1;
}

static Prop *prop_slot(int32_t item, const char *name, const char *fn)
{
    if (!name || !*name || strlen(name) >= PROP_NAME) { fw__set_error("%s: nombre invalido", fn); return NULL; }
    Props *p = props_of(item, true, fn);
    if (!p) return NULL;
    int32_t i = find_prop(p, name);
    if (i >= 0) return &p->list[i];
    if (p->n == PROP_MAX) { fw__set_error("%s: mas de %d propiedades en %d", fn, PROP_MAX, (int)item); return NULL; }
    Prop *s = &p->list[p->n++];
    snprintf(s->name, sizeof s->name, "%s", name);
    s->value = 0;
    return s;
}

FW_API void FW_CALL fw_item_set_prop(int32_t item, const char *name, float value)
{
    FW_CHECK_INIT_VOID();
    Prop *s = prop_slot(item, name, "fw_item_set_prop");
    if (s) s->value = value;
}

FW_API float FW_CALL fw_item_add_prop(int32_t item, const char *name, float amount)
{
    FW_CHECK_INIT(0);
    Prop *s = prop_slot(item, name, "fw_item_add_prop");
    if (!s) return 0;
    s->value += amount;
    return s->value;
}

FW_API float FW_CALL fw_item_prop(int32_t item, const char *name, float default_value)
{
    FW_CHECK_INIT(default_value);
    if (item <= 0 || item >= FW_ITEM_MAX) return default_value;
    Props *p = props_of(item, false, "fw_item_prop");
    int32_t i = find_prop(p, name);
    return i >= 0 ? p->list[i].value : default_value;
}

FW_API FwBool FW_CALL fw_item_has_prop(int32_t item, const char *name)
{
    FW_CHECK_INIT(FW_FALSE);
    if (item <= 0 || item >= FW_ITEM_MAX) return FW_FALSE;
    return find_prop(props_of(item, false, "fw_item_has_prop"), name) >= 0 ? FW_TRUE : FW_FALSE;
}

FW_API void FW_CALL fw_item_remove_prop(int32_t item, const char *name)
{
    FW_CHECK_INIT_VOID();
    if (item <= 0 || item >= FW_ITEM_MAX) return;
    Props *p = props_of(item, false, "fw_item_remove_prop");
    int32_t i = find_prop(p, name);
    if (i < 0) return;
    memmove(&p->list[i], &p->list[i + 1], (size_t)(p->n - i - 1) * sizeof p->list[0]);   /* el orden se mantiene */
    p->n--;
}

FW_API int32_t FW_CALL fw_item_prop_count(int32_t item)
{
    FW_CHECK_INIT(0);
    if (item <= 0 || item >= FW_ITEM_MAX) return 0;
    Props *p = props_of(item, false, "fw_item_prop_count");
    return p ? p->n : 0;
}

FW_API const char *FW_CALL fw_item_prop_name(int32_t item, int32_t index)
{
    FW_CHECK_INIT("");
    if (item <= 0 || item >= FW_ITEM_MAX) return "";
    Props *p = props_of(item, false, "fw_item_prop_name");
    return p && index >= 0 && index < p->n ? p->list[index].name : "";
}

FW_API void FW_CALL fw_item_clear_props(int32_t item)
{
    FW_CHECK_INIT_VOID();
    if (item <= 0 || item >= FW_ITEM_MAX || !g_items) return;
    free_props(&g_items[item]);
}

FW_API void FW_CALL fw_item_set_name(int32_t item, const char *name)
{
    FW_CHECK_INIT_VOID();
    Props *p = props_of(item, name && *name, "fw_item_set_name");
    if (!p) return;
    free(p->label);
    p->label = NULL;
    if (!name || !*name) return;
    size_t n = strlen(name) + 1;
    p->label = malloc(n);
    if (p->label) memcpy(p->label, name, n);
}

FW_API const char *FW_CALL fw_item_name(int32_t item)
{
    FW_CHECK_INIT("");
    if (item <= 0 || item >= FW_ITEM_MAX) return "";
    Props *p = props_of(item, false, "fw_item_name");
    return p && p->label ? p->label : "";
}

/* Lo de un objeto en "<path>.props" y "<path>.name" (para fw_inv_to_data) */
static void props_to_data(int32_t item, FwData data, const char *path)
{
    const ItemDef *d = peek_def(item);
    if (!d || !d->props) return;
    char k[384];
    for (int32_t i = 0; i < d->props->n; i++) {
        snprintf(k, sizeof k, "%s.props.%s", path, d->props->list[i].name);
        fw_data_set_number(data, k, d->props->list[i].value);
    }
    if (d->props->label) {
        snprintf(k, sizeof k, "%s.name", path);
        fw_data_set_text(data, k, d->props->label);
    }
}

static void props_from_data(int32_t item, FwData data, const char *path)
{
    char k[384];
    snprintf(k, sizeof k, "%s.props", path);
    bool any = fw_data_type(data, k) == FW_DATA_OBJECT;
    snprintf(k, sizeof k, "%s.name", path);
    bool named = fw_data_type(data, k) == FW_DATA_TEXT;
    if (!any && !named) { if (g_items) free_props(&g_items[item]); return; }
    if (g_items) free_props(&g_items[item]);
    if (named) fw_item_set_name(item, fw_data_get_text(data, k, ""));
    snprintf(k, sizeof k, "%s.props", path);
    for (int32_t i = 0, n = any ? fw_data_count(data, k) : 0; i < n; i++) {
        char key[PROP_NAME + 8];
        snprintf(key, sizeof key, "%s", fw_data_key(data, k, i));
        char v[sizeof k + sizeof key + 1];
        snprintf(v, sizeof v, "%s.%s", k, key);
        fw_item_set_prop(item, key, (float)fw_data_get_number(data, v, 0));
    }
}

/* ==== Partidas: que hay y donde ============================================== */
FW_API FwBool FW_CALL fw_inv_to_data(FwInventory inv, FwData data, const char *path)
{
    Inv *v = fw__inv_get(inv, "fw_inv_to_data");
    if (!v) return FW_FALSE;
    if (!path || !*path) { fw__set_error("fw_inv_to_data: falta el camino"); return FW_FALSE; }
    fw_data_set_list(data, path);
    if (fw_data_type(data, path) != FW_DATA_LIST) return FW_FALSE;
    char k[320];
    for (int32_t i = 0; i < v->n; i++) {
        int32_t c = 0, r = 0;
        fw__inv_find(v, v->list[i], &c, &r);
        snprintf(k, sizeof k, "%s[%d].item", path, (int)i); fw_data_set_number(data, k, v->list[i]);
        snprintf(k, sizeof k, "%s[%d].col", path, (int)i);  fw_data_set_number(data, k, c);
        snprintf(k, sizeof k, "%s[%d].row", path, (int)i);  fw_data_set_number(data, k, r);
        const ItemDef *d = peek_def(v->list[i]);
        if (d && d->dur_max > 0) {                       /* lo gastado tambien se guarda */
            snprintf(k, sizeof k, "%s[%d].durability", path, (int)i);
            fw_data_set_number(data, k, d->dur);
        }
        snprintf(k, sizeof k, "%s[%d]", path, (int)i);
        props_to_data(v->list[i], data, k);              /* y lo que le dejo la forja */
    }
    return FW_TRUE;
}

/* Vacia el inventario y pone lo guardado; falso si algo no entro */
FW_API FwBool FW_CALL fw_inv_from_data(FwInventory inv, FwData data, const char *path)
{
    Inv *v = fw__inv_get(inv, "fw_inv_from_data");
    if (!v) return FW_FALSE;
    if (!path || !*path || fw_data_type(data, path) != FW_DATA_LIST) { fw__set_error("fw_inv_from_data: no hay una lista en '%s'", path ? path : ""); return FW_FALSE; }
    fw_inv_clear(inv);
    bool ok = true;
    char k[320];
    for (int32_t i = 0, n = fw_data_count(data, path); i < n; i++) {
        snprintf(k, sizeof k, "%s[%d].item", path, (int)i); int32_t item = (int32_t)fw_data_get_number(data, k, 0);
        snprintf(k, sizeof k, "%s[%d].col", path, (int)i);  int32_t c = (int32_t)fw_data_get_number(data, k, 0);
        snprintf(k, sizeof k, "%s[%d].row", path, (int)i);  int32_t r = (int32_t)fw_data_get_number(data, k, 0);
        if (!fw_inv_place(inv, item, c, r)) ok = false;
        snprintf(k, sizeof k, "%s[%d].durability", path, (int)i);
        ItemDef *d = peek_def(item);
        if (d && d->dur_max > 0 && fw_data_type(data, k) == FW_DATA_NUMBER) {
            float queda = (float)fw_data_get_number(data, k, d->dur_max);
            d->dur = queda < 0 ? 0 : (queda > d->dur_max ? d->dur_max : queda);
        }
        snprintf(k, sizeof k, "%s[%d]", path, (int)i);
        if (item > 0 && item < FW_ITEM_MAX) props_from_data(item, data, k);
    }
    if (!ok) fw__set_error("fw_inv_from_data: algun objeto de '%s' no entro", path);
    return ok;
}
