"""Ejemplo 24 - Luces y sombras (mazmorra estilo rol de accion)

Una cueva generada (fw_grid_cave) a oscuras: solo se ve lo iluminado.
Tu antorcha titila (ruido) y la linterna apunta al mouse (luz en cono).
Las paredes se iluminan de frente y tiran sombra detras. Hay braseros de
colores por el mapa y fantasmas que te persiguen SOLO si estas iluminado
(fw_light_level): apaga la linterna para esconderte.

  WASD   moverse
  Mouse  apuntar la linterna
  F      linterna si/no
  L      luces si/no
  Q      sombras si/no
  F1     depuracion

Novedades: fw_light_set_ambient, fw_light_add, fw_light_add_cone,
fw_light_add_occluder_grid, fw_light_draw, fw_light_level, fw_noise.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

CASILLA = 16                  # pixeles
COLUMNAS = 60
FILAS = 40
NUM_BRASEROS = 10
NUM_FANTASMAS = 6
VEL_JUGADOR = 70              # pixeles por segundo
VEL_PERSIGUE = 38             # fantasma que te vio
VEL_PASEO = 15                # fantasma que da vueltas
LUZ_DELATA = 0.35             # con mas luz que esta, te ven
VISTA = 220                   # hasta donde ven los fantasmas, en pixeles
NOCHE = fw_rgb(18, 18, 32)    # la luz de ambiente


class Brasero:
    def __init__(self, x, y, color):
        self.x = x
        self.y = y
        self.color = color


class Fantasma:
    def __init__(self, x, y):
        self.x = x
        self.y = y


mapa = 0
jugador_x = jugador_y = 0.0
braseros = []
fantasmas = []
linterna = True
luces = True                  # False: todo iluminado, como de dia
sombras = True


def libre(x, y):
    return fw_grid_is(mapa, math.floor(x / CASILLA), math.floor(y / CASILLA), ".")


def lugar_libre():
    """Un lugar al azar sin pared: el centro de una casilla libre."""
    while True:
        x = fw_random_float(0, COLUMNAS * CASILLA)
        y = fw_random_float(0, FILAS * CASILLA)
        if libre(x, y):
            break
    x = (math.floor(x / CASILLA) + 0.5) * CASILLA
    y = (math.floor(y / CASILLA) + 0.5) * CASILLA
    return x, y


def crear_cueva():
    global mapa
    mapa = fw_grid_create(COLUMNAS, FILAS, ord("#"))
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA)
    fw_grid_cave(mapa, 11, 0.44, "#", ".", 5)   # 44% de pared al empezar, 5 pasadas
    fw_grid_set_color(mapa, "#", fw_rgb(95, 85, 80))
    fw_grid_set_color(mapa, ".", fw_rgb(150, 135, 110))


def repartir_todo():
    """El jugador, los braseros (de un color al azar) y los fantasmas."""
    global jugador_x, jugador_y
    fw_random_seed(5)                           # siempre el mismo reparto
    jugador_x, jugador_y = lugar_libre()
    for _ in range(NUM_BRASEROS):
        x, y = lugar_libre()
        color = fw_hsv(fw_random_float(0, 360), 0.6, 1, 1)
        braseros.append(Brasero(x, y, color))
    for _ in range(NUM_FANTASMAS):
        x, y = lugar_libre()
        fantasmas.append(Fantasma(x, y))


def cambiar_luces():
    global luces
    luces = not luces
    if luces:
        fw_light_set_ambient(NOCHE)
    else:
        fw_light_set_ambient(FW_WHITE)


def cambiar_sombras():
    global sombras
    sombras = not sombras
    fw_light_set_shadows(sombras)


def mover_jugador(dt):
    """Sin atravesar paredes: cada eje por separado, para deslizarse por ellas."""
    global jugador_x, jugador_y
    paso_x = fw_axis_x() * VEL_JUGADOR * dt
    paso_y = fw_axis_y() * VEL_JUGADOR * dt
    if libre(jugador_x + paso_x, jugador_y):
        jugador_x += paso_x
    if libre(jugador_x, jugador_y + paso_y):
        jugador_y += paso_y


def poner_luces(t):
    """Las luces se ponen de nuevo en cada frame, con lo que las tapa."""
    mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y())
    mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y())
    apunta = fw_angle_to(jugador_x, jugador_y, mouse_x, mouse_y)

    fw_light_add_occluder_grid(mapa, "#")
    titila = 0.85 + 0.3 * fw_noise(t * 4, 0)
    fw_light_add(jugador_x, jugador_y, 90 * titila, fw_rgba(255, 190, 120, 230))
    if linterna:
        fw_light_add_cone(jugador_x, jugador_y, 230, fw_rgba(255, 255, 230, 255), apunta, 22)
    for i, brasero in enumerate(braseros):
        radio = 70 + 6 * fw_noise(t * 3, i)
        fw_light_add(brasero.x, brasero.y, radio, brasero.color)


def te_ve(fantasma, luz):
    """Te ve si estas iluminado y cerca."""
    distancia = fw_distance(fantasma.x, fantasma.y, jugador_x, jugador_y)
    return luz > LUZ_DELATA and distancia < VISTA


def mover_fantasmas(luz, t, dt):
    for i, fantasma in enumerate(fantasmas):
        if te_ve(fantasma, luz):
            angulo = fw_angle_to(fantasma.x, fantasma.y, jugador_x, jugador_y)
            velocidad = VEL_PERSIGUE * dt
        else:
            angulo = fw_noise(t * 0.3, i * 10) * 720   # vueltas suaves al azar
            velocidad = VEL_PASEO * dt
        nueva_x = fantasma.x + fw_dir_x(angulo) * velocidad
        nueva_y = fantasma.y + fw_dir_y(angulo) * velocidad
        if libre(nueva_x, nueva_y):
            fantasma.x = nueva_x
            fantasma.y = nueva_y


def dibujar_braseros(t):
    for i, brasero in enumerate(braseros):
        x = brasero.x
        y = brasero.y
        llama = 2.5 + fw_noise(t * 8, i)
        fw_fill_circle(x, y, 4, fw_rgb(60, 50, 40))
        fw_fill_circle(x, y - 2, llama, brasero.color)


def dibujar_fantasmas(luz):
    """Rojos si te estan viendo."""
    for fantasma in fantasmas:
        color = fw_rgb(200, 220, 255)
        if te_ve(fantasma, luz):
            color = fw_rgb(255, 120, 120)
        x = fantasma.x
        y = fantasma.y
        fw_fill_circle(x, y, 6, color)
        fw_fill_rect(x - 6, y, 12, 6, color)


def dibujar_interfaz(luz):
    """Cuanta luz te da, con una barra que se pone roja cuando te pueden ver."""
    fw_draw_debug_text(f"Luz sobre vos {luz * 100:3.0f}%", 4, 4, FW_WHITE)
    color = fw_rgb(120, 200, 120)
    if luz > LUZ_DELATA:
        color = fw_rgb(255, 120, 90)
    fw_fill_rect(150, 5, 80 * luz, 6, color)
    fw_draw_rect(150, 5, 80, 6, FW_WHITE)
    fw_draw_debug_text("WASD  F: linterna  L: luces  Q: sombras", 4, 260, fw_rgb(200, 200, 210))


if not fw_init("24 - Luces y sombras", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(0, 0, 0))
crear_cueva()
repartir_todo()
fw_camera_set_bounds(0, 0, COLUMNAS * CASILLA, FILAS * CASILLA)
fw_light_set_ambient(NOCHE)

while fw_frame():
    dt = fw_delta()
    t = fw_time()

    # entrada
    if fw_was_key_pressed(FW_KEY_F):
        linterna = not linterna
    if fw_was_key_pressed(FW_KEY_L):
        cambiar_luces()
    if fw_was_key_pressed(FW_KEY_Q):
        cambiar_sombras()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # logica
    mover_jugador(dt)
    fw_camera_follow(jugador_x, jugador_y, 8)
    poner_luces(t)
    luz = fw_light_level(jugador_x, jugador_y)
    mover_fantasmas(luz, t, dt)

    # dibujo
    fw_grid_draw(mapa)
    dibujar_braseros(t)
    dibujar_fantasmas(luz)
    fw_fill_circle(jugador_x, jugador_y, 5, fw_rgb(240, 210, 80))
    fw_light_draw()                 # oscurece todo lo dibujado hasta aca

    # interfaz: sin oscurecer y sin camara
    fw_camera_reset()
    dibujar_interfaz(luz)

fw_shutdown()
