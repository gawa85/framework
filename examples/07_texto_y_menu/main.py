"""Ejemplo 07 - Texto y menu

Pantalla de titulo con un menu y una pantalla para escribir el nombre
del jugador (acepta acentos y enie). Cada pantalla es un estado: en cada
frame se atiende solo la que se esta viendo.

  Flechas / W S       moverse por el menu
  Enter / Espacio     elegir
  Mouse               pasar por encima marca la opcion, el click la elige
  Escape              volver al menu

Fuente: DejaVu Sans (licencia libre, ver assets/DejaVu-LICENSE.txt).

Novedades: fw_font_load, fw_draw_text_aligned, fw_text_width,
fw_text_input_start/get/stop y una maquina de estados simple.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

CANTIDAD_OPCIONES = 3
LARGO_NOMBRE = 32       # bytes en UTF-8, como en C (contando el 0 del final)

# las pantallas (los estados)
PANTALLA_MENU = 0
PANTALLA_NOMBRE = 1
PANTALLA_JUEGO = 2

OPCIONES = ["Jugar", "Cambiar nombre", "Salir"]

fuente_titulo = 0               # 48 puntos
fuente_texto = 0                # 24 puntos
pantalla = PANTALLA_MENU        # la que se esta viendo
seleccion = 0                   # opcion marcada en el menu
nombre = "Jugador"


def cargar_fuentes():
    global fuente_titulo, fuente_texto
    fuente_titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 48)
    fuente_texto = fw_font_load("assets/DejaVuSans.ttf", 24)
    return fuente_titulo and fuente_texto


def elegir_opcion():
    global pantalla
    if seleccion == 0:          # Jugar
        pantalla = PANTALLA_JUEGO
    elif seleccion == 1:        # Cambiar nombre
        pantalla = PANTALLA_NOMBRE
        fw_text_input_start()
    elif seleccion == 2:        # Salir
        fw_quit()


def mostrar_menu(centro_x, tiempo):
    global seleccion
    # teclado: arriba y abajo cambian la opcion; de la ultima se pasa a la primera
    if fw_was_key_pressed(FW_KEY_UP) or fw_was_key_pressed(FW_KEY_W):
        seleccion = (seleccion + CANTIDAD_OPCIONES - 1) % CANTIDAD_OPCIONES
    if fw_was_key_pressed(FW_KEY_DOWN) or fw_was_key_pressed(FW_KEY_S):
        seleccion = (seleccion + 1) % CANTIDAD_OPCIONES
    elegir = fw_was_key_pressed(FW_KEY_ENTER) or fw_was_key_pressed(FW_KEY_SPACE)

    color_titulo = fw_hsv(tiempo * 40, 0.6, 1, 1)       # va cambiando de tono
    fw_draw_text_aligned(fuente_titulo, "Mi Juego", centro_x, 50, FW_ALIGN_CENTER, color_titulo)

    for i, opcion in enumerate(OPCIONES):
        y = 170 + i * 44
        ancho = fw_text_width(fuente_texto, opcion)
        alto = fw_text_height(fuente_texto)
        izquierda = centro_x - ancho / 2

        # mouse: moverlo por encima marca la opcion; el click la elige
        if fw_point_in_rect(fw_mouse_x(), fw_mouse_y(), izquierda, y, ancho, alto):
            if fw_mouse_dx() != 0 or fw_mouse_dy() != 0:
                seleccion = i
            if fw_was_mouse_pressed(FW_MOUSE_LEFT):
                seleccion = i
                elegir = True

        if i == seleccion:
            marcada = f"> {opcion} <"
            fw_draw_text_aligned(fuente_texto, marcada, centro_x, y, FW_ALIGN_CENTER, FW_YELLOW)
        else:
            fw_draw_text_aligned(fuente_texto, opcion, centro_x, y, FW_ALIGN_CENTER, FW_GRAY)

    fw_draw_text(fuente_texto, f"Jugador: {nombre}", 16, 320, FW_WHITE)

    if elegir:
        elegir_opcion()


def borrar_ultima_letra():
    """En Python cada letra es un caracter, tenga acento o no."""
    global nombre
    nombre = nombre[:-1]


def pedir_nombre(centro_x, tiempo):
    global nombre, pantalla
    # lo que se tipeo en este frame (acentos y enie incluidos)
    tipeado = fw_text_input_get()
    if len((nombre + tipeado).encode("utf-8")) < LARGO_NOMBRE:
        nombre += tipeado
    if fw_was_key_pressed(FW_KEY_BACKSPACE):
        borrar_ultima_letra()
    if fw_was_key_pressed(FW_KEY_ENTER) or fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_text_input_stop()
        pantalla = PANTALLA_MENU

    fw_draw_text_aligned(fuente_texto, "Escribí tu nombre:", centro_x, 120,
                         FW_ALIGN_CENTER, FW_WHITE)
    fw_draw_rect(centro_x - 160, 165, 320, 44, FW_WHITE)        # la caja
    ancho = fw_text_width(fuente_texto, nombre)
    fw_draw_text(fuente_texto, nombre, centro_x - ancho / 2, 172, FW_YELLOW)

    # el cursor parpadea: medio segundo se ve y medio segundo no
    if tiempo % 1.0 < 0.5:
        alto = fw_text_height(fuente_texto)
        fw_fill_rect(centro_x + ancho / 2 + 3, 172, 2, alto, FW_YELLOW)
    fw_draw_text_aligned(FW_NONE, "Enter: aceptar", centro_x, 240, FW_ALIGN_CENTER, FW_GRAY)


def jugar(centro_x, tiempo):
    global pantalla
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        pantalla = PANTALLA_MENU

    saludo = f"¡Hola, {nombre}!"
    y = 140 + math.sin(tiempo * 3) * 12                     # sube y baja
    fw_draw_text_aligned(fuente_titulo, saludo, centro_x, y, FW_ALIGN_CENTER, FW_ORANGE)
    fw_draw_text_aligned(FW_NONE, "Esc: volver al menu", centro_x, 300, FW_ALIGN_CENTER, FW_GRAY)


if not fw_init("07 - Texto y menu", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(640, 360, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(24, 20, 44))
if not cargar_fuentes():
    print("Faltan fuentes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

while fw_frame():
    centro_x = fw_screen_width() / 2
    tiempo = fw_time()

    if pantalla == PANTALLA_MENU:
        mostrar_menu(centro_x, tiempo)
    elif pantalla == PANTALLA_NOMBRE:
        pedir_nombre(centro_x, tiempo)
    else:
        jugar(centro_x, tiempo)

fw_shutdown()
