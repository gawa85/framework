"""Ejemplo 17 - Interfaz: menus y opciones con fw_ui

Botones, casillas, deslizadores, opciones, campo de texto, barra y columnas,
sobre un fondo de pelotas que rebotan.

  Mouse                     usar los controles
  Flechas + Enter/Espacio   lo mismo con el teclado
  Cruceta + A               lo mismo con el mando
  Escape                    pausa (en el juego) o salir (en el menu)

El teclado y el mando no se programan: lo hace el motor. El valor entra y
sale de cada control (modo inmediato): no hay callbacks.

Novedades: fw_ui_begin/end, fw_ui_button, fw_ui_checkbox, fw_ui_slider,
fw_ui_choice, fw_ui_text, fw_ui_progress, fw_ui_columns, fw_ui_set_font.
"""
import copy, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_VISTA = 320      # pixeles que entran en la pantalla
ALTO_VISTA = 180
MAX_PELOTAS = 80
RADIO = 4              # de cada pelota, en pixeles
DURACION_BARRA = 30    # segundos que tarda en llenarse la barra del juego

# Escenas: fw_scene las numera, empieza en la 0
ESCENA_MENU = 0
ESCENA_OPCIONES = 1
ESCENA_JUEGO = 2
ESCENA_PAUSA = 3


class Pelota:
    def __init__(self, x, y, velocidad_x, velocidad_y, color):
        self.x = x
        self.y = y
        self.velocidad_x = velocidad_x      # pixeles por segundo
        self.velocidad_y = velocidad_y
        self.color = color


class Opciones:
    def __init__(self):
        self.volumen = 0.8                  # 0 a 1
        self.velocidad = 1.0                # de las pelotas: 1 = normal
        self.pantalla_completa = False
        self.cantidad = 1                   # 0 pocas, 1 normal, 2 muchas
        self.nombre = "Jugador"


pelotas = []
opciones = Opciones()
copia = Opciones()                          # para "Volver" sin guardar


def crear_pelotas():
    for i in range(MAX_PELOTAS):
        x = fw_random_float(10, 310)
        y = fw_random_float(10, 170)
        velocidad_x = fw_random_float(-60, 60)
        velocidad_y = fw_random_float(-60, 60)
        color = fw_hsv(fw_random_float(0, 360), 0.5, 0.6, 0.6)
        pelotas.append(Pelota(x, y, velocidad_x, velocidad_y, color))


def cuantas_pelotas():
    if opciones.cantidad == 0:
        return 10
    if opciones.cantidad == 1:
        return 30
    return MAX_PELOTAS


def mover_pelotas():
    """Rebotan contra los bordes de la pantalla."""
    dt = fw_delta() * opciones.velocidad
    for pelota in pelotas[:cuantas_pelotas()]:
        pelota.x += pelota.velocidad_x * dt
        pelota.y += pelota.velocidad_y * dt
        if pelota.x < RADIO or pelota.x > ANCHO_VISTA - RADIO:
            pelota.velocidad_x = -pelota.velocidad_x
        if pelota.y < RADIO or pelota.y > ALTO_VISTA - RADIO:
            pelota.velocidad_y = -pelota.velocidad_y


def dibujar_pelotas():
    for pelota in pelotas[:cuantas_pelotas()]:
        fw_fill_circle(pelota.x, pelota.y, RADIO, pelota.color)


def mostrar_menu():
    """x, y = -1: la ventana va centrada."""
    fw_ui_begin("MENU", -1, -1, 150)
    fw_ui_label(f"Hola, {opciones.nombre}")
    if fw_ui_button("Jugar"):
        fw_scene_go(ESCENA_JUEGO)
    if fw_ui_button("Opciones"):
        fw_scene_go(ESCENA_OPCIONES)
    if fw_ui_button("Salir"):
        fw_quit()
    fw_ui_end()


def mostrar_opciones():
    """Cada control recibe el valor actual y devuelve el nuevo."""
    global opciones, copia
    if fw_scene_entered():
        copia = copy.copy(opciones)
    pantalla_antes = opciones.pantalla_completa

    fw_ui_begin("OPCIONES", -1, -1, 220)
    opciones.volumen = fw_ui_slider("Volumen", opciones.volumen, 0, 1)
    opciones.velocidad = fw_ui_slider("Velocidad", opciones.velocidad, 0.5, 3)
    marcada = fw_ui_checkbox("Pantalla completa", opciones.pantalla_completa)
    opciones.pantalla_completa = bool(marcada)
    opciones.cantidad = fw_ui_choice("Pelotas", opciones.cantidad, "Pocas|Normal|Muchas")
    opciones.nombre = fw_ui_text("Nombre", opciones.nombre, 16)    # hasta 16 letras
    fw_ui_separator()
    fw_ui_columns(2)                        # los dos botones, uno al lado del otro
    if fw_ui_button("Aceptar"):
        fw_scene_go(ESCENA_MENU)
    if fw_ui_button("Volver"):
        opciones = copy.copy(copia)         # deshacer
        fw_scene_go(ESCENA_MENU)
    fw_ui_end()

    if opciones.pantalla_completa != pantalla_antes:
        fw_window_set_fullscreen(opciones.pantalla_completa)
    fw_audio_set_master_volume(opciones.volumen)


def mostrar_juego(escena):
    """Juego y pausa comparten el HUD; la pausa se apila encima del juego."""
    fw_ui_begin("", 4, 4, 110)              # HUD: sin titulo, en la esquina
    fw_ui_label(f"{opciones.nombre}: {fw_scene_time():.0f} s")
    fw_ui_progress(fw_scene_time() / DURACION_BARRA)
    if fw_ui_button("Pausa") and escena == ESCENA_JUEGO:
        fw_scene_push(ESCENA_PAUSA)
    fw_ui_end()
    if escena == ESCENA_JUEGO and fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_scene_push(ESCENA_PAUSA)

    if escena != ESCENA_PAUSA:
        return
    fw_ui_begin("PAUSA", -1, -1, 140)
    if fw_ui_button("Seguir"):
        fw_scene_pop()
    if fw_ui_button("Menu principal"):
        fw_scene_go(ESCENA_MENU)
    fw_ui_end()


if not fw_init("17 - Interfaz", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(20, 24, 36))
letra = fw_font_load("assets/DejaVuSans.ttf", 10)
fw_ui_set_font(letra)                       # sin esto usa la letra de depuracion
fw_ui_set_color(FW_UI_COLOR_ACCENT, fw_rgb(90, 200, 140))
crear_pelotas()

while fw_frame():
    escena = fw_scene_current()

    # fondo: en la pausa las pelotas se quedan quietas
    if escena != ESCENA_PAUSA:
        mover_pelotas()
    dibujar_pelotas()

    # interfaz
    if escena == ESCENA_MENU:
        mostrar_menu()
    elif escena == ESCENA_OPCIONES:
        mostrar_opciones()
    else:
        mostrar_juego(escena)
    if escena == ESCENA_MENU and fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
