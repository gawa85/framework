"""Ejemplo 23 - Estrategia en tiempo real: seleccion, ordenes, flujo y edificios

40 unidades en un mapa generado. Se eligen, se les da una orden y van todas
juntas rodeando el agua y las montanas; el bosque las frena.

  Click o recuadro   elegir unidades (fw_select_update)
  Shift              sumar a las elegidas
  Ctrl+1..9          guardar el grupo elegido
  1..9               volver a elegir ese grupo
  Click derecho      ir ahi
  B                  modo construccion (click: poner un cuartel)
  V                  ver las flechas del flujo
  Flechas            mover la camara (tambien: mouse en el borde, arrastrar
                     con la rueda apretada o click en el minimapa)
  F1                 depuracion

Cada orden es UN campo de flujo (fw_flow) para todo el grupo, no un camino
por unidad. El cuartel de 3x3 se puede poner (verde) si todo es pradera y
no hay unidades; al ponerlo, las ordenes se recalculan.

Novedades: fw_select_*, fw_formation_x/y, fw_flow_*, fw_camera_edge_scroll,
fw_camera_drag, fw_grid_area_is, fw_grid_fill_area.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

CASILLA = 16          # pixeles
PISABLE = ".T"        # pradera y bosque
UNIDADES = 40
ORDENES = 8           # ordenes distintas en marcha a la vez
LADO = 7              # de una unidad, en pixeles
VEL_UNIDAD = 55       # de una unidad en pradera, pixeles por segundo
CUARTEL = 3           # lado del cuartel, en casillas
VEL_CAMARA = 300      # pixeles por segundo
INICIO_X = 560        # centro de la formacion inicial, en pixeles
INICIO_Y = 440
SEPARACION = 11       # entre unidades de la formacion, en pixeles

mapa = 0
orden = []                    # un FwFlow por orden
en_orden = [0] * ORDENES      # cuantas unidades siguen cada orden
construir = False             # modo construccion
ver_flechas = False           # dibujar el flujo


def es_pisable(x, y):
    return fw_grid_is(mapa, math.floor(x / CASILLA), math.floor(y / CASILLA), PISABLE)


def etiquetadas(etiqueta):
    """Las entidades con esa etiqueta (pide la siguiente antes de entregar cada una)."""
    entidad = fw_entity_next(0, etiqueta)
    while entidad:
        siguiente = fw_entity_next(entidad, etiqueta)
        yield entidad
        entidad = siguiente


def crear_mapa():
    global mapa, orden
    mapa = fw_grid_create(80, 50, ord("."))
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA)
    fw_grid_generate(mapa, 3, 0.08, "~~...........TTT^")
    fw_grid_set_cost(mapa, "T", 2)                 # en el bosque van a mitad de velocidad
    fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 170))
    fw_grid_set_color(mapa, ".", fw_rgb(100, 150, 75))
    fw_grid_set_color(mapa, "T", fw_rgb(55, 110, 55))
    fw_grid_set_color(mapa, "^", fw_rgb(120, 110, 100))
    fw_grid_set_color(mapa, "H", fw_rgb(150, 90, 60))   # cuartel
    orden = [fw_flow_create(mapa) for _ in range(ORDENES)]


def crear_unidades():
    """Las unidades arrancan en formacion, en una pradera cerca del centro del
    mapa: fw_formation_x/y dan el centro del lugar numero i de un cuadrado."""
    for i in range(UNIDADES):
        centro_x = fw_formation_x(i, UNIDADES, INICIO_X, SEPARACION)
        centro_y = fw_formation_y(i, UNIDADES, INICIO_Y, SEPARACION)
        unidad = fw_entity_create(centro_x - LADO / 2, centro_y - LADO / 2, LADO, LADO)
        fw_entity_add_tag(unidad, "unidad")


def orden_libre():
    """La primera orden que no sigue nadie, o -1 si estan todas en uso."""
    for i in range(ORDENES):
        if en_orden[i] == 0:
            return i
    return -1


def dar_orden(col, fila):
    """Cada unidad guarda en "orden" cual sigue: 0 = ninguna, n = orden[n - 1]."""
    libre = orden_libre()
    if libre < 0:
        return
    if not fw_flow_build(orden[libre], col, fila, PISABLE, True):
        return
    for unidad in etiquetadas("seleccionada"):
        vieja = int(fw_entity_get(unidad, "orden"))
        if vieja > 0:
            en_orden[vieja - 1] -= 1
        fw_entity_set(unidad, "orden", libre + 1)
        en_orden[libre] += 1


def llego(o, x, y):
    """Llego si esta cerca del destino; mas lejos cuanto mas grande es el grupo,
    porque no entran todas en la misma casilla."""
    distancia = fw_flow_distance(orden[o], x, y)
    radio = 0.5 + math.sqrt(en_orden[o]) * 0.45
    return 0 <= distancia <= radio


def separar_de_vecinas(unidad, centro_x, centro_y, x, y):
    """Empuja (x, y) lejos de las otras unidades que tiene encima."""
    vecinas = fw_entity_query_radius(centro_x, centro_y, LADO + 1, "unidad")
    for i in range(vecinas):
        vecina = fw_entity_query_result(i)
        if vecina == unidad:
            continue
        dx = x - fw_entity_x(vecina)
        dy = y - fw_entity_y(vecina)
        distancia = math.hypot(dx, dy)
        if distancia < 0.01:
            x += fw_random_float(-0.5, 0.5)    # justo encima: para cualquier lado
            continue
        empuje = min((LADO + 1 - distancia) * 0.3, 1.5)
        if empuje > 0:
            x += dx / distancia * empuje
            y += dy / distancia * empuje
    return x, y


def mover(unidad, dt):
    o = int(fw_entity_get(unidad, "orden")) - 1
    x = fw_entity_x(unidad)
    y = fw_entity_y(unidad)
    centro_x = x + LADO / 2
    centro_y = y + LADO / 2
    if o >= 0 and llego(o, centro_x, centro_y):
        fw_entity_set(unidad, "orden", 0)
        en_orden[o] -= 1
        o = -1

    nueva_x = x
    nueva_y = y
    if o >= 0:
        costo = fw_grid_cost(mapa, int(centro_x / CASILLA), int(centro_y / CASILLA))
        velocidad = VEL_UNIDAD / costo
        nueva_x += fw_flow_dir_x(orden[o], centro_x, centro_y) * velocidad * dt
        nueva_y += fw_flow_dir_y(orden[o], centro_x, centro_y) * velocidad * dt
    nueva_x, nueva_y = separar_de_vecinas(unidad, centro_x, centro_y, nueva_x, nueva_y)

    # sin meterse en el agua ni en las montanas: cada eje por separado,
    # asi se desliza por la orilla en vez de frenarse
    if not es_pisable(nueva_x + LADO / 2, y + LADO / 2):
        nueva_x = x
    if not es_pisable(nueva_x + LADO / 2, nueva_y + LADO / 2):
        nueva_y = y
    fw_entity_set_position(unidad, nueva_x, nueva_y)


def mover_unidades(dt):
    for unidad in etiquetadas("unidad"):
        mover(unidad, dt)


def mover_camara(dt):
    """Camara: mouse en el borde, rueda apretada, flechas o minimapa."""
    fw_camera_edge_scroll(350, 6)
    fw_camera_drag(FW_MOUSE_MIDDLE)
    cam_x = fw_camera_x()
    cam_y = fw_camera_y()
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
    fw_camera_set(cam_x, cam_y, 1, 0)


def se_puede_construir(col, fila):
    """Todo pradera y sin unidades encima."""
    x = col * CASILLA
    y = fila * CASILLA
    if not fw_grid_area_is(mapa, col, fila, CUARTEL, CUARTEL, "."):
        return False
    return fw_entity_query_rect(x, y, CUARTEL * CASILLA, CUARTEL * CASILLA, "unidad") == 0


def poner_cuartel(col, fila):
    """El cuartel tapa el paso: las ordenes en marcha buscan otra vuelta."""
    fw_grid_fill_area(mapa, col, fila, CUARTEL, CUARTEL, ord("H"))
    for i in range(ORDENES):
        if en_orden[i] > 0:
            fw_flow_rebuild(orden[i])


def dibujar_flujo():
    """Las flechas del flujo que sigue la primera elegida."""
    primera = fw_entity_next(0, "seleccionada")
    if not primera:
        return
    o = int(fw_entity_get(primera, "orden")) - 1
    if o >= 0:
        fw_flow_draw(orden[o], fw_rgba(255, 255, 255, 120))


def dibujar_destinos():
    """Un circulo que late en el destino de cada orden en marcha."""
    for i in range(ORDENES):
        if en_orden[i] == 0:
            continue
        col = fw_flow_target_col(orden[i])
        fila = fw_flow_target_row(orden[i])
        x = fw_grid_cell_x(mapa, col, fila)
        y = fw_grid_cell_y(mapa, col, fila)
        radio = 5 + 2 * math.sin(fw_time() * 6)
        fw_draw_circle(x, y, radio, fw_rgb(255, 230, 120))


def dibujar_unidades():
    for unidad in etiquetadas("unidad"):
        x = fw_entity_x(unidad)
        y = fw_entity_y(unidad)
        fw_fill_rect(x, y, LADO, LADO, fw_rgb(70, 140, 230))
        if fw_entity_has_tag(unidad, "seleccionada"):
            fw_draw_rect(x - 1, y - 1, LADO + 2, LADO + 2, fw_rgb(140, 255, 140))


def dibujar_cuartel(col, fila, se_puede):
    """Donde quedaria el cuartel: verde si se puede, rojo si no."""
    color = fw_rgba(255, 60, 60, 110)
    if se_puede:
        color = fw_rgba(80, 255, 80, 110)
    x = col * CASILLA
    y = fila * CASILLA
    fw_fill_rect(x, y, CUARTEL * CASILLA, CUARTEL * CASILLA, color)


def dibujar_interfaz():
    fw_camera_reset()
    fw_minimap_draw(mapa, FW_NONE, 374, 194, 100, 62)

    activas = 0
    for i in range(ORDENES):
        if en_orden[i] > 0:
            activas += 1
    modo = ""
    if construir:
        modo = "   CONSTRUYENDO"
    fw_draw_debug_text(f"Elegidas {fw_select_count()}/{UNIDADES}   Ordenes {activas}{modo}",
                       4, 4, FW_WHITE)
    fw_draw_debug_text("Izq: elegir  Der: ir  B: construir  V: flujo", 4, 260,
                       fw_rgb(230, 230, 230))


if not fw_init("23 - Estrategia en tiempo real", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
crear_mapa()
crear_unidades()
fw_entity_set_cell_size(32)
fw_camera_set_bounds(0, 0, fw_grid_world_width(mapa), fw_grid_world_height(mapa))
fw_camera_set(640, 400, 1, 0)

while fw_frame():
    dt = fw_delta()

    # entrada
    if fw_was_key_pressed(FW_KEY_B):
        construir = not construir
    if fw_was_key_pressed(FW_KEY_V):
        ver_flechas = not ver_flechas
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    mover_camara(dt)

    # logica
    col_mouse = fw_grid_mouse_col(mapa)
    fila_mouse = fw_grid_mouse_row(mapa)
    col_cuartel = col_mouse - 1            # el cuartel, centrado en el mouse
    fila_cuartel = fila_mouse - 1
    se_puede = se_puede_construir(col_cuartel, fila_cuartel)
    if construir:
        click = fw_was_mouse_pressed(FW_MOUSE_LEFT) and not fw_minimap_is_hovered()
        if se_puede and click:
            poner_cuartel(col_cuartel, fila_cuartel)
    else:
        fw_select_update("unidad")
        hay_elegidas = fw_select_count() > 0
        destino_pisable = fw_grid_is(mapa, col_mouse, fila_mouse, PISABLE)
        if fw_was_mouse_pressed(FW_MOUSE_RIGHT) and hay_elegidas and destino_pisable:
            dar_orden(col_mouse, fila_mouse)
    mover_unidades(dt)

    # dibujo
    fw_grid_draw(mapa)
    if ver_flechas:
        dibujar_flujo()
    dibujar_destinos()
    dibujar_unidades()
    if construir and fw_grid_inside(mapa, col_mouse, fila_mouse):
        dibujar_cuartel(col_cuartel, fila_cuartel, se_puede)
    fw_select_draw(fw_rgb(140, 255, 140))

    # interfaz
    dibujar_interfaz()

fw_shutdown()
