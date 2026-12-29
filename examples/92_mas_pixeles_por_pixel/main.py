"""Ejemplo 92 - Mas pixeles por pixel

El juego mide 320x180, pero cada pixel logico puede tener 1, 2, 3 o 4
pixeles de verdad por lado. Las cuentas no cambian; lo que se dibuja a
medio pixel (el damero fino, la pelota que avanza un cuarto de pixel por
cuadro) se ve recien con mas detalle. Asi una figura dibujada al doble,
a escala 0.5, se ve con todo su detalle.

  1 2 3 4    pixeles de verdad por pixel logico
  Espacio    frenar la pelota (se puede cambiar en Opciones > Teclas)
  Esc        opciones: ventana, resolucion y teclas

Novedades: fw_set_pixel_detail, fw_pixel_detail, fw_window_display_width,
fw_window_display_height.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180
LADO_DAMERO = 32        # cuadritos de medio pixel por lado
RECORRIDO = 480         # cuadros que tarda la pelota en cruzar

cuadro = 0              # cuadros que lleva andando la pelota
en_opciones = False     # el menu de opciones esta abierto


def zoom_que_entra():
    """La ventana mas grande que entra en el monitor (de a 320x180)"""
    ancho_monitor = fw_window_display_width()
    alto_monitor = fw_window_display_height()
    if ancho_monitor <= 0:
        return 4
    zoom = 1
    while (zoom + 1) * ANCHO <= ancho_monitor and (zoom + 1) * ALTO <= alto_monitor:
        zoom += 1
    return zoom


def preparar_controles():
    fw_action_bind_key("frenar", FW_KEY_SPACE)
    fw_action_bind_pad("frenar", FW_PAD_A)
    fw_savegame_set_folder(fw_save_path("fw-ejemplos", "92_mas_pixeles_por_pixel"))
    fw_options_add_action("frenar", "Frenar la pelota")
    fw_options_load()


def teclas():
    global en_opciones
    if fw_was_key_pressed(FW_KEY_1):      fw_set_pixel_detail(1)
    if fw_was_key_pressed(FW_KEY_2):      fw_set_pixel_detail(2)
    if fw_was_key_pressed(FW_KEY_3):      fw_set_pixel_detail(3)
    if fw_was_key_pressed(FW_KEY_4):      fw_set_pixel_detail(4)
    if fw_was_key_pressed(FW_KEY_ESCAPE): en_opciones = True


def dibujar_damero(x, y):
    """Cuadritos de medio pixel: con un pixel de verdad por pixel logico no entran"""
    fw_fill_rect(x - 2, y - 2, LADO_DAMERO // 2 + 4, LADO_DAMERO // 2 + 4, fw_rgb(40, 40, 52))
    for fila in range(LADO_DAMERO):
        for col in range(LADO_DAMERO):
            if (fila + col) % 2 == 0:
                fw_fill_rect(x + col * 0.5, y + fila * 0.5, 0.5, 0.5, fw_rgb(220, 210, 180))


def dibujar_rampa(x, y):
    """Una escalera de medio pixel de alto por escalon"""
    for paso in range(40):
        fw_fill_rect(x + paso, y - paso * 0.5, 1, 0.5, fw_rgb(150, 200, 230))


def dibujar_pelota():
    """La pelota avanza un cuarto de pixel por cuadro"""
    x = 40 + (cuadro % RECORRIDO) * 0.25
    fw_fill_rect(x, 140, 3, 3, fw_rgb(240, 120, 80))
    fw_draw_line(40, 146, 40 + RECORRIDO * 0.25, 146, fw_rgb(70, 70, 90))


def dibujar_interfaz():
    detalle = fw_pixel_detail()
    texto = f"Detalle {detalle}: se dibuja en {ANCHO * detalle}x{ALTO * detalle}"
    fw_draw_debug_text(texto, 8, 8, fw_rgb(220, 220, 230))
    fw_draw_debug_text("1-4 detalle Espacio frena Esc opciones", 8, ALTO - 14,
                       fw_rgb(130, 130, 150))


def main():
    global cuadro, en_opciones
    if not fw_init("92 - Mas pixeles por pixel", ANCHO * 4, ALTO * 4, FW_INIT_RESIZABLE):
        return 1
    zoom = zoom_que_entra()
    fw_window_set_size(ANCHO * zoom, ALTO * zoom)
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
    preparar_controles()

    while fw_frame():
        # menu
        if en_opciones:
            fw_clear(fw_rgb(16, 16, 22))
            if fw_options_menu("Opciones"):
                en_opciones = False
            continue

        # entrada
        teclas()

        # logica
        if not fw_action_down("frenar"):
            cuadro += 1

        # dibujo
        fw_clear(fw_rgb(16, 16, 22))
        dibujar_damero(40, 40)
        dibujar_rampa(120, 100)
        dibujar_pelota()

        # interfaz
        dibujar_interfaz()

    fw_shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
