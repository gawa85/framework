"""Ejemplo 10 - Caminos y mapas desde archivo
El nivel esta en assets/mapa.txt (editalo y apreta R para recargarlo).
Click en una casilla: el heroe va hasta ahi ESQUIVANDO obstaculos (A*).
Un slime te persigue buscando su propio camino.
Novedades: fw_grid_load (mapa de texto), fw_grid_is / fw_grid_find_col/row,
fw_grid_find_path + fw_path_col/row (busqueda de caminos), fw_distance.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

PISABLE = ".-@S"        # caracteres del mapa que se pueden pisar


class Caminante:
    """Algo que camina siguiendo un camino de casillas."""
    def __init__(self, velocidad):
        self.col = self.fila = 0.0          # pies, en casillas
        self.camino = []                    # [(col, fila), ...]
        self.velocidad = velocidad
        self.flip = FW_FLIP_NONE

    def ir_a(self, mapa, dc, df):
        n = fw_grid_find_path(mapa, math.floor(self.col), math.floor(self.fila), dc, df, PISABLE, True)
        # se copia: fw_path_* se pisa en cada busqueda
        self.camino = [(fw_path_col(i), fw_path_row(i)) for i in range(n)]

    def avanzar(self):
        """Va hacia el centro de la proxima casilla. True si esta caminando."""
        if not self.camino:
            return False
        tc, tf = self.camino[0][0] + 0.5, self.camino[0][1] + 0.5
        nc = fw_move_towards_x(self.col, self.fila, tc, tf, self.velocidad * fw_delta())
        nf = fw_move_towards_y(self.col, self.fila, tc, tf, self.velocidad * fw_delta())
        dx_pantalla = (nc - self.col) - (nf - self.fila)
        if dx_pantalla < -0.001: self.flip = FW_FLIP_H
        if dx_pantalla > 0.001: self.flip = FW_FLIP_NONE
        self.col, self.fila = nc, nf
        if (nc, nf) == (tc, tf):
            self.camino.pop(0)
        return True

    def a_la_salida(self, mapa, marca):
        self.col = fw_grid_find_col(mapa, marca) + 0.5
        self.fila = fw_grid_find_row(mapa, marca) + 0.5
        self.camino = []


if not fw_init("10 - Caminos y mapas", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(24, 26, 40))

pasto = fw_texture_load("assets/pasto.png")
camino = fw_texture_load("assets/tierra.png")
bloque = fw_texture_load("assets/bloque.png")
arbol = fw_texture_load("assets/arbol.png")
heroe = fw_texture_load("assets/heroe.png")     # 4 cuadros 16x24
slime = fw_texture_load("assets/slime.png")     # 4 cuadros 16x16
mapa = fw_grid_load("assets/mapa.txt")
if not (pasto and camino and bloque and arbol and heroe and slime and mapa):
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
fw_iso_setup(32, 16)

yo, bicho = Caminante(3.5), Caminante(1.6)
yo.a_la_salida(mapa, "@")
bicho.a_la_salida(mapa, "S")
pensar = 0.0            # el slime recalcula su camino cada tanto
atrapado = 0

fw_camera_set(fw_iso_to_world_x(yo.col, yo.fila, 0), fw_iso_to_world_y(yo.col, yo.fila, 0), 2.0, 0)

while fw_frame():
    # R: recargar el mapa (editaste mapa.txt?)
    if fw_was_key_pressed(FW_KEY_R):
        nuevo = fw_grid_load("assets/mapa.txt")
        if nuevo:
            fw_grid_free(mapa)
            mapa = nuevo
            yo.a_la_salida(mapa, "@")
            bicho.a_la_salida(mapa, "S")

    # Click: camino hasta la casilla (si se puede llegar)
    mc, mf = fw_iso_mouse_col(), fw_iso_mouse_row()
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        yo.ir_a(mapa, mc, mf)
    camina = yo.avanzar()

    # El slime: cada 0.4 s busca el camino hacia el heroe
    pensar -= fw_delta()
    if pensar <= 0:
        pensar = 0.4
        bicho.ir_a(mapa, math.floor(yo.col), math.floor(yo.fila))
    bicho.avanzar()
    if fw_distance(yo.col, yo.fila, bicho.col, bicho.fila) < 0.5:
        atrapado += 1
        bicho.a_la_salida(mapa, "S")

    # Camara y zoom
    zoom = fw_clamp(fw_camera_zoom() + fw_mouse_wheel() * 0.25, 1, 4)
    fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0)
    fw_camera_follow(fw_iso_to_world_x(yo.col, yo.fila, 0), fw_iso_to_world_y(yo.col, yo.fila, 0) - 12, 5)

    # Mundo
    for f in range(fw_grid_rows(mapa)):
        for c in range(fw_grid_cols(mapa)):
            fw_iso_draw_floor(camino if fw_grid_is(mapa, c, f, "-") else pasto, c, f)
            if fw_grid_is(mapa, c, f, "#"): fw_iso_draw_block(bloque, c, f, 16)
            if fw_grid_is(mapa, c, f, "T"): fw_iso_draw_sprite(arbol, c, f, 0, FW_FLIP_NONE)
    # Vista previa: el camino que haria si haces click ahi
    n = fw_grid_find_path(mapa, math.floor(yo.col), math.floor(yo.fila), mc, mf, PISABLE, True)
    for i in range(n):
        fw_iso_draw_diamond(fw_path_col(i), fw_path_row(i), 0, fw_rgba(255, 255, 120, 110), True)
    if fw_grid_inside(mapa, mc, mf):
        fw_iso_draw_diamond(mc, mf, 0, fw_rgba(255, 255, 255, 200) if n else fw_rgba(255, 60, 60, 200), False)

    cuadro = int(fw_time() * 8) % 4 if camina else 0
    fw_iso_draw_frame(heroe, 16, 24, cuadro, yo.col - 0.5, yo.fila - 0.5, 0, yo.flip)
    fw_iso_draw_frame(slime, 16, 16, int(fw_time() * 6) % 4, bicho.col - 0.5, bicho.fila - 0.5, 0, bicho.flip)

    # HUD
    fw_camera_reset()
    estado = "click: ir" if n else ("no se puede llegar" if fw_grid_inside(mapa, mc, mf) else "")
    fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140))
    fw_draw_debug_text("Atrapado: %d   %s" % (atrapado, estado), 4, 3, FW_WHITE)
    fw_draw_debug_text("R: recargar assets/mapa.txt  Rueda: zoom", 4, 256, fw_rgb(200, 200, 220))
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
