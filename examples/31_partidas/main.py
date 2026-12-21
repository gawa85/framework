"""Ejemplo 31 - Guardar y cargar la partida

Un explorador recorre un mapa generado y va descubriendo la niebla.

  Flechas   mover al explorador
  N         mapa nuevo (al azar)
  F5        guardar la partida
  F9        cargar la ultima partida guardada

La partida es un FwData (JSON) que se arma por partes: cada modulo del
motor sabe guardarse y cargarse solo. Se guarda en la carpeta de partidas
del usuario (fw_save_path), primero en un .tmp: si se corta, no se rompe.

Novedades: fw_grid_to_data, fw_grid_from_data, fw_fog_to_data,
fw_fog_from_data, fw_entity_to_data, fw_entity_from_data, fw_random_state.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

COLUMNAS, FILAS, CASILLA = 60, 32, 16
PISABLE = ".T"          # pradera y bosque; agua y montana no
ALTO_VENTANA = FILAS * CASILLA + 32    # el mapa y una franja arriba para el texto

mapa = niebla = explorador = 0      # la x, y del explorador son la columna y la fila
aviso = ""                          # lo ultimo que paso, arriba de todo


def preparar_mapa():
    """Los colores son del dibujo, no de la partida: se ponen cada vez."""
    global niebla
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA)
    fw_grid_set_origin(mapa, 0, 32)
    fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 170))
    fw_grid_set_color(mapa, ".", fw_rgb(110, 160, 80))
    fw_grid_set_color(mapa, "T", fw_rgb(60, 120, 60))
    fw_grid_set_color(mapa, "^", fw_rgb(120, 110, 100))
    niebla = fw_fog_create(mapa)
    fw_fog_set_blockers(niebla, "^")    # las montanas tapan la vista


def borrar_todo():
    if mapa:
        fw_fog_free(niebla)
        fw_grid_free(mapa)
        fw_entity_destroy(explorador)


def mapa_nuevo():
    global mapa, explorador, aviso
    borrar_todo()
    mapa = fw_grid_create(COLUMNAS, FILAS, ord("."))
    fw_grid_generate(mapa, fw_random_int(1, 100000), 0.12, "~~...TT^")
    preparar_mapa()

    # el explorador arranca en el centro, en un claro de pradera
    col, fila = COLUMNAS // 2, FILAS // 2
    fw_grid_fill_area(mapa, col - 1, fila - 1, 3, 3, ord("."))
    explorador = fw_entity_create(col, fila, 1, 1)
    fw_entity_set_name(explorador, "explorador")
    fw_entity_set(explorador, "pasos", 0)
    aviso = "Mapa nuevo"


def guardar():
    global aviso
    partida = fw_data_create()
    fw_grid_to_data(mapa, partida, "mapa")
    fw_fog_to_data(niebla, partida, "niebla")
    fw_entity_to_data(partida, "entidades", "")         # "" = todas
    fw_data_set_number(partida, "azar", fw_random_state())

    aviso = "Partida guardada" if fw_data_save(partida, archivo) else "No se pudo guardar"
    fw_data_free(partida)


def cargar():
    global mapa, explorador, aviso
    partida = fw_data_load(archivo)
    if not partida:
        aviso = "Todavia no hay una partida guardada"
        return
    guardado = fw_grid_from_data(partida, "mapa")
    if guardado:
        borrar_todo()
        mapa = guardado
        preparar_mapa()
        fw_fog_from_data(niebla, partida, "niebla")
        fw_entity_from_data(partida, "entidades")
        explorador = fw_entity_find("explorador")
        fw_random_seed(int(fw_data_get_number(partida, "azar", 1)))
        aviso = "Partida cargada"
    fw_data_free(partida)


def mover(dc, df):
    col = int(fw_entity_x(explorador)) + dc
    fila = int(fw_entity_y(explorador)) + df
    if not fw_grid_is(mapa, col, fila, PISABLE):
        return
    fw_entity_set_position(explorador, col, fila)
    fw_entity_add(explorador, "pasos", 1)


if not fw_init("31 - Guardar y cargar la partida", COLUMNAS * CASILLA, ALTO_VENTANA, 0):
    sys.exit(1)
archivo = fw_save_path("fw", "ejemplo31") + "partida.json"
fw_random_randomize()
mapa_nuevo()
aviso = "F5 guardar, F9 cargar, N mapa nuevo"

while fw_frame():
    # entrada
    if fw_was_key_pressed(FW_KEY_LEFT):
        mover(-1, 0)
    if fw_was_key_pressed(FW_KEY_RIGHT):
        mover(1, 0)
    if fw_was_key_pressed(FW_KEY_UP):
        mover(0, -1)
    if fw_was_key_pressed(FW_KEY_DOWN):
        mover(0, 1)
    if fw_was_key_pressed(FW_KEY_N):
        mapa_nuevo()
    if fw_was_key_pressed(FW_KEY_F5):
        guardar()
    if fw_was_key_pressed(FW_KEY_F9):
        cargar()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # niebla: se ve alrededor del explorador
    col = int(fw_entity_x(explorador))
    fila = int(fw_entity_y(explorador))
    fw_fog_begin(niebla)
    fw_fog_reveal(niebla, col, fila, 5)

    # dibujo
    fw_clear(fw_rgb(0, 0, 0))
    fw_grid_draw(mapa)
    x = fw_grid_cell_x(mapa, col, fila)
    y = fw_grid_cell_y(mapa, col, fila)
    fw_fill_circle(x, y, 6, fw_rgb(255, 220, 60))
    fw_fog_draw(niebla)

    # interfaz
    pasos = int(fw_entity_get(explorador, "pasos"))
    descubierto = COLUMNAS * FILAS - fw_fog_count(niebla, FW_FOG_HIDDEN)
    texto = f"{aviso}  -  pasos: {pasos}  -  descubierto: {descubierto} casillas"
    fw_draw_debug_text(texto, 8, 12, FW_WHITE)

fw_shutdown()
