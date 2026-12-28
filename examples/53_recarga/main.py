"""Ejemplo 53 - Cambiar el arte y los datos sin cerrar el juego

Con el ejemplo abierto, edita assets/caballero.png con cualquier editor
de imagenes y guarda: el dibujo cambia en pantalla. Lo mismo con
assets/escena.json (el color de fondo, el titulo y las cajas): el juego
se entera y lo vuelve a leer. Ideal mientras se hace el juego; para la
version final se apaga.

  H          prender / apagar la recarga sola
  R          mirar ya si algo cambio
  Esc        salir

Novedades: fw_hotreload_enable, fw_hotreload_enabled,
fw_hotreload_set_interval, fw_hotreload_check, fw_hotreload_count,
fw_hotreload_last, fw_watch_file, fw_watch_changed, fw_watch_forget.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 640
ALTO_PANTALLA = 360
ESCENA = "assets/escena.json"
ZOOM = 3

escena = 0               # lo que se lee de escena.json


def color_de(camino):
    rgb = [int(fw_data_get_number(escena, "%s[%d]" % (camino, i), 255)) for i in range(3)]
    return fw_rgb(rgb[0], rgb[1], rgb[2])


def leer_escena():
    """Si el archivo esta mal escrito se queda la escena de antes."""
    global escena
    nueva = fw_data_load(ESCENA)
    if not nueva:
        fw_log(FW_LOG_WARN, fw_last_error())
        return
    if escena:
        fw_data_free(escena)
    escena = nueva


def dibujar_cajas():
    for i in range(fw_data_count(escena, "cajas")):
        camino = "cajas[%d]" % i
        x = fw_data_get_number(escena, camino + ".x", 0)
        y = fw_data_get_number(escena, camino + ".y", 0)
        ancho = fw_data_get_number(escena, camino + ".ancho", 10)
        alto = fw_data_get_number(escena, camino + ".alto", 10)
        fw_fill_rect(x, y, ancho, alto, color_de(camino + ".color"))


def dibujar_estado():
    gris = fw_rgb(150, 150, 160)
    linea = "Recarga sola: %s   (H)" % ("si" if fw_hotreload_enabled() else "no")
    fw_draw_text(letra, linea, 40, 290, FW_WHITE)
    ultimo = fw_hotreload_last() or "-"
    linea = "Recargas: %d   ultimo: %s" % (fw_hotreload_count(), ultimo)
    fw_draw_text(letra, linea, 40, 312, gris)
    fw_draw_text(letra, "R: mirar ya   Esc: salir", 40, 334, gris)


if not fw_init("53 - Recarga en caliente", ANCHO_PANTALLA, ALTO_PANTALLA, 0):
    sys.exit(1)
letra = fw_font_load("assets/DejaVuSans.ttf", 16)
caballero = fw_texture_load("assets/caballero.png")   # las texturas se vigilan solas
leer_escena()
fw_watch_file(ESCENA)                                  # los datos del juego, a mano
fw_hotreload_set_interval(0.5)
fw_hotreload_enable(True)

while fw_frame():
    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_H):
        fw_hotreload_enable(not fw_hotreload_enabled())
    if fw_was_key_pressed(FW_KEY_R):
        fw_hotreload_check()
    if fw_watch_changed(ESCENA):
        leer_escena()

    # dibujo
    fw_clear(color_de("fondo"))
    fw_draw_text(letra, fw_data_get_text(escena, "titulo", ""), 40, 30, FW_WHITE)
    ancho = fw_texture_width(caballero) * ZOOM
    alto = fw_texture_height(caballero) * ZOOM
    fw_draw_texture_ex(caballero, 0, 0, fw_texture_width(caballero),
                       fw_texture_height(caballero), 40, 80, ancho, alto,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE)
    dibujar_cajas()
    dibujar_estado()

fw_watch_forget(ESCENA)
fw_data_free(escena)
fw_shutdown()
