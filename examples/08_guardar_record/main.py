"""Ejemplo 08 - Guardar el record
"Atrapa la estrella": hace click en la estrella la mayor cantidad de
veces posible en 15 segundos. El mejor puntaje se guarda en un archivo
y sobrevive a cerrar el juego.
Novedades: fw_save_path (carpeta del usuario para guardar datos),
fw_file_read_text / fw_file_write_text, fw_random_float.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

DURACION = 15.0

if not fw_init("08 - Guardar el record", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)

fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(16, 20, 36))
fw_random_seed(int(fw_time() * 1000000))

# Windows: C:\Users\<usuario>\AppData\Roaming\fw-ejemplos\08_record\record.txt
archivo = fw_save_path("fw-ejemplos", "08_record") + "record.txt"
record = int(fw_file_read_text(archivo) or 0) if fw_file_exists(archivo) else 0

sx, sy, radio = 160.0, 90.0, 10
restante = DURACION
puntos, jugando, nuevo_record = 0, True, False

while fw_frame():
    t = fw_time()

    if jugando:
        restante -= fw_delta()
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT) and
                fw_circles_overlap(fw_mouse_x(), fw_mouse_y(), 0, sx, sy, radio + 2)):
            puntos += 1
            sx = fw_random_float(20, 300)       # nueva posicion al azar
            sy = fw_random_float(30, 160)
        if restante <= 0:                       # fin de la ronda
            jugando = False
            nuevo_record = puntos > record
            if nuevo_record:
                record = puntos
                fw_file_write_text(archivo, str(record))
        fw_fill_circle(sx, sy, radio + 2 * math.sin(t * 8), FW_YELLOW)
        fw_draw_debug_text(f"Puntos: {puntos}   Tiempo: {max(restante, 0):.1f}", 4, 4, FW_WHITE)
    else:
        fw_draw_text_aligned(FW_NONE, "Fin de la ronda", 160, 60, FW_ALIGN_CENTER, FW_WHITE)
        fw_draw_text_aligned(FW_NONE, f"Puntos: {puntos}", 160, 80, FW_ALIGN_CENTER, FW_YELLOW)
        if nuevo_record:
            fw_draw_text_aligned(FW_NONE, "Nuevo record!", 160, 96, FW_ALIGN_CENTER, fw_hsv(t * 200, 0.7, 1, 1))
        fw_draw_text_aligned(FW_NONE, "Espacio o click: otra vez", 160, 130, FW_ALIGN_CENTER, FW_GRAY)
        if fw_was_key_pressed(FW_KEY_SPACE) or fw_was_mouse_pressed(FW_MOUSE_LEFT):
            jugando, puntos, restante = True, 0, DURACION
    fw_draw_text_aligned(FW_NONE, f"Record: {record}", 316, 4, FW_ALIGN_RIGHT, FW_ORANGE)

fw_shutdown()
