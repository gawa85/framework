"""Ejemplo 98 - Tienda

Un herrero de pueblo: a la izquierda lo que vende, a la derecha la mochila.
Un click en algo suyo lo compra; un click en algo tuyo se lo vende. Paga
menos de lo que cobra, menos todavia por lo gastado, y no compra cualquier
cosa: frascos no. Lo que le vendes queda a la venta al mismo precio que te
pago, por si fue sin querer (recompra).

  Click     comprar o vender
  F         tener fe o no: el herrero es devoto y le hace precio al que reza
  R         renovar la mercaderia
  Esc       salir

Novedades: fw_shop_create, fw_shop_stock, fw_shop_set_rates, fw_shop_set_buys,
fw_shop_set_discount, fw_shop_add, fw_shop_clear, fw_shop_price, fw_shop_offer,
fw_shop_is_buyback, fw_shop_buy, fw_shop_sell, fw_item_set_value.
"""
import os
import sys
from collections import namedtuple
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180
ZOOM = 4
CASILLA = 16            # pixeles
ORO_INICIAL = 150
DESCUENTO_FE = 0.2

ARMA = 1
DEFENSA = 2
FRASCO = 3

# ancho y alto en casillas; durabilidad 0: no se gasta; gastado: cuanto le falta al empezar
Objeto = namedtuple("Objeto", "nombre tipo ancho alto valor durabilidad gastado rojo verde azul")

OBJETOS = [
    #      nombre          tipo     an al valor dura gas  color
    Objeto("espada",       ARMA,    1, 3, 120, 100,  0, 170, 175, 190),
    Objeto("hacha",        ARMA,    2, 3, 160, 100,  0, 150, 120, 100),
    Objeto("escudo",       DEFENSA, 2, 2,  90, 100,  0, 120,  90,  60),
    Objeto("yelmo",        DEFENSA, 2, 2, 110, 100,  0, 140, 140, 150),
    Objeto("frasco",       FRASCO,  1, 1,  25,   0,  0, 170,  40,  50),
    Objeto("daga gastada", ARMA,    1, 2,  60, 100, 70, 110, 105, 100),
    Objeto("maza vieja",   ARMA,    1, 3,  80, 100, 40, 100, 100, 110),
]
CUANTOS = len(OBJETOS)

herrero = 0
mochila = 0
oro = ORO_INICIAL
con_fe = 0
aviso = ""


def preparar():
    """Los objetos son el numero de su fila + 1"""
    global herrero, mochila
    for i in range(CUANTOS):
        o = OBJETOS[i]
        numero = i + 1
        fw_item_set_size(numero, o.ancho, o.alto)
        fw_item_set_kind(numero, o.tipo)
        fw_item_set_value(numero, o.valor)
        if o.durabilidad > 0:
            fw_item_set_durability(numero, float(o.durabilidad))
            fw_item_wear(numero, float(o.gastado))
    herrero = fw_shop_create(6, 6)
    fw_shop_set_rates(herrero, 1.0, 0.4)                       # cobra el valor, paga 40%
    fw_shop_set_buys(herrero, (1 << ARMA) | (1 << DEFENSA))    # frascos no
    fw_inv_set_layout(fw_shop_stock(herrero), 16, 40, CASILLA)
    mochila = fw_inv_create(6, 6)
    fw_inv_set_layout(mochila, 208, 40, CASILLA)


def renovar():
    """Lo de siempre a la venta; lo gastado y el frasco ya estan en la mochila"""
    fw_shop_clear(herrero)
    for numero in range(1, 5):
        if not fw_inv_contains(mochila, numero):
            fw_shop_add(herrero, numero)


def comprar_o_vender():
    global oro, aviso
    de_el = fw_inv_hovered_item(fw_shop_stock(herrero))
    mio = fw_inv_hovered_item(mochila)
    if de_el:
        queda = fw_shop_buy(herrero, de_el, mochila, oro)
        if queda < 0:
            aviso = "no alcanza o no entra"
        else:
            aviso = f"compraste {OBJETOS[de_el - 1].nombre} por {oro - queda}"
        if queda >= 0:
            oro = queda
    if mio:
        ahora = fw_shop_sell(herrero, mio, mochila, oro)
        if ahora < 0:
            aviso = "eso no lo compra"
        else:
            aviso = f"vendiste {OBJETOS[mio - 1].nombre} por {ahora - oro}"
        if ahora >= 0:
            oro = ahora


def teclas():
    global con_fe
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()
    if fw_was_key_pressed(FW_KEY_R): renovar()
    if fw_was_key_pressed(FW_KEY_F):
        con_fe = 1 - con_fe
        fw_shop_set_discount(herrero, DESCUENTO_FE if con_fe else 0)
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        comprar_o_vender()


def dibujar_objetos(inv):
    """Cada objeto: un rectangulo de su color; lo gastado, mas oscuro"""
    for i in range(fw_inv_count(inv)):
        numero = fw_inv_item(inv, i)
        o = OBJETOS[numero - 1]
        luz = 40 + int(60 * fw_item_condition(numero))
        x = fw_inv_item_x(inv, numero)
        y = fw_inv_item_y(inv, numero)
        fw_fill_rect(x + 2, y + 2, fw_inv_item_w(inv, numero) - 4, fw_inv_item_h(inv, numero) - 4,
                     fw_rgb(o.rojo * luz // 100, o.verde * luz // 100, o.azul * luz // 100))


def dibujar_precio():
    """Abajo: que es lo que esta bajo el mouse y cuanto vale"""
    de_el = fw_inv_hovered_item(fw_shop_stock(herrero))
    mio = fw_inv_hovered_item(mochila)
    if de_el:
        recompra = " (recompra)" if fw_shop_is_buyback(herrero, de_el) else ""
        texto = f"{OBJETOS[de_el - 1].nombre}: cuesta {fw_shop_price(herrero, de_el)}{recompra}"
        fw_draw_debug_text(texto, 16, 152, fw_rgb(230, 210, 160))
    if mio:
        oferta = fw_shop_offer(herrero, mio)
        if oferta > 0:
            texto = f"{OBJETOS[mio - 1].nombre}: te paga {oferta}"
        else:
            texto = f"{OBJETOS[mio - 1].nombre}: no lo compra"
        fw_draw_debug_text(texto, 16, 152, fw_rgb(160, 210, 230))


def dibujar():
    fw_clear(fw_rgb(24, 20, 22))
    fw_draw_debug_text("el herrero", 16, 26, fw_rgb(200, 180, 150))
    fw_draw_debug_text("tu mochila", 208, 26, fw_rgb(200, 180, 150))
    fw_inv_draw(fw_shop_stock(herrero))
    fw_inv_draw(mochila)
    dibujar_objetos(fw_shop_stock(herrero))
    dibujar_objetos(mochila)
    texto = f"oro {oro}   fe: {'si' if con_fe else 'no'}"
    fw_draw_debug_text(texto, 16, 6, fw_rgb(240, 200, 90))
    dibujar_precio()
    fw_draw_debug_text(aviso, 16, 164, fw_rgb(200, 200, 200))


def main():
    if not fw_init("98 - Tienda", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE):
        return 1
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
    preparar()
    renovar()
    fw_inv_add(mochila, 5)
    fw_inv_add(mochila, 6)
    fw_inv_add(mochila, 7)

    while fw_frame():
        teclas()
        dibujar()

    fw_shop_free(herrero)
    fw_inv_free(mochila)
    fw_shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
