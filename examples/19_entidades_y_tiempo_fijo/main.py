"""Ejemplo 19 - Entidades, busqueda por zona y tiempo fijo (estilo estrategia)

150 unidades en un campo grande: se eligen con un recuadro y se mandan a
un lugar, donde forman un cuadrado sin pisarse.

  Arrastrar (izq)     elegir unidades con un recuadro
  Click derecho       las elegidas van ahi, en formacion
  Flechas / borde     mover la camara (el mouse en el borde de la pantalla)
  F1                  panel de depuracion

Cada unidad es una ENTIDAD con la etiqueta "unidad" y valores con nombre
("destino_x", "destino_y"). Buscarlas por zona es rapido aunque haya miles
(fw_entity_query_rect / _radius usan una grilla espacial). La logica corre
a 30 pasos fijos por segundo: la partida es la misma en cualquier PC, y el
dibujo se suaviza con fw_entity_render_x/y.

Novedades: fw_entity_*, fw_set_fixed_step, fw_fixed_update, fw_fixed_delta.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_MUNDO = 1600
ALTO_MUNDO = 1000
ANCHO_PANTALLA = 480       # tamano logico
ALTO_PANTALLA = 270
UNIDADES = 150
LADO_UNIDAD = 8            # pixeles
SEPARACION = 3             # pixeles entre unidades en formacion
VELOCIDAD = 70             # pixeles por segundo
VELOCIDAD_CAMARA = 300     # pixeles por segundo
BORDE = 6                  # pixeles: el mouse ahi mueve la camara
PASOS_POR_SEGUNDO = 30     # de la logica

camara_x = 300.0
camara_y = 250.0
arrastrando = False        # se esta dibujando el recuadro
recuadro_x = 0.0           # esquina donde empezo el recuadro
recuadro_y = 0.0


def etiquetadas(etiqueta):
    """Recorre las entidades con esa etiqueta (se puede quitar la etiqueta en el camino)."""
    e = fw_entity_next(0, etiqueta)
    while e:
        siguiente = fw_entity_next(e, etiqueta)
        yield e
        e = siguiente


def crear_unidades():
    for _ in range(UNIDADES):
        x = fw_random_float(100, 500)
        y = fw_random_float(100, 400)
        unidad = fw_entity_create(x, y, LADO_UNIDAD, LADO_UNIDAD)
        fw_entity_add_tag(unidad, "unidad")
        fw_entity_set(unidad, "destino_x", fw_entity_x(unidad))
        fw_entity_set(unidad, "destino_y", fw_entity_y(unidad))


def mover_camara(pantalla_x, pantalla_y):
    """La camara va en tiempo real, no en pasos fijos."""
    global camara_x, camara_y
    en_borde_izquierdo = pantalla_x < BORDE
    en_borde_derecho = pantalla_x > ANCHO_PANTALLA - BORDE
    en_borde_de_arriba = pantalla_y < BORDE
    en_borde_de_abajo = pantalla_y > ALTO_PANTALLA - BORDE

    avance = VELOCIDAD_CAMARA * fw_delta()
    if fw_is_key_down(FW_KEY_LEFT) or en_borde_izquierdo:
        camara_x -= avance
    if fw_is_key_down(FW_KEY_RIGHT) or en_borde_derecho:
        camara_x += avance
    if fw_is_key_down(FW_KEY_UP) or en_borde_de_arriba:
        camara_y -= avance
    if fw_is_key_down(FW_KEY_DOWN) or en_borde_de_abajo:
        camara_y += avance

    # que no se vea afuera del mundo
    camara_x = fw_clamp(camara_x, ANCHO_PANTALLA / 2, ANCHO_MUNDO - ANCHO_PANTALLA / 2)
    camara_y = fw_clamp(camara_y, ALTO_PANTALLA / 2, ALTO_MUNDO - ALTO_PANTALLA / 2)
    fw_camera_set(camara_x, camara_y, 1, 0)


def deseleccionar_todas():
    for e in etiquetadas("seleccionada"):
        fw_entity_remove_tag(e, "seleccionada")


def seleccionar(mouse_x, mouse_y):
    """Al soltar el boton, quedan elegidas las unidades dentro del recuadro."""
    global arrastrando, recuadro_x, recuadro_y
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        arrastrando = True
        recuadro_x = mouse_x
        recuadro_y = mouse_y
    if arrastrando and fw_was_mouse_released(FW_MOUSE_LEFT):
        arrastrando = False
        deseleccionar_todas()
        ancho = mouse_x - recuadro_x
        alto = mouse_y - recuadro_y
        encontradas = fw_entity_query_rect(recuadro_x, recuadro_y, ancho, alto, "unidad")
        for i in range(encontradas):
            fw_entity_add_tag(fw_entity_query_result(i), "seleccionada")


def dar_orden(destino_x, destino_y):
    """Cada elegida recibe un lugar en un cuadrado centrado en el destino."""
    elegidas = list(etiquetadas("seleccionada"))
    por_fila = math.ceil(math.sqrt(len(elegidas))) if elegidas else 1
    for i, e in enumerate(elegidas):
        columna = i % por_fila - por_fila // 2
        fila = i // por_fila - por_fila // 2
        fw_entity_set(e, "destino_x", destino_x + columna * (LADO_UNIDAD + SEPARACION))
        fw_entity_set(e, "destino_y", destino_y + fila * (LADO_UNIDAD + SEPARACION))


def mover_unidad(unidad, dt):
    x = fw_entity_x(unidad)
    y = fw_entity_y(unidad)

    # ir hacia el destino
    destino_x = fw_entity_get(unidad, "destino_x")
    destino_y = fw_entity_get(unidad, "destino_y")
    distancia = fw_distance(x, y, destino_x, destino_y)
    if distancia > 1:
        avance = min(VELOCIDAD * dt, distancia)    # sin pasarse
        x += (destino_x - x) / distancia * avance
        y += (destino_y - y) / distancia * avance

    # separarse de las vecinas (sin esto se apilan todas en un punto)
    centro_x = x + LADO_UNIDAD / 2
    centro_y = y + LADO_UNIDAD / 2
    vecinas = fw_entity_query_radius(centro_x, centro_y, LADO_UNIDAD + 1, "unidad")
    for i in range(vecinas):
        vecina = fw_entity_query_result(i)
        if vecina == unidad:
            continue
        vecina_x = fw_entity_x(vecina)
        vecina_y = fw_entity_y(vecina)
        separacion = fw_distance(x, y, vecina_x, vecina_y)
        if separacion < 0.01:
            # justo encima: no hay hacia donde empujar, se corre al azar
            x += fw_random_float(-1, 1)
            continue
        empuje = (LADO_UNIDAD + 1 - separacion) * 0.25
        if empuje > 0:
            x += (x - vecina_x) / separacion * empuje
            y += (y - vecina_y) / separacion * empuje

    x = fw_clamp(x, 0, ANCHO_MUNDO - LADO_UNIDAD)
    y = fw_clamp(y, 0, ALTO_MUNDO - LADO_UNIDAD)
    fw_entity_set_position(unidad, x, y)


def dibujar_unidades():
    """Se dibuja entre el paso anterior y el actual, para que no salte."""
    for e in etiquetadas("unidad"):
        x = fw_entity_render_x(e)
        y = fw_entity_render_y(e)
        fw_fill_rect(x, y, LADO_UNIDAD, LADO_UNIDAD, fw_rgb(90, 170, 240))
        if fw_entity_has_tag(e, "seleccionada"):
            fw_draw_rect(x - 1, y - 1, LADO_UNIDAD + 2, LADO_UNIDAD + 2, fw_rgb(120, 255, 120))


def dibujar_recuadro(mouse_x, mouse_y):
    x = min(recuadro_x, mouse_x)
    y = min(recuadro_y, mouse_y)
    ancho = abs(mouse_x - recuadro_x)
    alto = abs(mouse_y - recuadro_y)
    fw_draw_rect(x, y, ancho, alto, fw_rgb(120, 255, 120))


def dibujar_interfaz():
    seleccionadas = fw_entity_count("seleccionada")
    unidades = fw_entity_count("unidad")
    fw_draw_debug_text(f"Seleccionadas {seleccionadas}/{unidades}   paso {fw_fixed_tick()}",
                       4, 4, FW_WHITE)
    fw_draw_debug_text("Izq: seleccionar  Der: mover  Borde: camara  F1", 4, 260,
                       fw_rgb(200, 220, 200))


if not fw_init("19 - Entidades y tiempo fijo", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(34, 52, 36))
fw_set_fixed_step(PASOS_POR_SEGUNDO)
fw_entity_set_cell_size(32)                # la grilla que acelera las busquedas

crear_unidades()
fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO)

while fw_frame():
    # entrada
    pantalla_x = fw_mouse_x()
    pantalla_y = fw_mouse_y()
    mover_camara(pantalla_x, pantalla_y)
    mouse_x = fw_screen_to_world_x(pantalla_x, pantalla_y)
    mouse_y = fw_screen_to_world_y(pantalla_x, pantalla_y)
    seleccionar(mouse_x, mouse_y)
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT):
        dar_orden(mouse_x, mouse_y)

    # logica: en pasos fijos, 0, 1 o varios por frame
    while fw_fixed_update():
        for e in etiquetadas("unidad"):
            mover_unidad(e, fw_fixed_delta())

    # dibujo
    dibujar_unidades()
    if arrastrando:
        dibujar_recuadro(mouse_x, mouse_y)
    fw_draw_rect(0, 0, ANCHO_MUNDO, ALTO_MUNDO, fw_rgb(80, 110, 80))

    # interfaz, en coordenadas de pantalla
    fw_camera_reset()
    dibujar_interfaz()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
