"""Ejemplo 10 - Caminos y mapas desde archivo

El heroe va hasta la casilla del click ESQUIVANDO obstaculos (A*) y un
slime lo persigue buscando su propio camino.

  Click             ir hasta esa casilla
  R                 recargar assets/mapa.txt
  Rueda del mouse   zoom

El nivel esta en assets/mapa.txt: se puede editar con cualquier editor de
texto y apretar R para verlo sin cerrar el juego.

Novedades: fw_grid_load (mapa de texto), fw_grid_is / fw_grid_find_col/row,
fw_grid_find_path + fw_path_col/row (busqueda de caminos), fw_distance.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

PISABLE = ".-@S"            # caracteres del mapa que se pueden pisar
MAX_PASOS = 512
VELOCIDAD_HEROE = 3.5       # casillas por segundo
VELOCIDAD_SLIME = 1.6
PENSAR_CADA = 0.4           # segundos entre busquedas del slime
DISTANCIA_ATRAPA = 0.5      # en casillas
ZOOM_PASO = 0.25            # cuanto acerca cada vuelta de la rueda


class Caminante:
    """Algo que camina siguiendo un camino de casillas."""
    def __init__(self, velocidad):
        self.col = 0.0              # pies, en casillas (con decimales)
        self.fila = 0.0
        self.camino = []            # [(col, fila), ...] en orden
        self.actual = 0             # por que paso del camino va
        self.velocidad = velocidad  # casillas por segundo
        self.flip = FW_FLIP_NONE    # hacia donde mira


pasto = 0
camino = 0
bloque = 0
arbol = 0
heroe = 0                   # 4 cuadros 16x24
slime = 0                   # 4 cuadros 16x16
mapa = 0

jugador = Caminante(VELOCIDAD_HEROE)
perseguidor = Caminante(VELOCIDAD_SLIME)
tiempo_para_pensar = 0.0    # el slime recalcula su camino cada tanto
veces_atrapado = 0


def ir_a(quien, destino_col, destino_fila):
    """Busca el camino hasta la casilla y lo copia: fw_path_* se pisa en cada busqueda."""
    desde_col = math.floor(quien.col)
    desde_fila = math.floor(quien.fila)
    pasos = fw_grid_find_path(mapa, desde_col, desde_fila, destino_col, destino_fila,
                              PISABLE, True)
    pasos = min(pasos, MAX_PASOS)
    quien.camino = [(fw_path_col(i), fw_path_row(i)) for i in range(pasos)]
    quien.actual = 0


def avanzar(quien):
    """Avanza hacia el centro de la proxima casilla del camino.
    Devuelve True si esta caminando."""
    if quien.actual >= len(quien.camino):
        return False

    casilla_col, casilla_fila = quien.camino[quien.actual]
    meta_col = casilla_col + 0.5
    meta_fila = casilla_fila + 0.5
    paso = quien.velocidad * fw_delta()
    nueva_col = fw_move_towards_x(quien.col, quien.fila, meta_col, meta_fila, paso)
    nueva_fila = fw_move_towards_y(quien.col, quien.fila, meta_col, meta_fila, paso)

    # en pantalla, subir de columna va a la derecha y subir de fila a la izquierda
    movimiento_x = (nueva_col - quien.col) - (nueva_fila - quien.fila)
    if movimiento_x < -0.001:
        quien.flip = FW_FLIP_H
    if movimiento_x > 0.001:
        quien.flip = FW_FLIP_NONE

    quien.col = nueva_col
    quien.fila = nueva_fila
    if nueva_col == meta_col and nueva_fila == meta_fila:
        quien.actual += 1
    return True


def volver_a_la_salida(quien, marca):
    """Lo pone en la casilla del mapa marcada con esa letra, quieto."""
    quien.col = fw_grid_find_col(mapa, marca) + 0.5
    quien.fila = fw_grid_find_row(mapa, marca) + 0.5
    quien.camino = []
    quien.actual = 0


def cargar_archivos():
    global pasto, camino, bloque, arbol, heroe, slime, mapa
    pasto = fw_texture_load("assets/pasto.png")
    camino = fw_texture_load("assets/tierra.png")
    bloque = fw_texture_load("assets/bloque.png")
    arbol = fw_texture_load("assets/arbol.png")
    heroe = fw_texture_load("assets/heroe.png")
    slime = fw_texture_load("assets/slime.png")
    mapa = fw_grid_load("assets/mapa.txt")
    return pasto and camino and bloque and arbol and heroe and slime and mapa


def recargar_mapa():
    """R: vuelve a leer mapa.txt (por si lo editaste)."""
    global mapa
    nuevo = fw_grid_load("assets/mapa.txt")
    if not nuevo:
        return
    fw_grid_free(mapa)
    mapa = nuevo
    volver_a_la_salida(jugador, "@")
    volver_a_la_salida(perseguidor, "S")


def perseguir():
    """El slime busca el camino hacia el heroe cada tanto; si lo alcanza, vuelve a salir."""
    global tiempo_para_pensar, veces_atrapado
    tiempo_para_pensar -= fw_delta()
    if tiempo_para_pensar <= 0:
        tiempo_para_pensar = PENSAR_CADA
        ir_a(perseguidor, math.floor(jugador.col), math.floor(jugador.fila))
    avanzar(perseguidor)

    distancia = fw_distance(jugador.col, jugador.fila, perseguidor.col, perseguidor.fila)
    if distancia < DISTANCIA_ATRAPA:
        veces_atrapado += 1
        volver_a_la_salida(perseguidor, "S")


def mover_camara():
    zoom = fw_clamp(fw_camera_zoom() + fw_mouse_wheel() * ZOOM_PASO, 1, 4)
    fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0)

    # la camara sigue al heroe, un poco arriba de los pies
    x = fw_iso_to_world_x(jugador.col, jugador.fila, 0)
    y = fw_iso_to_world_y(jugador.col, jugador.fila, 0) - 12
    fw_camera_follow(x, y, 5)


def dibujar_mapa():
    for fila in range(fw_grid_rows(mapa)):
        for col in range(fw_grid_cols(mapa)):
            if fw_grid_is(mapa, col, fila, "-"):
                fw_iso_draw_floor(camino, col, fila)
            else:
                fw_iso_draw_floor(pasto, col, fila)
            if fw_grid_is(mapa, col, fila, "#"):
                fw_iso_draw_block(bloque, col, fila, 16)
            if fw_grid_is(mapa, col, fila, "T"):
                fw_iso_draw_sprite(arbol, col, fila, 0, FW_FLIP_NONE)


def dibujar_vista_previa(pasos, col_mouse, fila_mouse):
    """El camino que haria con un click ahi: es la ultima busqueda, la que guarda fw_path_*.
    El rombo del mouse es blanco si se puede llegar y rojo si no."""
    for i in range(pasos):
        col = fw_path_col(i)
        fila = fw_path_row(i)
        fw_iso_draw_diamond(col, fila, 0, fw_rgba(255, 255, 120, 110), True)
    if not fw_grid_inside(mapa, col_mouse, fila_mouse):
        return
    color = fw_rgba(255, 60, 60, 200)
    if pasos > 0:
        color = fw_rgba(255, 255, 255, 200)
    fw_iso_draw_diamond(col_mouse, fila_mouse, 0, color, False)


def dibujar_personajes(heroe_camina):
    cuadro_heroe = 0
    if heroe_camina:
        cuadro_heroe = int(fw_time() * 8) % 4
    cuadro_slime = int(fw_time() * 6) % 4

    # (col, fila) son los pies; draw_frame espera la casilla
    fw_iso_draw_frame(heroe, 16, 24, cuadro_heroe,
                      jugador.col - 0.5, jugador.fila - 0.5, 0, jugador.flip)
    fw_iso_draw_frame(slime, 16, 16, cuadro_slime,
                      perseguidor.col - 0.5, perseguidor.fila - 0.5, 0, perseguidor.flip)


def dibujar_interfaz(pasos, col_mouse, fila_mouse):
    """Sin camara: en coordenadas de pantalla."""
    estado = ""
    if pasos > 0:
        estado = "click: ir"
    elif fw_grid_inside(mapa, col_mouse, fila_mouse):
        estado = "no se puede llegar"

    fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140))
    fw_draw_debug_text(f"Atrapado: {veces_atrapado}   {estado}", 4, 3, FW_WHITE)
    fw_draw_debug_text("R: recargar assets/mapa.txt  Rueda: zoom", 4, 256, fw_rgb(200, 200, 220))


if not fw_init("10 - Caminos y mapas", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(24, 26, 40))

if not cargar_archivos():
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
fw_iso_setup(32, 16)

volver_a_la_salida(jugador, "@")
volver_a_la_salida(perseguidor, "S")
camara_x = fw_iso_to_world_x(jugador.col, jugador.fila, 0)
camara_y = fw_iso_to_world_y(jugador.col, jugador.fila, 0)
fw_camera_set(camara_x, camara_y, 2.0, 0)

while fw_frame():
    # entrada
    if fw_was_key_pressed(FW_KEY_R):
        recargar_mapa()
    col_mouse = fw_iso_mouse_col()
    fila_mouse = fw_iso_mouse_row()
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        ir_a(jugador, col_mouse, fila_mouse)

    # logica
    heroe_camina = avanzar(jugador)
    perseguir()
    mover_camara()

    # dibujo
    dibujar_mapa()
    pasos = fw_grid_find_path(mapa, math.floor(jugador.col), math.floor(jugador.fila),
                              col_mouse, fila_mouse, PISABLE, True)
    dibujar_vista_previa(pasos, col_mouse, fila_mouse)
    dibujar_personajes(heroe_camina)

    # interfaz
    fw_camera_reset()
    dibujar_interfaz(pasos, col_mouse, fila_mouse)
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
