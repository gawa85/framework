"""Ejemplo 89 - Mazmorra viva: salas hechas a mano y solo piensan los de cerca

Una mazmorra grande (160x120 casillas) hecha al azar, con dos salas
dibujadas a mano adentro: el salon del trono (columnas y un trono) y una
cripta con tumbas. La recorren 300 muertos y un cazador.

  Flechas   caminar
  Espacio   gritar: los muertos de alrededor se despiertan y vienen
  Tab       ver las distancias (cerca y lejos)
  R         otra mazmorra
  Esc       salir

No piensan todos en todos los cuadros: los de cerca (verde) si; los de
mas lejos (amarillo) piensan uno de cada 4 cuadros, con el tiempo
juntado, asi caminan igual; los lejanos (gris) duermen. El cazador
(violeta) piensa siempre: te busca por todo el mapa.

Novedades: fw_dungeon_reserve, fw_dungeon_set_corridor_width,
fw_room_find_reserved, fw_room_reserved, fw_grid_stamp, fw_wake_create,
fw_wake_set, fw_wake_set_always, fw_wake_alert, fw_wake_update,
fw_wake_thinks, fw_wake_dt, fw_wake_level, fw_wake_count, fw_wake_clear,
fw_wake_draw_debug.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 640
ALTO = 360
CASILLA = 8           # pixeles
COLUMNAS = 160
FILAS = 120
SALAS = 40
SALA_MINIMA = 5       # casillas de lado
SALA_MAXIMA = 14
ANCHO_PASILLO = 2     # casillas
PISO = "."
CUANTOS_MUERTOS = 300
CERCA = 12            # casillas: piensan siempre
LEJOS = 30            # casillas: mas alla duermen
GRITO = 30            # casillas que alcanza el grito
ALERTA = 6.0          # segundos que dura el grito
PASO_HEROE = 4        # cuadros por casilla
PASO_MUERTO = 14
PASO_CAZADOR = 9

# Las salas hechas a mano: ' ' deja lo que haya (piso de la sala)
TRONO = ("             \n"
         " o  o    o o \n"
         "             \n"
         " o  o    o o \n"
         "             \n"
         "             \n"
         "             \n"
         " o  o T  o o \n"
         "             ")

CRIPTA = ("           \n"
          " ++ ++  ++ \n"
          "           \n"
          "           \n"
          "           \n"
          " ++ ++  ++ \n"
          "           ")


class Muerto:
    def __init__(self, col, fila, cazador):
        self.col = col
        self.fila = fila
        self.cuadros = 0          # juntados para el proximo paso
        self.cazador = cazador


mapa = 0
dibujo_trono = 0
dibujo_cripta = 0
despertar = 0
muertos = []                  # el 0 es el cazador
heroe_col = 0
heroe_fila = 0
cuadros_heroe = 0             # desde el ultimo paso
toques = 0                    # veces que un muerto te alcanzo
semilla = 7
ver_distancias = False


def signo(valor):
    if valor > 0:
        return 1
    if valor < 0:
        return -1
    return 0


def libre(col, fila):
    return fw_grid_is(mapa, col, fila, PISO)


def centro(lugar):
    return lugar * CASILLA + CASILLA // 2


def estampar(reserva, dibujo):
    """La sala reservada numero 'reserva' con su dibujo encima; -1 si no entro"""
    sala = fw_room_find_reserved(reserva)
    if sala < 0:
        return -1
    fw_grid_stamp(mapa, dibujo, fw_room_col(sala), fw_room_row(sala), " ")
    return sala


def poner_muerto(col, fila, cazador):
    indice = len(muertos)
    muertos.append(Muerto(col, fila, cazador))
    fw_wake_set(despertar, indice, centro(col), centro(fila))
    fw_wake_set_always(despertar, indice, cazador)


def poblar(salas_hechas):
    """En las salas al azar, lejos de la entrada (la sala 0)"""
    intentos = 0
    while len(muertos) < CUANTOS_MUERTOS + 1 and intentos < CUANTOS_MUERTOS * 20:
        intentos += 1
        sala = fw_random_int(1, salas_hechas - 1)
        if fw_room_reserved(sala) >= 0:
            continue
        col = fw_room_col(sala) + fw_random_int(0, fw_room_cols(sala) - 1)
        fila = fw_room_row(sala) + fw_random_int(0, fw_room_rows(sala) - 1)
        if libre(col, fila):
            poner_muerto(col, fila, False)


def mazmorra_nueva():
    global heroe_col, heroe_fila, toques
    fw_dungeon_reserve(fw_grid_cols(dibujo_trono), fw_grid_rows(dibujo_trono))     # reserva 0
    fw_dungeon_reserve(fw_grid_cols(dibujo_cripta), fw_grid_rows(dibujo_cripta))   # reserva 1
    salas_hechas = fw_grid_dungeon(mapa, semilla, SALAS, SALA_MINIMA, SALA_MAXIMA, "#", PISO)
    sala_trono = estampar(0, dibujo_trono)
    estampar(1, dibujo_cripta)

    fw_random_seed(semilla)
    fw_wake_clear(despertar)
    muertos.clear()
    heroe_col = fw_room_center_col(0)
    heroe_fila = fw_room_center_row(0)
    if sala_trono < 0:
        sala_trono = salas_hechas - 1
    poner_muerto(fw_room_center_col(sala_trono), fw_room_center_row(sala_trono), True)
    poblar(salas_hechas)
    toques = 0


def preparar():
    global dibujo_trono, dibujo_cripta, mapa, despertar
    dibujo_trono = fw_grid_from_text(TRONO)
    dibujo_cripta = fw_grid_from_text(CRIPTA)
    mapa = fw_grid_create(COLUMNAS, FILAS, ord("#"))
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA)
    fw_grid_set_color(mapa, "#", fw_rgb(24, 22, 28))
    fw_grid_set_color(mapa, ".", fw_rgb(56, 52, 60))
    fw_grid_set_color(mapa, "o", fw_rgb(120, 112, 120))
    fw_grid_set_color(mapa, "T", fw_rgb(200, 160, 60))
    fw_grid_set_color(mapa, "+", fw_rgb(90, 80, 104))
    fw_dungeon_set_corridor_width(ANCHO_PASILLO)
    despertar = fw_wake_create(CERCA * CASILLA, LEJOS * CASILLA)
    mazmorra_nueva()


def caminar_heroe():
    global cuadros_heroe, heroe_col, heroe_fila
    cuadros_heroe += 1
    if cuadros_heroe < PASO_HEROE:
        return
    paso_col = 0
    paso_fila = 0
    if fw_is_key_down(FW_KEY_LEFT):  paso_col = -1
    if fw_is_key_down(FW_KEY_RIGHT): paso_col = 1
    if fw_is_key_down(FW_KEY_UP):    paso_fila = -1
    if fw_is_key_down(FW_KEY_DOWN):  paso_fila = 1
    if paso_col == 0 and paso_fila == 0:
        return
    cuadros_heroe = 0
    if libre(heroe_col + paso_col, heroe_fila):
        heroe_col += paso_col
    if libre(heroe_col, heroe_fila + paso_fila):
        heroe_fila += paso_fila


def gritar():
    """Los que oyen el grito se despiertan del todo un rato, aunque esten lejos"""
    for i, muerto in enumerate(muertos):
        distancia = abs(muerto.col - heroe_col) + abs(muerto.fila - heroe_fila)
        if distancia <= GRITO:
            fw_wake_alert(despertar, i, ALERTA)


def ir_hacia(muerto, col, fila):
    """Mueve una casilla hacia el destino, si no hay pared; al heroe no lo pisa"""
    global toques
    if col == heroe_col and fila == heroe_fila:
        toques += 1
        return
    if not libre(col, fila):
        return
    muerto.col = col
    muerto.fila = fila


def dar_paso(indice):
    """El cazador sabe el camino; los demas van derecho o dan vueltas"""
    muerto = muertos[indice]
    if muerto.cazador:
        pasos = fw_grid_find_path_fast(mapa, muerto.col, muerto.fila,
                                       heroe_col, heroe_fila, PISO, False)
        if pasos > 0:
            ir_hacia(muerto, fw_path_col(0), fw_path_row(0))
        return
    falta_col = heroe_col - muerto.col
    falta_fila = heroe_fila - muerto.fila
    distancia = abs(falta_col) + abs(falta_fila)
    despierto = fw_wake_level(despertar, indice) == FW_WAKE_AWAKE
    if despierto and distancia <= GRITO:
        col = muerto.col
        fila = muerto.fila
        if abs(falta_col) >= abs(falta_fila):
            col += signo(falta_col)
        else:
            fila += signo(falta_fila)
        ir_hacia(muerto, col, fila)
        return
    direccion = fw_random_int(0, 4)                   # 4: se queda
    if direccion == 0: ir_hacia(muerto, muerto.col + 1, muerto.fila)
    if direccion == 1: ir_hacia(muerto, muerto.col - 1, muerto.fila)
    if direccion == 2: ir_hacia(muerto, muerto.col, muerto.fila + 1)
    if direccion == 3: ir_hacia(muerto, muerto.col, muerto.fila - 1)


def pensar(indice):
    """El tiempo que le toca (todo el que paso desde que penso) en pasos enteros"""
    muerto = muertos[indice]
    cuadros = int(fw_wake_dt(despertar, indice) * 60 + 0.5)
    paso = PASO_CAZADOR if muerto.cazador else PASO_MUERTO
    muerto.cuadros += cuadros
    while muerto.cuadros >= paso:
        muerto.cuadros -= paso
        dar_paso(indice)
    fw_wake_set(despertar, indice, centro(muerto.col), centro(muerto.fila))


def pensando():
    cuantos = 0
    for i in range(len(muertos)):
        if fw_wake_thinks(despertar, i):
            cuantos += 1
    return cuantos


def dibujar_muertos():
    por_estado = [0x4A4652FF, 0xB89A48FF, 0x7CD070FF]
    for i, muerto in enumerate(muertos):
        x = muerto.col * CASILLA + 1
        y = muerto.fila * CASILLA + 1
        color = por_estado[fw_wake_level(despertar, i)]
        if muerto.cazador:
            color = fw_rgb(190, 90, 230)
        fw_fill_rect(x, y, CASILLA - 2, CASILLA - 2, color)


def dibujar_interfaz(piensan):
    linea = (f"Despiertos {fw_wake_count(despertar, FW_WAKE_AWAKE)}   "
             f"De a ratos {fw_wake_count(despertar, FW_WAKE_DROWSY)}   "
             f"Dormidos {fw_wake_count(despertar, FW_WAKE_ASLEEP)}")
    fw_draw_debug_text(linea, 8, 8, FW_WHITE)
    linea = f"Piensan en este cuadro: {piensan} de {len(muertos)}"
    fw_draw_debug_text(linea, 8, 20, fw_rgb(170, 200, 170))
    linea = f"Mazmorra {semilla}   Te alcanzaron {toques}"
    fw_draw_debug_text(linea, 8, 32, fw_rgb(200, 170, 170))
    fw_draw_debug_text("Flechas caminar  Espacio gritar  Tab distancias  R otra mazmorra",
                       8, ALTO - 14, fw_rgb(150, 150, 170))


def main():
    global ver_distancias, semilla
    if not fw_init("89 - Mazmorra viva", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
        return 1
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
    preparar()

    while fw_frame():
        # entrada
        if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()
        if fw_was_key_pressed(FW_KEY_SPACE):  gritar()
        if fw_was_key_pressed(FW_KEY_TAB):    ver_distancias = not ver_distancias
        if fw_was_key_pressed(FW_KEY_R):
            semilla += 1
            mazmorra_nueva()

        # logica: primero quien piensa, despues que piensa cada uno
        caminar_heroe()
        fw_wake_update(despertar, centro(heroe_col), centro(heroe_fila), fw_delta())
        piensan = pensando()
        for i in range(len(muertos)):
            if fw_wake_thinks(despertar, i):
                pensar(i)

        # dibujo
        fw_clear(FW_BLACK)
        fw_camera_set(centro(heroe_col), centro(heroe_fila), 1, 0)
        fw_grid_draw(mapa)
        dibujar_muertos()
        fw_fill_rect(heroe_col * CASILLA, heroe_fila * CASILLA,
                     CASILLA, CASILLA, fw_rgb(90, 150, 255))
        if ver_distancias:
            fw_wake_draw_debug(despertar)

        # interfaz
        fw_camera_reset()
        dibujar_interfaz(piensan)

    fw_wake_free(despertar)
    fw_grid_free(mapa)
    fw_grid_free(dibujo_trono)
    fw_grid_free(dibujo_cripta)
    fw_shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
