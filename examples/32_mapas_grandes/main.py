"""Ejemplo 32 - Mapas grandes: 1024 x 1024 casillas (un millon)

  Click izquierdo    el viajero va hasta ahi (por el camino mas corto)
  Click derecho      arrastrar el mapa
  Flechas            mover la camara
  Minimapa           click para ir a ese lugar
  F1                 panel de depuracion: cuanto tarda cada parte del motor

Con un mapa asi, buscar caminos con fw_grid_find_path tarda 10-40 ms (se
nota). fw_grid_find_path_fast tarda 1-2 ms. Arriba se ve lo que tardo la
ultima busqueda y cuanto lleva dibujar cada frame (fw_profile_*: medir
partes propias; aparecen tambien en el panel de F1).

Novedades: fw_grid_find_path_fast, fw_grid_prepare_paths,
fw_profile_begin, fw_profile_end, fw_profile_ms, fw_profile_max_ms.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

LADO = 1024            # columnas y filas
CASILLA = 8            # pixeles
PISABLE = ".T"         # pradera y bosque
VELOCIDAD = 40         # casillas por segundo
VELOCIDAD_CAMARA = 600 # pixeles por segundo

camino = []            # [(col, fila), ...] del camino actual
avance = 0.0           # por que paso va el viajero (con decimales)
col = fila = LADO // 2
largo = 0              # pasos del ultimo camino buscado
busqueda_ms = 0.0      # y lo que tardo en encontrarlo


def ir_a(destino_col, destino_fila):
    global camino, avance, largo, busqueda_ms
    inicio = fw_time()
    largo = fw_grid_find_path_fast(mapa, col, fila, destino_col, destino_fila, PISABLE, True)
    busqueda_ms = (fw_time() - inicio) * 1000

    camino = [(fw_path_col(i), fw_path_row(i)) for i in range(largo)]
    avance = 0.0


def caminar():
    global col, fila, avance, camino
    if not camino:
        return
    avance += VELOCIDAD * fw_delta()
    paso = min(int(avance), len(camino) - 1)
    col, fila = camino[paso]
    if paso == len(camino) - 1:
        camino = []      # llego


if not fw_init("32 - Mapas grandes", 960, 540, 0):
    sys.exit(1)

mapa = fw_grid_create(LADO, LADO, ord("."))
fw_grid_generate(mapa, 2024, 0.02, "~~~...TT^")
fw_grid_fill_area(mapa, col - 2, fila - 2, 5, 5, ord("."))    # claro para arrancar
fw_grid_set_cell_size(mapa, CASILLA, CASILLA)
fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 170))
fw_grid_set_color(mapa, ".", fw_rgb(110, 160, 80))
fw_grid_set_color(mapa, "T", fw_rgb(60, 120, 60))
fw_grid_set_color(mapa, "^", fw_rgb(120, 110, 100))

# Arma de una vez lo que usan las busquedas rapidas (si no, la primera
# que cruza el mapa tiene un tiron). Va mientras carga el nivel.
fw_grid_prepare_paths(mapa, PISABLE, True)

fw_camera_set_bounds(0, 0, fw_grid_world_width(mapa), fw_grid_world_height(mapa))
fw_camera_set(fw_grid_cell_x(mapa, col, fila), fw_grid_cell_y(mapa, col, fila), 1, 0)

while fw_frame():
    # camara
    fw_camera_drag(FW_MOUSE_RIGHT)
    cam_x = fw_camera_x()
    cam_y = fw_camera_y()
    paso_camara = VELOCIDAD_CAMARA * fw_delta()
    if fw_is_key_down(FW_KEY_LEFT):
        cam_x -= paso_camara
    if fw_is_key_down(FW_KEY_RIGHT):
        cam_x += paso_camara
    if fw_is_key_down(FW_KEY_UP):
        cam_y -= paso_camara
    if fw_is_key_down(FW_KEY_DOWN):
        cam_y += paso_camara
    if fw_minimap_is_hovered() and fw_is_mouse_down(FW_MOUSE_LEFT):
        cam_x = fw_minimap_mouse_x()
        cam_y = fw_minimap_mouse_y()
    fw_camera_set(cam_x, cam_y, 1, 0)

    # viajero (un click sobre el minimapa es para la camara, no para ir)
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) and not fw_minimap_is_hovered():
        ir_a(fw_grid_mouse_col(mapa), fw_grid_mouse_row(mapa))
    caminar()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # mundo: solo se dibujan las casillas que se ven
    fw_profile_begin("dibujo")
    fw_clear(fw_rgb(0, 0, 0))
    fw_grid_draw(mapa)
    for c, f in camino[int(avance):]:
        fw_grid_draw_cell(mapa, c, f, fw_rgba(255, 255, 255, 120), True)
    x = fw_grid_cell_x(mapa, col, fila)
    y = fw_grid_cell_y(mapa, col, fila)
    fw_fill_circle(x, y, 6, fw_rgb(255, 220, 60))

    # interfaz, en coordenadas de pantalla
    fw_camera_reset()
    fw_minimap_draw(mapa, 0, 960 - 168, 540 - 168, 160, 160)
    fw_profile_end()
    texto = f"Mapa de {LADO}x{LADO}.  Ultimo camino: {largo} pasos, buscado en {busqueda_ms:.2f} ms"
    fw_draw_debug_text(texto, 8, 8, FW_WHITE)
    promedio = fw_profile_ms("dibujo")
    peor = fw_profile_max_ms("dibujo")
    texto = f"Dibujar: {promedio:.2f} ms por frame (el peor: {peor:.2f} ms)"
    fw_draw_debug_text(texto, 8, 22, FW_WHITE)
    ayuda = "Click: ir   Click derecho: arrastrar   F1: tiempos del motor"
    fw_draw_debug_text(ayuda, 8, 36, FW_WHITE)

fw_shutdown()
