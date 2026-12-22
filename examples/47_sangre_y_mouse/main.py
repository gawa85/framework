"""Ejemplo 47 - Sangre que queda y acciones con el mouse

Un patio de practica: cada golpe deja su marca en el piso y nunca se
borra (fw_decal): manchas de pixeles, cuerpos tirados, y sangre en la
columna (una mancha suelta dibujada encima de ella). Todo se maneja con
el mouse, con acciones que saben de tiempos: tocar, mantener, doble click,
click con Shift, la rueda y el boton del costado.

  WASD             mover al caballero
  Click corto      cortar donde apunta el mouse
  Mantener click   golpe cargado (al medio segundo)
  Doble click      rodar hacia el mouse
  Shift + click    salpicar alrededor
  Click derecho    marca en la columna o un cuerpo en el piso
  Rueda            cambiar que se pinta: sangre, barro o ceniza
  Boton atras / C  limpiar todo
  Esc              salir

Arte: 0x72, "16x16 DungeonTileset II" (CC0).

Novedades: fw_decal_setup, fw_decal_splat, fw_decal_stamp, fw_decal_draw,
fw_decal_make, fw_decal_clear, fw_decal_count, fw_action_bind_wheel,
fw_action_bind_mouse_mod, fw_action_tapped, fw_action_held,
fw_action_held_time, fw_action_double, FW_MOUSE_X1.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 320
ALTO_PANTALLA = 180
ZOOM_VENTANA = 4
BALDOSA = 16
VELOCIDAD = 60           # pixeles por segundo
VELOCIDAD_RODAR = 260
TIEMPO_RODAR = 0.18
TOQUE_CORTO = 0.25       # segundos: si se suelta antes, es un corte
CARGA = 0.5              # segundos manteniendo para el golpe cargado
DOBLE_CLICK = 0.3

# La columna: un rectangulo de piedra donde tambien queda sangre
COLUMNA_X = 220
COLUMNA_Y = 50
COLUMNA_ANCHO = 20
COLUMNA_ALTO = 48
MAX_MARCAS = 24

NOMBRES = ["sangre", "barro", "ceniza"]
colores = []

hoja_caballero = None
caballero = None
caballero_x, caballero_y = 100.0, 110.0
rodar_x, rodar_y, rodar_tiempo = 0.0, 0.0, 0.0
pintura = 0                  # 0 sangre, 1 barro, 2 ceniza
mancha_columna = None
marcas = []                  # (x, y) en la columna


def asignar_acciones():
    fw_action_bind_mouse("atacar", FW_MOUSE_LEFT)
    fw_action_bind_mouse_mod("salpicar", FW_MOUSE_LEFT, FW_KEY_LSHIFT)
    fw_action_bind_mouse("marcar", FW_MOUSE_RIGHT)
    fw_action_bind_wheel("pintura_siguiente", 1)
    fw_action_bind_wheel("pintura_anterior", -1)
    fw_action_bind_mouse("limpiar", FW_MOUSE_X1)
    fw_action_bind_key("limpiar", FW_KEY_C)


def sobre_la_columna(x, y):
    return (COLUMNA_X <= x < COLUMNA_X + COLUMNA_ANCHO and
            COLUMNA_Y <= y < COLUMNA_Y + COLUMNA_ALTO)


def usar_el_mouse():
    """Cada accion del mouse deja una marca distinta."""
    global rodar_x, rodar_y, rodar_tiempo, pintura
    x = fw_mouse_x()
    y = fw_mouse_y()
    color = colores[pintura]

    if fw_action_tapped("atacar", TOQUE_CORTO):
        fw_decal_splat(x, y, 3, color)
    if fw_action_held("atacar", CARGA):
        fw_decal_splat(x, y, 8, color)
        fw_camera_shake(3, 0.2)
    if fw_action_double("atacar", DOBLE_CLICK):
        angulo = round(fw_angle_to(caballero_x, caballero_y, x, y))   # grados enteros
        rodar_x = fw_dir_x(angulo)
        rodar_y = fw_dir_y(angulo)
        rodar_tiempo = TIEMPO_RODAR
    if fw_action_pressed("salpicar"):
        for i in range(6):
            fw_decal_splat(x + fw_dir_x(i * 60.0) * 14, y + fw_dir_y(i * 60.0) * 14, 2, color)
    if fw_action_pressed("marcar"):
        if sobre_la_columna(x, y) and len(marcas) < MAX_MARCAS:
            marcas.append((x, y))
        elif not sobre_la_columna(x, y):
            # un cuerpo tirado: el cuadro del caballero, girado y oscuro
            fw_decal_stamp(hoja_caballero, 0, 0, 16, 28, x, y, 90, fw_rgb(70, 60, 60))
    if fw_action_pressed("pintura_siguiente"):
        pintura = (pintura + 1) % 3
    if fw_action_pressed("pintura_anterior"):
        pintura = (pintura + 2) % 3
    if fw_action_pressed("limpiar"):
        fw_decal_clear()
        marcas.clear()


def mover_caballero(dt):
    global caballero_x, caballero_y, rodar_tiempo
    if rodar_tiempo > 0:
        rodar_tiempo -= dt
        caballero_x += rodar_x * VELOCIDAD_RODAR * dt
        caballero_y += rodar_y * VELOCIDAD_RODAR * dt
    else:
        caballero_x += fw_axis_x() * VELOCIDAD * dt
        caballero_y += fw_axis_y() * VELOCIDAD * dt
    caballero_x = fw_clamp(caballero_x, BALDOSA, ANCHO_PANTALLA - BALDOSA)
    caballero_y = fw_clamp(caballero_y, BALDOSA * 2, ALTO_PANTALLA - BALDOSA)
    camina = fw_axis_x() != 0 or fw_axis_y() != 0
    fw_anim_play(caballero, "correr" if camina else "quieto")


def dibujar_piso():
    for fila in range(ALTO_PANTALLA // BALDOSA + 1):
        for col in range(ANCHO_PANTALLA // BALDOSA):
            color = fw_rgb(70, 64, 56) if (col + fila) % 2 else fw_rgb(62, 56, 50)
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA - 1, BALDOSA - 1, color)


def dibujar_columna():
    """La columna y la sangre pegada en ella."""
    fw_fill_rect(COLUMNA_X, COLUMNA_Y, COLUMNA_ANCHO, COLUMNA_ALTO, fw_rgb(96, 90, 84))
    fw_fill_rect(COLUMNA_X, COLUMNA_Y, 3, COLUMNA_ALTO, fw_rgb(120, 112, 104))
    fw_fill_rect(COLUMNA_X - 2, COLUMNA_Y + COLUMNA_ALTO - 4, COLUMNA_ANCHO + 4, 4, fw_rgb(80, 74, 70))
    lado = fw_texture_width(mancha_columna)
    fw_clip_set(COLUMNA_X, COLUMNA_Y, COLUMNA_ANCHO, COLUMNA_ALTO)   # no se sale de la piedra
    for x, y in marcas:
        fw_draw_texture(mancha_columna, x - lado / 2, y - lado / 2)
    fw_clip_reset()


def dibujar_interfaz():
    texto = "pintura: %s (rueda)   marcas: %d" % (NOMBRES[pintura], fw_decal_count())
    fw_draw_debug_text(texto, 4, 4, FW_WHITE)
    carga = fw_action_held_time("atacar") / CARGA
    if carga > 0:
        fw_fill_rect(fw_mouse_x() - 8, fw_mouse_y() + 8, 16, 2, fw_rgb(40, 30, 30))
        fw_fill_rect(fw_mouse_x() - 8, fw_mouse_y() + 8, math.floor(16 * fw_clamp(carga, 0, 1)), 2,
                     fw_rgb(220, 60, 50))
    fw_draw_debug_text("corto/mantener/doble  shift  derecho  C", 4, ALTO_PANTALLA - 12,
                       fw_rgb(170, 170, 180))


if not fw_init("47 - Sangre y mouse", ANCHO_PANTALLA * ZOOM_VENTANA, ALTO_PANTALLA * ZOOM_VENTANA, 0):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL)
colores = [fw_rgba(110, 8, 12, 230), fw_rgba(60, 42, 24, 220), fw_rgba(40, 40, 44, 200)]
hoja_caballero = fw_texture_load("assets/caballero.png")
caballero = fw_anim_create(hoja_caballero, 16, 28)
fw_anim_add(caballero, "quieto", 0, 4, 6, FW_TRUE)
fw_anim_add(caballero, "correr", 4, 4, 12, FW_TRUE)
fw_anim_set_origin(caballero, 8, 28)
fw_decal_setup(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA)
mancha_columna = fw_decal_make(4, fw_rgba(100, 6, 10, 235))
asignar_acciones()
fw_post_set_vignette(0.8, fw_rgb(8, 2, 4))

while fw_frame():
    dt = fw_delta()

    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    usar_el_mouse()

    # logica
    mover_caballero(dt)

    # dibujo
    fw_clear(FW_BLACK)
    dibujar_piso()
    fw_decal_draw()                # todas las marcas: una sola textura
    dibujar_columna()
    fw_anim_draw(caballero, round(caballero_x), round(caballero_y), FW_FLIP_NONE)
    fw_post_draw()

    # interfaz
    dibujar_interfaz()

fw_shutdown()
