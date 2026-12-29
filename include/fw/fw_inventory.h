/*
 * fw_inventory.h - Inventario por casillas, con arrastrar y soltar (estilo Diablo).
 *
 * Los OBJETOS son numeros tuyos (1..65535). Cada uno tiene tamano en
 * casillas y un tipo (0..31) para filtrar donde entra:
 *
 *   fw_item_set_size(ESPADA, 1, 3);  fw_item_set_kind(ESPADA, ARMA);
 *
 *   FwInventory mochila = fw_inv_create(10, 4);
 *   fw_inv_set_layout(mochila, 20, 120, 18);      // en pantalla: x, y, lado de casilla
 *   fw_inv_add(mochila, ESPADA);                  // primer lugar libre
 *
 *   FwInventory mano = fw_inv_create(1, 1);       // ranura de equipo:
 *   fw_inv_set_single(mano, FW_TRUE);             //   un objeto de cualquier tamano
 *   fw_inv_set_accept(mano, 1 << ARMA);           //   solo armas
 *
 *   // cada frame (en coordenadas de pantalla, sin camara):
 *   fw_inv_update(mochila); fw_inv_update(mano);  // click: agarrar / soltar / cambiar
 *   fw_inv_draw(mochila);   fw_inv_draw(mano);    // casillas, objetos y donde caeria
 *   ...dibujar los iconos en fw_inv_item_x/y/w/h...
 *   if (fw_inv_held()) dibujar_icono(fw_inv_held(), fw_inv_held_x(), fw_inv_held_y());
 *
 * Lo que esta "en la mano" es uno solo y se puede llevar de un inventario a
 * otro. Soltar sobre UN objeto los intercambia (el otro pasa a la mano).
 */
#ifndef FW_INVENTORY_H
#define FW_INVENTORY_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Objetos ---------------------------------------------------------------- */
FW_API void    FW_CALL fw_item_set_size(int32_t item, int32_t cols, int32_t rows);   /* 1x1 si no */
FW_API void    FW_CALL fw_item_set_kind(int32_t item, int32_t kind);                 /* 0..31 */
FW_API int32_t FW_CALL fw_item_cols(int32_t item);
FW_API int32_t FW_CALL fw_item_rows(int32_t item);
FW_API int32_t FW_CALL fw_item_kind(int32_t item);

/* Durabilidad: lo que se gasta con el uso (una armadura que recibe golpes, una
 * espada que pega) hasta romperse; se repara. Cada objeto tiene la suya:
 *   fw_item_set_durability(COTA, 120);          // nueva: 120 de 120
 *   fw_item_set_durability(PLACAS, 300);        // dura mas
 *   if (fw_item_wear(COTA, dano * 0.5f)) avisar("se rompio la cota");
 *   if (fw_item_is_broken(COTA)) ...no protege...;
 *   fw_item_repair(COTA, 0);                    // 0 o menos: del todo
 * fw_item_condition: 0..1 (1 nuevo o si no se gasta), para barras y tintes.
 * fw_item_wear devuelve verdadero solo en el golpe que lo rompe. Lo que queda
 * se guarda con fw_inv_to_data (y vuelve con fw_inv_from_data). */
FW_API void   FW_CALL fw_item_set_durability(int32_t item, float max);       /* 0: no se gasta */
FW_API void   FW_CALL fw_item_set_durability_left(int32_t item, float left);
FW_API float  FW_CALL fw_item_durability(int32_t item);         /* lo que queda */
FW_API float  FW_CALL fw_item_max_durability(int32_t item);
FW_API float  FW_CALL fw_item_condition(int32_t item);
FW_API FwBool FW_CALL fw_item_is_broken(int32_t item);
FW_API FwBool FW_CALL fw_item_wear(int32_t item, float amount);   /* verdadero: se rompio ahora */
FW_API float  FW_CALL fw_item_repair(int32_t item, float amount); /* devuelve lo reparado */

/* Propiedades: numeros con nombre que tiene ESE objeto (no su tipo): lo que le
 * dejo la forja, lo que trae un arma unica, el veneno de una flecha. Y un nombre
 * propio, para las piezas unicas. Se guardan con fw_inv_to_data:
 *   fw_item_set_prop(ESPADA, "filo", 1.15f);            // la forja la mejoro
 *   fw_item_add_prop(ESPADA, "temple", 1);               // un golpe mas en el yunque
 *   float filo = fw_item_prop(ESPADA, "filo", 1.0f);     // 1 si no tiene
 *   fw_item_set_name(ESPADA, "Colmillo del Carcelero");
 *   for (int i = 0; i < fw_item_prop_count(ESPADA); i++)  // para una ficha
 *       ... fw_item_prop_name(ESPADA, i) ...
 * Hasta 32 propiedades por objeto, de hasta 23 letras el nombre. */
