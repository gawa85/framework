"""Ejemplo 46 - Pixel art de verdad y retoque final

Un caballero en un sotano oscuro, con una espada que le gira alrededor.
Con FW_SCALE_PIXEL todo se dibuja en un lienzo chico (320x180) y se
agranda entero al final: la espada girada y la luz quedan en pixeles
gruesos, como en los juegos de pixel art. Con P se compara contra
FW_SCALE_INTEGER, que agranda igual pero dibuja a la resolucion de la
ventana (los giros salen finos). El retoque (fw_post) le da el clima:
vineta en escalones tramados, grano, un tinte y destellos.

  Flechas / WASD   mover al caballero
  P                lienzo pixel si / no
  V                vineta si / no
  G                grano si / no
  T                tinte calido si / no
  F                destello (como un golpe)
  Esc              salir

Arte: 0x72, "16x16 DungeonTileset II" (CC0).

Novedades: FW_SCALE_PIXEL, fw_post_set_vignette, fw_post_set_grain,
fw_post_set_tint, fw_post_flash, fw_post_draw.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 320     # el lienzo
ALTO_PANTALLA = 180
ZOOM_VENTANA = 4
BALDOSA = 16
VELOCIDAD = 60           # pixeles por segundo
RADIO_ESPADA = 20
GIRO_ESPADA = 140        # grados por segundo

espada = None
caballero = None
caballero_x, caballero_y = ANCHO_PANTALLA / 2, ALTO_PANTALLA / 2
angulo_espada = 0.0
pixel = True
vineta = True
grano = True
tinte = True


def aplicar_ajustes():
    """Lo que se puede prender y apagar: se aplica cada vez que cambia algo."""
    modo = FW_SCALE_PIXEL if pixel else FW_SCALE_INTEGER
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, modo)
    fw_post_set_vignette(0.9 if vineta else 0, fw_rgb(6, 2, 10))
    fw_post_set_grain(0.08 if grano else 0)
    fw_post_set_tint(fw_rgb(255, 225, 190) if tinte else FW_WHITE)


def mover_caballero(dt):
    global caballero_x, caballero_y
    caballero_x += fw_axis_x() * VELOCIDAD * dt
    caballero_y += fw_axis_y() * VELOCIDAD * dt
    caballero_x = fw_clamp(caballero_x, BALDOSA, ANCHO_PANTALLA - BALDOSA)
    caballero_y = fw_clamp(caballero_y, BALDOSA * 2, ALTO_PANTALLA - BALDOSA)
    camina = fw_axis_x() != 0 or fw_axis_y() != 0
    fw_anim_play(caballero, "correr" if camina else "quieto")


def dibujar_piso():
    """Un piso de piedras: dos tonos alternados."""
    for fila in range(ALTO_PANTALLA // BALDOSA + 1):
        for col in range(ANCHO_PANTALLA // BALDOSA):
            color = fw_rgb(70, 58, 52) if (col + fila) % 2 else fw_rgb(60, 50, 46)
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA - 1, BALDOSA - 1, color)


def dibujar_espada():
    """La espada gira alrededor del caballero, apuntando hacia afuera."""
    x = caballero_x + fw_dir_x(angulo_espada) * RADIO_ESPADA
    y = caballero_y - 12 + fw_dir_y(angulo_espada) * RADIO_ESPADA
    ancho = fw_texture_width(espada)
    alto = fw_texture_height(espada)
    izquierda = math.floor(x - ancho / 2)       # en pixeles enteros
    arriba = math.floor(y - alto / 2)
    fw_draw_texture_ex(espada, 0, 0, ancho, alto, izquierda, arriba, ancho, alto,
                       ancho / 2, alto / 2, angulo_espada + 90, FW_FLIP_NONE, FW_WHITE)


def dibujar_luces():
    fw_light_add(caballero_x, caballero_y - 10, 90, fw_rgba(255, 200, 140, 255))
    fw_light_add(40, 40, 50, fw_rgba(90, 120, 255, 200))
    fw_light_draw()


def dibujar_interfaz():
    fw_draw_debug_text("P lienzo pixel: " + ("si" if pixel else "no"), 4, 4, FW_WHITE)
    fw_draw_debug_text("V vineta  G grano  T tinte  F destello", 4, ALTO_PANTALLA - 12,
                       fw_rgb(170, 170, 180))


ancho_ventana = ANCHO_PANTALLA * ZOOM_VENTANA
alto_ventana = ALTO_PANTALLA * ZOOM_VENTANA
if not fw_init("46 - Pixel art y retoque", ancho_ventana, alto_ventana, 0):
    sys.exit(1)
espada = fw_texture_load("assets/espada.png")
caballero = fw_anim_create(fw_texture_load("assets/caballero.png"), 16, 28)
fw_anim_add(caballero, "quieto", 0, 4, 6, FW_TRUE)
fw_anim_add(caballero, "correr", 4, 4, 12, FW_TRUE)
fw_anim_set_origin(caballero, 8, 28)
fw_light_set_ambient(fw_rgb(20, 16, 30))
aplicar_ajustes()

while fw_frame():
    dt = fw_delta()

    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_P):
        pixel = not pixel
        aplicar_ajustes()
    if fw_was_key_pressed(FW_KEY_V):
        vineta = not vineta
        aplicar_ajustes()
    if fw_was_key_pressed(FW_KEY_G):
        grano = not grano
        aplicar_ajustes()
    if fw_was_key_pressed(FW_KEY_T):
        tinte = not tinte
        aplicar_ajustes()
    if fw_was_key_pressed(FW_KEY_F):
        fw_post_flash(fw_rgba(200, 30, 30, 140), 0.3)

    # logica
    mover_caballero(dt)
    angulo_espada = round(fw_time() * GIRO_ESPADA)   # grados enteros, del reloj

    # dibujo
    fw_clear(FW_BLACK)
    dibujar_piso()
    fw_anim_draw(caballero, caballero_x, caballero_y, FW_FLIP_NONE)
    dibujar_espada()
    dibujar_luces()
    fw_post_draw()                 # el retoque, antes de la interfaz

    # interfaz
    dibujar_interfaz()

fw_shutdown()
