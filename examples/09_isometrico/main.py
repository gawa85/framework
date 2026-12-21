"""Ejemplo 09 - Mundo isometrico

Un personaje camina por un mapa isometrico con arboles y bloques.

  Flechas / WASD / stick   caminar
  Click                    ir hasta esa casilla
  Rueda del mouse          zoom

El juego piensa en CASILLAS (columna, fila); fw hace la matematica:
donde dibujar, en que orden (lo de adelante tapa lo de atras) y que
casilla hay bajo el mouse, aunque la camara se mueva o haga zoom.

Novedades: fw_iso_setup, fw_iso_draw_floor/block/sprite/frame/diamond,
fw_iso_mouse_col/row, fw_move_towards_x/y, fw_camera_follow.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

COLUMNAS = 12
FILAS = 12
VELOCIDAD = 3.0         # casillas por segundo
ZOOM_PASO = 0.25        # cuanto acerca cada vuelta de la rueda
ZOOM_MIN = 1.0
ZOOM_MAX = 4.0

# '.' pasto  '-' camino  '#' bloque de piedra  'T' arbol
MAPA = [
    "##########..",
    "#....T....T.",
    "#.--------..",
    "#.-..T..#-..",
    "#.-.....#-.T",
    "T.-..##.#-..",
    "..-......-..",
    ".T--------..",
    "....T.....T.",
    "..#....T....",
    ".T..........",
    "......T...T.",
]

pasto = 0               # rombos 32x16
camino = 0
bloque = 0              # cubo 32x32
arbol = 0
heroe = 0               # 4 cuadros 16x24

heroe_col = 5.5         # pies del heroe, en casillas (con decimales)
heroe_fila = 6.5
destino_col = 0.0       # adonde va despues de un click
destino_fila = 0.0
flip = FW_FLIP_NONE     # hacia donde mira el heroe


def que_hay_en(col, fila):
    return MAPA[fila][col]


def se_puede_pisar(col, fila):
    casilla_col = math.floor(col)
    casilla_fila = math.floor(fila)
    if casilla_col < 0 or casilla_fila < 0 or casilla_col >= COLUMNAS or casilla_fila >= FILAS:
        return False
    tipo = que_hay_en(casilla_col, casilla_fila)
    return tipo == "." or tipo == "-"


def cargar_imagenes():
    global pasto, camino, bloque, arbol, heroe
    pasto = fw_texture_load("assets/pasto.png")
    camino = fw_texture_load("assets/tierra.png")
    bloque = fw_texture_load("assets/bloque.png")
    arbol = fw_texture_load("assets/arbol.png")
    heroe = fw_texture_load("assets/heroe.png")
    return pasto and camino and bloque and arbol and heroe


def mirar_hacia(movimiento_x):
    """Mira a la izquierda o a la derecha segun hacia donde se mueve en pantalla."""
    global flip
    if movimiento_x < 0:
        flip = FW_FLIP_H
    if movimiento_x > 0:
        flip = FW_FLIP_NONE


def caminar_con_teclado():
    """Teclado: las direcciones son de PANTALLA y se pasan a casillas.
    Devuelve True si se esta usando."""
    global heroe_col, heroe_fila, destino_col, destino_fila
    eje_x = fw_axis_x()
    eje_y = fw_axis_y()
    if eje_x == 0 and eje_y == 0:
        return False

    # derecha en pantalla = columna + 1, fila - 1
    avance_col = eje_x + eje_y
    avance_fila = eje_y - eje_x
    largo = math.sqrt(avance_col * avance_col + avance_fila * avance_fila)
    paso = VELOCIDAD * fw_delta() / largo

    # cada eje por separado: asi se desliza por las paredes
    if se_puede_pisar(heroe_col + avance_col * paso, heroe_fila):
        heroe_col += avance_col * paso
    if se_puede_pisar(heroe_col, heroe_fila + avance_fila * paso):
        heroe_fila += avance_fila * paso

    destino_col = heroe_col
    destino_fila = heroe_fila
    mirar_hacia(eje_x)
    return True


def elegir_destino(col_mouse, fila_mouse):
    """Click en una casilla libre: ir hasta su centro."""
    global destino_col, destino_fila
    if not se_puede_pisar(col_mouse, fila_mouse):
        return
    destino_col = col_mouse + 0.5
    destino_fila = fila_mouse + 0.5


def ir_al_destino():
    global heroe_col, heroe_fila, destino_col, destino_fila
    paso = VELOCIDAD * fw_delta()
    nueva_col = fw_move_towards_x(heroe_col, heroe_fila, destino_col, destino_fila, paso)
    nueva_fila = fw_move_towards_y(heroe_col, heroe_fila, destino_col, destino_fila, paso)

    if not se_puede_pisar(nueva_col, nueva_fila):
        # algo en el camino: frena
        destino_col = heroe_col
        destino_fila = heroe_fila
        return

    # en pantalla, subir de columna va a la derecha y subir de fila a la izquierda
    movimiento_x = (nueva_col - heroe_col) - (nueva_fila - heroe_fila)
    mirar_hacia(movimiento_x)
    heroe_col = nueva_col
    heroe_fila = nueva_fila


def llego_al_destino():
    return abs(heroe_col - destino_col) <= 0.01 and abs(heroe_fila - destino_fila) <= 0.01


def mover_camara():
    zoom = fw_camera_zoom() + fw_mouse_wheel() * ZOOM_PASO
    zoom = fw_clamp(zoom, ZOOM_MIN, ZOOM_MAX)
    fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0)

    # la camara sigue al heroe, un poco arriba de los pies
    x = fw_iso_to_world_x(heroe_col, heroe_fila, 0)
    y = fw_iso_to_world_y(heroe_col, heroe_fila, 0) - 12
    fw_camera_follow(x, y, 5)


def dibujar_mapa():
    """Se dibuja en cualquier orden: fw lo ordena para que lo de adelante tape."""
    for fila in range(FILAS):
        for col in range(COLUMNAS):
            tipo = que_hay_en(col, fila)
            if tipo == "-":
                fw_iso_draw_floor(camino, col, fila)
            else:
                fw_iso_draw_floor(pasto, col, fila)
            if tipo == "#":     # z = 16: apoyado en el piso
                fw_iso_draw_block(bloque, col, fila, 16)
            if tipo == "T":
                fw_iso_draw_sprite(arbol, col, fila, 0, FW_FLIP_NONE)


def marcar_casilla_del_mouse(col_mouse, fila_mouse):
    """Rombo blanco si se puede ir, rojo si no."""
    if col_mouse < 0 or fila_mouse < 0 or col_mouse >= COLUMNAS or fila_mouse >= FILAS:
        return
    color = fw_rgba(255, 60, 60, 90)
    if se_puede_pisar(col_mouse, fila_mouse):
        color = fw_rgba(255, 255, 255, 90)
    fw_iso_draw_diamond(col_mouse, fila_mouse, 0, color, True)


def dibujar_heroe(caminando):
    cuadro = 0
    if caminando:
        cuadro = int(fw_time() * 8) % 4
    # (heroe_col, heroe_fila) son los pies; draw_frame espera la casilla
    fw_iso_draw_frame(heroe, 16, 24, cuadro, heroe_col - 0.5, heroe_fila - 0.5, 0, flip)


def dibujar_interfaz(col_mouse, fila_mouse):
    """Sin camara: en coordenadas de pantalla."""
    casilla_col = math.floor(heroe_col)
    casilla_fila = math.floor(heroe_fila)
    texto = f"Heroe en casilla {casilla_col},{casilla_fila}   mouse en {col_mouse},{fila_mouse}"
    fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140))
    fw_draw_debug_text(texto, 4, 3, FW_WHITE)
    fw_draw_debug_text("Flechas/click: caminar  Rueda: zoom", 4, 256, fw_rgb(200, 200, 220))


if not fw_init("09 - Isometrico", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(24, 26, 40))

if not cargar_imagenes():
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

fw_iso_setup(32, 16)                    # tamano del rombo de cada casilla
destino_col = heroe_col
destino_fila = heroe_fila
camara_x = fw_iso_to_world_x(heroe_col, heroe_fila, 0)
camara_y = fw_iso_to_world_y(heroe_col, heroe_fila, 0)
fw_camera_set(camara_x, camara_y, 2.0, 0)

while fw_frame():
    # entrada y logica
    con_teclado = caminar_con_teclado()
    col_mouse = fw_iso_mouse_col()
    fila_mouse = fw_iso_mouse_row()
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        elegir_destino(col_mouse, fila_mouse)
    ir_al_destino()
    caminando = con_teclado or not llego_al_destino()
    mover_camara()

    # dibujo
    dibujar_mapa()
    marcar_casilla_del_mouse(col_mouse, fila_mouse)
    dibujar_heroe(caminando)

    # interfaz
    fw_camera_reset()
    dibujar_interfaz(col_mouse, fila_mouse)
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
