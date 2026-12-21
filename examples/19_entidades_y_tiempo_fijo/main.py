"""Ejemplo 19 - Entidades, busqueda por zona y tiempo fijo (estilo estrategia)
 - 150 unidades como ENTIDADES con etiqueta "unidad" y valores con nombre
   ("destino_x", "destino_y").
 - Arrastrar con el boton izquierdo: selecciona con un recuadro
   (fw_entity_query_rect, rapido aunque haya miles: grilla espacial).
 - Boton derecho: las seleccionadas van al lugar en formacion y se
   separan entre ellas (fw_entity_query_radius).
 - La logica corre a 30 pasos fijos por segundo (fw_set_fixed_step):
   la partida es la misma en cualquier PC; el dibujo se suaviza con
   fw_entity_render_x/y.
 - Mouse en el borde o flechas: mover la camara. F1: depuracion.
Novedades: fw_entity_*, fw_set_fixed_step, fw_fixed_update, fw_fixed_delta.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

MUNDO_W, MUNDO_H, UNIDADES, LADO = 1600, 1000, 150, 8


def mover_unidad(e, dt):
    x, y = fw_entity_x(e), fw_entity_y(e)
    # ir hacia el destino
    tx, ty = fw_entity_get(e, "destino_x"), fw_entity_get(e, "destino_y")
    d = fw_distance(x, y, tx, ty)
    if d > 1:
        paso = min(70 * dt, d)
        x += (tx - x) / d * paso
        y += (ty - y) / d * paso
    # separarse de las vecinas (sin esto se apilan todas en un punto)
    n = fw_entity_query_radius(x + LADO / 2, y + LADO / 2, LADO + 1, "unidad")
    for i in range(n):
        o = fw_entity_query_result(i)
        if o == e:
            continue
        ox, oy = fw_entity_x(o), fw_entity_y(o)
        dd = fw_distance(x, y, ox, oy)
        if dd < 0.01:
            x += fw_random_float(-1, 1)
            continue
        empuje = (LADO + 1 - dd) * 0.25
        if empuje > 0:
            x += (x - ox) / dd * empuje
            y += (y - oy) / dd * empuje
    fw_entity_set_position(e, fw_clamp(x, 0, MUNDO_W - LADO), fw_clamp(y, 0, MUNDO_H - LADO))


def etiquetadas(tag):
    e = fw_entity_next(0, tag)
    while e:
        siguiente = fw_entity_next(e, tag)
        yield e
        e = siguiente


if not fw_init("19 - Entidades y tiempo fijo", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(34, 52, 36))
fw_set_fixed_step(30)                         # la logica: 30 pasos por segundo
fw_entity_set_cell_size(32)

for _ in range(UNIDADES):
    u = fw_entity_create(fw_random_float(100, 500), fw_random_float(100, 400), LADO, LADO)
    fw_entity_add_tag(u, "unidad")
    fw_entity_set(u, "destino_x", fw_entity_x(u))
    fw_entity_set(u, "destino_y", fw_entity_y(u))

cam_x, cam_y = 300.0, 250.0
fw_camera_set_bounds(0, 0, MUNDO_W, MUNDO_H)
sel_x = sel_y = 0.0
arrastrando = False

while fw_frame():
    # Camara: flechas o mouse en el borde (en tiempo real, no en pasos)
    vel, mx, my = 300 * fw_delta(), fw_mouse_x(), fw_mouse_y()
    if fw_is_key_down(FW_KEY_LEFT) or mx < 6: cam_x -= vel
    if fw_is_key_down(FW_KEY_RIGHT) or mx > 474: cam_x += vel
    if fw_is_key_down(FW_KEY_UP) or my < 6: cam_y -= vel
    if fw_is_key_down(FW_KEY_DOWN) or my > 264: cam_y += vel
    cam_x = fw_clamp(cam_x, 240, MUNDO_W - 240)
    cam_y = fw_clamp(cam_y, 135, MUNDO_H - 135)
    fw_camera_set(cam_x, cam_y, 1, 0)
    wx, wy = fw_screen_to_world_x(mx, my), fw_screen_to_world_y(mx, my)

    # Seleccion con recuadro
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        arrastrando, sel_x, sel_y = True, wx, wy
    if arrastrando and fw_was_mouse_released(FW_MOUSE_LEFT):
        arrastrando = False
        for e in etiquetadas("seleccionada"):
            fw_entity_remove_tag(e, "seleccionada")
        n = fw_entity_query_rect(sel_x, sel_y, wx - sel_x, wy - sel_y, "unidad")
        for i in range(n):
            fw_entity_add_tag(fw_entity_query_result(i), "seleccionada")

    # Orden: ir al lugar, en formacion cuadrada
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT):
        elegidas = list(etiquetadas("seleccionada"))
        lado = math.ceil(math.sqrt(len(elegidas))) if elegidas else 1
        for i, e in enumerate(elegidas):
            fw_entity_set(e, "destino_x", wx + (i % lado - lado // 2) * (LADO + 3))
            fw_entity_set(e, "destino_y", wy + (i // lado - lado // 2) * (LADO + 3))

    # Logica en pasos fijos: 0, 1 o varios por frame
    while fw_fixed_update():
        for e in etiquetadas("unidad"):
            mover_unidad(e, fw_fixed_delta())

    # Dibujo suavizado
    for e in etiquetadas("unidad"):
        x, y = fw_entity_render_x(e), fw_entity_render_y(e)
        fw_fill_rect(x, y, LADO, LADO, fw_rgb(90, 170, 240))
        if fw_entity_has_tag(e, "seleccionada"):
            fw_draw_rect(x - 1, y - 1, LADO + 2, LADO + 2, fw_rgb(120, 255, 120))
    if arrastrando:
        fw_draw_rect(min(sel_x, wx), min(sel_y, wy), abs(wx - sel_x), abs(wy - sel_y), fw_rgb(120, 255, 120))
    fw_draw_rect(0, 0, MUNDO_W, MUNDO_H, fw_rgb(80, 110, 80))

    fw_camera_reset()
    fw_draw_debug_text(f"Seleccionadas {fw_entity_count('seleccionada')}/{fw_entity_count('unidad')}"
                       f"   paso {fw_fixed_tick()}", 4, 4, FW_WHITE)
    fw_draw_debug_text("Izq: seleccionar  Der: mover  Borde: camara  F1", 4, 260, fw_rgb(200, 220, 200))
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
