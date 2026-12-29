/*
 * fw_shop.h - Comercio: comprar, vender y recomprar (estilo Diablo).
 *
 * Una tienda tiene su mercaderia en un inventario por casillas (fw_inventory.h),
 * asi se dibuja y se arrastra como cualquier otro. Los precios salen del VALOR
 * de cada objeto (fw_item_set_value) y de las tasas de la tienda:
 *
 *   precio  = valor x vende_a x (1 - descuento) x estado
 *   oferta  = valor x compra_a x (1 + descuento) x estado
 *
 * donde estado va de 0.25 (roto) a 1 (sano) segun fw_item_condition: lo gastado
 * vale menos. El descuento (-0.5 .. 0.5) es lo que el juego quiera: fe, fama,
 * regateo. Cada tienda compra solo ciertos TIPOS de objeto (fw_item_set_kind):
 * el herrero armas y armaduras, la curandera frascos.
 *
 * Lo que se le vende queda a la venta para RECOMPRARLO al mismo precio que se
 * cobro (por si fue sin querer), hasta que se lo lleve otro o se renueve.
 *
 *   fw_item_set_value(ESPADA, 120);
 *   FwShop herrero = fw_shop_create(6, 5);
 *   fw_shop_set_rates(herrero, 1.0f, 0.4f);        // vende al valor, paga el 40%
 *   fw_shop_set_buys(herrero, 1 << ARMA);
 *   fw_shop_add(herrero, ESPADA);
 *   fw_inv_set_layout(fw_shop_stock(herrero), 20, 40, 18);
 *   ...
 *   int32_t queda = fw_shop_buy(herrero, ESPADA, mochila, oro);   // -1: no alcanza o no entra
 *   if (queda >= 0) oro = queda;
 *   int32_t ahora = fw_shop_sell(herrero, ESCUDO, mochila, oro);  // -1: no lo compra
 *
 * Con inventario FW_NONE la mano (fw_inv_held) hace de inventario: comprar deja
 * el objeto en la mano y vender toma el que esta en la mano. Asi se compra y se
 * vende arrastrando.
 */
#ifndef FW_SHOP_H
#define FW_SHOP_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* El valor de un objeto (en la moneda del juego; 0 si no se le puso) */
FW_API void    FW_CALL fw_item_set_value(int32_t item, int32_t value);
FW_API int32_t FW_CALL fw_item_value(int32_t item);

FW_API FwShop      FW_CALL fw_shop_create(int32_t cols, int32_t rows);
FW_API void        FW_CALL fw_shop_free(FwShop shop);
FW_API FwInventory FW_CALL fw_shop_stock(FwShop shop);          /* lo que tiene a la venta */
/* sells_at: cuanto del valor cobra (1 = el valor); buys_at: cuanto paga (0.4 = 40%) */
FW_API void   FW_CALL fw_shop_set_rates(FwShop shop, float sells_at, float buys_at);
FW_API void   FW_CALL fw_shop_set_discount(FwShop shop, float discount);   /* -0.5 .. 0.5 */
FW_API void   FW_CALL fw_shop_set_buys(FwShop shop, uint32_t kinds);       /* bits: 1 << tipo; 0 nada */
FW_API FwBool FW_CALL fw_shop_add(FwShop shop, int32_t item);              /* a la venta */
FW_API FwBool FW_CALL fw_shop_remove(FwShop shop, int32_t item);
FW_API void   FW_CALL fw_shop_clear(FwShop shop);                          /* renovar: sin mercaderia */

/* Cuanto cuesta comprarle un objeto suyo (0 si no lo tiene) y cuanto paga por
 * uno del jugador (0 si no compra eso) */
FW_API int32_t FW_CALL fw_shop_price(FwShop shop, int32_t item);
FW_API int32_t FW_CALL fw_shop_offer(FwShop shop, int32_t item);
FW_API FwBool  FW_CALL fw_shop_is_buyback(FwShop shop, int32_t item);      /* se lo vendio el jugador */

/* Devuelven la plata que queda despues, o -1 si no se pudo (no alcanza, no
 * entra, no lo tiene, no compra eso). Inventario FW_NONE: la mano. */
FW_API int32_t FW_CALL fw_shop_buy(FwShop shop, int32_t item, FwInventory to, int32_t money);
FW_API int32_t FW_CALL fw_shop_sell(FwShop shop, int32_t item, FwInventory from, int32_t money);

/* Para guardar la partida: la mercaderia y lo que se puede recomprar */
FW_API FwBool FW_CALL fw_shop_to_data(FwShop shop, FwData data, const char *path);
FW_API FwBool FW_CALL fw_shop_from_data(FwShop shop, FwData data, const char *path);

FW_EXTERN_C_END
#endif /* FW_SHOP_H */
