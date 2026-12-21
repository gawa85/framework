"""Ejemplo 14 - Mapa isometrico de Tiled
Un mapa isometrico de 40x40 casillas (assets/mapa.tmx, editable con Tiled)
mucho mas grande que la pantalla: la camara sigue al heroe y el mapa corre.
fw dibuja solo lo que se ve y ordena los arboles/ruinas del mapa con el
heroe (pasa por detras de un arbol y queda tapado).
Click: caminar hasta ahi esquivando arboles, ruinas y agua (A*).
Rueda: zoom.
Novedades: fw_tilemap_load con mapas isometricos, fw_tilemap_draw (1a capa
piso, el resto ordenado), fw_tilemap_layer_to_grid, fw_tilemap_object_col/row,
fw_camera_set_bounds con el rombo del mapa.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

AGUA = 3                # numero del tile de agua en el tileset

if not fw_init("14 - Isometrico con Tiled", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(24, 26, 40))

mapa = fw_tilemap_load("assets/mapa.tmx")      # tambien configura fw_iso
heroe = fw_texture_load("assets/heroe.png")    # 4 cuadros 16x24
if not (mapa and heroe):
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
suelo = fw_tilemap_layer_find(mapa, "suelo")
objetos = fw_tilemap_layer_find(mapa, "objetos")

# Donde se puede caminar: sin objetos ('#') y sin agua
paso = fw_tilemap_layer_to_grid(mapa, objetos)
for f in range(fw_tilemap_rows(mapa)):
    for c in range(fw_tilemap_cols(mapa)):
        if fw_tilemap_get(mapa, suelo, c, f) == AGUA:
            fw_grid_set(paso, c, f, ord("#"))

ini = fw_tilemap_object_find(mapa, "inicio")
col, fila = fw_tilemap_object_col(mapa, ini), fw_tilemap_object_row(mapa, ini)
camino = []
flip = FW_FLIP_NONE

fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa))
fw_camera_set(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0), 1.5, 0)

while fw_frame():
    # --- Click: buscar camino ---
    mc, mf = fw_iso_mouse_col(), fw_iso_mouse_row()
    n = fw_grid_find_path(paso, math.floor(col), math.floor(fila), mc, mf, ".", True)
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) and n > 0:
        camino = [(fw_path_col(i), fw_path_row(i)) for i in range(n)]

    # --- Caminar hacia el centro de la proxima casilla ---
    camina = bool(camino)
    if camina:
        tc, tf = camino[0][0] + 0.5, camino[0][1] + 0.5
        nc = fw_move_towards_x(col, fila, tc, tf, 4 * fw_delta())
        nf = fw_move_towards_y(col, fila, tc, tf, 4 * fw_delta())
        dx_pantalla = (nc - col) - (nf - fila)
        if dx_pantalla < -0.001: flip = FW_FLIP_H
        if dx_pantalla > 0.001: flip = FW_FLIP_NONE
        col, fila = nc, nf
        if (col, fila) == (tc, tf):
            camino.pop(0)

    # --- Camara: sigue al heroe, sin salirse del mapa; rueda = zoom ---
    zoom = fw_clamp(fw_camera_zoom() + fw_mouse_wheel() * 0.25, 1, 4)
    fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0)
    fw_camera_follow(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0) - 12, 6)

    # --- Mundo: el mapa (piso + objetos ordenados) y el heroe ---
    fw_tilemap_draw(mapa)
    for i in range(n):
        fw_iso_draw_diamond(fw_path_col(i), fw_path_row(i), 0, fw_rgba(255, 255, 120, 90), True)
    if fw_grid_inside(paso, mc, mf):
        fw_iso_draw_diamond(mc, mf, 0, FW_WHITE if n else fw_rgb(255, 60, 60), False)
    cuadro = int(fw_time() * 8) % 4 if camina else 0
    fw_iso_draw_frame(heroe, 16, 24, cuadro, col - 0.5, fila - 0.5, 0, flip)

    # --- HUD ---
    fw_camera_reset()
    fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140))
    fw_draw_debug_text("Casilla %d,%d   zoom %.2f   FPS %d" % (math.floor(col), math.floor(fila), zoom, fw_fps()),
                       4, 3, FW_WHITE)
    fw_draw_debug_text("Click: caminar   Rueda: zoom", 4, 256, fw_rgb(200, 200, 220))
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
