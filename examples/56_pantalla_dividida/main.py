"""Ejemplo 56 - Pantalla dividida y varias camaras

Dos jugadores en el mismo mundo, cada uno con su mitad de pantalla y su
camara. Arriba a la derecha, una tercera vista con el mapa entero (otra
camara, con zoom chico). Un click en cualquier vista pone una bandera
en ese punto del mundo: el motor sabe que vista hay debajo del mouse.

  WASD           jugador 1           flechas     jugador 2
  V              mitades al lado / una arriba de otra
  M              mostrar / ocultar el mapa
  click          bandera
  Esc            salir

Novedades: fw_view_set, fw_view_split, fw_view_clear, fw_view_count,
fw_view_begin, fw_view_end, fw_view_current, fw_view_at, fw_view_x,
fw_view_y, fw_view_width, fw_view_height.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 640
ALTO_PANTALLA = 360
ANCHO_MUNDO = 1200
ALTO_MUNDO = 800
BALDOSA = 50
VELOCIDAD = 160.0
VISTA_MAPA = 2
MAX_BANDERAS = 16


class Jugador:
    def __init__(self, x, y, hoja, alto, arriba, abajo, izquierda, derecha):
        self.x = x
        self.y = y
        self.hoja = hoja
        self.alto = alto                 # alto del cuadro (16 o 28)
        self.arriba = arriba
        self.abajo = abajo
        self.izquierda = izquierda
        self.derecha = derecha


apiladas = False
con_mapa = True
banderas = []


def armar_vistas():
    fw_view_split(2, apiladas)
    if con_mapa:
        fw_view_set(VISTA_MAPA, ANCHO_PANTALLA - 170, 10, 160, 107)


def mover(j, dt):
    dx = 0
    dy = 0
    if fw_is_key_down(j.izquierda): dx -= 1
    if fw_is_key_down(j.derecha): dx += 1
    if fw_is_key_down(j.arriba): dy -= 1
    if fw_is_key_down(j.abajo): dy += 1
    j.x = fw_clamp(j.x + dx * VELOCIDAD * dt, 20, ANCHO_MUNDO - 20)
    j.y = fw_clamp(j.y + dy * VELOCIDAD * dt, 40, ALTO_MUNDO - 10)


def poner_bandera():
    """El click cae en una vista: con su camara se sabe que punto del mundo es."""
    vista = fw_view_at(fw_mouse_x(), fw_mouse_y())
    if vista < 0 or len(banderas) == MAX_BANDERAS:
        return
    fw_view_begin(vista)
    x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y())
    y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y())
    fw_view_end()
    banderas.append((x, y))


def dibujar_mundo():
    for fila in range(ALTO_MUNDO // BALDOSA):
        for col in range(ANCHO_MUNDO // BALDOSA):
            tono = 60 if (fila + col) % 2 == 0 else 50
            color = fw_rgb(tono - 10, tono, tono - 20)
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color)
    fw_fill_rect(500, 300, 200, 200, fw_rgb(40, 70, 120))               # un lago
    fw_draw_rect(0, 0, ANCHO_MUNDO, ALTO_MUNDO, fw_rgb(200, 180, 120))
    for x, y in banderas:
        fw_fill_rect(x, y - 30, 3, 30, fw_rgb(220, 220, 220))
        fw_fill_triangle(x + 3, y - 30, x + 21, y - 24, x + 3, y - 18, fw_rgb(220, 60, 60))
    for j in jugadores:
        alto = j.alto * 3
        fw_draw_texture_ex(j.hoja, 0, 0, 16, j.alto, j.x - 24, j.y - alto, 48, alto,
                           0, 0, 0, FW_FLIP_NONE, FW_WHITE)


def dibujar_vistas():
    """Cada jugador en su vista, y el mapa con el mundo entero."""
    for i in range(2):
        fw_view_begin(i)
        fw_camera_follow(jugadores[i].x, jugadores[i].y - 40, 6)
        dibujar_mundo()
        fw_view_end()
    if not con_mapa:
        return
    fw_view_begin(VISTA_MAPA)
    zoom = fw_view_width(VISTA_MAPA) / ANCHO_MUNDO
    fw_camera_set(ANCHO_MUNDO / 2, ALTO_MUNDO / 2, zoom, 0)
    dibujar_mundo()
    fw_view_end()


def dibujar_marcos():
    """En pantalla (sin camara): el borde de cada vista y su nombre."""
    nombres = ["Jugador 1", "Jugador 2", "Mapa"]
    for i in range(3):
        if i == VISTA_MAPA and not con_mapa:
            continue
        x = fw_view_x(i)
        y = fw_view_y(i)
        fw_draw_rect(x, y, fw_view_width(i), fw_view_height(i), fw_rgb(20, 20, 24))
        fw_draw_text(letra, nombres[i], x + 6, y + 4, FW_WHITE)
    linea = "vistas: %d   banderas: %d" % (fw_view_count(), len(banderas))
    fw_draw_text(letra, linea, 10, ALTO_PANTALLA - 22, fw_rgb(230, 230, 200))


if not fw_init("56 - Pantalla dividida", ANCHO_PANTALLA, ALTO_PANTALLA, 0):
    sys.exit(1)
letra = fw_font_load("assets/DejaVuSans.ttf", 14)
jugadores = [
    Jugador(300, 400, fw_texture_load("assets/caballero.png"), 28,
            FW_KEY_W, FW_KEY_S, FW_KEY_A, FW_KEY_D),
    Jugador(900, 400, fw_texture_load("assets/esqueleto.png"), 16,
            FW_KEY_UP, FW_KEY_DOWN, FW_KEY_LEFT, FW_KEY_RIGHT),
]
fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO)   # las vistas la heredan
armar_vistas()

while fw_frame():
    dt = fw_delta()
    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_V):
        apiladas = not apiladas
        armar_vistas()
    if fw_was_key_pressed(FW_KEY_M):
        con_mapa = not con_mapa
        armar_vistas()
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        poner_bandera()
    for j in jugadores:
        mover(j, dt)

    # dibujo
    fw_clear(FW_BLACK)
    dibujar_vistas()
    dibujar_marcos()

fw_shutdown()
