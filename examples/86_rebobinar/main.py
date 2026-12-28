"""Ejemplo 86 - Rebobinar: volver el tiempo atras y ver de nuevo la jugada

Caen piedras (al azar) y hay que esquivarlas. Con R el tiempo vuelve
atras; al soltarla se sigue desde ahi y lo de adelante se borra. El
azar tambien vuelve: si no te moves, caen las mismas piedras. Con
Espacio se ve de nuevo lo que paso en los ultimos 2 segundos.

  flechas  mover     R  rebobinar (mantener)     Espacio  repeticion

Novedades: fw_rewind_start, fw_rewind_set, fw_rewind_get,
fw_rewind_record, fw_rewind_back, fw_rewind_forward, fw_rewind_at_end,
fw_rewind_peek, fw_rewind_seconds.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180
PIEDRAS = 8
SEGUNDOS = 5
NUMEROS = 5 + PIEDRAS * 3

x = 160
y = 150
vida = 5
espera = 0
cuantas = 0
piedra_x = [0] * PIEDRAS
piedra_y = [0] * PIEDRAS
piedra_v = [0] * PIEDRAS
viendo = False


def guardar():
    fw_rewind_set(0, x)
    fw_rewind_set(1, y)
    fw_rewind_set(2, vida)
    fw_rewind_set(3, espera)
    fw_rewind_set(4, cuantas)
    for i in range(PIEDRAS):
        fw_rewind_set(5 + i * 3, piedra_x[i])
        fw_rewind_set(6 + i * 3, piedra_y[i])
        fw_rewind_set(7 + i * 3, piedra_v[i])
    fw_rewind_record()


def cargar():
    global x, y, vida, espera, cuantas
    x = int(fw_rewind_get(0))
    y = int(fw_rewind_get(1))
    vida = int(fw_rewind_get(2))
    espera = int(fw_rewind_get(3))
    cuantas = int(fw_rewind_get(4))
    for i in range(PIEDRAS):
        piedra_x[i] = int(fw_rewind_get(5 + i * 3))
        piedra_y[i] = int(fw_rewind_get(6 + i * 3))
        piedra_v[i] = int(fw_rewind_get(7 + i * 3))


def sacar_piedra(i):
    global cuantas
    cuantas = cuantas - 1
    piedra_x[i] = piedra_x[cuantas]
    piedra_y[i] = piedra_y[cuantas]
    piedra_v[i] = piedra_v[cuantas]


def jugar():
    global x, y, vida, espera, cuantas
    if vida <= 0:
        return
    if fw_is_key_down(FW_KEY_LEFT) and x > 8:
        x = x - 2
    if fw_is_key_down(FW_KEY_RIGHT) and x < ANCHO - 8:
        x = x + 2
    if fw_is_key_down(FW_KEY_UP) and y > 40:
        y = y - 2
    if fw_is_key_down(FW_KEY_DOWN) and y < ALTO - 8:
        y = y + 2
    espera = espera - 1
    if espera <= 0 and cuantas < PIEDRAS:
        piedra_x[cuantas] = fw_random_int(10, ANCHO - 10)
        piedra_y[cuantas] = -6
        piedra_v[cuantas] = fw_random_int(1, 3)
        cuantas = cuantas + 1
        espera = 14
    i = 0
    while i < cuantas:
        piedra_y[i] = piedra_y[i] + piedra_v[i]
        if abs(piedra_x[i] - x) < 10 and abs(piedra_y[i] - y) < 10:
            vida = vida - 1
            sacar_piedra(i)
        elif piedra_y[i] > ALTO + 6:
            sacar_piedra(i)
        else:
            i = i + 1


def tiempo():
    global viendo
    if viendo:                                        # repeticion: hacia adelante de a uno
        fw_rewind_forward(1)
        cargar()
        if fw_rewind_at_end():
            viendo = False
        return
    if fw_was_key_pressed(FW_KEY_SPACE) and fw_rewind_back(120) > 0:
        cargar()
        viendo = True
        return
    if fw_is_key_down(FW_KEY_R):
        if fw_rewind_back(2) > 0:                     # el doble de rapido
            cargar()
        return
    jugar()
    guardar()


def dibujar():
    fw_clear(fw_rgb(26, 30, 40))
    for atras in (30, 20, 10):                        # el rastro de antes
        fx = fw_rewind_peek(atras, 0)
        fy = fw_rewind_peek(atras, 1)
        fw_fill_rect(fx - 5, fy - 5, 10, 10, fw_rgba(120, 170, 255, 50))
    for i in range(cuantas):
        fw_fill_circle(piedra_x[i], piedra_y[i], 6, fw_rgb(150, 120, 100))
    fw_fill_rect(x - 7, y - 7, 14, 14, fw_rgb(120, 170, 255))
    fw_draw_debug_text("vida %d" % vida, 8, 8, FW_WHITE)
    fw_fill_rect(8, 20, 100, 4, fw_rgb(50, 56, 70))
    fw_fill_rect(8, 20, fw_rewind_seconds() * 100 / SEGUNDOS, 4, fw_rgb(120, 200, 255))
    if viendo:
        fw_draw_debug_text("REPETICION", 120, 8, FW_YELLOW)
    elif fw_is_key_down(FW_KEY_R):
        fw_draw_debug_text("<< REBOBINANDO", 120, 8, fw_rgb(120, 200, 255))
    elif vida <= 0:
        fw_draw_debug_text("Perdiste. R para volver", 120, 8, fw_rgb(255, 120, 110))


if not fw_init("86 - Rebobinar", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
fw_random_seed(7)
fw_rewind_start(SEGUNDOS, NUMEROS)
guardar()

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    tiempo()
    dibujar()

fw_shutdown()
