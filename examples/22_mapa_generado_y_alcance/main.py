"""Ejemplo 22 - Mapa generado, costos de terreno, alcance y minimapa (por turnos)

Un explorador recorre por turnos un mapa hexagonal que se GENERA con una
semilla (fw_grid_generate): agua, pradera, bosque, colinas y montanas.

  Click      ir hasta ahi (si le alcanzan los puntos)
  Espacio    nueva ronda
  N          otro mapa
  C          mapa de cuevas
  Flechas    mover la camara
  Minimapa   click o arrastrar para mirar ese lugar
  F1         depuracion

El explorador tiene 4 puntos por ronda. Pradera cuesta 1, bosque y colina
2; agua y montana no se pisan. Se pintan los hexagonos a los que llega
(fw_grid_reach) y el camino mas barato hasta el mouse, con su costo.
Desde una colina ve mas lejos.

Novedades: fw_grid_generate, fw_grid_cave, fw_grid_set_cost, fw_grid_reach,
fw_reach_*, fw_path_cost, fw_grid_set_color, fw_grid_draw, fw_minimap_*.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480                   # pantalla logica, en pixeles
ALTO = 270
COLUMNAS = 60
FILAS = 40
TERRENO = "~~~~....TThh^"     # de lo mas bajo a lo mas alto
ESCALA_TERRENO = 0.09         # mas chico = manchas mas grandes
PISABLE = ".Th"               # pradera, bosque y colina
PUNTOS_RONDA = 4
PAUSA_PASO = 0.15             # segundos entre paso y paso
VISTA_LLANO = 3               # casillas que ve alrededor
VISTA_COLINA = 5
VEL_CAMARA = 300              # pixeles por segundo

mapa = 0
niebla = 0
semilla = 7                   # la del mapa actual
ronda = 1
col = fila = 0                # donde esta el explorador
puntos = 0.0                  # los que le quedan en esta ronda
camino = []                   # [(col, fila), ...] que le falta recorrer
espera = 0.0                  # falta para dar el proximo paso
cam_x = cam_y = 0.0


def crear_mapa():
    global mapa, niebla
    mapa = fw_grid_create(COLUMNAS, FILAS, ord("."))
    fw_grid_set_shape(mapa, FW_GRID_HEX)
    fw_grid_set_cell_size(mapa, 28, 32)
    fw_grid_set_cost(mapa, "Th", 2)                # bosque y colina cuestan 2
    fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 170))
    fw_grid_set_color(mapa, ".", fw_rgb(110, 160, 80))
    fw_grid_set_color(mapa, "T", fw_rgb(60, 120, 60))
    fw_grid_set_color(mapa, "h", fw_rgb(150, 150, 90))
    fw_grid_set_color(mapa, "^", fw_rgb(120, 110, 100))
    niebla = fw_fog_create(mapa)
    fw_fog_set_blockers(niebla, "T^")              # bosque y montana tapan la vista


def empezar_mapa():
    """Pone al explorador en la pradera mas cercana al centro y empieza de cero."""
    global col, fila, camino, puntos, ronda, cam_x, cam_y
    menor_distancia = 1 << 30
    for f in range(FILAS):
        for c in range(COLUMNAS):
            distancia = fw_grid_distance(mapa, c, f, COLUMNAS // 2, FILAS // 2)
            if fw_grid_is(mapa, c, f, ".") and distancia < menor_distancia:
                menor_distancia = distancia
                col = c
                fila = f
    camino = []
    puntos = float(PUNTOS_RONDA)
    ronda = 1
    fw_fog_reset(niebla)
    cam_x = fw_grid_cell_x(mapa, col, fila)
    cam_y = fw_grid_cell_y(mapa, col, fila)


def mapa_nuevo():
    global semilla
    semilla += 1
    fw_grid_generate(mapa, semilla, ESCALA_TERRENO, TERRENO)
    empezar_mapa()


def mapa_de_cuevas():
    global semilla
    semilla += 1
    fw_grid_cave(mapa, semilla, 0.45, "^", ".", 5)   # 45% de montana al empezar, 5 pasadas
    empezar_mapa()


def nueva_ronda():
    global puntos, ronda
    puntos = float(PUNTOS_RONDA)
    ronda += 1


def mover_camara(dt):
    global cam_x, cam_y
    velocidad = VEL_CAMARA * dt
    if fw_is_key_down(FW_KEY_LEFT):
        cam_x -= velocidad
    if fw_is_key_down(FW_KEY_RIGHT):
        cam_x += velocidad
    if fw_is_key_down(FW_KEY_UP):
        cam_y -= velocidad
    if fw_is_key_down(FW_KEY_DOWN):
        cam_y += velocidad
    if fw_minimap_is_hovered() and fw_is_mouse_down(FW_MOUSE_LEFT):
        cam_x = fw_minimap_mouse_x()
        cam_y = fw_minimap_mouse_y()
    # que no se vea afuera del mapa
    cam_x = fw_clamp(cam_x, ANCHO // 2, fw_grid_world_width(mapa) - ANCHO // 2)
    cam_y = fw_clamp(cam_y, ALTO // 2, fw_grid_world_height(mapa) - ALTO // 2)
    fw_camera_set(cam_x, cam_y, 1, 0)


def ir_a(col_destino, fila_destino):
    global camino
    largo = fw_grid_find_path(mapa, col, fila, col_destino, fila_destino, PISABLE, False)
    camino = [(fw_path_col(i), fw_path_row(i)) for i in range(largo)]


def caminar(dt):
    """Un paso cada PAUSA_PASO segundos; cada paso gasta el costo de la casilla."""
    global espera, col, fila, puntos
    espera -= dt
    if not camino or espera > 0:
        return
    col, fila = camino.pop(0)
    puntos -= fw_grid_cost(mapa, col, fila)
    espera = PAUSA_PASO


def descubrir_alrededor():
    """Desde una colina se ve mas lejos."""
    vista = VISTA_LLANO
    if fw_grid_is(mapa, col, fila, "h"):
        vista = VISTA_COLINA
    fw_fog_begin(niebla)
    fw_fog_reveal(niebla, col, fila, vista)


def dibujar_detalles():
    """Montanas, arboles y colinas, solo en lo que se ve (y un poco mas, para no
    cortar los del borde). Fuera del mapa fw_grid_get da 0: no se dibuja nada."""
    izquierda = cam_x - 260
    arriba = cam_y - 150
    col_desde = fw_grid_col_at(mapa, izquierda, arriba)
    fila_desde = fw_grid_row_at(mapa, izquierda, arriba)
    col_hasta = fw_grid_col_at(mapa, izquierda + 520, arriba + 300)
    fila_hasta = fw_grid_row_at(mapa, izquierda + 520, arriba + 300)

    for f in range(fila_desde, fila_hasta + 1):
        for c in range(col_desde, col_hasta + 1):
            tipo = fw_grid_get(mapa, c, f)
            x = fw_grid_cell_x(mapa, c, f)
            y = fw_grid_cell_y(mapa, c, f)
            if tipo == ord("^"):
                fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150))
            elif tipo == ord("T"):
                fw_fill_circle(x, y - 1, 6, fw_rgb(35, 85, 40))
            elif tipo == ord("h"):
                fw_fill_circle(x, y + 6, 8, fw_rgb(170, 170, 105))


def dibujar_alcance(alcance):
    for i in range(alcance):
        c = fw_reach_col(i)
        f = fw_reach_row(i)
        fw_grid_draw_cell(mapa, c, f, fw_rgba(255, 255, 255, 45), True)


def dibujar_camino(col_destino, fila_destino):
    """Dibuja el camino mas barato hasta ahi y devuelve lo que cuesta."""
    largo = fw_grid_find_path(mapa, col, fila, col_destino, fila_destino, PISABLE, False)
    for i in range(largo):
        fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), fw_rgb(255, 230, 120), False)
    return fw_path_cost()


def dibujar_explorador():
    x = fw_grid_cell_x(mapa, col, fila)
    y = fw_grid_cell_y(mapa, col, fila)
    fw_fill_circle(x, y, 7, fw_rgb(240, 220, 90))
    fw_draw_circle(x, y, 8, fw_rgb(60, 40, 0))


def dibujar_interfaz(costo):
    """costo: el del camino hasta el mouse; None si no hay camino que mostrar"""
    fw_camera_reset()
    fw_minimap_draw(mapa, niebla, 354, 194, 120, 70)
    fw_draw_debug_text(f"Ronda {ronda}   Puntos {puntos:.0f}/{PUNTOS_RONDA}   Semilla {semilla}",
                       4, 4, FW_WHITE)
    if costo is not None:
        fw_draw_debug_text(f"Ir ahi cuesta {costo:.0f}", 4, 16, fw_rgb(255, 230, 120))
    fw_draw_debug_text("Click: mover  Espacio: ronda  N/C: mapa", 4, 260, fw_rgb(220, 220, 230))


if not fw_init("22 - Mapa generado y alcance", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(0, 0, 0))
crear_mapa()
fw_grid_generate(mapa, semilla, ESCALA_TERRENO, TERRENO)
empezar_mapa()

while fw_frame():
    dt = fw_delta()

    # entrada
    if fw_was_key_pressed(FW_KEY_N):
        mapa_nuevo()
    if fw_was_key_pressed(FW_KEY_C):
        mapa_de_cuevas()
    if fw_was_key_pressed(FW_KEY_SPACE):
        nueva_ronda()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    mover_camara(dt)

    # logica: mientras camina no se muestra el alcance ni se dan ordenes
    caminar(dt)
    quieto = not camino
    descubrir_alrededor()
    alcance = 0
    if quieto:
        alcance = fw_grid_reach(mapa, col, fila, puntos, PISABLE, False)
    col_mouse = fw_grid_mouse_col(mapa)
    fila_mouse = fw_grid_mouse_row(mapa)
    mouse_en_alcance = (quieto
                        and not fw_minimap_is_hovered()
                        and fw_reach_contains(col_mouse, fila_mouse))
    if mouse_en_alcance and fw_was_mouse_pressed(FW_MOUSE_LEFT):
        ir_a(col_mouse, fila_mouse)

    # dibujo
    fw_grid_draw(mapa)                 # el terreno, una tanda por color
    dibujar_detalles()
    dibujar_alcance(alcance)
    costo = None
    if mouse_en_alcance:
        costo = dibujar_camino(col_mouse, fila_mouse)
    dibujar_explorador()
    fw_fog_draw(niebla)

    # interfaz
    dibujar_interfaz(costo)

fw_shutdown()
