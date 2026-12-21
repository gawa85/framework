"""Ejemplo 17 - Interfaz: menus y opciones con fw_ui
Botones, casillas, deslizadores, opciones, campo de texto, barra y columnas.
Todo se maneja con mouse, con teclado (flechas + Enter/Espacio) o con
joystick (cruceta + A), sin escribir nada de eso: lo hace el motor.
El valor entra y sale de cada control (modo inmediato): no hay callbacks.
Novedades: fw_ui_begin/end, fw_ui_button, fw_ui_checkbox, fw_ui_slider,
fw_ui_choice, fw_ui_text, fw_ui_progress, fw_ui_columns, fw_ui_set_font.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

MENU, OPCIONES, JUEGO, PAUSA = range(4)

if not fw_init("17 - Interfaz", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(20, 24, 36))
letra = fw_font_load("assets/DejaVuSans.ttf", 10)
fw_ui_set_font(letra)                         # sin esto usa la letra de depuracion
fw_ui_set_color(FW_UI_COLOR_ACCENT, fw_rgb(90, 200, 140))

pelotas = [[fw_random_float(10, 310), fw_random_float(10, 170),
            fw_random_float(-60, 60), fw_random_float(-60, 60),
            fw_hsv(fw_random_float(0, 360), 0.5, 0.6, 0.6)] for _ in range(80)]

# Opciones (lo que se guarda)
opciones = {"volumen": 0.8, "velocidad": 1.0, "pantalla": False, "cantidad": 1, "nombre": "Jugador"}
copia = dict(opciones)                        # para "Volver" sin guardar


def cuantas():
    return (10, 30, 80)[opciones["cantidad"]]


def fondo(mover):
    dt = fw_delta() * opciones["velocidad"]
    for p in pelotas[:cuantas()]:
        if mover:
            p[0] += p[2] * dt
            p[1] += p[3] * dt
            if p[0] < 4 or p[0] > 316: p[2] = -p[2]
            if p[1] < 4 or p[1] > 176: p[3] = -p[3]
        fw_fill_circle(p[0], p[1], 4, p[4])


while fw_frame():
    escena = fw_scene_current()
    fondo(escena != PAUSA)

    if escena == MENU:
        fw_ui_begin("MENU", -1, -1, 150)
        fw_ui_label(f"Hola, {opciones['nombre']}")
        if fw_ui_button("Jugar"): fw_scene_go(JUEGO)
        if fw_ui_button("Opciones"): fw_scene_go(OPCIONES)
        if fw_ui_button("Salir"): fw_quit()
        fw_ui_end()
    elif escena == OPCIONES:
        if fw_scene_entered():
            copia = dict(opciones)
        o = opciones
        fw_ui_begin("OPCIONES", -1, -1, 220)
        o["volumen"] = fw_ui_slider("Volumen", o["volumen"], 0, 1)
        o["velocidad"] = fw_ui_slider("Velocidad", o["velocidad"], 0.5, 3)
        pantalla = bool(fw_ui_checkbox("Pantalla completa", o["pantalla"]))
        o["cantidad"] = fw_ui_choice("Pelotas", o["cantidad"], "Pocas|Normal|Muchas")
        o["nombre"] = fw_ui_text("Nombre", o["nombre"], 16)
        fw_ui_separator()
        fw_ui_columns(2)
        if fw_ui_button("Aceptar"): fw_scene_go(MENU)
        if fw_ui_button("Volver"):            # deshacer
            pantalla = copia["pantalla"]
            opciones.update(copia)
            fw_scene_go(MENU)
        fw_ui_end()
        if pantalla != opciones["pantalla"]:
            opciones["pantalla"] = pantalla
            fw_window_set_fullscreen(pantalla)
        fw_audio_set_master_volume(opciones["volumen"])
    elif escena in (JUEGO, PAUSA):
        fw_ui_begin("", 4, 4, 110)            # HUD
        fw_ui_label(f"{opciones['nombre']}: {fw_scene_time():.0f} s")
        fw_ui_progress(fw_scene_time() / 30)
        if fw_ui_button("Pausa") and escena == JUEGO: fw_scene_push(PAUSA)
        fw_ui_end()
        if escena == JUEGO and fw_was_key_pressed(FW_KEY_ESCAPE): fw_scene_push(PAUSA)
        if escena == PAUSA:
            fw_ui_begin("PAUSA", -1, -1, 140)
            if fw_ui_button("Seguir"): fw_scene_pop()
            if fw_ui_button("Menu principal"): fw_scene_go(MENU)
            fw_ui_end()
    if escena == MENU and fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
