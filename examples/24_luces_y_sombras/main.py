"""Ejemplo 24 - Luces y sombras (mazmorra estilo rol de accion)
 - Cueva generada (fw_grid_cave). Esta oscuro: solo se ve lo iluminado.
 - Tu antorcha titila (ruido) y la linterna apunta al mouse (luz en cono).
   Las paredes se iluminan de frente y tiran sombra detras.
 - Braseros de colores por el mapa. Fantasmas que te persiguen SOLO si
   estas iluminado (fw_light_level): apaga la linterna para esconderte.
 - WASD: moverse. F: linterna. L: luces si/no. Q: sombras si/no. F1.
Novedades: fw_light_set_ambient, fw_light_add, fw_light_add_cone,
fw_light_add_occluder_grid, fw_light_draw, fw_light_level, fw_noise.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

CASILLA, BRASEROS, FANTASMAS = 16, 10, 6


def libre(x, y):
    return fw_grid_is(mapa, math.floor(x / CASILLA), math.floor(y / CASILLA), ".")


def lugar_libre():
    while True:
        x, y = fw_random_float(0, 60 * CASILLA), fw_random_float(0, 40 * CASILLA)
        if libre(x, y):
            return (math.floor(x / CASILLA) + 0.5) * CASILLA, (math.floor(y / CASILLA) + 0.5) * CASILLA


if not fw_init("24 - Luces y sombras", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(0, 0, 0))

mapa = fw_grid_create(60, 40, ord("#"))
fw_grid_set_cell_size(mapa, CASILLA, CASILLA)
fw_grid_cave(mapa, 11, 0.44, "#", ".", 5)
fw_grid_set_color(mapa, "#", fw_rgb(95, 85, 80))
fw_grid_set_color(mapa, ".", fw_rgb(150, 135, 110))
fw_random_seed(5)

px, py = lugar_libre()
braseros = []
for _ in range(BRASEROS):
    x, y = lugar_libre()
    braseros.append((x, y, fw_hsv(fw_random_float(0, 360), 0.6, 1, 1)))
fantasmas = [list(lugar_libre()) for _ in range(FANTASMAS)]
fw_camera_set_bounds(0, 0, 60 * CASILLA, 40 * CASILLA)
NOCHE = fw_rgb(18, 18, 32)
fw_light_set_ambient(NOCHE)
linterna = luces = sombras = True

while fw_frame():
    dt, t = fw_delta(), fw_time()
    if fw_was_key_pressed(FW_KEY_F): linterna = not linterna
    if fw_was_key_pressed(FW_KEY_L):
        luces = not luces
        fw_light_set_ambient(NOCHE if luces else FW_WHITE)
    if fw_was_key_pressed(FW_KEY_Q):
        sombras = not sombras
        fw_light_set_shadows(sombras)

    # Moverse sin atravesar paredes (cada eje por separado)
    vx, vy = fw_axis_x() * 70 * dt, fw_axis_y() * 70 * dt
    if libre(px + vx, py): px += vx
    if libre(px, py + vy): py += vy
    fw_camera_follow(px, py, 8)
    mx, my = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y()), fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y())
    apunta = fw_angle_to(px, py, mx, my)

    # Luces de este frame (y lo que tapa)
    fw_light_add_occluder_grid(mapa, "#")
    titila = 0.85 + 0.3 * fw_noise(t * 4, 0)
    fw_light_add(px, py, 90 * titila, fw_rgba(255, 190, 120, 230))
    if linterna:
        fw_light_add_cone(px, py, 230, fw_rgba(255, 255, 230, 255), apunta, 22)
    for i, (x, y, color) in enumerate(braseros):
        fw_light_add(x, y, 70 + 6 * fw_noise(t * 3, i), color)

    # Fantasmas: te persiguen si te ven iluminado
    luz = fw_light_level(px, py)
    for i, f in enumerate(fantasmas):
        te_ve = luz > 0.35 and fw_distance(f[0], f[1], px, py) < 220
        a = fw_angle_to(f[0], f[1], px, py) if te_ve else fw_noise(t * 0.3, i * 10) * 720
        v = (38 if te_ve else 15) * dt
        nx, ny = f[0] + fw_dir_x(a) * v, f[1] + fw_dir_y(a) * v
        if libre(nx, ny):
            f[0], f[1] = nx, ny

    # Dibujo del mundo
    fw_grid_draw(mapa)
    for i, (x, y, color) in enumerate(braseros):
        fw_fill_circle(x, y, 4, fw_rgb(60, 50, 40))
        fw_fill_circle(x, y - 2, 2.5 + fw_noise(t * 8, i), color)
    for x, y in fantasmas:
        color = fw_rgb(255, 120, 120) if luz > 0.35 and fw_distance(x, y, px, py) < 220 else fw_rgb(200, 220, 255)
        fw_fill_circle(x, y, 6, color)
        fw_fill_rect(x - 6, y, 12, 6, color)
    fw_fill_circle(px, py, 5, fw_rgb(240, 210, 80))
    fw_light_draw()                                  # oscurece todo lo dibujado

    # Interfaz: sin oscurecer
    fw_camera_reset()
    fw_draw_debug_text(f"Luz sobre vos {luz * 100:3.0f}%", 4, 4, FW_WHITE)
    fw_fill_rect(150, 5, 80 * luz, 6, fw_rgb(255, 120, 90) if luz > 0.35 else fw_rgb(120, 200, 120))
    fw_draw_rect(150, 5, 80, 6, FW_WHITE)
    fw_draw_debug_text("WASD  F: linterna  L: luces  Q: sombras", 4, 260, fw_rgb(200, 200, 210))
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
