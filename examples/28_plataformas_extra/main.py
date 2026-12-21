"""Ejemplo 28 - Extras de plataformas

Un nivel de plataformas con rampas, una escalera, una plataforma y agua
animada. Todo sale del mapa de Tiled.

  Flechas / WASD   mover
  Espacio          saltar (soltarlo antes: salto mas corto)
  Shift            dash
  Arriba / Abajo   trepar, en la escalera

Las formas (rampa, escalera, plataforma) y la animacion del agua estan
puestas en el tileset con Tiled (propiedad "shape" y editor de animacion).
El mapa tambien trae propiedades propias: su titulo y la velocidad del
objeto "inicio". El dash hace temblar la camara, que tiene zona muerta.

Novedades: FW_TILE_*, fw_tilemap_tile_shape, fw_tilemap_get_at,
fw_tilemap_*_property, fw_parse_number, fw_body_set_climbing, fw_body_on_ladder,
fw_body_dash, fw_body_on_slope,
fw_camera_set_deadzone, fw_camera_shake.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 10             # del jugador, en pixeles
ALTO = 14
GRAVEDAD = 900         # pixeles por segundo, cada segundo
CAIDA_MAXIMA = 400     # pixeles por segundo
SALTO = 300            # pixeles por segundo, hacia arriba
TREPAR_X = 30          # en la escalera, pixeles por segundo
TREPAR_Y = 60
VELOCIDAD_DASH = 300   # pixeles por segundo
DURACION_DASH = 0.15   # segundos

mapa = 0
jugador = 0
velocidad = 0          # caminando; la trae el objeto "inicio" del mapa
mirando = 1            # 1 derecha, -1 izquierda: para ahi sale el dash


def crear_jugador():
    """Donde arranca y que tan rapido camina salen del mapa: el objeto "inicio"
    tiene una propiedad propia "velocidad", puesta en Tiled."""
    global jugador, velocidad
    inicio = fw_tilemap_object_find(mapa, "inicio")
    propiedad = fw_tilemap_object_property(mapa, inicio, "velocidad")
    velocidad = fw_parse_number(propiedad, 80)           # 80 si el mapa no la trae

    x = fw_tilemap_object_x(mapa, inicio)
    y = fw_tilemap_object_y(mapa, inicio)
    jugador = fw_body_create(x, y, ANCHO, ALTO)
    fw_body_set_gravity(jugador, GRAVEDAD, CAIDA_MAXIMA)
    fw_body_set_tilemap(jugador, mapa, 0, -1)            # choca con la capa 0
    fw_body_set_jump_assist(jugador, 0.1, 0.1)           # coyote y buffer, en segundos


def mover_jugador():
    global mirando
    eje_x = fw_axis_x()
    eje_y = fw_axis_y()
    if eje_x != 0:
        mirando = eje_x

    # en la escalera, arriba o abajo engancha al jugador
    if fw_body_on_ladder(jugador) and eje_y != 0:
        fw_body_set_climbing(jugador, True)

    if fw_body_is_climbing(jugador):
        fw_body_set_velocity(jugador, eje_x * TREPAR_X, eje_y * TREPAR_Y)
    elif not fw_body_is_dashing(jugador):                # durante el dash manda el dash
        fw_body_set_velocity_x(jugador, eje_x * velocidad)

    if fw_was_key_pressed(FW_KEY_SPACE):
        fw_body_jump(jugador, SALTO)
    if fw_was_key_released(FW_KEY_SPACE):
        fw_body_cut_jump(jugador, 0.5)

    if fw_was_key_pressed(FW_KEY_LSHIFT) and not fw_body_is_dashing(jugador):
        fw_body_dash(jugador, mirando * VELOCIDAD_DASH, 0, DURACION_DASH)
        fw_camera_shake(3, 0.2)


def dibujar_jugador(x, y):
    color = fw_rgb(240, 90, 80)
    if fw_body_is_dashing(jugador):
        color = fw_rgb(255, 240, 120)
    fw_fill_rect(x, y, ANCHO, ALTO, color)


# Nombre de cada forma de tile (FW_TILE_*): las pone Tiled con la
# propiedad "shape" del tileset, o el codigo con fw_tilemap_set_tile_shape.
NOMBRE_DE_FORMA = {
    FW_TILE_SOLID: "solido",
    FW_TILE_ONEWAY: "plataforma",
    FW_TILE_SLOPE_UP: "rampa",
    FW_TILE_SLOPE_DOWN: "rampa",
    FW_TILE_SLOPE_UP_LOW: "rampa",
    FW_TILE_SLOPE_UP_HIGH: "rampa",
    FW_TILE_SLOPE_DOWN_HIGH: "rampa",
    FW_TILE_SLOPE_DOWN_LOW: "rampa",
    FW_TILE_LADDER: "escalera",
    FW_TILE_EMPTY: "vacio",
}


def nombre_de_forma(forma):
    return NOMBRE_DE_FORMA.get(forma, "piso")     # FW_TILE_NORMAL


def dibujar_interfaz():
    """Arriba: el titulo del mapa (propiedad propia) y lo que esta haciendo el jugador."""
    fw_draw_debug_text(fw_tilemap_property(mapa, "titulo"), 4, 4, FW_WHITE)

    rampa = ""
    escalera = ""
    dash = ""
    if fw_body_on_slope(jugador):
        rampa = "rampa "
    if fw_body_is_climbing(jugador):
        escalera = "trepando "
    elif fw_body_on_ladder(jugador):
        escalera = "escalera "
    if fw_body_is_dashing(jugador):
        dash = "dash"

    estado = f"{rampa}{escalera}{dash}"
    fw_draw_debug_text(estado, 4, 14, FW_YELLOW)

    # el tile que esta justo debajo de los pies
    pies_x = fw_body_x(jugador) + ANCHO / 2
    pies_y = fw_body_y(jugador) + ALTO + 1
    tile = fw_tilemap_get_at(mapa, 0, pies_x, pies_y)
    debajo = "debajo: aire"
    if tile != 0:
        debajo = "debajo: " + nombre_de_forma(fw_tilemap_tile_shape(mapa, tile))
    fw_draw_debug_text(debajo, 4, 24, FW_GRAY)


if not fw_init("28 - Extras de plataformas", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)

mapa = fw_tilemap_load("assets/nivel.tmx")
if not mapa:
    print("No se pudo cargar el mapa:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
crear_jugador()

fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa))
fw_camera_set_deadzone(60, 40)      # la camara no se mueve mientras el jugador ande ahi

while fw_frame():
    # entrada
    mover_jugador()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # dibujo: la camara sigue al centro del jugador
    x = fw_body_render_x(jugador)
    y = fw_body_render_y(jugador)
    fw_camera_follow(x + ANCHO / 2, y + ALTO / 2, 8)
    fw_clear(fw_rgb(36, 40, 64))
    fw_tilemap_draw(mapa)                               # el agua se anima sola
    dibujar_jugador(x, y)

    # interfaz, en coordenadas de pantalla
    fw_camera_reset()
    dibujar_interfaz()

fw_shutdown()
