"""Ejemplo 100 - Nieve y nubes

Un campo de dia. La nieve cae lenta, se mece y el viento la lleva mucho
mas que a la lluvia. Las nubes no tapan la vista: son sombras grandes y
suaves que el viento arrastra por el suelo. Todo llega de a poco.

  Arriba / abajo         mas o menos nieve
  Derecha / izquierda    el viento, hacia un lado o el otro
  N / M                  mas o menos nubes
  1 2 3 4                despejado, nublado, nevada, ventisca
  Esc                    salir

Novedades: fw_weather_set_snow, fw_weather_set_clouds, fw_weather_snow_level,
fw_weather_cloud_level, fw_weather_wind_level.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180
ZOOM = 4
CAMBIO = 1              # segundos que tarda en llegar a lo pedido

nieve = 4               # en decimos: 0 a 10
nubes = 5
viento = 2              # en decimos: -10 a 10


def acotar(valor, minimo, maximo):
    """Entre un minimo y un maximo"""
    if valor < minimo:
        return minimo
    if valor > maximo:
        return maximo
    return valor


def pedir(nueva_nieve, nuevas_nubes, nuevo_viento):
    global nieve, nubes, viento
    nieve = acotar(nueva_nieve, 0, 10)
    nubes = acotar(nuevas_nubes, 0, 10)
    viento = acotar(nuevo_viento, -10, 10)
    fw_weather_set_snow(nieve / 10.0)
    fw_weather_set_clouds(nubes / 10.0)
    fw_weather_set_wind(viento / 10.0)


def teclas():
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()
    if fw_was_key_pressed(FW_KEY_UP):     pedir(nieve + 1, nubes, viento)
    if fw_was_key_pressed(FW_KEY_DOWN):   pedir(nieve - 1, nubes, viento)
    if fw_was_key_pressed(FW_KEY_RIGHT):  pedir(nieve, nubes, viento + 1)
    if fw_was_key_pressed(FW_KEY_LEFT):   pedir(nieve, nubes, viento - 1)
    if fw_was_key_pressed(FW_KEY_N):      pedir(nieve, nubes + 1, viento)
    if fw_was_key_pressed(FW_KEY_M):      pedir(nieve, nubes - 1, viento)
    if fw_was_key_pressed(FW_KEY_1):      pedir(0, 1, 1)        # despejado
    if fw_was_key_pressed(FW_KEY_2):      pedir(0, 9, 3)        # nublado
    if fw_was_key_pressed(FW_KEY_3):      pedir(7, 8, 1)        # nevada
    if fw_was_key_pressed(FW_KEY_4):      pedir(10, 10, -9)     # ventisca


def dibujar_campo():
    """Un campo de dia: pasto, un camino y una casa"""
    fw_clear(fw_rgb(96, 112, 80))
    fw_fill_rect(0, 100, ANCHO, 16, fw_rgb(140, 124, 96))
    for x in range(0, ANCHO, 24):
        fw_fill_rect(x + 6, 60 + (x // 24) % 3 * 14, 2, 2, fw_rgb(70, 86, 58))
    fw_fill_rect(200, 50, 60, 40, fw_rgb(150, 136, 120))
    fw_fill_rect(196, 40, 68, 12, fw_rgb(110, 60, 50))
    fw_fill_rect(224, 70, 12, 20, fw_rgb(70, 50, 40))


def dibujar_barra(nombre, pedido, ahora, y):
    """Una barra: lo pedido (el numero) y lo que hay ahora (lleno: llega de a poco)"""
    fw_fill_rect(4, y - 2, 236, 12, fw_rgba(0, 0, 0, 120))
    fw_draw_debug_text(nombre, 8, y, fw_rgb(230, 230, 240))
    fw_draw_rect(100, y, 101, 8, fw_rgb(200, 200, 220))
    lleno = int(99 * ahora)
    fw_fill_rect(101, y + 1, lleno, 6, fw_rgb(220, 226, 240))
    fw_draw_debug_text(f"{pedido}/10", 206, y, fw_rgb(230, 230, 240))


def main():
    if not fw_init("100 - Nieve y nubes", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE):
        return 1
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
    fw_weather_set_transition(CAMBIO)
    pedir(nieve, nubes, viento)

    while fw_frame():
        # entrada
        teclas()

        # dibujo
        dibujar_campo()
        fw_weather_draw()

        # interfaz
        dibujar_barra("Nieve", nieve, fw_weather_snow_level(), 8)
        dibujar_barra("Nubes", nubes, fw_weather_cloud_level(), 22)
        fw_draw_debug_text(f"Viento {viento}/10", 8, 36, fw_rgb(230, 230, 240))
        fw_draw_debug_text("1 sol 2 nublado 3 nevada 4 ventisca", 4, ALTO - 12,
                           fw_rgb(30, 34, 30))

    fw_shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
