"""Ejemplo 23 - Estrategia en tiempo real: seleccion, ordenes, flujo y edificios
 - 40 unidades. Click o recuadro: elegir. Shift: sumar. Ctrl+1..9 guarda
   el grupo y 1..9 lo vuelve a elegir (fw_select_update).
 - Click derecho: van todas al lugar con UN campo de flujo por orden
   (fw_flow), rodeando agua y montanas; el bosque las frena.
 - B: modo construccion. Un cuartel de 3x3 se puede poner (verde) si todo
   es pradera y no hay unidades; al ponerlo, las ordenes se recalculan.
 - Camara: mouse en el borde, arrastrar con la rueda apretada, flechas o
   click en el minimapa. V: ver las flechas del flujo. F1: depuracion.
Novedades: fw_select_*, fw_formation_x/y, fw_flow_*, fw_camera_edge_scroll,
fw_camera_drag, fw_grid_area_is, fw_grid_fill_area.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

CASILLA, PISABLE, UNIDADES, ORDENES, LADO = 16, ".T", 40, 8, 7


def pisable(x, y):
    return fw_grid_is(mapa, math.floor(x / CASILLA), math.floor(y / CASILLA), PISABLE)


def etiquetadas(tag):
    e = fw_entity_next(0, tag)
    while e:
        siguiente = fw_entity_next(e, tag)
        yield e
        e = siguiente


def dar_orden(col, fila):
    libres = [i for i in range(ORDENES) if en_orden[i] == 0]
    if not libres or not fw_flow_build(orden[libres[0]], col, fila, PISABLE, True):
        return
    libre = libres[0]
    for e in etiquetadas("seleccionada"):
        vieja = int(fw_entity_get(e, "orden"))
        if vieja > 0:
            en_orden[vieja - 1] -= 1
        fw_entity_set(e, "orden", libre + 1)
        en_orden[libre] += 1


def mover(e, dt):
    o = int(fw_entity_get(e, "orden")) - 1
    x, y = fw_entity_x(e), fw_entity_y(e)
    cx, cy = x + LADO / 2, y + LADO / 2
    if o >= 0:
        # llego: cerca del destino (mas lejos si el grupo es grande)
        d = fw_flow_distance(orden[o], cx, cy)
        if 0 <= d <= 0.5 + math.sqrt(en_orden[o]) * 0.45:
            fw_entity_set(e, "orden", 0)
            en_orden[o] -= 1
            o = -1
    nx, ny = x, y
    if o >= 0:
        vel = 55 / fw_grid_cost(mapa, int(cx / CASILLA), int(cy / CASILLA))
        nx += fw_flow_dir_x(orden[o], cx, cy) * vel * dt
        ny += fw_flow_dir_y(orden[o], cx, cy) * vel * dt
    # separarse de las vecinas
    for i in range(fw_entity_query_radius(cx, cy, LADO + 1, "unidad")):
        v = fw_entity_query_result(i)
        if v == e:
            continue
        dx, dy = nx - fw_entity_x(v), ny - fw_entity_y(v)
        dd = math.hypot(dx, dy)
        if dd < 0.01:
            nx += fw_random_float(-0.5, 0.5)
            continue
        empuje = min((LADO + 1 - dd) * 0.3, 1.5)
        if empuje > 0:
            nx += dx / dd * empuje
            ny += dy / dd * empuje
    # sin meterse en el agua ni en las montanas: probar cada eje
    if not pisable(nx + LADO / 2, y + LADO / 2): nx = x
    if not pisable(nx + LADO / 2, ny + LADO / 2): ny = y
    fw_entity_set_position(e, nx, ny)


if not fw_init("23 - Estrategia en tiempo real", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)

mapa = fw_grid_create(80, 50, ord("."))
fw_grid_set_cell_size(mapa, CASILLA, CASILLA)
fw_grid_generate(mapa, 3, 0.08, "~~...........TTT^")
fw_grid_set_cost(mapa, "T", 2)
for chars, color in (("~", fw_rgb(50, 90, 170)), (".", fw_rgb(100, 150, 75)), ("T", fw_rgb(55, 110, 55)),
                     ("^", fw_rgb(120, 110, 100)), ("H", fw_rgb(150, 90, 60))):
    fw_grid_set_color(mapa, chars, color)
orden = [fw_flow_create(mapa) for _ in range(ORDENES)]
en_orden = [0] * ORDENES                  # cuantas unidades siguen cada orden
mundo_w, mundo_h = fw_grid_world_width(mapa), fw_grid_world_height(mapa)

# unidades en pradera, cerca del centro
creadas = 0
while creadas < UNIDADES:
    x, y = fw_random_float(560, 720), fw_random_float(330, 470)
    if pisable(x + LADO / 2, y + LADO / 2) and fw_grid_is(mapa, int(x / CASILLA), int(y / CASILLA), "."):
        fw_entity_add_tag(fw_entity_create(x, y, LADO, LADO), "unidad")
        creadas += 1
fw_entity_set_cell_size(32)
fw_camera_set_bounds(0, 0, mundo_w, mundo_h)
fw_camera_set(640, 400, 1, 0)
construir = flechas = False

while fw_frame():
    dt = fw_delta()
    vel = 300 * dt
    # Camara: borde, rueda apretada, flechas, minimapa
    fw_camera_edge_scroll(350, 6)
    fw_camera_drag(FW_MOUSE_MIDDLE)
    camx, camy = fw_camera_x(), fw_camera_y()
    if fw_is_key_down(FW_KEY_LEFT): camx -= vel
    if fw_is_key_down(FW_KEY_RIGHT): camx += vel
    if fw_is_key_down(FW_KEY_UP): camy -= vel
    if fw_is_key_down(FW_KEY_DOWN): camy += vel
    if fw_minimap_is_hovered() and fw_is_mouse_down(FW_MOUSE_LEFT):
        camx, camy = fw_minimap_mouse_x(), fw_minimap_mouse_y()
    fw_camera_set(camx, camy, 1, 0)

    if fw_was_key_pressed(FW_KEY_B): construir = not construir
    if fw_was_key_pressed(FW_KEY_V): flechas = not flechas
    mc, mf = fw_grid_mouse_col(mapa), fw_grid_mouse_row(mapa)

    # Construir: cuartel de 3x3 centrado en el mouse
    bc, bf = mc - 1, mf - 1
    se_puede = (fw_grid_area_is(mapa, bc, bf, 3, 3, ".") and
                fw_entity_query_rect(bc * CASILLA, bf * CASILLA, 3 * CASILLA, 3 * CASILLA, "unidad") == 0)
    if construir:
        if se_puede and fw_was_mouse_pressed(FW_MOUSE_LEFT) and not fw_minimap_is_hovered():
            fw_grid_fill_area(mapa, bc, bf, 3, 3, ord("H"))
            for i in range(ORDENES):
                if en_orden[i] > 0:
                    fw_flow_rebuild(orden[i])
    else:
        fw_select_update("unidad")
        if fw_was_mouse_pressed(FW_MOUSE_RIGHT) and fw_select_count() > 0 and fw_grid_is(mapa, mc, mf, PISABLE):
            dar_orden(mc, mf)

    for e in etiquetadas("unidad"):
        mover(e, dt)

    # Dibujo
    fw_grid_draw(mapa)
    primera = fw_entity_next(0, "seleccionada")
    if flechas and primera and fw_entity_get(primera, "orden") > 0:
        fw_flow_draw(orden[int(fw_entity_get(primera, "orden")) - 1], fw_rgba(255, 255, 255, 120))
    for i in range(ORDENES):
        if en_orden[i]:
            tc, tf = fw_flow_target_col(orden[i]), fw_flow_target_row(orden[i])
            fw_draw_circle(fw_grid_cell_x(mapa, tc, tf), fw_grid_cell_y(mapa, tc, tf),
                           5 + 2 * math.sin(fw_time() * 6), fw_rgb(255, 230, 120))
    for e in etiquetadas("unidad"):
        x, y = fw_entity_x(e), fw_entity_y(e)
        fw_fill_rect(x, y, LADO, LADO, fw_rgb(70, 140, 230))
        if fw_entity_has_tag(e, "seleccionada"):
            fw_draw_rect(x - 1, y - 1, LADO + 2, LADO + 2, fw_rgb(140, 255, 140))
    if construir and fw_grid_inside(mapa, mc, mf):
        fw_fill_rect(bc * CASILLA, bf * CASILLA, 3 * CASILLA, 3 * CASILLA,
                     fw_rgba(80, 255, 80, 110) if se_puede else fw_rgba(255, 60, 60, 110))
    fw_select_draw(fw_rgb(140, 255, 140))

    fw_camera_reset()
    fw_minimap_draw(mapa, FW_NONE, 374, 194, 100, 62)
    activas = sum(1 for n in en_orden if n > 0)
    fw_draw_debug_text(f"Elegidas {fw_select_count()}/{UNIDADES}   Ordenes {activas}"
                       + ("   CONSTRUYENDO" if construir else ""), 4, 4, FW_WHITE)
    fw_draw_debug_text("Izq: elegir  Der: ir  B: construir  V: flujo", 4, 260, fw_rgb(230, 230, 230))
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
