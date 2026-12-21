"""Ejemplo 25 - Animaciones en 8 direcciones (estilo rol de accion)
 - assets/heroe.png: una FILA POR DIRECCION (S, SO, O, NO, N, NE, E, SE);
   columnas 0..3 caminar y 4..6 atacar (generada con generar_sprites.py).
 - assets/esqueleto.png tiene solo 5 filas (S, SO, O, NO, N): el lado
   derecho se dibuja ESPEJANDO el izquierdo. Media hoja menos de dibujo.
 - Click (o mantener) para caminar hasta ahi; WASD tambien. Click
   derecho o Espacio: atacar hacia el mouse. Se tapan bien (fw_sort).
Novedades: fw_anim_set_directions, fw_anim_add_directional, fw_anim_face,
fw_anim_direction, fw_anim_flip.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

DIRECCION = ["E", "SE", "S", "SO", "O", "NO", "N", "NE"]

if not fw_init("25 - Ocho direcciones", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)

hoja_heroe = fw_texture_load("assets/heroe.png")
hoja_esq = fw_texture_load("assets/esqueleto.png")
if not hoja_heroe or not hoja_esq:
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

heroe = fw_anim_create(hoja_heroe, 24, 32)
fw_anim_set_directions(heroe, "S,SO,O,NO,N,NE,E,SE")
fw_anim_add_directional(heroe, "quieto", 0, 0, 1, 1, True)
fw_anim_add_directional(heroe, "caminar", 0, 0, 4, 9, True)
fw_anim_add_directional(heroe, "atacar", 0, 4, 3, 14, False)
fw_anim_play(heroe, "quieto")


class Esqueleto:
    def __init__(self):
        self.x = self.tx = fw_random_float(60, 580)
        self.y = self.ty = fw_random_float(60, 420)
        self.espera = fw_random_float(0, 2)
        self.anim = fw_anim_create(hoja_esq, 24, 32)
        fw_anim_set_directions(self.anim, "S,SO,O,NO,N")     # el resto, espejado
        fw_anim_add_directional(self.anim, "quieto", 0, 0, 1, 1, True)
        fw_anim_add_directional(self.anim, "caminar", 0, 0, 4, 6, True)


esqueletos = [Esqueleto() for _ in range(6)]

# Piso a cuadros con una grilla de colores
piso = fw_grid_create(40, 30, ord("."))
fw_grid_set_cell_size(piso, 16, 16)
for f in range(30):
    for c in range(40):
        if (c + f) % 2:
            fw_grid_set(piso, c, f, ord(","))
fw_grid_set_color(piso, ".", fw_rgb(86, 110, 70))
fw_grid_set_color(piso, ",", fw_rgb(80, 102, 64))
fw_camera_set_bounds(0, 0, 640, 480)

x, y = 320.0, 240.0
tx, ty = x, y

while fw_frame():
    dt = fw_delta()
    mx, my = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y()), fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y())
    atacando = fw_anim_current(heroe) == "atacar" and not fw_anim_finished(heroe)

    if not atacando and (fw_was_mouse_pressed(FW_MOUSE_RIGHT) or fw_was_key_pressed(FW_KEY_SPACE)):
        fw_anim_face(heroe, mx - x, my - y)              # atacar hacia el mouse
        fw_anim_play(heroe, "atacar")
        fw_anim_restart(heroe)
        tx, ty = x, y
        atacando = True
    if not atacando:
        if fw_is_mouse_down(FW_MOUSE_LEFT):
            tx, ty = mx, my
        vx, vy = fw_axis_x(), fw_axis_y()
        if vx or vy:
            tx, ty = x + vx * 20, y + vy * 20
        nx, ny = fw_move_towards_x(x, y, tx, ty, 80 * dt), fw_move_towards_y(x, y, tx, ty, 80 * dt)
        fw_anim_face(heroe, nx - x, ny - y)              # mira hacia donde camina
        fw_anim_play(heroe, "caminar" if (nx, ny) != (x, y) else "quieto")
        x, y = fw_clamp(nx, 12, 628), fw_clamp(ny, 30, 476)

    for e in esqueletos:
        e.espera -= dt
        if e.espera > 0:
            fw_anim_play(e.anim, "quieto")
            continue
        nx, ny = fw_move_towards_x(e.x, e.y, e.tx, e.ty, 30 * dt), fw_move_towards_y(e.x, e.y, e.tx, e.ty, 30 * dt)
        fw_anim_face(e.anim, nx - e.x, ny - e.y)
        fw_anim_play(e.anim, "caminar")
        e.x, e.y = nx, ny
        if (nx, ny) == (e.tx, e.ty):                     # llego: descansa y elige otro lugar
            e.espera = fw_random_float(0.5, 2.5)
            e.tx = fw_clamp(e.x + fw_random_float(-120, 120), 20, 620)
            e.ty = fw_clamp(e.y + fw_random_float(-90, 90), 40, 470)

    fw_camera_follow(x, y - 12, 6)
    fw_grid_draw(piso)
    if fw_is_mouse_down(FW_MOUSE_LEFT):
        fw_draw_circle(tx, ty, 4, fw_rgba(255, 255, 255, 120))
    fw_sort_begin()                                      # los pies mandan
    for e in esqueletos:
        fw_sort_depth(e.y)
        fw_anim_draw(e.anim, e.x - 12, e.y - 29, FW_FLIP_NONE)   # el espejo lo pone el animador
    fw_sort_depth(y)
    fw_anim_draw(heroe, x - 12, y - 29, FW_FLIP_NONE)
    fw_sort_end()

    # Brujula: hacia donde mira el heroe
    fw_camera_reset()
    fw_fill_circle(290, 150, 22, fw_rgba(0, 0, 0, 120))
    for d in range(8):
        color = fw_rgb(255, 220, 90) if d == fw_anim_direction(heroe) else fw_rgba(255, 255, 255, 70)
        fw_draw_line(290, 150, 290 + fw_dir_x(d * 45) * 18, 150 + fw_dir_y(d * 45) * 18, color)
    fw_draw_debug_text(f"Heroe mira {DIRECCION[fw_anim_direction(heroe)]}", 4, 4, FW_WHITE)
    espejo = " (espejado)" if fw_anim_flip(esqueletos[0].anim) else ""
    fw_draw_debug_text(f"Esqueleto: {DIRECCION[fw_anim_direction(esqueletos[0].anim)]}{espejo}", 4, 14, fw_rgb(230, 225, 200))
    fw_draw_debug_text("Click: ir  Der/Espacio: atacar", 4, 170, fw_rgb(220, 230, 210))
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
