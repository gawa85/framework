"""Ejemplo 38 - Hojas de sprites de Aseprite

Un caballero camina y prueba la espada contra unos munecos de paja, en
una sala isometrica con antorchas. Todo el arte viene de Aseprite.

  Flechas / WASD   caminar
  Espacio          atacar
  H                ver el origen y la zona de golpe
  Esc              salir

assets/caballero.json es lo que exporta Aseprite (Archivo > Exportar hoja
de sprites, con "Etiquetas" y "Slices"). Cada etiqueta es una animacion
con sus tiempos por cuadro. Las que terminan en _S, _SO, _O, _NO o _N
forman una sola animacion de 5 direcciones: el lado derecho se espeja.
El slice "golpe" marca la punta de la espada solo en el cuadro que
lastima: el codigo no sabe nada de cuadros ni de pixeles de la hoja.
(assets/generar_assets.py dibuja las hojas en el mismo formato.)

Novedades: fw_anim_load_aseprite, fw_anim_copy, fw_iso_draw_anim,
fw_anim_slice_has, fw_anim_slice_x, fw_anim_slice_y, fw_anim_slice_w,
fw_anim_slice_h, fw_anim_frame_changed, fw_anim_frame_index.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

LADO_SALA = 10          # casillas por lado
NUM_MUNECOS = 3
NUM_ANTORCHAS = 4
VELOCIDAD = 70          # pixeles por segundo, en pantalla
TIEMPO_SACUDIDA = 0.3   # segundos que tiembla un muneco golpeado
ANCHO_MUNECO = 14       # lo que ocupa en pantalla, en pixeles
ALTO_MUNECO = 26


class Muneco:
    def __init__(self, col, fila):
        self.col = col
        self.fila = fila
        self.sacudida = 0.0      # segundos que le quedan temblando
        self.golpes = 0


caballero = 0
caballero_x, caballero_y = 0.0, 0.0     # los pies, en pixeles del mundo
antorchas = []
munecos = []
ver_ayuda = False                       # H: origen y zona de golpe


def crear_antorchas(antorcha):
    """Las antorchas son copias: comparten imagen y cuadros, cada una con su tiempo."""
    for i in range(NUM_ANTORCHAS):
        copia = fw_anim_copy(antorcha)
        fw_anim_play(copia, "arder")
        fw_anim_set_speed(copia, 0.8 + 0.15 * i)   # que no titilen juntas
        antorchas.append(copia)


def crear_munecos():
    for i in range(NUM_MUNECOS):
        munecos.append(Muneco(3.0 + 2.0 * i, 3.0))


def esta_atacando():
    """Un ataque empezado no se corta: hasta que termina, no camina."""
    return fw_anim_current(caballero) == "atacar" and not fw_anim_finished(caballero)


def caminar(dt):
    """Se mueve en pantalla y el animador elige la direccion (y el espejo)."""
    global caballero_x, caballero_y
    eje_x = fw_axis_x()
    eje_y = fw_axis_y()
    if eje_x == 0 and eje_y == 0:
        fw_anim_play(caballero, "quieto")
        return
    fw_anim_face(caballero, eje_x, eje_y)
    fw_anim_play(caballero, "caminar")
    nueva_x = caballero_x + eje_x * VELOCIDAD * dt
    nueva_y = caballero_y + eje_y * VELOCIDAD * dt
    col = fw_iso_col_at(nueva_x, nueva_y)
    fila = fw_iso_row_at(nueva_x, nueva_y)
    adentro = 0.3 < col < LADO_SALA - 0.3 and 0.3 < fila < LADO_SALA - 0.3
    if adentro:
        caballero_x = nueva_x
        caballero_y = nueva_y


def revisar_golpe():
    """El golpe cuenta una sola vez: cuando empieza el cuadro que tiene "golpe"."""
    if not fw_anim_frame_changed(caballero) or not fw_anim_slice_has(caballero, "golpe"):
        return
    golpe_x = caballero_x + fw_anim_slice_x(caballero, "golpe")
    golpe_y = caballero_y + fw_anim_slice_y(caballero, "golpe")
    golpe_ancho = fw_anim_slice_w(caballero, "golpe")
    golpe_alto = fw_anim_slice_h(caballero, "golpe")
    for muneco in munecos:
        pies_x = fw_iso_to_world_x(muneco.col, muneco.fila, 0)
        pies_y = fw_iso_to_world_y(muneco.col, muneco.fila, 0)
        toca = fw_rects_overlap(golpe_x, golpe_y, golpe_ancho, golpe_alto,
                                pies_x - ANCHO_MUNECO / 2, pies_y - ALTO_MUNECO,
                                ANCHO_MUNECO, ALTO_MUNECO)
        if toca:
            muneco.sacudida = TIEMPO_SACUDIDA
            muneco.golpes += 1


def actualizar_munecos(dt):
    for muneco in munecos:
        if muneco.sacudida > 0:
            muneco.sacudida -= dt


def dibujar_sala():
    """Piso a cuadros y paredes al fondo, con dos antorchas en cada pared."""
    for fila in range(LADO_SALA):
        for col in range(LADO_SALA):
            color = fw_rgb(92, 84, 76)
            if (col + fila) % 2:
                color = fw_rgb(84, 76, 70)
            fw_iso_draw_diamond(col, fila, 0, color, True)
    for i in range(LADO_SALA):
        fw_iso_draw_box(i, -1, 0, 1, 30, fw_rgb(70, 64, 80))
        fw_iso_draw_box(-1, i, 0, 1, 30, fw_rgb(62, 56, 72))
    fw_iso_draw_anim(antorchas[0], 3, 0, 12, FW_FLIP_NONE)
    fw_iso_draw_anim(antorchas[1], 7, 0, 12, FW_FLIP_NONE)
    fw_iso_draw_anim(antorchas[2], 0, 3, 12, FW_FLIP_NONE)
    fw_iso_draw_anim(antorchas[3], 0, 7, 12, FW_FLIP_NONE)


def dibujar_munecos():
    """Los munecos son cajas de color; el golpeado tiembla y se pone rojo."""
    for muneco in munecos:
        temblor = 0
        color = fw_rgb(200, 170, 90)
        if muneco.sacudida > 0:
            temblor = fw_random_float(-0.05, 0.05)
            color = fw_rgb(230, 90, 70)
        fw_iso_draw_box(muneco.col - 0.5 + temblor, muneco.fila - 0.5, 0, 0.4, 24, color)


def dibujar_caballero():
    """El caballero, ordenado con todo lo demas por la profundidad de sus pies."""
    col = fw_iso_col_at(caballero_x, caballero_y)
    fila = fw_iso_row_at(caballero_x, caballero_y)
    fw_iso_draw_anim(caballero, col - 0.5, fila - 0.5, 0, FW_FLIP_NONE)


def dibujar_ayuda():
    fw_draw_circle(caballero_x, caballero_y, 2, fw_rgb(90, 200, 255))
    if fw_anim_slice_has(caballero, "golpe"):
        x = caballero_x + fw_anim_slice_x(caballero, "golpe")
        y = caballero_y + fw_anim_slice_y(caballero, "golpe")
        ancho = fw_anim_slice_w(caballero, "golpe")
        alto = fw_anim_slice_h(caballero, "golpe")
        fw_draw_rect(x, y, ancho, alto, fw_rgb(255, 60, 60))


def dibujar_interfaz():
    animacion = fw_anim_current(caballero)
    cuadro = fw_anim_frame_index(caballero)
    fw_draw_debug_text(f"Animacion: {animacion}  cuadro {cuadro}", 4, 4, FW_WHITE)
    for i, muneco in enumerate(munecos):
        fw_draw_debug_text(f"Muneco {i + 1}: {muneco.golpes} golpes", 4, 16 + 10 * i,
                           fw_rgb(230, 210, 150))
    fw_draw_debug_text("Espacio: atacar  H: ver golpe", 4, 170, fw_rgb(220, 220, 230))


if not fw_init("38 - Hojas de Aseprite", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_iso_setup(32, 16)

caballero = fw_anim_load_aseprite("assets/caballero.json")
antorcha = fw_anim_load_aseprite("assets/antorcha.json")
if not caballero or not antorcha:
    print("Faltan las hojas:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
crear_antorchas(antorcha)
crear_munecos()
caballero_x = fw_iso_to_world_x(5, 7, 0)
caballero_y = fw_iso_to_world_y(5, 7, 0)
fw_anim_play(caballero, "quieto")

while fw_frame():
    dt = fw_delta()

    # entrada
    if fw_was_key_pressed(FW_KEY_H):
        ver_ayuda = not ver_ayuda
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    quiere_atacar = fw_was_key_pressed(FW_KEY_SPACE)

    # logica
    if not esta_atacando():
        if quiere_atacar:
            fw_anim_play(caballero, "atacar")
            fw_anim_restart(caballero)
        else:
            caminar(dt)
    revisar_golpe()
    actualizar_munecos(dt)

    # dibujo
    fw_clear(fw_rgb(24, 20, 28))
    fw_camera_follow(caballero_x, caballero_y - 16, 6)
    dibujar_sala()
    dibujar_munecos()
    dibujar_caballero()
    fw_iso_flush()
    if ver_ayuda:
        dibujar_ayuda()

    # interfaz
    fw_camera_reset()
    dibujar_interfaz()

fw_shutdown()
