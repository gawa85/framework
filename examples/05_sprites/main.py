"""Ejemplo 05 - Sprites: imagenes, animacion y rotacion

Un slime animado junta monedas que giran sobre un piso de baldosas.
Cuando junta todas, vuelven a aparecer.

  Flechas / WASD / stick   mover al slime

Las imagenes estan en assets/ (generadas por assets/generar_assets.py).
Se ejecuta desde la carpeta del ejemplo (make run EJ=05 lo hace solo).

Novedades: fw_texture_load, fw_draw_texture (baldosas), fw_draw_frame
(animacion desde una tira de cuadros), fw_draw_texture_ex (rotacion,
escala y tinte), volteo horizontal e icono de ventana.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

MONEDAS = 6
TAM = 16                # lado de cada imagen, en pixeles
MEDIO = 8               # mitad de TAM: del borde al centro
VELOCIDAD = 90          # del slime, en pixeles por segundo
RADIO_SLIME = 7         # para ver si toca una moneda
RADIO_MONEDA = 6
CUADROS_POR_SEGUNDO = 8     # de la animacion del slime

# donde esta cada moneda (su esquina de arriba a la izquierda)
MONEDA_X = [40, 120, 200, 280, 80, 240]
MONEDA_Y = [40, 30, 50, 40, 140, 130]

imagen_slime = 0        # tira de 4 cuadros de 16x16
imagen_moneda = 0
imagen_piso = 0
x, y = 152.0, 90.0      # posicion del slime
volteo = FW_FLIP_NONE   # FW_FLIP_H cuando mira a la izquierda
visible = [True] * MONEDAS
juntadas = 0            # monedas juntadas en total


def cargar_imagenes():
    global imagen_slime, imagen_moneda, imagen_piso
    imagen_slime = fw_texture_load("assets/slime.png")
    imagen_moneda = fw_texture_load("assets/moneda.png")
    imagen_piso = fw_texture_load("assets/piso.png")
    return imagen_slime and imagen_moneda and imagen_piso


def mover_slime():
    """La imagen del slime mira a la derecha: para ir a la izquierda se voltea."""
    global x, y, volteo
    direccion_x = fw_axis_x()
    x += direccion_x * VELOCIDAD * fw_delta()
    y += fw_axis_y() * VELOCIDAD * fw_delta()
    if direccion_x < 0:
        volteo = FW_FLIP_H
    if direccion_x > 0:
        volteo = FW_FLIP_NONE


def juntar_monedas():
    """Las que toca el slime desaparecen (se comparan circulos en los centros)."""
    global juntadas
    for i in range(MONEDAS):
        if not visible[i]:
            continue
        centro_x = MONEDA_X[i] + MEDIO
        centro_y = MONEDA_Y[i] + MEDIO
        if fw_circles_overlap(x + MEDIO, y + MEDIO, RADIO_SLIME, centro_x, centro_y, RADIO_MONEDA):
            visible[i] = False
            juntadas += 1


def reponer_monedas():
    """Cuando no queda ninguna, vuelven a aparecer todas."""
    if any(visible):
        return
    for i in range(MONEDAS):
        visible[i] = True


def dibujar_piso():
    """La misma baldosa repetida en grilla hasta cubrir la pantalla."""
    for baldosa_y in range(0, fw_screen_height(), TAM):
        for baldosa_x in range(0, fw_screen_width(), TAM):
            fw_draw_texture(imagen_piso, baldosa_x, baldosa_y)


def dibujar_monedas(tiempo):
    """Giran (rotacion) y laten (escala y tinte); cada una con su desfase i."""
    for i in range(MONEDAS):
        if not visible[i]:
            continue
        escala = 1 + 0.15 * math.sin(tiempo * 4 + i)
        tam_actual = TAM * escala
        centro_x = MONEDA_X[i] + MEDIO
        centro_y = MONEDA_Y[i] + MEDIO
        angulo = tiempo * 90 + i * 30                       # grados
        brillo = 0.5 + 0.5 * math.sin(tiempo * 3 + i)       # 0 blanca, 1 naranja
        tinte = fw_color_lerp(FW_WHITE, FW_ORANGE, brillo)
        mitad = tam_actual / 2
        fw_draw_texture_ex(imagen_moneda,
                           0, 0, 0, 0,                                  # la imagen entera
                           centro_x - mitad, centro_y - mitad, tam_actual, tam_actual,
                           mitad, mitad, angulo,                        # gira sobre su centro
                           FW_FLIP_NONE, tinte)


if not fw_init("05 - Sprites", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_window_set_icon("assets/moneda.png")
if not cargar_imagenes():
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

while fw_frame():
    # logica
    mover_slime()
    juntar_monedas()

    # dibujo
    dibujar_piso()
    tiempo = fw_time()
    dibujar_monedas(tiempo)
    reponer_monedas()       # las repuestas se ven desde el frame que viene
    # cuadro de la animacion; pasado el ultimo, el motor vuelve al primero
    cuadro = int(tiempo * CUADROS_POR_SEGUNDO)
    fw_draw_frame(imagen_slime, TAM, TAM, cuadro, x, y, volteo)

    # interfaz
    fw_draw_debug_text(f"Monedas: {juntadas}", 4, 4, FW_WHITE)

fw_shutdown()       # libera tambien las imagenes