FW_API void        FW_CALL fw_item_set_prop(int32_t item, const char *name, float value);
FW_API float       FW_CALL fw_item_add_prop(int32_t item, const char *name, float amount);  /* la nueva */
FW_API float       FW_CALL fw_item_prop(int32_t item, const char *name, float default_value);
FW_API FwBool      FW_CALL fw_item_has_prop(int32_t item, const char *name);
FW_API void        FW_CALL fw_item_remove_prop(int32_t item, const char *name);
FW_API int32_t     FW_CALL fw_item_prop_count(int32_t item);
FW_API const char *FW_CALL fw_item_prop_name(int32_t item, int32_t index);   /* "" si no hay */
FW_API void        FW_CALL fw_item_clear_props(int32_t item);                /* y el nombre */
FW_API void        FW_CALL fw_item_set_name(int32_t item, const char *name); /* "" lo borra */
FW_API const char *FW_CALL fw_item_name(int32_t item);                       /* "" si no tiene */

/* Inventarios -------------------------------------------------------------- */
FW_API FwInventory FW_CALL fw_inv_create(int32_t cols, int32_t rows);
FW_API void        FW_CALL fw_inv_free(FwInventory inv);
FW_API void        FW_CALL fw_inv_set_layout(FwInventory inv, float x, float y, float cell_size);
FW_API void        FW_CALL fw_inv_set_single(FwInventory inv, FwBool single);       /* casilla = un objeto */
FW_API void        FW_CALL fw_inv_set_accept(FwInventory inv, uint32_t kinds);      /* bits: 1 << tipo */
FW_API FwBool      FW_CALL fw_inv_add(FwInventory inv, int32_t item);               /* primer lugar libre */
FW_API FwBool      FW_CALL fw_inv_place(FwInventory inv, int32_t item, int32_t col, int32_t row);
FW_API FwBool      FW_CALL fw_inv_can_place(FwInventory inv, int32_t item, int32_t col, int32_t row);
FW_API FwBool      FW_CALL fw_inv_remove(FwInventory inv, int32_t item);
FW_API void        FW_CALL fw_inv_clear(FwInventory inv);
FW_API FwBool      FW_CALL fw_inv_contains(FwInventory inv, int32_t item);
FW_API int32_t     FW_CALL fw_inv_item_at(FwInventory inv, int32_t col, int32_t row);  /* 0 = vacia */
FW_API int32_t     FW_CALL fw_inv_count(FwInventory inv);
FW_API int32_t     FW_CALL fw_inv_item(FwInventory inv, int32_t index);
/* Partidas: los objetos y donde estan (lista en 'path'). from_data vacia el
 * inventario y los vuelve a poner; falso si alguno no entro. */
FW_API FwBool      FW_CALL fw_inv_to_data(FwInventory inv, FwData data, const char *path);
FW_API FwBool      FW_CALL fw_inv_from_data(FwInventory inv, FwData data, const char *path);
FW_API int32_t     FW_CALL fw_inv_item_col(FwInventory inv, int32_t item);
FW_API int32_t     FW_CALL fw_inv_item_row(FwInventory inv, int32_t item);
/* Rectangulo en pantalla donde dibujar el icono. */
FW_API float       FW_CALL fw_inv_item_x(FwInventory inv, int32_t item);
FW_API float       FW_CALL fw_inv_item_y(FwInventory inv, int32_t item);
FW_API float       FW_CALL fw_inv_item_w(FwInventory inv, int32_t item);
FW_API float       FW_CALL fw_inv_item_h(FwInventory inv, int32_t item);

/* Mouse: agarrar y soltar ----------------------------------------------------- */
#define FW_INV_NOTHING  0
#define FW_INV_PICKED   1   /* agarro un objeto                       */
#define FW_INV_PLACED   2   /* solto el de la mano                    */
#define FW_INV_SWAPPED  3   /* solto y agarro el que estaba ahi       */
#define FW_INV_REJECTED 4   /* no entra (lugar ocupado, tipo, borde)  */
FW_API int32_t FW_CALL fw_inv_update(FwInventory inv);                 /* que paso con el click */
FW_API FwBool  FW_CALL fw_inv_is_hovered(FwInventory inv);
FW_API int32_t FW_CALL fw_inv_hovered_item(FwInventory inv);           /* 0 = ninguno (tooltips) */
FW_API int32_t FW_CALL fw_inv_drop_result(FwInventory inv);            /* que pasaria al soltar aca */
FW_API int32_t FW_CALL fw_inv_held(void);                              /* 0 = mano vacia */
FW_API float   FW_CALL fw_inv_held_x(void);                            /* donde dibujarlo */
FW_API float   FW_CALL fw_inv_held_y(void);
FW_API void    FW_CALL fw_inv_hold(int32_t item);                      /* agarrar del piso */
FW_API int32_t FW_CALL fw_inv_release(void);                           /* tirarlo: lo saca de la mano */
FW_API FwBool  FW_CALL fw_inv_return_held(void);                       /* devolverlo a donde estaba */

/* Dibujo por defecto: casillas, contorno de objetos y donde caeria. */
FW_API void FW_CALL fw_inv_draw(FwInventory inv);
FW_API void FW_CALL fw_inv_set_colors(FwColor slot, FwColor item, FwColor ok, FwColor bad);

FW_EXTERN_C_END
#endif /* FW_INVENTORY_H */
