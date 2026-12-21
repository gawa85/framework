"""Ejemplo 08 - Guardar el record

"Atrapa la estrella": hay que hacer click en la estrella la mayor cantidad
de veces posible en 15 segundos. El mejor puntaje se guarda en un archivo
y sobrevive a cerrar el juego.

  Click             atrapar la estrella
  Espacio / click   jugar otra ronda (al terminar)

Novedades: fw_save_path (carpeta del usuario para guardar datos),
fw_file_read_text / fw_file_write_text, fw_random_float.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

DURACION = 15.0         # segundos de cada ronda
RADIO = 10              # de la estrella, en pixeles logicos

archivo = ""            # donde se guarda el record
puntaje_record = 0      # el mejor puntaje de todas las partidas
estrella_x = 160.0
estrella_y = 90.0
restante = DURACION     # segundos que le quedan a la ronda
puntos = 0
jugando = True          # False: se muestra el resultado
nuevo_record = False    # la ultima ronda supero al record


def cargar_record():
    global archivo, puntaje_record
    # Windows: C:\Users\<usuario>\AppData\Roaming\fw-ejemplos\08_record\record.txt
    archivo = fw_save_path("fw-ejemplos", "08_record") + "record.txt"
    puntaje_record = 0
    if fw_file_exists(archivo):
        texto = fw_file_read_text(archivo).strip()
        if texto.isdigit():                 # si alguien lo rompio a mano, queda en 0
            puntaje_record = int(texto)


def guardar_record():
    fw_file_write_text(archivo, str(puntaje_record))


def empezar_ronda():
    global jugando, puntos, restante
    jugando = True
    puntos = 0
    restante = DURACION


def terminar_ronda():
    global jugando, nuevo_record, puntaje_record
    jugando = False
    nuevo_record = puntos > puntaje_record
    if nuevo_record:
        puntaje_record = puntos
        guardar_record()


def jugar_ronda(tiempo):
    global restante, puntos, estrella_x, estrella_y
    restante -= fw_delta()

    # RADIO + 2: el tamano mas grande que llega a tener al latir
    atrapada = (fw_was_mouse_pressed(FW_MOUSE_LEFT) and
                fw_circles_overlap(fw_mouse_x(), fw_mouse_y(), 0,
                                   estrella_x, estrella_y, RADIO + 2))
    if atrapada:
        puntos += 1
        estrella_x = fw_random_float(20, 300)       # salta a otro lugar
        estrella_y = fw_random_float(30, 160)
    if restante <= 0:
        terminar_ronda()

    radio = RADIO + 2 * math.sin(tiempo * 8)        # late
    fw_fill_circle(estrella_x, estrella_y, radio, FW_YELLOW)

    segundos = max(restante, 0)                     # sin negativos
    fw_draw_debug_text(f"Puntos: {puntos}   Tiempo: {segundos:.1f}", 4, 4, FW_WHITE)


def mostrar_resultado(tiempo):
    fw_draw_text_aligned(FW_NONE, "Fin de la ronda", 160, 60, FW_ALIGN_CENTER, FW_WHITE)
    fw_draw_text_aligned(FW_NONE, f"Puntos: {puntos}", 160, 80, FW_ALIGN_CENTER, FW_YELLOW)
    if nuevo_record:
        color = fw_hsv(tiempo * 200, 0.7, 1, 1)     # cambia rapido de color
        fw_draw_text_aligned(FW_NONE, "Nuevo record!", 160, 96, FW_ALIGN_CENTER, color)
    fw_draw_text_aligned(FW_NONE, "Espacio o click: otra vez", 160, 130, FW_ALIGN_CENTER, FW_GRAY)

    if fw_was_key_pressed(FW_KEY_SPACE) or fw_was_mouse_pressed(FW_MOUSE_LEFT):
        empezar_ronda()


if not fw_init("08 - Guardar el record", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(16, 20, 36))
fw_random_seed(int(fw_time() * 1000000))      # otro azar en cada partida
cargar_record()

while fw_frame():
    tiempo = fw_time()
    if jugando:
        jugar_ronda(tiempo)
    else:
        mostrar_resultado(tiempo)

    # el record se ve siempre, arriba a la derecha
    fw_draw_text_aligned(FW_NONE, f"Record: {puntaje_record}", 316, 4, FW_ALIGN_RIGHT, FW_ORANGE)

fw_shutdown()
