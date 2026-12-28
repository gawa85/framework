"""Ejemplo 62 - Un mundo sin fin, por pedazos

El mundo no tiene borde: esta cortado en pedazos de 16x16 casillas y solo
estan en memoria los que rodean al heroe. Al caminar se generan los de
adelante (de a dos por cuadro, primero los mas cercanos) y se sueltan los
que quedan lejos. Los arboles que se talan siguen talados al volver: el
pedazo cambiado se guarda al soltarlo. Las orillas empalman entre pedazos.

  Flechas / WASD   caminar (Shift: correr; en el agua se nada despacio)
  Click            talar el arbol (suma madera)
  Tab              ver los pedazos
  Esc              salir

Novedades: fw_chunks_create, fw_chunks_template, fw_chunks_set_radius,
fw_chunks_set_budget, fw_chunks_update, fw_chunks_poll,
fw_chunks_event_x, fw_chunks_event_y, fw_chunks_event_grid,
fw_chunks_get_at, fw_chunks_set, fw_chunks_col_at, fw_chunks_row_at,
fw_chunks_grid, fw_chunks_count, fw_chunks_pending, fw_chunks_data,
fw_chunks_draw_tiles, fw_grid_noise.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
PEDAZO = 16          # casillas por lado
CASILLA = 16         # pixeles
SEMILLA = 2024
VELOCIDAD = 90       # pixeles por segundo
NADANDO = 0.4        # en el agua, parte de la velocidad
PRIMER_PASTO = 16    # cuadros de la hoja de suelo (ejemplo 39)
PRIMER_AGUA = 64

heroe_x = 0.0
heroe_y = 0.0
mirando_izquierda = False
ver_pedazos = False
generados = 0
soltados = 0
madera = 0


def preparar_tilesets():
    suelo = fw_tileset_create(fw_texture_load("assets/suelo.png"), CASILLA, CASILLA)
    fw_tileset_set_variants(suelo, ":", 0, 4)
    fw_tileset_set_autotile(suelo, ".T^", PRIMER_PASTO, FW_AUTOTILE_BLOB, ".T^")
    fw_tileset_set_autotile(suelo, "~", PRIMER_AGUA, FW_AUTOTILE_EDGES, "~")
    fw_tileset_set_animation(suelo, "~", 2, 2, 16)
    objetos = fw_tileset_create(fw_texture_load("assets/objetos.png"), CASILLA, 24)
    fw_tileset_set_variants(objetos, "T", 0, 3)
    fw_tileset_set_variants(objetos, "^", 3, 2)
    return suelo, objetos


def preparar_mundo():
    nuevo_mundo = fw_chunks_create(PEDAZO, CASILLA, CASILLA, ord("."))
    fw_chunks_set_radius(nuevo_mundo, 1, 2)      # carga a 1 pedazo, suelta a mas de 2
    fw_chunks_set_budget(nuevo_mundo, 2)          # de a dos por cuadro
    return nuevo_mundo


def atender_pedazos():
    """Los avisos del mundo: llenar los pedazos nuevos y contar"""
    global generados, soltados
    aviso = fw_chunks_poll(mundo)
    while aviso != FW_CHUNK_NONE:
        if aviso == FW_CHUNK_GENERATE:
            nuevo = fw_chunks_event_grid(mundo)
            fw_grid_noise(nuevo, SEMILLA, 0.06, "~~~~::.....TTT^^")
            generados += 1
        if aviso == FW_CHUNK_UNLOADED:
            soltados += 1
        aviso = fw_chunks_poll(mundo)


def se_puede_pisar(x, y):
    valor = fw_chunks_get_at(mundo, x, y)
    return valor != ord("^") and valor != -1


def mover_heroe(dt):
    global heroe_x, heroe_y, mirando_izquierda
    rapidez = VELOCIDAD
    if fw_is_key_down(FW_KEY_LSHIFT):
        rapidez = VELOCIDAD * 4
    if fw_chunks_get_at(mundo, heroe_x, heroe_y) == ord("~"):
        rapidez = rapidez * NADANDO
    nuevo_x = heroe_x + fw_axis_x() * rapidez * dt
    nuevo_y = heroe_y + fw_axis_y() * rapidez * dt
    if se_puede_pisar(nuevo_x, heroe_y):
        heroe_x = nuevo_x
    if se_puede_pisar(heroe_x, nuevo_y):
        heroe_y = nuevo_y
    if fw_axis_x() < 0:
        mirando_izquierda = True
    if fw_axis_x() > 0:
        mirando_izquierda = False


def talar():
    """Talar: el cambio queda en el pedazo y se guarda al soltarlo"""
    global madera
    x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y())
    y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y())
    col = fw_chunks_col_at(mundo, x)
    fila = fw_chunks_row_at(mundo, y)
    if fw_chunks_get(mundo, col, fila) == ord("T"):
        fw_chunks_set(mundo, col, fila, ord("."))
        madera += 1


def dibujar_pedazos():
    centro_x = fw_chunks_col_at(mundo, heroe_x) // PEDAZO
    centro_y = fw_chunks_row_at(mundo, heroe_y) // PEDAZO
    lado = PEDAZO * CASILLA
    for y in range(centro_y - 4, centro_y + 5):
        for x in range(centro_x - 4, centro_x + 5):
            if fw_chunks_grid(mundo, x, y) != FW_NONE:
                fw_draw_rect(x * lado, y * lado, lado, lado, fw_rgba(255, 255, 0, 160))


def dibujar_heroe():
    cuadro = 0
    if fw_axis_x() != 0 or fw_axis_y() != 0:
        cuadro = int(fw_time() * 8) % 4
    giro = FW_FLIP_H if mirando_izquierda else FW_FLIP_NONE
    fw_draw_frame(hoja_heroe, 16, 24, cuadro, heroe_x - 8, heroe_y - 22, giro)


def dibujar_datos():
    col = fw_chunks_col_at(mundo, heroe_x)
    fila = fw_chunks_row_at(mundo, heroe_y)
    cambiados = fw_data_count(fw_chunks_data(mundo), "")
    fw_fill_rect(0, 0, ANCHO, 26, fw_rgba(0, 0, 0, 170))
    linea = "casilla %d,%d   cargados %d  esperando %d" % (
        col, fila, fw_chunks_count(mundo), fw_chunks_pending(mundo))
    fw_draw_debug_text(linea, 4, 4, FW_WHITE)
    linea = "generados %d  soltados %d  con cambios %d  madera %d" % (
        generados, soltados, cambiados, madera)
    fw_draw_debug_text(linea, 4, 15, fw_rgb(200, 220, 160))
    fw_fill_rect(0, ALTO - 14, ANCHO, 14, fw_rgba(0, 0, 0, 150))
    fw_draw_debug_text("WASD caminar  Shift correr  Click talar  Tab pedazos", 4, ALTO - 11,
                       fw_rgb(220, 220, 230))


if not fw_init("62 - Mundo sin fin", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX)
suelo, objetos = preparar_tilesets()
mundo = preparar_mundo()
hoja_heroe = fw_texture_load("assets/heroe.png")

# Al empezar se carga todo lo de alrededor de una vez, y se busca pasto
fw_chunks_set_budget(mundo, 0)
fw_chunks_update(mundo, heroe_x, heroe_y)
atender_pedazos()
fw_chunks_set_budget(mundo, 2)
while not se_puede_pisar(heroe_x, heroe_y) and heroe_x < PEDAZO * CASILLA * 2:
    heroe_x += CASILLA

while fw_frame():
    dt = fw_delta()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_TAB):
        ver_pedazos = not ver_pedazos
    mover_heroe(dt)
    fw_chunks_update(mundo, heroe_x, heroe_y)
    atender_pedazos()

    fw_camera_set(heroe_x, heroe_y, 1, 0)
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        talar()
    fw_clear(fw_rgb(20, 30, 50))
    fw_chunks_draw_tiles(mundo, suelo)
    fw_chunks_draw_tiles(mundo, objetos)
    dibujar_heroe()
    if ver_pedazos:
        dibujar_pedazos()

    fw_camera_reset()
    dibujar_datos()

fw_shutdown()
