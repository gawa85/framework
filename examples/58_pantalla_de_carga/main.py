"""Ejemplo 58 - Pantalla de carga

El juego anota todo lo que necesita (imagenes, sonidos, musica, una
letra) y un paso propio: generar el mapa. El motor lo carga de a poco,
unos milisegundos por frame, y mientras tanto se ve la pantalla de carga
con su barra. El mapa se genera de a unas filas por frame, asi la barra
sigue moviendose. Al terminar se muestra lo cargado.

  Espacio   campana            M   musica
  R         cargar todo otra vez
  Esc       salir

Novedades: fw_loader_add, fw_loader_add_font, fw_loader_add_step,
fw_loader_start, fw_loader_clear, fw_loader_set_budget,
fw_loader_set_min_time, fw_loader_loading, fw_loader_done,
fw_loader_progress, fw_loader_count, fw_loader_loaded,
fw_loader_current, fw_loader_failed, fw_loader_failed_path,
fw_loader_step_pending, fw_loader_step_done, fw_loader_texture,
fw_loader_sound, fw_loader_music, fw_loader_font, fw_loader_draw.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 640
ALTO = 360
COLUMNAS = 80
FILAS = 36
FILAS_POR_FRAME = 2
PASO_MAPA = "generar el mapa"

IMAGENES = [
    "assets/caballero.png", "assets/esqueleto.png", "assets/moneda.png",
    "assets/slime.png", "assets/mazmorra.png", "assets/no_existe.png",
]

alturas = [[0.0] * COLUMNAS for _ in range(FILAS)]
filas_hechas = 0
listo = False
letra = FW_NONE
campana = FW_NONE
musica = FW_NONE


def pedir_todo():
    global filas_hechas, listo
    fw_loader_clear()
    for ruta in IMAGENES:
        fw_loader_add(FW_LOAD_TEXTURE, ruta)
    fw_loader_add(FW_LOAD_SOUND, "assets/campana.wav")
    fw_loader_add(FW_LOAD_SOUND, "assets/paso.wav")
    fw_loader_add(FW_LOAD_MUSIC, "assets/musica_calma.wav")
    fw_loader_add_font("assets/DejaVuSans.ttf", 14)
    fw_loader_add_step(PASO_MAPA)
    fw_loader_set_min_time(1.5)       # que se llegue a ver
    fw_loader_start()
    filas_hechas = 0
    listo = False


def generar_mapa():
    """El paso propio: unas filas por frame, y avisa al terminar."""
    global filas_hechas
    for _ in range(FILAS_POR_FRAME):
        if filas_hechas == FILAS:
            break
        for col in range(COLUMNAS):
            alturas[filas_hechas][col] = fw_noise_fractal(col * 0.08, filas_hechas * 0.08, 4)
        filas_hechas += 1
    if filas_hechas == FILAS:
        fw_loader_step_done()


def tomar_lo_cargado():
    """Ya cargado: se busca cada cosa por su ruta."""
    global letra, campana, musica, listo
    letra = fw_loader_font("assets/DejaVuSans.ttf", 14)
    campana = fw_loader_sound("assets/campana.wav")
    musica = fw_loader_music("assets/musica_calma.wav")
    listo = True


def dibujar_mapa():
    lado = ANCHO / COLUMNAS
    for fila in range(FILAS):
        for col in range(COLUMNAS):
            altura = alturas[fila][col]
            color = fw_rgb(30, 60, 120)
            if altura > 0.45:
                color = fw_rgb(70, 110, 50)
            if altura > 0.6:
                color = fw_rgb(110, 100, 80)
            fw_fill_rect(col * lado, fila * 10, lado, 10, color)


def dibujar_entera(imagen, x, y):
    """La imagen entera dentro de un cuadro de 64x64, sin deformarla."""
    ancho = fw_texture_width(imagen)
    alto = fw_texture_height(imagen)
    escala = 64 / max(ancho, alto)
    w = ancho * escala
    h = alto * escala
    fw_draw_texture_ex(imagen, 0, 0, ancho, alto, x + (64 - w) / 2, y + (64 - h) / 2, w, h,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE)


def dibujar_lo_cargado():
    fw_clear(FW_BLACK)
    dibujar_mapa()
    for i, ruta in enumerate(IMAGENES):
        imagen = fw_loader_texture(ruta)
        x = 30.0 + i * 100.0
        fw_fill_rect(x - 4, 96, 72, 72, fw_rgba(0, 0, 0, 150))
        if imagen != FW_NONE:
            dibujar_entera(imagen, x, 100)
        else:
            fw_draw_text(letra, "falta", x + 12, 124, fw_rgb(230, 90, 80))
    linea = "cargados: %d   fallaron: %d (%s)" % (fw_loader_loaded(), fw_loader_failed(),
                                                 fw_loader_failed_path(0))
    fw_draw_text(letra, linea, 20, 20, FW_WHITE)
    fw_draw_text(letra, "Espacio campana   M musica   R cargar otra vez", 20, 330, FW_WHITE)


if not fw_init("58 - Pantalla de carga", ANCHO, ALTO, 0):
    sys.exit(1)
letra_carga = fw_font_load("assets/DejaVuSans.ttf", 18)   # la de la pantalla, enseguida
fw_loader_set_budget(4)
pedir_todo()

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    if fw_loader_loading():
        if fw_loader_step_pending(PASO_MAPA):
            generar_mapa()
        fw_loader_draw(letra_carga, "Cargando la cripta...")
        continue
    if not listo:
        tomar_lo_cargado()

    if fw_was_key_pressed(FW_KEY_SPACE):
        fw_sound_play(campana)
    if fw_was_key_pressed(FW_KEY_M):
        fw_music_play(musica, True, 0.5)
    if fw_was_key_pressed(FW_KEY_R):
        pedir_todo()
    dibujar_lo_cargado()

fw_shutdown()
