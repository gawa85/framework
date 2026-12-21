/* fw_inventory_internal.h - (interno) Modelo de inventarios compartido por
 * fw_inventory.c (casillas, objetos, mano) y fw_inventory_ui.c (mouse, dibujo). */
#ifndef FW_INVENTORY_INTERNAL_H
#define FW_INVENTORY_INTERNAL_H
#include "fw_internal.h"

#define FW_ITEM_MAX 65536

typedef struct Inv {
    int32_t  cols, rows;
    int32_t *cells;                   /* objeto que ocupa cada casilla (0 = vacia) */
    int32_t *list, n;                 /* objetos, en orden de llegada */
    float    x, y, cell;
    bool     single;
    uint32_t accept;
} Inv;

typedef struct {
    int32_t     item;                 /* en la mano (0 = nada) */
    float       fx, fy;               /* de donde se agarro: 0..1 del tamano del objeto */
    float       cell;                 /* lado de casilla para dibujarlo */
    FwInventory from;                 /* de donde salio (para devolverlo) */
    int32_t     from_col, from_row;
} Held;

Inv     *fw__inv_get(FwInventory h, const char *fn);
Held    *fw__inv_held(void);
int32_t  fw__item_cols(int32_t item);
int32_t  fw__item_rows(int32_t item);
/* Que pasaria al poner item en (col,row); *other = el objeto que se cambiaria. */
int32_t  fw__inv_try(const Inv *v, int32_t item, int32_t col, int32_t row, int32_t *other);
bool     fw__inv_put(Inv *v, int32_t item, int32_t col, int32_t row);
bool     fw__inv_take(Inv *v, int32_t item);
int32_t  fw__inv_find(const Inv *v, int32_t item, int32_t *col, int32_t *row);   /* false si no esta */
/* Casillas que ocupa en este inventario (en los "single" siempre 1x1). */
void     fw__inv_footprint(const Inv *v, int32_t item, int32_t *w, int32_t *h);

#endif
