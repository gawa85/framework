"""Ejemplo 03 - Objeto en movimiento

Una pelota rebota contra los bordes y cambia de color con el tiempo.

  Agrandar la ventana   el juego se escala solo

La velocidad se multiplica por fw_delta() (los segundos que duro el
frame): asi la pelota se mueve igual a 30, 60 o 144 FPS.

Novedades: movimiento con delta, fw_screen_width/height, resolucion logica.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

RADIO = 12              # de la pelota, en pixeles logicos

if not fw_init("03 - Objeto en movimiento", 800, 600, FW_INIT_RESIZABLE):
    sys.exit(1)
# el juego "piensa" en 400x300: fw lo escala al tamano de la ventana
fw_set_logical_size(400, 300, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(20, 24, 40))

x, y = 200.0, 150.0     # posicion, en pixeles logicos
velocidad_x = 140.0     # pixeles por segundo
velocidad_y = 100.0

while fw_frame():
    ancho = fw_screen_width()       # en pixeles logicos: 400 x 300
    alto = fw_screen_height()

    # mover
    segundos = fw_delta()
    x += velocidad_x * segundos
    y += velocidad_y * segundos

    # rebotar: volver adentro e invertir la velocidad
    if x - RADIO < 0:
        x = RADIO
        velocidad_x = -velocidad_x
    if x + RADIO > ancho:
        x = ancho - RADIO
        velocidad_x = -velocidad_x
    if y - RADIO < 0:
        y = RADIO
        velocidad_y = -velocidad_y
    if y + RADIO > alto:
        y = alto - RADIO
        velocidad_y = -velocidad_y

    # dibujo: el borde de la pantalla logica y la pelota
    fw_draw_rect(0, 0, ancho, alto, FW_GRAY)
    tono = fw_time() * 60           # da la vuelta a los colores cada 6 s
    fw_fill_circle(x, y, RADIO, fw_hsv(tono, 0.7, 1, 1))

    fw_draw_debug_text(f"FPS {fw_fps()}  x {x:.0f}  y {y:.0f}", 6, 6, FW_WHITE)

fw_shutdown()
