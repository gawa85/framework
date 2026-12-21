"""Ejemplo 09 - Mundo isometrico
Un personaje camina por un mapa isometrico con arboles y bloques.
El juego piensa en CASILLAS (columna, fila); fw hace la matematica:
donde dibujar, en que orden (lo de adelante tapa lo de atras) y que
casilla hay bajo el mouse, aunque la camara se mueva o haga zoom.
Novedades: fw_iso_setup, fw_iso_draw_floor/block/sprite/frame/diamond,
fw_iso_mouse_col/row, fw_move_towards_x/y, fw_camera_follow.
Controles: flechas/WASD o stick para caminar, click para ir a una casilla,
rueda del mouse para zoom.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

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
ALTO, ANCHO = len(MAPA), len(MAPA[0])


def libre(col, fila):
    """Se puede pisar?"""
    c, f = math.floor(col), math.floor(fila)
    return 0 <= c < ANCHO and 0 <= f < ALTO and MAPA[f][c] in ".-"


if not fw_init("09 - Isometrico", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(24, 26, 40))

pasto = fw_texture_load("assets/pasto.png")     # rombos 32x16
camino = fw_texture_load("assets/tierra.png")
bloque = fw_texture_load("assets/bloque.png")   # cubo 32x32
arbol = fw_texture_load("assets/arbol.png")
heroe = fw_texture_load("assets/heroe.png")     # 4 cuadros 16x24
if not (pasto and camino and bloque and arbol and heroe):
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

fw_iso_setup(32, 16)                            # tamano del rombo de cada casilla

col, fila = 5.5, 6.5                            # pies del heroe, en casillas (con decimales)
destino_col, destino_fila = col, fila
flip = FW_FLIP_NONE

fw_camera_set(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0), 2.0, 0)

while fw_frame():
    # --- Teclado: direcciones de PANTALLA convertidas a casillas ---
    ax, ay = fw_axis_x(), fw_axis_y()
    if ax or ay:
        dc, df = ax + ay, ay - ax                   # derecha en pantalla = col+1, fila-1
        paso = 3.0 * fw_delta() / math.hypot(dc, df)  # 3 casillas por segundo
        if libre(col + dc * paso, fila): col += dc * paso    # cada eje por separado:
        if libre(col, fila + df * paso): fila += df * paso   # se desliza por las paredes
        destino_col, destino_fila = col, fila
        if ax < 0: flip = FW_FLIP_H
        if ax > 0: flip = FW_FLIP_NONE

    # --- Mouse: click en una casilla libre = ir hasta ahi ---
    mc, mf = fw_iso_mouse_col(), fw_iso_mouse_row()
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) and libre(mc, mf):
        destino_col, destino_fila = mc + 0.5, mf + 0.5   # centro de la casilla
    nc = fw_move_towards_x(col, fila, destino_col, destino_fila, 3.0 * fw_delta())
    nf = fw_move_towards_y(col, fila, destino_col, destino_fila, 3.0 * fw_delta())
    if libre(nc, nf):
        dx_pantalla = (nc - col) - (nf - fila)
        if dx_pantalla < 0: flip = FW_FLIP_H
        if dx_pantalla > 0: flip = FW_FLIP_NONE
        col, fila = nc, nf
    else:
        destino_col, destino_fila = col, fila       # algo en el camino: frena
    caminando = abs(col - destino_col) > 0.01 or abs(fila - destino_fila) > 0.01 or ax or ay

    # --- Zoom con la rueda ---
    zoom = min(4.0, max(1.0, fw_camera_zoom() + fw_mouse_wheel() * 0.25))
    fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0)

    # --- La camara sigue al heroe (un poco arriba de los pies) ---
    fw_camera_follow(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0) - 12, 5)

    # --- Mundo: se dibuja en cualquier orden, fw lo ordena ---
    for f, linea in enumerate(MAPA):
        for c, t in enumerate(linea):
            fw_iso_draw_floor(camino if t == "-" else pasto, c, f)
            if t == "#": fw_iso_draw_block(bloque, c, f, 16)   # z=16: apoyado en el piso
            if t == "T": fw_iso_draw_sprite(arbol, c, f, 0, FW_FLIP_NONE)
    if 0 <= mc < ANCHO and 0 <= mf < ALTO:
        color = fw_rgba(255, 255, 255, 90) if libre(mc, mf) else fw_rgba(255, 60, 60, 90)
        fw_iso_draw_diamond(mc, mf, 0, color, True)
    cuadro = int(fw_time() * 8) % 4 if caminando else 0
    # (col, fila) es la posicion de los pies; draw_frame espera la casilla
    fw_iso_draw_frame(heroe, 16, 24, cuadro, col - 0.5, fila - 0.5, 0, flip)

    # --- HUD: sin camara, en coordenadas de pantalla ---
    fw_camera_reset()
    fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140))
    fw_draw_debug_text("Heroe en casilla %d,%d   mouse en %d,%d" % (math.floor(col), math.floor(fila), mc, mf),
                       4, 3, FW_WHITE)
    fw_draw_debug_text("Flechas/click: caminar  Rueda: zoom", 4, 256, fw_rgb(200, 200, 220))
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
