"""Ejemplo 61 - Atlas de texturas

Miles de sprites de 8 imagenes distintas, mezclados: cada dibujo usa otra
imagen que el anterior. Con las imagenes sueltas la placa de video tiene
que cambiar de textura todo el tiempo; con el atlas las 8 estan en una
sola textura grande y los dibujos van en tandas. El juego usa los mismos
handles en los dos casos.

  A           sueltas / atlas
  + y -       mas o menos sprites
  P           ver la pagina del atlas
  Esc         salir

Novedades: fw_atlas_begin, fw_atlas_add, fw_atlas_add_texture,
fw_atlas_end, fw_atlas_page_count, fw_atlas_page, fw_texture_page.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 800
ALTO = 450
IMAGENES = 8
MAX_SPRITES = 20000

RUTAS = [
    "assets/caballero.png", "assets/esqueleto.png", "assets/slime.png", "assets/moneda.png",
    "assets/arbol.png", "assets/bloque.png", "assets/pasto.png", "assets/heroe.png",
]
ANCHO_CUADRO = [16, 16, 16, 16, 24, 32, 32, 16]


class Sprite:
    def __init__(self, i):
        self.x = fw_random_float(0, ANCHO - 32)
        self.y = fw_random_float(0, ALTO - 40)
        self.vx = fw_random_float(-60, 60)
        self.vy = fw_random_float(-60, 60)
        self.imagen = i % IMAGENES                 # mezclados: siempre cambia


cantidad = 5000
con_atlas = True
ver_pagina = False


def cargar():
    """Las mismas imagenes dos veces: sueltas y en un atlas"""
    sueltas = [fw_texture_load(ruta) for ruta in RUTAS]
    fw_atlas_begin(256)
    del_atlas = [fw_atlas_add(ruta) for ruta in RUTAS]
    fw_atlas_end()
    return sueltas, del_atlas


def mover(dt):
    for s in sprites[:cantidad]:
        s.x += s.vx * dt
        s.y += s.vy * dt
        if s.x < 0 or s.x > ANCHO - 32:
            s.vx = -s.vx
        if s.y < 0 or s.y > ALTO - 40:
            s.vy = -s.vy


def dibujar_sprites():
    imagenes = del_atlas if con_atlas else sueltas
    altos = [fw_texture_height(imagen) for imagen in imagenes]
    for s in sprites[:cantidad]:
        ancho_imagen = ANCHO_CUADRO[s.imagen]
        alto_imagen = altos[s.imagen]
        fw_draw_texture_ex(imagenes[s.imagen], 0, 0, ancho_imagen, alto_imagen, s.x, s.y,
                           ancho_imagen, alto_imagen, 0, 0, 0, FW_FLIP_NONE, FW_WHITE)


def dibujar_datos():
    fw_fill_rect(0, 0, ANCHO, 52, fw_rgba(0, 0, 0, 200))
    modo = "ATLAS" if con_atlas else "sueltas"
    linea = "%d sprites   %s   paginas del atlas: %d" % (cantidad, modo, fw_atlas_page_count())
    fw_draw_text(letra, linea, 10, 6, FW_WHITE)
    if not fw_replay_is_active():                # cambia en cada maquina: no en la repeticion
        fw_draw_text(letra, "%d cuadros por segundo" % fw_fps(), 10, 28, fw_rgb(240, 220, 120))
    fw_draw_text(letra, "A: sueltas/atlas   + -: cantidad   P: ver pagina", 440, 28,
                 fw_rgb(180, 180, 180))


def dibujar_pagina():
    pagina = fw_texture_page(del_atlas[0])
    fw_fill_rect(ANCHO - 280, 60, 272, 272, fw_rgb(60, 20, 60))
    fw_draw_texture(pagina, ANCHO - 272, 68)


if not fw_init("61 - Atlas", ANCHO, ALTO, FW_INIT_NO_VSYNC):
    sys.exit(1)
letra = fw_font_load("assets/DejaVuSans.ttf", 15)
sueltas, del_atlas = cargar()
sprites = [Sprite(i) for i in range(MAX_SPRITES)]

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_A):
        con_atlas = not con_atlas
    if fw_was_key_pressed(FW_KEY_P):
        ver_pagina = not ver_pagina
    if fw_was_key_pressed(FW_KEY_EQUALS) or fw_was_key_pressed(FW_KEY_KP_PLUS):
        cantidad = min(cantidad + 2500, MAX_SPRITES)
    if fw_was_key_pressed(FW_KEY_MINUS) or fw_was_key_pressed(FW_KEY_KP_MINUS):
        cantidad = max(cantidad - 2500, 0)
    mover(fw_delta())

    fw_clear(fw_rgb(30, 30, 38))
    dibujar_sprites()
    if ver_pagina:
        dibujar_pagina()
    dibujar_datos()

fw_shutdown()
