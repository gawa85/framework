"""Ejemplo 05 - Sprites: imagenes, animacion y rotacion
Un slime animado junta monedas que giran sobre un piso de baldosas.
Las imagenes estan en assets/ (generadas por assets/generar_assets.py).
Novedades: fw_texture_load, fw_draw_texture (baldosas), fw_draw_frame
(animacion desde una tira de cuadros), fw_draw_texture_ex (rotacion,
escala y tinte), volteo horizontal e icono de ventana.
Se ejecuta desde la carpeta del ejemplo (make run EJ=05 lo hace solo).
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

if not fw_init("05 - Sprites", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)

fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_window_set_icon("assets/moneda.png")

slime = fw_texture_load("assets/slime.png")     # 4 cuadros de 16x16
moneda = fw_texture_load("assets/moneda.png")
piso = fw_texture_load("assets/piso.png")
if not (slime and moneda and piso):
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

monedas = [[40, 40], [120, 30], [200, 50], [280, 40], [80, 140], [240, 130]]
visible = [True] * len(monedas)
x, y = 152.0, 90.0
flip, juntadas = FW_FLIP_NONE, 0

while fw_frame():
    # Mover y mirar hacia donde camina
    ax = fw_axis_x()
    x += ax * 90 * fw_delta()
    y += fw_axis_y() * 90 * fw_delta()
    if ax < 0: flip = FW_FLIP_H
    if ax > 0: flip = FW_FLIP_NONE

    # Piso: la misma imagen repetida en grilla
    for ty in range(0, fw_screen_height(), 16):
        for tx in range(0, fw_screen_width(), 16):
            fw_draw_texture(piso, tx, ty)

    # Monedas: giran (rotacion) y laten (escala + tinte)
    t = fw_time()
    for i, (mx, my) in enumerate(monedas):
        if not visible[i]:
            continue
        if fw_circles_overlap(x + 8, y + 8, 7, mx + 8, my + 8, 6):
            visible[i] = False
            juntadas += 1
            continue
        tam = 16 * (1 + 0.15 * math.sin(t * 4 + i))
        fw_draw_texture_ex(moneda, 0, 0, 0, 0,                       # imagen entera
                           mx + 8 - tam / 2, my + 8 - tam / 2, tam, tam,
                           tam / 2, tam / 2, t * 90 + i * 30,          # rotar sobre su centro
                           FW_FLIP_NONE, fw_color_lerp(FW_WHITE, FW_ORANGE, 0.5 + 0.5 * math.sin(t * 3 + i)))

    # Todas juntadas: vuelven a aparecer
    if not any(visible):
        visible = [True] * len(monedas)

    # Slime: cuadro de animacion segun el tiempo (8 cuadros por segundo)
    fw_draw_frame(slime, 16, 16, int(t * 8), x, y, flip)

    fw_draw_debug_text(f"Monedas: {juntadas}", 4, 4, FW_WHITE)

fw_shutdown()       # libera tambien las texturas
