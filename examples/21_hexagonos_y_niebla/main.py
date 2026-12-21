"""Ejemplo 21 - Mapa hexagonal y niebla de guerra (estilo Civilization)
 - El mapa es texto (assets/mapa.txt) dibujado con casillas HEXAGONALES:
   '.' pradera, 'T' bosque, '^' montana, '~' agua, 'E' campamento enemigo.
 - Click en un explorador para elegirlo (o Tab) y click en un hexagono:
   va por el camino mas corto (A* en 6 direcciones); se ve el recorrido
   antes de hacer click.
 - NIEBLA: lo que nunca se vio esta negro, lo explorado se ve oscuro y
   los campamentos solo aparecen cuando un explorador los ve. Bosques y
   montanas tapan la vista.
 - Flechas: mover la camara. F: ver todo (sin niebla). F1: depuracion.
Novedades: fw_grid_set_shape(FW_GRID_HEX), fw_grid_mouse_col/row,
fw_grid_cell_x/y, fw_grid_draw_cell, fw_fog_* (niebla de guerra).
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

PISABLE = "._T@&E"
VISTA = 3


class Explorador:
    def __init__(self, col, fila, color):
        self.col, self.fila, self.ant_col, self.ant_fila = col, fila, col, fila
        self.t = 1.0                     # 0..1 entre la casilla anterior y la actual
        self.camino = []
        self.color = color

    def ir_a(self, c, f):
        n = fw_grid_find_path(mapa, self.col, self.fila, c, f, PISABLE, False)
        self.camino = [(fw_path_col(i), fw_path_row(i)) for i in range(n)]

    def avanzar(self, dt):
        self.t = min(1.0, self.t + dt * 6)   # 6 casillas por segundo
        if self.t >= 1 and self.camino:
            self.ant_col, self.ant_fila = self.col, self.fila
            self.col, self.fila = self.camino.pop(0)
            self.t = 0.0

    def pos(self):
        return (fw_lerp(fw_grid_cell_x(mapa, self.ant_col, self.ant_fila), fw_grid_cell_x(mapa, self.col, self.fila), self.t),
                fw_lerp(fw_grid_cell_y(mapa, self.ant_col, self.ant_fila), fw_grid_cell_y(mapa, self.col, self.fila), self.t))


COLORES = {"~": fw_rgb(50, 90, 170), "^": fw_rgb(120, 110, 100), "T": fw_rgb(60, 120, 60)}
PRADERA = fw_rgb(110, 160, 80)

if not fw_init("21 - Hexagonos y niebla", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(10, 10, 16))

mapa = fw_grid_load("assets/mapa.txt")
if not mapa:
    print("Falta el mapa:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
fw_grid_set_shape(mapa, FW_GRID_HEX)
fw_grid_set_cell_size(mapa, 28, 32)
cols, filas = fw_grid_cols(mapa), fw_grid_rows(mapa)
ancho, alto = (cols + 0.5) * 28, filas * 24 + 8
celdas = [(c, f, chr(fw_grid_get(mapa, c, f)), fw_grid_cell_x(mapa, c, f), fw_grid_cell_y(mapa, c, f))
          for f in range(filas) for c in range(cols)]

niebla = fw_fog_create(mapa)
fw_fog_set_blockers(niebla, "T^")       # bosques y montanas tapan lo que hay detras

ex = [Explorador(fw_grid_find_col(mapa, "@"), fw_grid_find_row(mapa, "@"), fw_rgb(240, 220, 90)),
      Explorador(fw_grid_find_col(mapa, "&"), fw_grid_find_row(mapa, "&"), fw_rgb(90, 220, 240))]
elegido, ver_todo, vistos = 0, False, set()
total_campos = sum(1 for celda in celdas if celda[2] == "E")
cam_x, cam_y = 240.0, 135.0

while fw_frame():
    dt = fw_delta()
    vel = 250 * dt
    if fw_is_key_down(FW_KEY_LEFT): cam_x -= vel
    if fw_is_key_down(FW_KEY_RIGHT): cam_x += vel
    if fw_is_key_down(FW_KEY_UP): cam_y -= vel
    if fw_is_key_down(FW_KEY_DOWN): cam_y += vel
    cam_x = fw_clamp(cam_x, 240, ancho - 240)
    cam_y = fw_clamp(cam_y, 135, alto - 135)
    fw_camera_set(cam_x, cam_y, 1, 0)
    if fw_was_key_pressed(FW_KEY_TAB): elegido = 1 - elegido
    if fw_was_key_pressed(FW_KEY_F): ver_todo = not ver_todo

    mc, mf = fw_grid_mouse_col(mapa), fw_grid_mouse_row(mapa)
    en_mapa = fw_grid_inside(mapa, mc, mf)
    if en_mapa and fw_was_mouse_pressed(FW_MOUSE_LEFT):
        otros = [i for i, e in enumerate(ex) if (e.col, e.fila) == (mc, mf)]
        if otros:
            elegido = otros[0]
        else:
            ex[elegido].ir_a(mc, mf)
    for e in ex:
        e.avanzar(dt)

    # Niebla: lo de antes queda explorado, y cada explorador ve a su alrededor
    fw_fog_begin(niebla)
    for e in ex:
        fw_fog_reveal(niebla, e.col, e.fila, VISTA)

    # Terreno
    for c, f, v, x, y in celdas:
        estado = fw_fog_state(niebla, c, f)
        if estado == FW_FOG_HIDDEN and not ver_todo:
            continue                                     # lo tapa la niebla
        fw_grid_draw_cell(mapa, c, f, COLORES.get(v, PRADERA), True)
        fw_grid_draw_cell(mapa, c, f, fw_rgba(0, 0, 0, 60), False)
        if v == "^":
            fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150))
        elif v == "T":
            fw_fill_circle(x - 5, y + 1, 5, fw_rgb(30, 80, 40))
            fw_fill_circle(x + 4, y - 3, 6, fw_rgb(40, 95, 45))
        elif v == "E" and (estado == FW_FOG_VISIBLE or ver_todo):   # solo si se ve ahora
            fw_fill_triangle(x - 8, y + 7, x, y - 8, x + 8, y + 7, fw_rgb(200, 60, 50))
            vistos.add((c, f))

    # Recorrido posible hasta el mouse
    if en_mapa:
        n = fw_grid_find_path(mapa, ex[elegido].col, ex[elegido].fila, mc, mf, PISABLE, False)
        for i in range(n):
            fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), fw_rgba(255, 255, 255, 70), True)
        fw_grid_draw_cell(mapa, mc, mf, FW_WHITE if n else FW_RED, False)

    for i, e in enumerate(ex):
        x, y = e.pos()
        if i == elegido:
            fw_draw_circle(x, y, 9, FW_WHITE)
        fw_fill_circle(x, y, 6, e.color)
    if not ver_todo:
        fw_fog_draw(niebla)

    fw_camera_reset()
    total = cols * filas
    explorado = (total - fw_fog_count(niebla, FW_FOG_HIDDEN)) * 100 // total
    fw_draw_debug_text(f"Explorado {explorado}%   Campamentos {len(vistos)}/{total_campos}", 4, 4, FW_WHITE)
    fw_draw_debug_text("Click: elegir/mover  Tab  Flechas  F: ver todo", 4, 260, fw_rgb(200, 200, 210))
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
