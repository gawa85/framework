"""Ejemplo 40 - Unidades que se esquivan

Un campo con un rio y dos puentes. Tus tropas (azules) van a donde les
digas; una caravana (amarilla) va y viene entre los puentes. Se cruzan,
se esquivan y pasan por los puentes sin encimarse.

  Click / recuadro   elegir tropas
  Click derecho      mandarlas ahi
  G                  las elegidas se plantan (nadie las empuja)
  D                  ver radios y rumbos
  Esc                salir

Cada unidad es un agente de una multitud (fw_crowd): el motor busca el
camino, mira hacia adelante para correrse antes de chocar, se desliza
por la orilla y, cuando llegan muchas al mismo lugar, se juntan
alrededor en vez de empujarse para siempre. El juego solo dice a donde
ir; la entidad de cada unidad (para elegirla con el mouse) sigue al
agente sola.

Novedades: fw_crowd_create, fw_crowd_update, fw_crowd_draw_debug,
fw_agent_create, fw_agent_set_entity, fw_agent_move_to, fw_agent_arrived,
fw_agent_set_anchored, fw_agent_x, fw_agent_y, fw_agent_vel_x,
fw_agent_vel_y.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

CASILLA = 16          # pixeles por casilla
NUM_SOLDADOS = 30
NUM_TANQUES = 6
NUM_CARAVANA = 12
RADIO_SOLDADO = 5     # pixeles
RADIO_TANQUE = 9
VEL_SOLDADO = 70      # pixeles por segundo
VEL_TANQUE = 45
VEL_CARAVANA = 50
PISABLE = ".="        # pasto y puentes

# Los extremos del viaje de la caravana: de un puente al otro
CARAVANA_X = [30 * CASILLA, 30 * CASILLA]
CARAVANA_Y = [8 * CASILLA + 8, 24 * CASILLA + 8]


class Unidad:
    def __init__(self, x, y, radio, velocidad, es_caravana):
        self.agente = fw_agent_create(multitud, x, y, radio, velocidad)
        self.radio = radio
        self.es_caravana = es_caravana
        self.plantada = False
        self.entidad = fw_entity_create(0, 0, radio * 2, radio * 2)   # para elegirla con el mouse
        if not es_caravana:
            fw_entity_add_tag(self.entidad, "unidad")   # solo las propias se eligen
        fw_agent_set_entity(self.agente, self.entidad)


campo = 0
multitud = 0
unidades = []
ver_radios = False
destino_caravana = 0    # 0: puente de arriba, 1: de abajo


def crear_unidades():
    """Tropas a la izquierda del rio, caravana en fila sobre la orilla derecha."""
    for i in range(NUM_SOLDADOS):
        x = 80 + (i % 6) * 16
        y = 200 + (i // 6) * 16
        unidades.append(Unidad(x, y, RADIO_SOLDADO, VEL_SOLDADO, False))
    for i in range(NUM_TANQUES):
        x = 220 + (i % 2) * 24
        y = 220 + (i // 2) * 24
        unidades.append(Unidad(x, y, RADIO_TANQUE, VEL_TANQUE, False))
    for i in range(NUM_CARAVANA):
        x = 560
        y = 160 + i * 18
        unidades.append(Unidad(x, y, RADIO_SOLDADO + 1, VEL_CARAVANA, True))


def mandar_elegidas(x, y):
    """Todas las elegidas al mismo punto: el motor las acomoda alrededor."""
    for unidad in unidades:
        if fw_entity_has_tag(unidad.entidad, "seleccionada") and not unidad.plantada:
            fw_agent_move_to(unidad.agente, x, y)


def plantar_elegidas():
    for unidad in unidades:
        if not fw_entity_has_tag(unidad.entidad, "seleccionada"):
            continue
        unidad.plantada = not unidad.plantada
        fw_agent_set_anchored(unidad.agente, unidad.plantada)


def mover_caravana():
    """Cuando llegaron todas, la caravana sale para el otro puente."""
    global destino_caravana
    llegaron = True
    for unidad in unidades:
        if unidad.es_caravana and not fw_agent_arrived(unidad.agente):
            llegaron = False
    if not llegaron:
        return
    destino_caravana = 1 - destino_caravana
    for unidad in unidades:
        if unidad.es_caravana:
            fw_agent_move_to(unidad.agente, CARAVANA_X[destino_caravana],
                             CARAVANA_Y[destino_caravana])


def preparar_campo():
    fw_grid_set_cell_size(campo, CASILLA, CASILLA)
    fw_grid_set_color(campo, ".", fw_rgb(78, 112, 64))
    fw_grid_set_color(campo, "~", fw_rgb(50, 92, 160))
    fw_grid_set_color(campo, "=", fw_rgb(130, 100, 70))
    fw_grid_set_color(campo, "#", fw_rgb(110, 108, 104))


def dibujar_unidades():
    """Un circulo por unidad con una raya hacia donde camina."""
    for unidad in unidades:
        x = fw_agent_x(unidad.agente)
        y = fw_agent_y(unidad.agente)
        color = fw_rgb(90, 140, 230)
        if unidad.es_caravana:
            color = fw_rgb(230, 200, 80)
        if unidad.plantada:
            color = fw_rgb(160, 110, 230)
        fw_fill_circle(x, y, unidad.radio, color)
        rumbo_x = fw_agent_vel_x(unidad.agente) * 0.15
        rumbo_y = fw_agent_vel_y(unidad.agente) * 0.15
        fw_draw_line(x, y, x + rumbo_x, y + rumbo_y, fw_rgb(20, 20, 30))
        if fw_entity_has_tag(unidad.entidad, "seleccionada"):
            fw_draw_circle(x, y, unidad.radio + 2, fw_rgb(140, 255, 140))


def dibujar_interfaz():
    fw_draw_debug_text(f"Elegidas: {fw_select_count()}", 6, 6, FW_WHITE)
    fw_draw_debug_text("Click: elegir  Der: mandar  G: plantar  D: radios", 6, 528,
                       fw_rgb(230, 230, 230))


if not fw_init("40 - Unidades que se esquivan", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(960, 540, FW_SCALE_LETTERBOX)

campo = fw_grid_load("assets/campo.txt")
if not campo:
    print("Falta el mapa:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
preparar_campo()
multitud = fw_crowd_create(campo, PISABLE)
crear_unidades()

while fw_frame():
    dt = fw_delta()

    # entrada
    fw_select_update("unidad")
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT):
        mandar_elegidas(fw_mouse_x(), fw_mouse_y())
    if fw_was_key_pressed(FW_KEY_G):
        plantar_elegidas()
    if fw_was_key_pressed(FW_KEY_D):
        ver_radios = not ver_radios
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # logica
    mover_caravana()
    fw_crowd_update(multitud, dt)

    # dibujo
    fw_grid_draw(campo)
    dibujar_unidades()
    if ver_radios:
        fw_crowd_draw_debug(multitud, fw_rgba(255, 255, 255, 160))
    fw_select_draw(fw_rgb(140, 255, 140))

    # interfaz
    dibujar_interfaz()

fw_shutdown()
