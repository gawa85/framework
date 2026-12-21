/* fw_inventory_ui.c - Mouse y dibujo de los inventarios (en pantalla).
 * Usa el modelo de fw_inventory.c y la API publica de entrada y dibujo. */
#include "fw_inventory_internal.h"
#include <math.h>
#include <string.h>

static struct { FwColor slot, item, ok, bad; } C = { 0x1E1A24D0u, 0x5A5068FFu, 0x50DC6478u, 0xF0465078u };

FW_API void FW_CALL fw_inv_set_colors(FwColor slot, FwColor item, FwColor ok, FwColor bad)
{
    FW_CHECK_INIT_VOID();
    C.slot = slot; C.item = item; C.ok = ok; C.bad = bad;
}

static float mx(void) { return fw_mouse_x(); }
static float my(void) { return fw_mouse_y(); }

static bool hovered(const Inv *v)
{
    return mx() >= v->x && my() >= v->y && mx() < v->x + (float)v->cols * v->cell && my() < v->y + (float)v->rows * v->cell;
}

/* Casilla donde caeria la esquina del objeto de la mano: se mantiene el punto
 * de donde se agarro, y se redondea a la casilla mas cercana. */
static void drop_cell(const Inv *v, int32_t *col, int32_t *row)
{
    const Held *H = fw__inv_held();
    int32_t w, h;
    fw__inv_footprint(v, H->item, &w, &h);
    if (v->single) {
        *col = (int32_t)floorf((mx() - v->x) / v->cell);
        *row = (int32_t)floorf((my() - v->y) / v->cell);
        return;
    }
    float left = mx() - H->fx * (float)w * v->cell, top = my() - H->fy * (float)h * v->cell;
    *col = (int32_t)floorf((left - v->x) / v->cell + 0.5f);
    *row = (int32_t)floorf((top - v->y) / v->cell + 0.5f);
}

FW_API FwBool FW_CALL fw_inv_is_hovered(FwInventory h) { Inv *v = fw__inv_get(h, "fw_inv_is_hovered"); return v && hovered(v); }

FW_API int32_t FW_CALL fw_inv_hovered_item(FwInventory h)
{
    Inv *v = fw__inv_get(h, "fw_inv_hovered_item");
    if (!v || !hovered(v)) return 0;
    return v->cells[(int32_t)((my() - v->y) / v->cell) * v->cols + (int32_t)((mx() - v->x) / v->cell)];
}

FW_API int32_t FW_CALL fw_inv_drop_result(FwInventory h)
{
    Inv *v = fw__inv_get(h, "fw_inv_drop_result");
    const Held *H = fw__inv_held();
    if (!v || !H->item || !hovered(v)) return FW_INV_NOTHING;
    int32_t c, r, other;
    drop_cell(v, &c, &r);
    return fw__inv_try(v, H->item, c, r, &other);
}

FW_API int32_t FW_CALL fw_inv_update(FwInventory h)
{
    Inv *v = fw__inv_get(h, "fw_inv_update");
    Held *H = fw__inv_held();
    if (!v) return FW_INV_NOTHING;
    if (hovered(v) && H->item && !v->single) H->cell = v->cell;       /* dibujarlo a la escala de aca */
    if (!hovered(v) || !fw_was_mouse_pressed(FW_MOUSE_LEFT)) return FW_INV_NOTHING;

    if (!H->item) {                                                   /* agarrar */
        int32_t c = (int32_t)((mx() - v->x) / v->cell), r = (int32_t)((my() - v->y) / v->cell);
        int32_t item = v->cells[r * v->cols + c], ic, ir, w, hh;
        if (!item) return FW_INV_NOTHING;
        fw__inv_find(v, item, &ic, &ir);
        fw__inv_footprint(v, item, &w, &hh);
        H->item = item;
        H->fx = v->single ? 0.5f : (mx() - (v->x + (float)ic * v->cell)) / ((float)w * v->cell);
        H->fy = v->single ? 0.5f : (my() - (v->y + (float)ir * v->cell)) / ((float)hh * v->cell);
        H->cell = v->cell;
        H->from = h; H->from_col = ic; H->from_row = ir;
        fw__inv_take(v, item);
        return FW_INV_PICKED;
    }

    int32_t c, r, other;                                              /* soltar */
    drop_cell(v, &c, &r);
    int32_t res = fw__inv_try(v, H->item, c, r, &other);
    if (res == FW_INV_REJECTED) return res;
    int32_t oc = 0, orow = 0;
    if (res == FW_INV_SWAPPED) { fw__inv_find(v, other, &oc, &orow); fw__inv_take(v, other); }
    fw__inv_put(v, H->item, c, r);
    if (res == FW_INV_SWAPPED) {
        H->item = other; H->fx = H->fy = 0.5f; H->from = h; H->from_col = oc; H->from_row = orow;
    } else {
        H->item = 0; H->from = FW_NONE;
    }
    return res;
}

