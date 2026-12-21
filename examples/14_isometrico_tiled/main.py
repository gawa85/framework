"""Ejemplo 14 - Mapa isometrico de Tiled

Un mapa isometrico de 40x40 casillas (assets/mapa.tmx, editable con Tiled)
mucho mas grande que la pantalla: la camara sigue al heroe y el mapa corre.

  Click    caminar hasta ahi, esquivando arboles, ruinas y agua (A*)
  Rueda    zoom

fw dibuja solo lo que se ve y ordena los arboles y ruinas del mapa con el
heroe: si pasa por detras de un arbol, queda tapado.

Novedades: fw_tilemap_load con mapas isometricos, fw_tilemap_draw (1a capa
piso, el resto ordenado), fw_tilemap_layer_to_grid, fw_tilemap_object_col/row,
fw_camera_set_bounds con el rombo del mapa.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_VISTA = 480      # pixeles del mundo que entran en la pantalla
ALTO_VISTA = 270
AGUA = 3               # numero del tile de agua en el tileset
VELOCIDAD = 4          # casillas por segundo
ANCHO_CUADRO = 16      # cada cuadro de heroe.png
ALTO_CUADRO = 24
ZOOM_MINIMO = 1
ZOOM_MAXIMO = 4
PASO_ZOOM = 0.25       # por cada vuelta de la rueda

mapa = 0
imagen_heroe = 0              # 4 cuadros de 16x24
caminable = 0                 # '.' se puede pisar, '#' no
col = fila = 0.0              # el heroe, en casillas (con decimales)
camino = []                   # [(col, fila), ...] que le falta recorrer
caminando = False
espejo = FW_FLIP_NONE         # el dibujo mira a la derecha
col_mouse = fila_mouse = 0    # casilla bajo el mouse
largo_al_mouse = 0            # pasos hasta ahi; 0 si no se llega
zoom = 1.0


def preparar_caminable():
    """Se camina donde no hay objetos (la capa "objetos" pasa a '#') ni agua."""
    global caminable
    suelo = fw_tilemap_layer_find(mapa, "suelo")
    objetos = fw_tilemap_layer_find(mapa, "objetos")
    caminable = fw_tilemap_layer_to_grid(mapa, objetos)
    for f in range(fw_tilemap_rows(mapa)):
        for c in range(fw_tilemap_cols(mapa)):
            if fw_tilemap_get(mapa, suelo, c, f) == AGUA:
                fw_grid_set(caminable, c, f, ord("#"))


def buscar_camino_al_mouse():
    """Se busca el camino hasta el mouse en cada frame, para mostrarlo antes del click."""
    global col_mouse, fila_mouse, largo_al_mouse
    col_mouse = fw_iso_mouse_col()
    fila_mouse = fw_iso_mouse_row()
    largo_al_mouse = fw_grid_find_path(caminable, math.floor(col), math.floor(fila),
                                       col_mouse, fila_mouse, ".", True)


def seguir_camino_al_mouse():
    global camino
    camino = [(fw_path_col(i), fw_path_row(i)) for i in range(largo_al_mouse)]


def caminar():
    """Avanza hacia el centro de la proxima casilla del camino."""
    global col, fila, caminando, espejo
    caminando = bool(camino)
    if not caminando:
        return
    destino_col = camino[0][0] + 0.5
    destino_fila = camino[0][1] + 0.5
    avance = VELOCIDAD * fw_delta()
    nueva_col = fw_move_towards_x(col, fila, destino_col, destino_fila, avance)
    nueva_fila = fw_move_towards_y(col, fila, destino_col, destino_fila, avance)

    # en isometrico, ir a la derecha en pantalla es sumar columnas o restar filas
    hacia_la_derecha = (nueva_col - col) - (nueva_fila - fila)
    if hacia_la_derecha < -0.001:
        espejo = FW_FLIP_H
    if hacia_la_derecha > 0.001:
        espejo = FW_FLIP_NONE

    col = nueva_col
    fila = nueva_fila
    if col == destino_col and fila == destino_fila:
        camino.pop(0)


def mover_camara():
    """La camara sigue al heroe sin salirse del mapa; la rueda cambia el zoom."""
    global zoom
    zoom = fw_clamp(fw_camera_zoom() + fw_mouse_wheel() * PASO_ZOOM, ZOOM_MINIMO, ZOOM_MAXIMO)
    fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0)
    x = fw_iso_to_world_x(col, fila, 0)
    y = fw_iso_to_world_y(col, fila, 0) - 12      # mirar al cuerpo, no a los pies
    fw_camera_follow(x, y, 6)


def elegir_cuadro():
    if not caminando:
        return 0
    return int(fw_time() * 8) % 4           # 8 cuadros por segundo


def dibujar_mundo():
    """El mapa (piso + objetos ordenados), el camino hasta el mouse y el heroe."""
    fw_tilemap_draw(mapa)
    for i in range(largo_al_mouse):
        c = fw_path_col(i)
        f = fw_path_row(i)
        fw_iso_draw_diamond(c, f, 0, fw_rgba(255, 255, 120, 90), True)
    if fw_grid_inside(caminable, col_mouse, fila_mouse):
        borde = FW_WHITE if largo_al_mouse else fw_rgb(255, 60, 60)     # rojo: no se llega
        fw_iso_draw_diamond(col_mouse, fila_mouse, 0, borde, False)
    # el dibujo se apoya en el centro de la casilla
    fw_iso_draw_frame(imagen_heroe, ANCHO_CUADRO, ALTO_CUADRO, elegir_cuadro(),
                      col - 0.5, fila - 0.5, 0, espejo)


def dibujar_interfaz():
    fw_camera_reset()
    texto = f"Casilla {math.floor(col)},{math.floor(fila)}   zoom {zoom:.2f}   FPS {int(fw_fps())}"
    fw_fill_rect(0, 0, ANCHO_VISTA, 14, fw_rgba(0, 0, 0, 140))
    fw_draw_debug_text(texto, 4, 3, FW_WHITE)
    fw_draw_debug_text("Click: caminar   Rueda: zoom", 4, 256, fw_rgb(200, 200, 220))


if not fw_init("14 - Isometrico con Tiled", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(24, 26, 40))

mapa = fw_tilemap_load("assets/mapa.tmx")           # tambien configura fw_iso
imagen_heroe = fw_texture_load("assets/heroe.png")
if not mapa or not imagen_heroe:
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
preparar_caminable()

inicio = fw_tilemap_object_find(mapa, "inicio")
col = fw_tilemap_object_col(mapa, inicio)
fila = fw_tilemap_object_row(mapa, inicio)

fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa))
fw_camera_set(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0), 1.5, 0)

while fw_frame():
    # entrada
    buscar_camino_al_mouse()
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) and largo_al_mouse > 0:
        seguir_camino_al_mouse()

    # logica
    caminar()
    mover_camara()

    # dibujo
    dibujar_mundo()

    # interfaz
    dibujar_interfaz()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
