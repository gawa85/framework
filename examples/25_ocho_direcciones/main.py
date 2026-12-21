"""Ejemplo 25 - Animaciones en 8 direcciones (estilo rol de accion)

Un heroe camina y ataca en 8 direcciones entre esqueletos que pasean.

  Click (o mantener)   caminar hasta ahi
  WASD                 caminar
  Click derecho        atacar hacia el mouse
  Espacio              atacar hacia el mouse

assets/heroe.png tiene una FILA POR DIRECCION (S, SO, O, NO, N, NE, E, SE);
columnas 0..3 caminar y 4..6 atacar (generada con generar_sprites.py).
assets/esqueleto.png tiene solo 5 filas (S, SO, O, NO, N): el lado derecho
se dibuja ESPEJANDO el izquierdo. Media hoja menos de dibujo. Se tapan
bien entre ellos porque se dibujan ordenados por los pies (fw_sort).

Novedades: fw_anim_set_directions, fw_anim_add_directional, fw_anim_face,
fw_anim_direction, fw_anim_flip.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

NUM_ESQUELETOS = 6
ANCHO_CUADRO = 24      # de cada cuadro de las hojas, en pixeles
ALTO_CUADRO = 32
VEL_HEROE = 80         # pixeles por segundo
VEL_ESQUELETO = 30
ANCHO_MUNDO = 640      # el piso, en pixeles
ALTO_MUNDO = 480

# Como las numera fw_anim_direction: 0 = este y sigue cada 45 grados.
NOMBRE_DIRECCION = ["E", "SE", "S", "SO", "O", "NO", "N", "NE"]


class Esqueleto:
    def __init__(self, hoja):
        self.x = fw_random_float(60, 580)
        self.destino_x = self.x
        self.y = fw_random_float(60, 420)
        self.destino_y = self.y
        self.espera = fw_random_float(0, 2)     # segundos que le quedan de descanso
        self.anim = fw_anim_create(hoja, ANCHO_CUADRO, ALTO_CUADRO)
        fw_anim_set_directions(self.anim, "S,SO,O,NO,N")   # el resto, espejado
        fw_anim_add_directional(self.anim, "quieto", 0, 0, 1, 1, True)
        fw_anim_add_directional(self.anim, "caminar", 0, 0, 4, 6, True)


heroe = 0
heroe_x, heroe_y = 320.0, 240.0
destino_x, destino_y = 320.0, 240.0     # a donde camina el heroe
esqueletos = []
piso = 0


def crear_heroe(hoja):
    global heroe
    heroe = fw_anim_create(hoja, ANCHO_CUADRO, ALTO_CUADRO)
    fw_anim_set_directions(heroe, "S,SO,O,NO,N,NE,E,SE")   # una fila por direccion
    fw_anim_add_directional(heroe, "quieto", 0, 0, 1, 1, True)
    fw_anim_add_directional(heroe, "caminar", 0, 0, 4, 9, True)
    fw_anim_add_directional(heroe, "atacar", 0, 4, 3, 14, False)
    fw_anim_play(heroe, "quieto")


def crear_esqueletos(hoja):
    for _ in range(NUM_ESQUELETOS):
        esqueletos.append(Esqueleto(hoja))


def crear_piso():
    """Piso a cuadros con una grilla de dos colores."""
    global piso
    piso = fw_grid_create(40, 30, ord("."))
    fw_grid_set_cell_size(piso, 16, 16)
    for f in range(30):
        for c in range(40):
            if (c + f) % 2:
                fw_grid_set(piso, c, f, ord(","))
    fw_grid_set_color(piso, ".", fw_rgb(86, 110, 70))
    fw_grid_set_color(piso, ",", fw_rgb(80, 102, 64))


def esta_atacando():
    """Un ataque empezado no se corta: hasta que termina, no camina ni ataca."""
    return fw_anim_current(heroe) == "atacar" and not fw_anim_finished(heroe)


def atacar(mouse_x, mouse_y):
    global destino_x, destino_y
    fw_anim_face(heroe, mouse_x - heroe_x, mouse_y - heroe_y)   # hacia el mouse
    fw_anim_play(heroe, "atacar")
    fw_anim_restart(heroe)
    destino_x = heroe_x                    # al terminar, se queda donde esta
    destino_y = heroe_y


def caminar_heroe(mouse_x, mouse_y, dt):
    """Con el mouse apretado va hacia el mouse; con WASD, hacia donde apunten las
    teclas. Siempre mira hacia donde camina."""
    global heroe_x, heroe_y, destino_x, destino_y
    if fw_is_mouse_down(FW_MOUSE_LEFT):
        destino_x = mouse_x
        destino_y = mouse_y
    eje_x = fw_axis_x()
    eje_y = fw_axis_y()
    if eje_x != 0 or eje_y != 0:
        destino_x = heroe_x + eje_x * 20
        destino_y = heroe_y + eje_y * 20

    paso = VEL_HEROE * dt
    nueva_x = fw_move_towards_x(heroe_x, heroe_y, destino_x, destino_y, paso)
    nueva_y = fw_move_towards_y(heroe_x, heroe_y, destino_x, destino_y, paso)
    fw_anim_face(heroe, nueva_x - heroe_x, nueva_y - heroe_y)
    if nueva_x != heroe_x or nueva_y != heroe_y:
        fw_anim_play(heroe, "caminar")
    else:
        fw_anim_play(heroe, "quieto")
    heroe_x = fw_clamp(nueva_x, 12, 628)   # sin salirse del piso
    heroe_y = fw_clamp(nueva_y, 30, 476)


def mover_esqueleto(esqueleto, dt):
    """Descansa un rato, camina hasta su destino y elige otro lugar cerca."""
    esqueleto.espera -= dt
    if esqueleto.espera > 0:
        fw_anim_play(esqueleto.anim, "quieto")
        return
    x = esqueleto.x
    y = esqueleto.y
    paso = VEL_ESQUELETO * dt
    nueva_x = fw_move_towards_x(x, y, esqueleto.destino_x, esqueleto.destino_y, paso)
    nueva_y = fw_move_towards_y(x, y, esqueleto.destino_x, esqueleto.destino_y, paso)
    fw_anim_face(esqueleto.anim, nueva_x - x, nueva_y - y)
    fw_anim_play(esqueleto.anim, "caminar")
    esqueleto.x = nueva_x
    esqueleto.y = nueva_y

    llego = nueva_x == esqueleto.destino_x and nueva_y == esqueleto.destino_y
    if llego:
        esqueleto.espera = fw_random_float(0.5, 2.5)
        esqueleto.destino_x = fw_clamp(nueva_x + fw_random_float(-120, 120), 20, 620)
        esqueleto.destino_y = fw_clamp(nueva_y + fw_random_float(-90, 90), 40, 470)


def dibujar_personajes():
    """Ordenados por los pies (la y): el que esta mas abajo tapa al de arriba."""
    fw_sort_begin()
    for esqueleto in esqueletos:
        x = esqueleto.x
        y = esqueleto.y
        fw_sort_depth(y)
        # sin FW_FLIP: el espejo de los esqueletos lo pone el animador
        fw_anim_draw(esqueleto.anim, x - 12, y - 29, FW_FLIP_NONE)
    fw_sort_depth(heroe_y)
    fw_anim_draw(heroe, heroe_x - 12, heroe_y - 29, FW_FLIP_NONE)
    fw_sort_end()


def dibujar_brujula():
    """Las 8 direcciones, con la que mira el heroe resaltada."""
    fw_fill_circle(290, 150, 22, fw_rgba(0, 0, 0, 120))
    for d in range(8):
        angulo = d * 45
        punta_x = 290 + fw_dir_x(angulo) * 18
        punta_y = 150 + fw_dir_y(angulo) * 18
        color = fw_rgba(255, 255, 255, 70)
        if d == fw_anim_direction(heroe):
            color = fw_rgb(255, 220, 90)
        fw_draw_line(290, 150, punta_x, punta_y, color)


def dibujar_interfaz():
    dibujar_brujula()

    fw_draw_debug_text(f"Heroe mira {NOMBRE_DIRECCION[fw_anim_direction(heroe)]}", 4, 4, FW_WHITE)

    primero = esqueletos[0].anim
    espejo = ""
    if fw_anim_flip(primero):
        espejo = " (espejado)"
    fw_draw_debug_text(f"Esqueleto: {NOMBRE_DIRECCION[fw_anim_direction(primero)]}{espejo}",
                       4, 14, fw_rgb(230, 225, 200))
    fw_draw_debug_text("Click: ir  Der/Espacio: atacar", 4, 170, fw_rgb(220, 230, 210))


if not fw_init("25 - Ocho direcciones", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)

hoja_heroe = fw_texture_load("assets/heroe.png")
hoja_esqueleto = fw_texture_load("assets/esqueleto.png")
if not hoja_heroe or not hoja_esqueleto:
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
crear_heroe(hoja_heroe)
crear_esqueletos(hoja_esqueleto)
crear_piso()
fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO)

while fw_frame():
    dt = fw_delta()
    mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y())
    mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y())

    # entrada
    quiere_atacar = fw_was_mouse_pressed(FW_MOUSE_RIGHT) or fw_was_key_pressed(FW_KEY_SPACE)
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # logica
    if not esta_atacando():
        if quiere_atacar:
            atacar(mouse_x, mouse_y)
        else:
            caminar_heroe(mouse_x, mouse_y, dt)
    for esqueleto in esqueletos:
        mover_esqueleto(esqueleto, dt)

    # dibujo
    fw_camera_follow(heroe_x, heroe_y - 12, 6)
    fw_grid_draw(piso)
    if fw_is_mouse_down(FW_MOUSE_LEFT):
        fw_draw_circle(destino_x, destino_y, 4, fw_rgba(255, 255, 255, 120))
    dibujar_personajes()

    # interfaz
    fw_camera_reset()
    dibujar_interfaz()

fw_shutdown()
