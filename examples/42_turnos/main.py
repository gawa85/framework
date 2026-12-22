"""Ejemplo 42 - Turnos y puntos de movimiento

Dos jugadores en la misma computadora se turnan sobre un mapa de
hexagonos. Cada pieza tiene puntos por turno: la pradera cuesta 1, el
bosque 2 y la montana 3; el agua no se cruza. Se ve hasta donde llega
la pieza elegida y el camino hasta el mouse (en gris lo que queda para
el turno siguiente).

  Click           mover la pieza elegida (o elegir otra propia)
  Espacio         esperar (pasa a la siguiente pieza)
  F               fortificar / despertar (no pide ordenes)
  Enter           terminar el turno
  Esc             salir

El motor lleva de quien es el turno, la ronda, los puntos de cada pieza
y cual espera ordenes (fw_turns); fw_path_steps_within dice hasta que
paso del camino alcanzan los puntos.

Novedades: fw_turns_create, fw_turns_add_player, fw_turns_player_name,
fw_turns_current, fw_turns_round, fw_turns_end_turn, fw_turns_started,
fw_turns_add_unit, fw_turns_unit_owner, fw_turns_moves, fw_turns_spend,
fw_turns_next_unit, fw_turns_ready_count, fw_turns_wait,
fw_turns_set_sleeping, fw_turns_sleeping, fw_path_step_cost,
fw_path_steps_within.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

COLUMNAS = 25
FILAS = 13
SEMILLA = 7
ESCALA_TERRENO = 0.18
TERRENO = "~~....bb^"        # agua, pradera, bosque, montana
PISABLE = ".b^"
SEGUNDOS_PASO = 0.15         # lo que tarda en cruzar una casilla
SEGUNDOS_CARTEL = 1.5

COLOR_JUGADOR = [0xD04A3CFF, 0x3C78D0FF]


class Pieza:
    def __init__(self, numero, nombre, col, fila):
        self.numero = numero  # el de fw_turns
        self.nombre = nombre
        self.col = col
        self.fila = fila


mapa = 0
turnos = 0
piezas = []
elegida = 0                  # numero de la pieza elegida, 0 = ninguna
camino = []                  # el que esta recorriendo: (col, fila, costo)
camino_paso = 0
reloj_paso = 0.0
reloj_cartel = 0.0


def preparar_mapa():
    global mapa
    mapa = fw_grid_create(COLUMNAS, FILAS, ord("."))
    fw_grid_set_shape(mapa, FW_GRID_HEX)
    fw_grid_set_cell_size(mapa, 36, 42)
    fw_grid_set_origin(mapa, 20, 20)
    fw_grid_generate(mapa, SEMILLA, ESCALA_TERRENO, TERRENO)
    fw_grid_fill_area(mapa, 1, 4, 3, 5, ord("."))           # las bases, en pradera
    fw_grid_fill_area(mapa, COLUMNAS - 4, 4, 3, 5, ord("."))
    fw_grid_set_cost(mapa, "b", 2)
    fw_grid_set_cost(mapa, "^", 3)
    fw_grid_set_color(mapa, "~", fw_rgb(40, 80, 150))
    fw_grid_set_color(mapa, ".", fw_rgb(110, 160, 80))
    fw_grid_set_color(mapa, "b", fw_rgb(50, 110, 60))
    fw_grid_set_color(mapa, "^", fw_rgb(130, 120, 110))


def agregar_pieza(jugador, nombre, puntos, col, fila):
    numero = fw_turns_add_unit(turnos, jugador, puntos)
    piezas.append(Pieza(numero, nombre, col, fila))


def preparar_turnos():
    global turnos
    turnos = fw_turns_create()
    rojo = fw_turns_add_player(turnos, "Rojo")
    azul = fw_turns_add_player(turnos, "Azul")
    for i in range(3):
        agregar_pieza(rojo, "guerrero", 2, 2, 4 + i * 2)
        agregar_pieza(azul, "guerrero", 2, COLUMNAS - 3, 4 + i * 2)
    agregar_pieza(rojo, "jinete", 4, 1, 6)
    agregar_pieza(azul, "jinete", 4, COLUMNAS - 2, 6)


def buscar_pieza(numero):
    for pieza in piezas:
        if pieza.numero == numero:
            return pieza
    return None


def pieza_en(col, fila):
    for pieza in piezas:
        if pieza.col == col and pieza.fila == fila:
            return pieza
    return None


def moviendo():
    return camino_paso < len(camino)


def ordenar_mover(col, fila):
    """Copia el camino hasta donde alcanzan los puntos de la pieza."""
    global camino, camino_paso, reloj_paso
    pieza = buscar_pieza(elegida)
    pasos = fw_grid_find_path(mapa, pieza.col, pieza.fila, col, fila, PISABLE, False)
    alcanza = fw_path_steps_within(fw_turns_moves(turnos, elegida))
    if pasos == 0 or alcanza == 0:
        return
    camino = []
    camino_paso = 0
    gastado = 0
    for i in range(alcanza):
        camino.append((fw_path_col(i), fw_path_row(i), fw_path_step_cost(i) - gastado))
        gastado = fw_path_step_cost(i)
    reloj_paso = 0


def avanzar(dt):
    """Un paso por vez; se frena si la casilla siguiente esta ocupada."""
    global camino, camino_paso, reloj_paso
    reloj_paso += dt
    if reloj_paso < SEGUNDOS_PASO:
        return
    reloj_paso = 0
    pieza = buscar_pieza(elegida)
    col, fila, costo = camino[camino_paso]
    if pieza_en(col, fila) or not fw_turns_spend(turnos, elegida, costo):
        camino = []
        camino_paso = 0
        return
    pieza.col = col
    pieza.fila = fila
    camino_paso += 1


def click():
    global elegida
    col = fw_grid_mouse_col(mapa)
    fila = fw_grid_mouse_row(mapa)
    otra = pieza_en(col, fila)
    if otra and fw_turns_unit_owner(turnos, otra.numero) == fw_turns_current(turnos):
        elegida = otra.numero
        fw_turns_set_sleeping(turnos, elegida, False)
        return
    if elegida and not otra:
        ordenar_mover(col, fila)


def esperar():
    global elegida
    if elegida == 0:
        return
    fw_turns_wait(turnos, elegida)
    elegida = fw_turns_next_unit(turnos)


def fortificar():
    global elegida
    if elegida == 0:
        return
    fw_turns_set_sleeping(turnos, elegida, not fw_turns_sleeping(turnos, elegida))
    elegida = fw_turns_next_unit(turnos)


def elegir_siguiente():
    """Cuando la elegida ya no puede hacer nada, pasa a la que sigue."""
    global elegida
    if moviendo():
        return
    propia = elegida and fw_turns_unit_owner(turnos, elegida) == fw_turns_current(turnos)
    if not propia or fw_turns_moves(turnos, elegida) <= 0:
        elegida = fw_turns_next_unit(turnos)


def dibujar_alcance():
    if elegida == 0 or moviendo():
        return
    pieza = buscar_pieza(elegida)
    puntos = fw_turns_moves(turnos, elegida)
    cuantas = fw_grid_reach(mapa, pieza.col, pieza.fila, puntos, PISABLE, False)
    alcance = fw_rgba(255, 255, 255, 50)
    for i in range(cuantas):
        fw_grid_draw_cell(mapa, fw_reach_col(i), fw_reach_row(i), alcance, True)

    # el camino hasta el mouse: blanco lo de este turno, gris el resto
    pasos = fw_grid_find_path(mapa, pieza.col, pieza.fila, fw_grid_mouse_col(mapa),
                              fw_grid_mouse_row(mapa), PISABLE, False)
    alcanza = fw_path_steps_within(puntos)
    for i in range(pasos):
        color = fw_rgb(120, 120, 120)
        if i < alcanza:
            color = FW_WHITE
        fw_fill_circle(fw_grid_cell_x(mapa, fw_path_col(i), fw_path_row(i)),
                       fw_grid_cell_y(mapa, fw_path_col(i), fw_path_row(i)), 3, color)


def dibujar_piezas():
    for pieza in piezas:
        x = fw_grid_cell_x(mapa, pieza.col, pieza.fila)
        y = fw_grid_cell_y(mapa, pieza.col, pieza.fila)
        color = COLOR_JUGADOR[fw_turns_unit_owner(turnos, pieza.numero)]
        radio = 10
        if pieza.nombre[0] == "j":
            radio = 13
        fw_fill_circle(x, y, radio, color)
        if fw_turns_sleeping(turnos, pieza.numero):
            fw_draw_debug_text("F", x - 3, y - 4, FW_WHITE)
        if pieza.numero == elegida:
            fw_draw_circle(x, y, radio + 4, fw_rgb(255, 240, 120))


def dibujar_interfaz():
    jugador = fw_turns_current(turnos)
    fw_fill_rect(0, 480, 960, 60, fw_rgb(30, 30, 36))
    texto = (f"Ronda {fw_turns_round(turnos)} - juega {fw_turns_player_name(turnos, jugador)}"
             f" - piezas que esperan ordenes: {fw_turns_ready_count(turnos)}")
    fw_draw_debug_text(texto, 8, 488, COLOR_JUGADOR[jugador])
    if elegida:
        puntos = fw_turns_moves(turnos, elegida)
        maximo = fw_turns_max_moves(turnos, elegida)
        texto = f"{buscar_pieza(elegida).nombre}: {puntos:.0f} de {maximo:.0f} puntos"
        fw_draw_debug_text(texto, 8, 504, FW_WHITE)
    else:
        fw_draw_debug_text("Nadie espera ordenes: Enter termina el turno", 8, 504, FW_WHITE)
    fw_draw_debug_text("Click mover   Espacio esperar   F fortificar   Enter terminar turno",
                       8, 520, fw_rgb(170, 170, 170))
    if reloj_cartel > 0:
        texto = f"Turno de {fw_turns_player_name(turnos, jugador)}"
        fw_fill_rect(330, 200, 300, 40, fw_rgba(0, 0, 0, 180))
        fw_draw_debug_text(texto, 420, 216, COLOR_JUGADOR[jugador])


if not fw_init("42 - Turnos y puntos de movimiento", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(960, 540, FW_SCALE_LETTERBOX)
preparar_mapa()
preparar_turnos()

while fw_frame():
    dt = fw_delta()

    # entrada
    if not moviendo():
        if fw_was_mouse_pressed(FW_MOUSE_LEFT):
            click()
        if fw_was_key_pressed(FW_KEY_SPACE):
            esperar()
        if fw_was_key_pressed(FW_KEY_F):
            fortificar()
        if fw_was_key_pressed(FW_KEY_ENTER):
            fw_turns_end_turn(turnos)
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # logica
    if fw_turns_started(turnos):
        reloj_cartel = SEGUNDOS_CARTEL
        elegida = 0
    reloj_cartel -= dt
    if moviendo():
        avanzar(dt)
    elegir_siguiente()

    # dibujo
    fw_grid_draw(mapa)
    dibujar_alcance()
    dibujar_piezas()

    # interfaz
    dibujar_interfaz()

fw_shutdown()