FW_API float FW_CALL fw_inv_held_x(void)
{
    FW_CHECK_INIT(0);
    const Held *H = fw__inv_held();
    return mx() - H->fx * (float)fw__item_cols(H->item) * H->cell;
}

FW_API float FW_CALL fw_inv_held_y(void)
{
    FW_CHECK_INIT(0);
    const Held *H = fw__inv_held();
    return my() - H->fy * (float)fw__item_rows(H->item) * H->cell;
}

/* ---- Rectangulo de un objeto en pantalla ---------------------------------------- */
static bool rect(FwInventory h, int32_t item, float *x, float *y, float *w, float *hh, const char *fn)
{
    Inv *v = fw__inv_get(h, fn);
    int32_t c, r, fw_, fh;
    if (!v || item <= 0 || !fw__inv_find(v, item, &c, &r)) { *x = *y = *w = *hh = 0; return false; }
    fw__inv_footprint(v, item, &fw_, &fh);
    *x = v->x + (float)c * v->cell; *y = v->y + (float)r * v->cell;
    *w = (float)fw_ * v->cell; *hh = (float)fh * v->cell;
    return true;
}
FW_API float FW_CALL fw_inv_item_x(FwInventory h, int32_t item) { float x, y, w, hh; rect(h, item, &x, &y, &w, &hh, "fw_inv_item_x"); return x; }
FW_API float FW_CALL fw_inv_item_y(FwInventory h, int32_t item) { float x, y, w, hh; rect(h, item, &x, &y, &w, &hh, "fw_inv_item_y"); return y; }
FW_API float FW_CALL fw_inv_item_w(FwInventory h, int32_t item) { float x, y, w, hh; rect(h, item, &x, &y, &w, &hh, "fw_inv_item_w"); return w; }
FW_API float FW_CALL fw_inv_item_h(FwInventory h, int32_t item) { float x, y, w, hh; rect(h, item, &x, &y, &w, &hh, "fw_inv_item_h"); return hh; }

/* ---- Dibujo por defecto ---------------------------------------------------------- */
FW_API void FW_CALL fw_inv_draw(FwInventory h)
{
    Inv *v = fw__inv_get(h, "fw_inv_draw");
    if (!v) return;
    bool cam = fw__cam_active();
    fw__cam_set_active(false);                                      /* el inventario va en pantalla */
    for (int32_t r = 0; r < v->rows; r++)
        for (int32_t c = 0; c < v->cols; c++) {
            float x = v->x + (float)c * v->cell, y = v->y + (float)r * v->cell;
            fw_fill_rect(x + 1, y + 1, v->cell - 2, v->cell - 2, C.slot);
        }
    for (int32_t i = 0; i < v->n; i++) {
        float x, y, w, hh;
        rect(h, v->list[i], &x, &y, &w, &hh, "fw_inv_draw");
        fw_fill_rect(x + 1, y + 1, w - 2, hh - 2, C.item);
        if (fw_inv_hovered_item(h) == v->list[i] && !fw__inv_held()->item) fw_draw_rect(x + 1, y + 1, w - 2, hh - 2, FW_WHITE);
    }
    int32_t res = fw_inv_drop_result(h);                             /* donde caeria */
    if (res != FW_INV_NOTHING) {
        int32_t c, r, w, hh;
        drop_cell(v, &c, &r);
        fw__inv_footprint(v, fw__inv_held()->item, &w, &hh);
        float x0 = v->x + (float)c * v->cell, y0 = v->y + (float)r * v->cell;
        float x1 = x0 + (float)w * v->cell, y1 = y0 + (float)hh * v->cell;   /* recortado al inventario */
        x0 = fmaxf(x0, v->x); y0 = fmaxf(y0, v->y);
        x1 = fminf(x1, v->x + (float)v->cols * v->cell); y1 = fminf(y1, v->y + (float)v->rows * v->cell);
        if (x1 > x0 && y1 > y0) fw_fill_rect(x0, y0, x1 - x0, y1 - y0, res == FW_INV_REJECTED ? C.bad : C.ok);
    }
    fw__cam_set_active(cam);
}
