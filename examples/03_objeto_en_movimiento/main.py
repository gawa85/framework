"""Ejemplo 03 - Objeto en movimiento
Una pelota rebota contra los bordes. La velocidad se multiplica por
fw_delta() (segundos del frame), asi se mueve igual a 30, 60 o 144 FPS.
Novedades: movimiento con delta, fw_screen_width/height, resolucion logica.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

if not fw_init("03 - Objeto en movimiento", 800, 600, FW_INIT_RESIZABLE):
    sys.exit(1)

# El juego "piensa" en 400x300: fw lo escala a la ventana (proba agrandarla).
fw_set_logical_size(400, 300, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(20, 24, 40))

x, y = 200.0, 150.0       # posicion  (pixeles logicos)
vx, vy = 140.0, 100.0     # velocidad (pixeles / segundo)
radio = 12

while fw_frame():
    dt = fw_delta()
    x += vx * dt
    y += vy * dt

    # Rebote: invertir la velocidad al tocar un borde
    if x - radio < 0:                  x, vx = radio, -vx
    if x + radio > fw_screen_width():  x, vx = fw_screen_width() - radio, -vx
    if y - radio < 0:                  y, vy = radio, -vy
    if y + radio > fw_screen_height(): y, vy = fw_screen_height() - radio, -vy

    fw_draw_rect(0, 0, fw_screen_width(), fw_screen_height(), FW_GRAY)
    fw_fill_circle(x, y, radio, fw_hsv(fw_time() * 60, 0.7, 1, 1))

    fw_draw_debug_text(f"FPS {fw_fps()}  x {x:.0f}  y {y:.0f}", 6, 6, FW_WHITE)

fw_shutdown()
