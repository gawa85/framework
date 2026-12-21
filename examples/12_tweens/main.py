"""Ejemplo 12 - Tweens: animaciones con curvas suaves

A la izquierda, un menu que ENTRA animado: el titulo cae y rebota, los
botones se deslizan uno tras otro y el boton elegido "late".
A la derecha, todas las curvas (FW_EASE_*) lado a lado para compararlas.

  Arriba / Abajo   elegir boton
  Espacio          repetir la entrada

Un tween es un numero que va de un valor a otro en un tiempo, siguiendo
una curva: se crea una vez y cada frame se le pide su valor.

Novedades: fw_tween_create / fw_tween_value / fw_tween_set_delay /
fw_tween_restart, repeticion ONCE / PINGPONG, fw_ease + fw_lerp.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

BOTONES = 3
BOTON_ANCHO = 140
BOTON_ALTO = 28

TEXTOS = ["Jugar", "Opciones", "Salir"]
CURVAS = [
    "LINEAR", "IN_QUAD", "OUT_QUAD", "IN_OUT_QUAD", "IN_CUBIC", "OUT_CUBIC",
    "IN_OUT_CUBIC", "IN_OUT_SINE", "OUT_BACK", "OUT_ELASTIC", "OUT_BOUNCE",
]

titulo = 0
letra = 0

caida = 0               # altura del titulo
boton = []              # x de cada boton
latido = 0              # cuanto crece el boton elegido
brillo = 0              # opacidad del boton elegido
demo = 0                # de 0 a 1 y vuelta, para las curvas
elegido = 0             # boton elegido


def cargar_letras():
    global titulo, letra
    titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 30)
    letra = fw_font_load("assets/DejaVuSans.ttf", 14)
    return titulo and letra


def crear_tweens():
    global caida, latido, brillo, demo
    # entrada del menu: cada tween va de un valor a otro con su curva
    caida = fw_tween_create(-50, 40, 1.2, FW_EASE_OUT_BOUNCE, FW_TWEEN_ONCE)
    for i in range(BOTONES):
        boton.append(fw_tween_create(-160, 40, 0.7, FW_EASE_OUT_BACK, FW_TWEEN_ONCE))
        fw_tween_set_delay(boton[i], 0.5 + i * 0.15)       # uno detras del otro
    latido = fw_tween_create(0, 6, 0.5, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG)
    brillo = fw_tween_create(90, 255, 0.8, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG)

    # demo de curvas: un solo tween lineal de 0 a 1 que va y vuelve;
    # cada fila le aplica su curva con fw_ease
    demo = fw_tween_create(0, 1, 1.6, FW_EASE_LINEAR, FW_TWEEN_PINGPONG)


def repetir_entrada():
    fw_tween_restart(caida)
    for i in range(BOTONES):
        fw_tween_restart(boton[i])      # respeta la demora


def dibujar_menu():
    fw_draw_text(titulo, "TWEENS", 40, fw_tween_value(caida), FW_YELLOW)

    for i in range(BOTONES):
        x = fw_tween_value(boton[i])
        y = 110 + i * 40
        crece = 0
        fondo = fw_rgba(60, 60, 90, 200)
        if i == elegido:
            crece = fw_tween_value(latido)
            fondo = fw_rgba(70, 110, 220, int(fw_tween_value(brillo)))
        # crece hacia los cuatro lados, sin moverse de lugar
        ancho = BOTON_ANCHO + crece * 2
        alto = BOTON_ALTO + crece
        fw_fill_rect(x - crece, y - crece / 2, ancho, alto, fondo)
        centro_x = x + BOTON_ANCHO / 2
        fw_draw_text_aligned(letra, TEXTOS[i], centro_x, y + 6, FW_ALIGN_CENTER, FW_WHITE)
    fw_draw_debug_text("Espacio: repetir", 40, 248, FW_GRAY)


def dibujar_curvas():
    """Una fila por curva: la bolita va de izquierda a derecha con esa curva."""
    t = fw_tween_value(demo)
    fw_draw_line(250, 20, 250, 258, fw_rgb(60, 60, 90))
    fw_draw_line(460, 20, 460, 258, fw_rgb(60, 60, 90))
    for curva in range(FW_EASE_COUNT):
        y = 26 + curva * 21.5
        x = fw_lerp(256, 454, fw_ease(curva, t))
        fw_draw_debug_text(CURVAS[curva], 254, y - 10, FW_GRAY)
        fw_draw_line(250, y + 4, 460, y + 4, fw_rgb(40, 40, 64))
        fw_fill_circle(x, y + 4, 4, fw_hsv(curva * 32, 0.6, 1, 1))


if not fw_init("12 - Tweens", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(22, 24, 44))

if not cargar_letras():
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
crear_tweens()

while fw_frame():
    # entrada
    if fw_was_key_pressed(FW_KEY_SPACE):
        repetir_entrada()
    if fw_was_key_pressed(FW_KEY_DOWN):
        elegido = (elegido + 1) % BOTONES
    if fw_was_key_pressed(FW_KEY_UP):
        elegido = (elegido + BOTONES - 1) % BOTONES

    # dibujo
    dibujar_menu()
    dibujar_curvas()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
