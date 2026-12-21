"""Ejemplo 22 - Mapa generado, costos de terreno, alcance y minimapa (por turnos)
 - El mapa hexagonal se GENERA con una semilla (fw_grid_generate): agua,
   pradera, bosque, colinas y montanas. N: otro mapa. C: cuevas.
 - El explorador tiene 4 puntos por ronda. Pradera cuesta 1, bosque y
   colina 2; agua y montana no se pisan. Se pintan los hexagonos a los que
   llega (fw_grid_reach) y el camino mas barato hasta el mouse con su costo.
 - Desde una colina ve mas lejos. Espacio: nueva ronda.
 - Minimapa abajo a la derecha (con niebla): click o arrastrar para mirar.
 - Flechas: mover la camara. F1: depuracion.
Novedades: fw_grid_generate, fw_grid_cave, fw_grid_set_cost, fw_grid_reach,
fw_reach_*, fw_path_cost, fw_grid_set_color, fw_grid_draw, fw_minimap_*.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

PISABLE = ".Th"
PUNTOS = 4
TERRENO = "~~~~....TThh^"

if not fw_init("22 - Mapa generado y alcance", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(0, 0, 0))

mapa = fw_grid_create(60, 40, ord("."))
fw_grid_set_shape(mapa, FW_GRID_HEX)
fw_grid_set_cell_size(mapa, 28, 32)
fw_grid_set_cost(mapa, "Th", 2)                    # bosque y colina cuestan 2
fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 170))
fw_grid_set_color(mapa, ".", fw_rgb(110, 160, 80))
fw_grid_set_color(mapa, "T", fw_rgb(60, 120, 60))
fw_grid_set_color(mapa, "h", fw_rgb(150, 150, 90))
fw_grid_set_color(mapa, "^", fw_rgb(120, 110, 100))
niebla = fw_fog_create(mapa)
fw_fog_set_blockers(niebla, "T^")
cols, filas = fw_grid_cols(mapa), fw_grid_rows(mapa)
mundo_w, mundo_h = fw_grid_world_width(mapa), fw_grid_world_height(mapa)


def preparar():
    """El explorador arranca en la pradera mas cercana al centro."""
    global col, fila, camino, puntos, cam_x, cam_y
    praderas = [(fw_grid_distance(mapa, c, f, cols // 2, filas // 2), c, f)
                for f in range(filas) for c in range(cols) if fw_grid_is(mapa, c, f, ".")]
    _, col, fila = min(praderas)
    camino, puntos = [], float(PUNTOS)
    fw_fog_reset(niebla)
    cam_x, cam_y = fw_grid_cell_x(mapa, col, fila), fw_grid_cell_y(mapa, col, fila)


semilla, ronda, espera = 7, 1, 0.0
fw_grid_generate(mapa, semilla, 0.09, TERRENO)
preparar()

while fw_frame():
    dt = fw_delta()
    vel = 300 * dt
    if fw_was_key_pressed(FW_KEY_N):
        semilla += 1
        fw_grid_generate(mapa, semilla, 0.09, TERRENO)
        preparar(); ronda = 1
    if fw_was_key_pressed(FW_KEY_C):
        semilla += 1
        fw_grid_cave(mapa, semilla, 0.45, "^", ".", 5)
        preparar(); ronda = 1
    if fw_was_key_pressed(FW_KEY_SPACE):
        puntos, ronda = float(PUNTOS), ronda + 1
    if fw_is_key_down(FW_KEY_LEFT): cam_x -= vel
    if fw_is_key_down(FW_KEY_RIGHT): cam_x += vel
    if fw_is_key_down(FW_KEY_UP): cam_y -= vel
    if fw_is_key_down(FW_KEY_DOWN): cam_y += vel
    if fw_minimap_is_hovered() and fw_is_mouse_down(FW_MOUSE_LEFT):
        cam_x, cam_y = fw_minimap_mouse_x(), fw_minimap_mouse_y()
    cam_x = fw_clamp(cam_x, 240, mundo_w - 240)
    cam_y = fw_clamp(cam_y, 135, mundo_h - 135)
    fw_camera_set(cam_x, cam_y, 1, 0)

    # Caminar paso a paso; cada paso gasta el costo de la casilla
    espera -= dt
    if camino and espera <= 0:
        col, fila = camino.pop(0)
        puntos -= fw_grid_cost(mapa, col, fila)
        espera = 0.15
    quieto = not camino

    # Niebla: desde una colina se ve mas lejos
    fw_fog_begin(niebla)
    fw_fog_reveal(niebla, col, fila, 5 if fw_grid_is(mapa, col, fila, "h") else 3)

    # A donde llega con los puntos que le quedan
    alcance = fw_grid_reach(mapa, col, fila, puntos, PISABLE, False) if quieto else 0
    mc, mf = fw_grid_mouse_col(mapa), fw_grid_mouse_row(mapa)
    sobre_mapa = quieto and not fw_minimap_is_hovered() and fw_reach_contains(mc, mf)
    if sobre_mapa and fw_was_mouse_pressed(FW_MOUSE_LEFT):
        n = fw_grid_find_path(mapa, col, fila, mc, mf, PISABLE, False)
        camino = [(fw_path_col(i), fw_path_row(i)) for i in range(n)]

    # Dibujo: terreno (una tanda por color), detalles solo en lo que se ve
    fw_grid_draw(mapa)
    x0, y0 = cam_x - 260, cam_y - 150
    c0, f0 = fw_grid_col_at(mapa, x0, y0), fw_grid_row_at(mapa, x0, y0)
    c1, f1 = fw_grid_col_at(mapa, x0 + 520, y0 + 300), fw_grid_row_at(mapa, x0 + 520, y0 + 300)
    for f in range(max(f0, 0), min(f1, filas - 1) + 1):
        for c in range(max(c0, 0), min(c1, cols - 1) + 1):
            v = fw_grid_get(mapa, c, f)
            x, y = fw_grid_cell_x(mapa, c, f), fw_grid_cell_y(mapa, c, f)
            if v == ord("^"):
                fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150))
            elif v == ord("T"):
                fw_fill_circle(x, y - 1, 6, fw_rgb(35, 85, 40))
            elif v == ord("h"):
                fw_fill_circle(x, y + 6, 8, fw_rgb(170, 170, 105))
    for i in range(alcance):
        fw_grid_draw_cell(mapa, fw_reach_col(i), fw_reach_row(i), fw_rgba(255, 255, 255, 45), True)
    costo = None
    if sobre_mapa:
        n = fw_grid_find_path(mapa, col, fila, mc, mf, PISABLE, False)
        for i in range(n):
            fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), fw_rgb(255, 230, 120), False)
        costo = fw_path_cost()
    ux, uy = fw_grid_cell_x(mapa, col, fila), fw_grid_cell_y(mapa, col, fila)
    fw_fill_circle(ux, uy, 7, fw_rgb(240, 220, 90))
    fw_draw_circle(ux, uy, 8, fw_rgb(60, 40, 0))
    fw_fog_draw(niebla)

    fw_camera_reset()
    fw_minimap_draw(mapa, niebla, 354, 194, 120, 70)
    fw_draw_debug_text(f"Ronda {ronda}   Puntos {puntos:.0f}/{PUNTOS}   Semilla {semilla}", 4, 4, FW_WHITE)
    if costo is not None:
        fw_draw_debug_text(f"Ir ahi cuesta {costo:.0f}", 4, 16, fw_rgb(255, 230, 120))
    fw_draw_debug_text("Click: mover  Espacio: ronda  N/C: mapa", 4, 260, fw_rgb(220, 220, 230))
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
