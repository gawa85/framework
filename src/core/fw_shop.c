/* fw_shop.c - Comercio: precios, compra, venta y recompra (fw_shop.h).
 * La mercaderia es un inventario comun; aca solo se decide cuanto vale y
 * se mueven los objetos y la plata. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ITEM_MAX 65536

typedef struct { int32_t item, price; } Buyback;

typedef struct {
    FwInventory stock;
    float       sells_at, buys_at, discount;
    uint32_t    buys;
    Buyback    *back;
    int32_t     nback, capback;
} Shop;

static FwPool   g_pool;
static int32_t *g_value;               /* por numero de objeto */

static void free_shop(void *p) { Shop *s = p; free(s->back); free(s); }
static bool shop_init(void) { fw__pool_init(&g_pool); g_value = NULL; return true; }
static void shop_shutdown(void) { fw__pool_clear(&g_pool, free_shop); free(g_value); g_value = NULL; }
static void shop_debug_text(char *out, size_t size) { snprintf(out, size, "tiendas: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__shop_subsystem = {
    .name = "shop",
    .init = shop_init,
    .shutdown = shop_shutdown,
    .debug_text = shop_debug_text,
};

static Shop *get(FwShop h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Shop *s = fw__pool_get(&g_pool, h);
    if (!s) fw__set_error("%s: tienda invalida (%u)", fn, (unsigned)h);
    return s;
}

/* ---- Valor de los objetos ------------------------------------------------------ */
FW_API void FW_CALL fw_item_set_value(int32_t item, int32_t value)
{
    FW_CHECK_INIT_VOID();
    if (item <= 0 || item >= ITEM_MAX) { fw__set_error("fw_item_set_value: objeto invalido (%d)", (int)item); return; }
    if (!g_value) {
        g_value = calloc(ITEM_MAX, sizeof *g_value);
        if (!g_value) { fw__set_error("fw_item_set_value: sin memoria"); return; }
    }
    g_value[item] = value > 0 ? value : 0;
}

FW_API int32_t FW_CALL fw_item_value(int32_t item)
{
    FW_CHECK_INIT(0);
    return g_value && item > 0 && item < ITEM_MAX ? g_value[item] : 0;
}

/* ---- Recompra ------------------------------------------------------------------ */
static int32_t find_back(const Shop *s, int32_t item)
{
    for (int32_t i = 0; i < s->nback; i++)
        if (s->back[i].item == item) return i;
    return -1;
}

static void forget_back(Shop *s, int32_t item)
{
    int32_t i = find_back(s, item);
    if (i < 0) return;
    s->back[i] = s->back[--s->nback];
}

static bool remember_back(Shop *s, int32_t item, int32_t price)
{
    int32_t i = find_back(s, item);
    if (i >= 0) { s->back[i].price = price; return true; }
    if (s->nback == s->capback) {
        int32_t cap = s->capback ? s->capback * 2 : 8;
        Buyback *b = realloc(s->back, (size_t)cap * sizeof *b);
        if (!b) return false;
        s->back = b; s->capback = cap;
    }
    s->back[s->nback].item = item;
    s->back[s->nback].price = price;
    s->nback++;
    return true;
}

/* ---- Tienda -------------------------------------------------------------------- */
FW_API FwShop FW_CALL fw_shop_create(int32_t cols, int32_t rows)
{
    FW_CHECK_INIT(FW_NONE);
    Shop *s = calloc(1, sizeof *s);
    if (!s) { fw__set_error("fw_shop_create: sin memoria"); return FW_NONE; }
    s->stock = fw_inv_create(cols, rows);
    if (!s->stock) { free(s); return FW_NONE; }
    s->sells_at = 1.0f;
    s->buys_at = 0.4f;
    s->buys = 0xFFFFFFFFu;
    FwShop h = fw__pool_add(&g_pool, s);
    if (!h) { fw_inv_free(s->stock); free(s); fw__set_error("fw_shop_create: demasiadas"); }
    return h;
}

FW_API void FW_CALL fw_shop_free(FwShop shop)
{
    if (!fw__ctx.initialized) return;
    Shop *s = fw__pool_remove(&g_pool, shop);
    if (!s) return;
    fw_inv_free(s->stock);
    free_shop(s);
}

FW_API FwInventory FW_CALL fw_shop_stock(FwShop shop)
{
    Shop *s = get(shop, "fw_shop_stock");
    return s ? s->stock : FW_NONE;
}

FW_API void FW_CALL fw_shop_set_rates(FwShop shop, float sells_at, float buys_at)
{
    Shop *s = get(shop, "fw_shop_set_rates");
    if (!s) return;
    s->sells_at = sells_at > 0 ? sells_at : 0;
    s->buys_at = buys_at > 0 ? buys_at : 0;
}

FW_API void FW_CALL fw_shop_set_discount(FwShop shop, float discount)
{
    Shop *s = get(shop, "fw_shop_set_discount");
    if (!s) return;
    s->discount = discount < -0.5f ? -0.5f : (discount > 0.5f ? 0.5f : discount);
}

FW_API void FW_CALL fw_shop_set_buys(FwShop shop, uint32_t kinds)
{
    Shop *s = get(shop, "fw_shop_set_buys");
    if (s) s->buys = kinds;
}

FW_API FwBool FW_CALL fw_shop_add(FwShop shop, int32_t item)
{
    Shop *s = get(shop, "fw_shop_add");
    if (!s) return FW_FALSE;
    if (fw_inv_contains(s->stock, item)) return FW_TRUE;
    return fw_inv_add(s->stock, item);
}

FW_API FwBool FW_CALL fw_shop_remove(FwShop shop, int32_t item)
{
    Shop *s = get(shop, "fw_shop_remove");
    if (!s) return FW_FALSE;
    forget_back(s, item);
    return fw_inv_remove(s->stock, item);
}

FW_API void FW_CALL fw_shop_clear(FwShop shop)
{
    Shop *s = get(shop, "fw_shop_clear");
    if (!s) return;
    fw_inv_clear(s->stock);
    s->nback = 0;
}

/* De 0.25 (roto) a 1 (sano): lo gastado vale menos */
static float condition_factor(int32_t item)
{
    return 0.25f + 0.75f * fw_item_condition(item);
}

static int32_t round_price(float x)
{
    if (x <= 0) return 0;
    int32_t p = (int32_t)floorf(x + 0.5f);
    return p < 1 ? 1 : p;
}

static int32_t price_of(const Shop *s, int32_t item)
{
    int32_t i = find_back(s, item);
    if (i >= 0) return s->back[i].price;
    return round_price((float)fw_item_value(item) * s->sells_at * (1 - s->discount) * condition_factor(item));
}

static int32_t offer_of(const Shop *s, int32_t item)
{
    if (!(s->buys & (1u << (fw_item_kind(item) & 31)))) return 0;
    return round_price((float)fw_item_value(item) * s->buys_at * (1 + s->discount) * condition_factor(item));
}

FW_API int32_t FW_CALL fw_shop_price(FwShop shop, int32_t item)
{
    Shop *s = get(shop, "fw_shop_price");
    if (!s || !fw_inv_contains(s->stock, item)) return 0;
    return price_of(s, item);
}

FW_API int32_t FW_CALL fw_shop_offer(FwShop shop, int32_t item)
{
    Shop *s = get(shop, "fw_shop_offer");
    return s ? offer_of(s, item) : 0;
}

FW_API FwBool FW_CALL fw_shop_is_buyback(FwShop shop, int32_t item)
{
    Shop *s = get(shop, "fw_shop_is_buyback");
    return s && find_back(s, item) >= 0 ? FW_TRUE : FW_FALSE;
}

FW_API int32_t FW_CALL fw_shop_buy(FwShop shop, int32_t item, FwInventory to, int32_t money)
{
    Shop *s = get(shop, "fw_shop_buy");
    if (!s || item <= 0 || !fw_inv_contains(s->stock, item)) return -1;
    int32_t price = price_of(s, item);
    if (price > money) return -1;
    if (to == FW_NONE) {
        if (fw_inv_held()) return -1;                       /* la mano esta ocupada */
        fw_inv_remove(s->stock, item);
        fw_inv_hold(item);
    } else {
        fw_inv_remove(s->stock, item);
        if (!fw_inv_add(to, item)) { fw_inv_add(s->stock, item); return -1; }   /* no entra */
    }
    forget_back(s, item);
    return money - price;
}

FW_API int32_t FW_CALL fw_shop_sell(FwShop shop, int32_t item, FwInventory from, int32_t money)
{
    Shop *s = get(shop, "fw_shop_sell");
    if (!s || item <= 0) return -1;
    int32_t offer = offer_of(s, item);
    if (offer <= 0) return -1;                              /* eso no lo compra */
    if (from == FW_NONE ? fw_inv_held() != item : !fw_inv_contains(from, item)) return -1;
    if (fw_inv_contains(s->stock, item) || !fw_inv_add(s->stock, item)) return -1;   /* no le entra */
    if (from == FW_NONE) fw_inv_release();
    else fw_inv_remove(from, item);
    remember_back(s, item, offer);                          /* se recompra a lo que pago */
    return money + offer;
}

/* ---- Partidas ------------------------------------------------------------------ */
FW_API FwBool FW_CALL fw_shop_to_data(FwShop shop, FwData data, const char *path)
{
    Shop *s = get(shop, "fw_shop_to_data");
    if (!s) return FW_FALSE;
    if (!path || !*path) { fw__set_error("fw_shop_to_data: falta el camino"); return FW_FALSE; }
    char k[320];
    snprintf(k, sizeof k, "%s.stock", path);
    if (!fw_inv_to_data(s->stock, data, k)) return FW_FALSE;
    snprintf(k, sizeof k, "%s.buyback", path);
    fw_data_set_list(data, k);
    for (int32_t i = 0; i < s->nback; i++) {
        snprintf(k, sizeof k, "%s.buyback[%d].item", path, (int)i);
        fw_data_set_number(data, k, s->back[i].item);
        snprintf(k, sizeof k, "%s.buyback[%d].price", path, (int)i);
        fw_data_set_number(data, k, s->back[i].price);
    }
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_shop_from_data(FwShop shop, FwData data, const char *path)
{
    Shop *s = get(shop, "fw_shop_from_data");
    if (!s) return FW_FALSE;
    if (!path || !*path) { fw__set_error("fw_shop_from_data: falta el camino"); return FW_FALSE; }
    char k[320];
    snprintf(k, sizeof k, "%s.stock", path);
    if (fw_data_type(data, k) != FW_DATA_LIST) { fw__set_error("fw_shop_from_data: no hay tienda en '%s'", path); return FW_FALSE; }
    bool ok = fw_inv_from_data(s->stock, data, k);
    s->nback = 0;
    snprintf(k, sizeof k, "%s.buyback", path);
    for (int32_t i = 0, n = fw_data_count(data, k); i < n; i++) {
        char c[320];
        snprintf(c, sizeof c, "%s.buyback[%d].item", path, (int)i);
        int32_t item = (int32_t)fw_data_get_number(data, c, 0);
        snprintf(c, sizeof c, "%s.buyback[%d].price", path, (int)i);
        int32_t price = (int32_t)fw_data_get_number(data, c, 0);
        if (item > 0 && fw_inv_contains(s->stock, item)) remember_back(s, item, price);
    }
    return ok ? FW_TRUE : FW_FALSE;
}
