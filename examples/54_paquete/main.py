"""Ejemplo 54 - Todos los recursos en un solo archivo

La primera vez arma datos.pak con la carpeta assets/ entera (imagen,
fuente, sonido y datos). Despues lo monta y carga todo con las rutas de
siempre: el motor busca primero en el paquete. Para repartir el juego
alcanza con el programa y datos.pak, sin la carpeta assets/.

  Espacio    sonido (sale del paquete)
  M          montar / desmontar el paquete
  P          armar el paquete de nuevo
  Esc        salir

Novedades: fw_pack_build, fw_pack_mount, fw_pack_unmount,
fw_pack_unmount_all, fw_pack_count, fw_pack_files, fw_pack_has.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 640
ALTO_PANTALLA = 360
PAQUETE = "datos.pak"

RECURSOS = [
    "assets/caballero.png",
    "assets/DejaVuSans.ttf",
    "assets/moneda.wav",
    "assets/nivel.json",
]

aviso = ""


def armar_paquete():
    global aviso
    archivos = fw_pack_build("assets", PAQUETE)
    if archivos < 0:
        aviso = "No se pudo armar: %s" % fw_last_error()
    else:
        aviso = "%s armado con %d archivos" % (PAQUETE, archivos)


def cambiar_montado():
    global aviso
    if fw_pack_count() > 0:
        fw_pack_unmount(PAQUETE)
        aviso = "Desmontado: lo que se cargue sale del disco"
    elif fw_pack_mount(PAQUETE):
        aviso = "Montado: %d archivos" % fw_pack_files()


def dibujar_origenes():
    """Cada recurso y de donde saldria si se cargara ahora."""
    for i, recurso in enumerate(RECURSOS):
        en_paquete = fw_pack_has(recurso)
        color = fw_rgb(120, 220, 140) if en_paquete else fw_rgb(200, 160, 120)
        y = 90 + i * 24
        fw_draw_text(letra, recurso, 300, y, color)
        fw_draw_text(letra, "paquete" if en_paquete else "disco", 520, y, color)


if not fw_init("54 - Paquete de recursos", ANCHO_PANTALLA, ALTO_PANTALLA, 0):
    sys.exit(1)
if not fw_file_exists(PAQUETE):
    armar_paquete()
fw_pack_mount(PAQUETE)

# con el paquete montado, todo esto sale de ahi (mismas rutas de siempre)
letra = fw_font_load("assets/DejaVuSans.ttf", 16)
caballero = fw_texture_load("assets/caballero.png")
moneda = fw_sound_load("assets/moneda.wav")
nivel = fw_data_load("assets/nivel.json")
color_moneda = fw_rgb(240, 200, 60)
if nivel:
    color_moneda = fw_rgb(int(fw_data_get_number(nivel, "color[0]", 240)),
                          int(fw_data_get_number(nivel, "color[1]", 200)),
                          int(fw_data_get_number(nivel, "color[2]", 60)))

while fw_frame():
    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_SPACE):
        fw_sound_play(moneda)
    if fw_was_key_pressed(FW_KEY_M):
        cambiar_montado()
    if fw_was_key_pressed(FW_KEY_P):
        fw_pack_unmount(PAQUETE)
        armar_paquete()
        fw_pack_mount(PAQUETE)

    # dibujo
    fw_clear(fw_rgb(24, 26, 34))
    fw_draw_text(letra, fw_data_get_text(nivel, "titulo", "?"), 40, 30, FW_WHITE)
    fw_draw_texture_ex(caballero, 0, 0, 16, 28, 60, 90, 64, 112, 0, 0, 0, FW_FLIP_NONE,
                       FW_WHITE)
    monedas = int(fw_data_get_number(nivel, "monedas", 0))
    for i in range(monedas):
        fw_fill_circle(70 + i * 30, 240, 10, color_moneda)
    dibujar_origenes()
    fw_draw_text(letra, "Paquetes montados: %d" % fw_pack_count(), 300, 200, FW_WHITE)
    fw_draw_text(letra, aviso, 40, 290, fw_rgb(255, 230, 160))
    fw_draw_text(letra, "Espacio sonido   M montar   P armar   Esc salir", 40, 330,
                 fw_rgb(130, 130, 140))

fw_data_free(nivel)
fw_pack_unmount_all()
fw_shutdown()
