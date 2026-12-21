"""Ejemplo 07 - Texto y menu
Pantalla de titulo con menu (teclado o mouse) y una pantalla para
escribir el nombre del jugador (acepta acentos y enie).
Novedades: fw_font_load, fw_draw_text_aligned, fw_text_width,
fw_text_input_start/get/stop y una maquina de estados simple.
Fuente: DejaVu Sans (licencia libre, ver assets/DejaVu-LICENSE.txt).
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

MENU, NOMBRE, JUGANDO = range(3)

if not fw_init("07 - Texto y menu", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)

fw_set_logical_size(640, 360, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(24, 20, 44))

titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 48)
texto = fw_font_load("assets/DejaVuSans.ttf", 24)
if not (titulo and texto):
    print("Faltan fuentes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

opciones = ["Jugar", "Cambiar nombre", "Salir"]
nombre = "Jugador"
estado, sel = MENU, 0

while fw_frame():
    cx = fw_screen_width() / 2
    t = fw_time()

    if estado == MENU:
        # Teclado: arriba/abajo cambia la opcion
        if fw_was_key_pressed(FW_KEY_UP) or fw_was_key_pressed(FW_KEY_W):   sel = (sel + 2) % 3
        if fw_was_key_pressed(FW_KEY_DOWN) or fw_was_key_pressed(FW_KEY_S): sel = (sel + 1) % 3
        elegir = fw_was_key_pressed(FW_KEY_ENTER) or fw_was_key_pressed(FW_KEY_SPACE)

        fw_draw_text_aligned(titulo, "Mi Juego", cx, 50, FW_ALIGN_CENTER, fw_hsv(t * 40, 0.6, 1, 1))

        for i, opcion in enumerate(opciones):
            y = 170 + i * 44
            w = fw_text_width(texto, opcion)
            # Mouse: pasar por encima selecciona, click elige
            if fw_point_in_rect(fw_mouse_x(), fw_mouse_y(), cx - w / 2, y, w, fw_text_height(texto)):
                if fw_mouse_dx() or fw_mouse_dy(): sel = i
                if fw_was_mouse_pressed(FW_MOUSE_LEFT): sel, elegir = i, True
            if i == sel:
                fw_draw_text_aligned(texto, f"> {opcion} <", cx, y, FW_ALIGN_CENTER, FW_YELLOW)
            else:
                fw_draw_text_aligned(texto, opcion, cx, y, FW_ALIGN_CENTER, FW_GRAY)

        fw_draw_text(texto, f"Jugador: {nombre}", 16, 320, FW_WHITE)

        if elegir:
            if sel == 0: estado = JUGANDO
            if sel == 1: estado = NOMBRE; fw_text_input_start()
            if sel == 2: fw_quit()

    elif estado == NOMBRE:
        # Lo tipeado en este frame (acentos y enie incluidos)
        nuevo = fw_text_input_get()
        if len((nombre + nuevo).encode("utf-8")) < 32:
            nombre += nuevo
        if fw_was_key_pressed(FW_KEY_BACKSPACE):
            nombre = nombre[:-1]
        if fw_was_key_pressed(FW_KEY_ENTER) or fw_was_key_pressed(FW_KEY_ESCAPE):
            fw_text_input_stop()
            estado = MENU

        fw_draw_text_aligned(texto, "Escribí tu nombre:", cx, 120, FW_ALIGN_CENTER, FW_WHITE)
        fw_draw_rect(cx - 160, 165, 320, 44, FW_WHITE)
        w = fw_text_width(texto, nombre)
        fw_draw_text(texto, nombre, cx - w / 2, 172, FW_YELLOW)
        if t % 1.0 < 0.5:                                   # cursor que parpadea
            fw_fill_rect(cx + w / 2 + 3, 172, 2, fw_text_height(texto), FW_YELLOW)
        fw_draw_text_aligned(FW_NONE, "Enter: aceptar", cx, 240, FW_ALIGN_CENTER, FW_GRAY)

    else:  # JUGANDO
        if fw_was_key_pressed(FW_KEY_ESCAPE):
            estado = MENU
        fw_draw_text_aligned(titulo, f"¡Hola, {nombre}!", cx, 140 + math.sin(t * 3) * 12,
                             FW_ALIGN_CENTER, FW_ORANGE)
        fw_draw_text_aligned(FW_NONE, "Esc: volver al menu", cx, 300, FW_ALIGN_CENTER, FW_GRAY)

fw_shutdown()
