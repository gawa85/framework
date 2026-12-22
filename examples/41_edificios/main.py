"""Ejemplo 41 - Edificios y produccion

Una base: se colocan edificios en el campo y cada uno hace lo suyo. Las
minas dan oro, el cuartel entrena soldados y la fabrica arma tanques.
Las unidades salen por la puerta y se acomodan solas.

  1 / 2 / 3       colocar cuartel / mina / fabrica
  Click           colocar (o elegir un edificio)
  Click derecho   dejar de colocar
  E               entrenar (en el edificio elegido)
  X               cancelar el ultimo de la cola (devuelve el oro)
  Esc             salir

El motor lleva el oro, que se puede hacer y por que no, y las colas
(fw_production); la vista previa en verde o rojo (fw_grid_draw_footprint);
y que las unidades que quedan debajo de un edificio nuevo salgan y las
que caminaban lo rodeen (fw_crowd se entera solo de que el mapa cambio).

Novedades: fw_production_create, fw_production_set_resource,
fw_production_resource, fw_production_add_resource, fw_production_define,
fw_production_require, fw_production_unlock, fw_production_unlocked,
fw_production_can_build, fw_production_missing, fw_production_cost,
fw_production_pay, fw_production_enqueue, fw_production_cancel,
fw_production_update, fw_production_poll, fw_production_poll_queue,
fw_production_progress, fw_production_queue_count, fw_grid_draw_footprint,
fw_crowd_find_spot, fw_crowd_spot_x, fw_crowd_spot_y.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

CASILLA = 16          # pixeles
COLUMNAS = 60
FILAS = 30
MAX_EDIFICIOS = 40
MAX_UNIDADES = 200
ORO_POR_MINA = 4      # por segundo
RADIO_UNIDAD = 5


class TipoEdificio:
    def __init__(self, nombre, letra, ancho, alto, costo, produce):
        self.nombre = nombre
        self.letra = letra        # como queda en el mapa
        self.ancho = ancho        # en casillas
        self.alto = alto
        self.costo = costo
        self.produce = produce    # "" si no entrena nada


TIPOS = [
    TipoEdificio("cuartel", "C", 3, 3, "oro:150", "soldado"),
    TipoEdificio("mina", "M", 2, 2, "oro:100", ""),
    TipoEdificio("fabrica", "F", 4, 3, "oro:300", "tanque"),
]


class Edificio:
    def __init__(self, col, fila, tipo):
        self.col = col
        self.fila = fila
        self.tipo = tipo          # indice en TIPOS


campo = 0
multitud = 0
produccion = 0
edificios = []
unidades = []                 # (agente, radio)
colocando = -1                # tipo que se esta colocando, -1 = ninguno
elegido = -1                  # edificio elegido, -1 = ninguno
aviso = ""                    # por que no se pudo


def preparar_produccion():
    global produccion
    produccion = fw_production_create(0)
    fw_production_set_resource(produccion, "oro", 600)
    for tipo in TIPOS:
        fw_production_define(produccion, tipo.nombre, 0, tipo.costo)
    fw_production_require(produccion, "fabrica", "cuartel,mina")
    fw_production_define(produccion, "soldado", 3, "oro:50")
    fw_production_define(produccion, "tanque", 6, "oro:150")


def preparar_campo():
    global campo, multitud
    campo = fw_grid_create(COLUMNAS, FILAS, ord("."))
    fw_grid_set_cell_size(campo, CASILLA, CASILLA)
    fw_grid_set_color(campo, ".", fw_rgb(84, 116, 66))
    fw_grid_set_color(campo, "C", fw_rgb(150, 90, 70))
    fw_grid_set_color(campo, "M", fw_rgb(200, 170, 60))
    fw_grid_set_color(campo, "F", fw_rgb(110, 110, 130))
    multitud = fw_crowd_create(campo, ".")


def col_colocar():
    """La esquina del edificio queda centrada en el mouse."""
    return fw_grid_mouse_col(campo) - TIPOS[colocando].ancho // 2


def fila_colocar():
    return fw_grid_mouse_row(campo) - TIPOS[colocando].alto // 2


def construir(numero_tipo, col, fila):
    global aviso
    tipo = TIPOS[numero_tipo]
    if len(edificios) == MAX_EDIFICIOS:
        return
    if not fw_grid_area_is(campo, col, fila, tipo.ancho, tipo.alto, "."):
        return
    if not fw_production_can_build(produccion, tipo.nombre):
        aviso = f"{tipo.nombre}: {fw_production_missing(produccion, tipo.nombre)}"
        return
    fw_production_pay(produccion, fw_production_cost(produccion, tipo.nombre))
    fw_grid_fill_area(campo, col, fila, tipo.ancho, tipo.alto, ord(tipo.letra))
    fw_production_unlock(produccion, tipo.nombre)   # habilita lo que lo requiere
    edificios.append(Edificio(col, fila, numero_tipo))
    aviso = ""


def edificio_bajo_el_mouse():
    col = fw_grid_mouse_col(campo)
    fila = fw_grid_mouse_row(campo)
    for i, edificio in enumerate(edificios):
        tipo = TIPOS[edificio.tipo]
        dentro_col = edificio.col <= col < edificio.col + tipo.ancho
        dentro_fila = edificio.fila <= fila < edificio.fila + tipo.alto
        if dentro_col and dentro_fila:
            return i
    return -1


def entrenar():
    """La cola de cada edificio es su numero."""
    global aviso
    if elegido < 0:
        return
    unidad = TIPOS[edificios[elegido].tipo].produce
    if not unidad:
        return
    if not fw_production_enqueue(produccion, elegido, unidad):
        aviso = f"{unidad}: {fw_production_missing(produccion, unidad)}"


def cancelar():
    if elegido < 0:
        return
    cuantos = fw_production_queue_count(produccion, elegido)
    if cuantos > 0:
        fw_production_cancel(produccion, elegido, cuantos - 1)


def sacar_unidad(numero_edificio, nombre):
    """Sale por la puerta (abajo al medio) al lugar libre mas cercano y camina
    un poco para no tapar la salida."""
    if len(unidades) == MAX_UNIDADES:
        return
    edificio = edificios[numero_edificio]
    tipo = TIPOS[edificio.tipo]
    puerta_x = edificio.col * CASILLA + tipo.ancho * CASILLA / 2
    puerta_y = (edificio.fila + tipo.alto) * CASILLA + RADIO_UNIDAD + 1
    radio = RADIO_UNIDAD
    velocidad = 60
    if nombre[0] == "t":
        radio = 8
        velocidad = 40
    if not fw_crowd_find_spot(multitud, puerta_x, puerta_y, radio):
        return
    salida_x = fw_crowd_spot_x()
    salida_y = fw_crowd_spot_y()
    unidad = fw_agent_create(multitud, salida_x, salida_y, radio, velocidad)
    fw_agent_move_to(unidad, puerta_x, puerta_y + 3 * CASILLA)
    unidades.append((unidad, radio))


def producir(dt):
    minas = fw_production_unlocked(produccion, "mina")
    fw_production_add_resource(produccion, "oro", minas * ORO_POR_MINA * dt)
    fw_production_update(produccion, dt)
    hecho = fw_production_poll(produccion)
    while hecho:
        sacar_unidad(fw_production_poll_queue(produccion), hecho)
        hecho = fw_production_poll(produccion)


def dibujar_edificios():
    for i, edificio in enumerate(edificios):
        tipo = TIPOS[edificio.tipo]
        x = edificio.col * CASILLA
        y = edificio.fila * CASILLA
        ancho = tipo.ancho * CASILLA
        alto = tipo.alto * CASILLA
        borde = fw_rgb(30, 30, 30)
        if i == elegido:
            borde = fw_rgb(140, 255, 140)
        fw_draw_rect(x, y, ancho, alto, borde)
        fw_draw_debug_text(tipo.nombre, x + 3, y + 3, FW_WHITE)
        if fw_production_queue_count(produccion, i) > 0:   # barra de progreso
            progreso = fw_production_progress(produccion, i)
            fw_fill_rect(x + 2, y + alto - 6, (ancho - 4) * progreso, 4, fw_rgb(120, 230, 120))
            cola = str(fw_production_queue_count(produccion, i))
            fw_draw_debug_text(cola, x + ancho - 10, y + 3, fw_rgb(255, 230, 120))


def dibujar_unidades():
    for unidad, radio in unidades:
        fw_fill_circle(fw_agent_x(unidad), fw_agent_y(unidad), radio, fw_rgb(90, 140, 230))


def dibujar_interfaz():
    fw_fill_rect(0, 480, 960, 60, fw_rgb(30, 30, 36))
    oro = int(fw_production_resource(produccion, "oro"))
    minas = fw_production_unlocked(produccion, "mina")
    texto = f"Oro: {oro}   Minas: {minas}   Unidades: {len(unidades)}"
    fw_draw_debug_text(texto, 8, 488, fw_rgb(255, 230, 120))
    fw_draw_debug_text("1 cuartel 150  2 mina 100  3 fabrica 300  E entrenar  X cancelar",
                       8, 504, FW_WHITE)
    fw_draw_debug_text(aviso, 8, 520, fw_rgb(255, 140, 120))


if not fw_init("41 - Edificios y produccion", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(960, 540, FW_SCALE_LETTERBOX)
preparar_produccion()
preparar_campo()
construir(0, 10, 8)                   # un cuartel y una mina para empezar
construir(1, 20, 8)

while fw_frame():
    dt = fw_delta()

    # entrada
    for i in range(3):
        if fw_was_key_pressed(FW_KEY_1 + i):
            colocando = i
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT):
        colocando = -1
    if fw_was_key_pressed(FW_KEY_E):
        entrenar()
    if fw_was_key_pressed(FW_KEY_X):
        cancelar()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        if colocando >= 0:
            construir(colocando, col_colocar(), fila_colocar())
        else:
            elegido = edificio_bajo_el_mouse()

    # logica
    producir(dt)
    fw_crowd_update(multitud, dt)

    # dibujo
    fw_grid_draw(campo)
    dibujar_edificios()
    dibujar_unidades()
    if colocando >= 0:
        tipo = TIPOS[colocando]
        fw_grid_draw_footprint(campo, col_colocar(), fila_colocar(), tipo.ancho, tipo.alto,
                               ".", fw_rgba(80, 255, 80, 110), fw_rgba(255, 60, 60, 130))

    # interfaz
    dibujar_interfaz()

fw_shutdown()
