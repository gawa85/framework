"""Ejemplo 21 - Mapa hexagonal y niebla de guerra (estilo Civilization)

Dos exploradores recorren un mapa de hexagonos cubierto por la niebla y
buscan los campamentos enemigos.

  Click en explorador   elegirlo
  Tab                   elegir el otro
  Click en hexagono     el elegido va por el camino mas corto
  Flechas               mover la camara
  F                     ver todo (sin niebla)
  F1                    panel de depuracion

El mapa es texto (assets/mapa.txt): '.' pradera, 'T' bosque, '^' montana,
'~' agua, 'E' campamento enemigo. El camino es A* en 6 direcciones y se
ve antes de hacer click. NIEBLA: lo que nunca se vio esta negro, lo
explorado se ve oscuro y los campamentos solo aparecen cuando un
explorador los ve. Bosques y montanas tapan la vista.

Novedades: fw_grid_set_shape(FW_GRID_HEX), fw_grid_mouse_col/row,
fw_grid_cell_x/y, fw_grid_draw_cell, fw_fog_* (niebla de guerra).
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

PISABLE = "._T@&E"         # '@' y '&' marcan donde arranca cada explorador
VISTA = 3                  # casillas que ve un explorador
ANCHO_CASILLA = 28         # pixeles
ALTO_CASILLA = 32
VELOCIDAD = 6              # casillas por segundo
VELOCIDAD_CAMARA = 250     # pixeles por segundo
ANCHO_PANTALLA = 480       # tamano logico
ALTO_PANTALLA = 270


class Explorador:
    def __init__(self, col, fila, color):
        self.col = col                   # casilla actual
        self.fila = fila
        self.col_anterior = col          # de donde viene (para suavizar)
        self.fila_anterior = fila
        self.avance = 1.0                # 0..1 entre la anterior y la actual
        self.camino = []                 # [(col, fila), ...] los pasos que faltan
        self.color = color


mapa = 0
niebla = 0
exploradores = []
elegido = 0                # el que recibe las ordenes
ver_todo = False           # F: sin niebla
vistos = set()             # (col, fila) de los campamentos ya vistos
total_campamentos = 0
camara_x = 240.0
camara_y = 135.0


def crear_explorador(marca, color):
    """Arranca en la casilla marcada con esa letra en el mapa."""
    return Explorador(fw_grid_find_col(mapa, marca), fw_grid_find_row(mapa, marca), color)


def ir_a(explorador, col, fila):
    pasos = fw_grid_find_path(mapa, explorador.col, explorador.fila, col, fila, PISABLE, False)
    explorador.camino = [(fw_path_col(i), fw_path_row(i)) for i in range(pasos)]


def avanzar(explorador, dt):
    """Cuando termina de llegar a una casilla, pasa a la siguiente del camino."""
    explorador.avance += dt * VELOCIDAD
    if explorador.avance < 1:
        return
    explorador.avance = 1.0
    if not explorador.camino:
        return                                      # llego

    explorador.col_anterior = explorador.col
    explorador.fila_anterior = explorador.fila
    explorador.col, explorador.fila = explorador.camino.pop(0)
    explorador.avance = 0.0


def posicion_x(explorador):
    """Donde se dibuja: entre el centro de la casilla anterior y el de la actual."""
    desde = fw_grid_cell_x(mapa, explorador.col_anterior, explorador.fila_anterior)
    hasta = fw_grid_cell_x(mapa, explorador.col, explorador.fila)
    return fw_lerp(desde, hasta, explorador.avance)


def posicion_y(explorador):
    desde = fw_grid_cell_y(mapa, explorador.col_anterior, explorador.fila_anterior)
    hasta = fw_grid_cell_y(mapa, explorador.col, explorador.fila)
    return fw_lerp(desde, hasta, explorador.avance)


def contar_campamentos():
    global total_campamentos
    for fila in range(filas):
        for col in range(columnas):
            if chr(fw_grid_get(mapa, col, fila)) == "E":
                total_campamentos += 1


def mover_camara(dt):
    global camara_x, camara_y
    avance = VELOCIDAD_CAMARA * dt
    if fw_is_key_down(FW_KEY_LEFT):
        camara_x -= avance
    if fw_is_key_down(FW_KEY_RIGHT):
        camara_x += avance
    if fw_is_key_down(FW_KEY_UP):
        camara_y -= avance
    if fw_is_key_down(FW_KEY_DOWN):
        camara_y += avance

    # que no se vea afuera del mapa
    camara_x = fw_clamp(camara_x, ANCHO_PANTALLA / 2, ancho_mundo - ANCHO_PANTALLA / 2)
    camara_y = fw_clamp(camara_y, ALTO_PANTALLA / 2, alto_mundo - ALTO_PANTALLA / 2)
    fw_camera_set(camara_x, camara_y, 1, 0)


def explorador_en(col, fila):
    """Que explorador esta en esa casilla (-1 si ninguno)."""
    for i, explorador in enumerate(exploradores):
        if explorador.col == col and explorador.fila == fila:
            return i
    return -1


def hacer_click(col, fila):
    """Click sobre un explorador: elegirlo. Sobre otra casilla: mandar al elegido."""
    global elegido
    otro = explorador_en(col, fila)
    if otro >= 0:
        elegido = otro
    else:
        ir_a(exploradores[elegido], col, fila)


def color_terreno(casilla):
    if casilla == "~":
        return fw_rgb(50, 90, 170)
    if casilla == "^":
        return fw_rgb(120, 110, 100)
    if casilla == "T":
        return fw_rgb(60, 120, 60)
    return fw_rgb(110, 160, 80)                     # pradera


def dibujar_casilla(col, fila):
    estado = fw_fog_state(niebla, col, fila)
    if estado == FW_FOG_HIDDEN and not ver_todo:
        return                                      # lo tapa la niebla

    casilla = chr(fw_grid_get(mapa, col, fila))
    x = fw_grid_cell_x(mapa, col, fila)
    y = fw_grid_cell_y(mapa, col, fila)
    fw_grid_draw_cell(mapa, col, fila, color_terreno(casilla), True)
    fw_grid_draw_cell(mapa, col, fila, fw_rgba(0, 0, 0, 60), False)    # el borde

    if casilla == "^":
        fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150))
    if casilla == "T":
        fw_fill_circle(x - 5, y + 1, 5, fw_rgb(30, 80, 40))
        fw_fill_circle(x + 4, y - 3, 6, fw_rgb(40, 95, 45))

    # los campamentos solo aparecen si alguien los ve ahora, no en lo explorado
    se_ve_ahora = estado == FW_FOG_VISIBLE or ver_todo
    if casilla == "E" and se_ve_ahora:
        fw_fill_triangle(x - 8, y + 7, x, y - 8, x + 8, y + 7, fw_rgb(200, 60, 50))
        vistos.add((col, fila))


def dibujar_terreno():
    for fila in range(filas):
        for col in range(columnas):
            dibujar_casilla(col, fila)


def dibujar_recorrido(col, fila):
    """El camino que haria el elegido hasta el mouse; rojo si no se puede llegar."""
    explorador = exploradores[elegido]
    pasos = fw_grid_find_path(mapa, explorador.col, explorador.fila, col, fila, PISABLE, False)
    sombra = fw_rgba(255, 255, 255, 70)
    for i in range(pasos):
        fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), sombra, True)

    if pasos > 0:
        fw_grid_draw_cell(mapa, col, fila, FW_WHITE, False)
    else:
        fw_grid_draw_cell(mapa, col, fila, FW_RED, False)


def dibujar_exploradores():
    for i, explorador in enumerate(exploradores):
        x = posicion_x(explorador)
        y = posicion_y(explorador)
        if i == elegido:
            fw_draw_circle(x, y, 9, FW_WHITE)
        fw_fill_circle(x, y, 6, explorador.color)


def dibujar_interfaz():
    casillas = columnas * filas
    descubiertas = casillas - fw_fog_count(niebla, FW_FOG_HIDDEN)
    explorado = descubiertas * 100 // casillas            # por ciento

    fw_draw_debug_text(f"Explorado {explorado}%   Campamentos {len(vistos)}/{total_campamentos}",
                       4, 4, FW_WHITE)
    fw_draw_debug_text("Click: elegir/mover  Tab  Flechas  F: ver todo", 4, 260,
                       fw_rgb(200, 200, 210))


if not fw_init("21 - Hexagonos y niebla", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(10, 10, 16))

mapa = fw_grid_load("assets/mapa.txt")
if not mapa:
    print("Falta el mapa:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
fw_grid_set_shape(mapa, FW_GRID_HEX)
fw_grid_set_cell_size(mapa, ANCHO_CASILLA, ALTO_CASILLA)
columnas = fw_grid_cols(mapa)
filas = fw_grid_rows(mapa)

# Las filas de hexagonos se encastran: cada una baja 3/4 del alto, y
# las impares se corren media casilla a la derecha.
ancho_mundo = (columnas + 0.5) * ANCHO_CASILLA
alto_mundo = filas * (ALTO_CASILLA * 3 // 4) + ALTO_CASILLA // 4

niebla = fw_fog_create(mapa)
fw_fog_set_blockers(niebla, "T^")      # bosques y montanas tapan lo que hay detras

exploradores.append(crear_explorador("@", fw_rgb(240, 220, 90)))
exploradores.append(crear_explorador("&", fw_rgb(90, 220, 240)))
contar_campamentos()

while fw_frame():
    dt = fw_delta()

    # entrada
    mover_camara(dt)
    if fw_was_key_pressed(FW_KEY_TAB):
        elegido = 1 - elegido
    if fw_was_key_pressed(FW_KEY_F):
        ver_todo = not ver_todo

    col_mouse = fw_grid_mouse_col(mapa)
    fila_mouse = fw_grid_mouse_row(mapa)
    mouse_en_mapa = fw_grid_inside(mapa, col_mouse, fila_mouse)
    if mouse_en_mapa and fw_was_mouse_pressed(FW_MOUSE_LEFT):
        hacer_click(col_mouse, fila_mouse)

    # logica
    for explorador in exploradores:
        avanzar(explorador, dt)

    # niebla: lo de antes queda explorado, y cada explorador ve a su alrededor
    fw_fog_begin(niebla)
    for explorador in exploradores:
        fw_fog_reveal(niebla, explorador.col, explorador.fila, VISTA)

    # dibujo
    dibujar_terreno()
    if mouse_en_mapa:
        dibujar_recorrido(col_mouse, fila_mouse)
    dibujar_exploradores()
    if not ver_todo:
        fw_fog_draw(niebla)

    # interfaz, en coordenadas de pantalla
    fw_camera_reset()
    dibujar_interfaz()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
