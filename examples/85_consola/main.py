"""Ejemplo 85 - Consola: comandos y variables para probar el juego en vivo

La tecla de arriba a la izquierda (la de º) abre la consola. Ahi se
cambian variables mientras el juego corre y se dan ordenes de prueba.
Mientras esta abierta el juego no ve el teclado.

  flechas  mover                     º  abrir / cerrar la consola
  En la consola: velocidad 4, color rojo, dar pocion 3, ir 40 60, dios,
  ayuda, vars, tiempo 0.5 ... Tab completa, flechas: lo anterior.

Novedades: fw_cvar_add, fw_cvar_add_text, fw_cvar_get, fw_cvar_get_text,
fw_cvar_set_file, fw_console_add_command, fw_console_next,
fw_console_command, fw_console_arg, fw_console_arg_number, fw_console_print.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180
COSAS = 6

x = 150
y = 100
dios = False
cosas = []
cantidades = []


def preparar_consola():
    fw_cvar_add("velocidad", 2, 1, 6, "pixeles por frame")
    fw_cvar_add_text("color", "azul", "azul, rojo o verde")
    fw_console_add_command("dar", "dar <cosa> [cantidad]")
    fw_console_add_command("ir", "ir <x> <y>")
    fw_console_add_command("dios", "no te hacen dano")
    fw_cvar_set_file("85_consola.cfg")


def dar(cosa, cantidad):
    for i in range(len(cosas)):
        if cosas[i] == cosa:
            cantidades[i] = cantidades[i] + cantidad
            return
    if len(cosas) == COSAS:
        return
    cosas.append(cosa)
    cantidades.append(cantidad)
    fw_console_print("tenes %s nuevo" % cosa)


def leer_comandos():
    global x, y, dios
    while fw_console_next():
        orden = fw_console_command()
        if orden == "dar" and fw_console_arg_count() > 1:
            dar(fw_console_arg(1), int(fw_console_arg_number(2, 1)))
        if orden == "ir":
            x = int(fw_console_arg_number(1, x))
            y = int(fw_console_arg_number(2, y))
        if orden == "dios":
            dios = not dios
            fw_console_print("modo dios: si" if dios else "modo dios: no")


def mover():
    global x, y
    paso = int(fw_cvar_get("velocidad"))
    if fw_is_key_down(FW_KEY_LEFT):
        x = x - paso
    if fw_is_key_down(FW_KEY_RIGHT):
        x = x + paso
    if fw_is_key_down(FW_KEY_UP):
        y = y - paso
    if fw_is_key_down(FW_KEY_DOWN):
        y = y + paso


def color_elegido():
    nombre = fw_cvar_get_text("color")
    if nombre == "rojo":
        return fw_rgb(230, 80, 70)
    if nombre == "verde":
        return fw_rgb(110, 210, 110)
    return fw_rgb(90, 150, 240)


def dibujar():
    fw_clear(fw_rgb(22, 24, 30))
    fw_fill_rect(x - 8, y - 8, 16, 16, color_elegido())
    if dios:
        fw_draw_rect(x - 11, y - 11, 22, 22, FW_YELLOW)
    fw_draw_debug_text("Mochila:", 8, 100, FW_WHITE)
    for i in range(len(cosas)):
        linea = "%s x%d" % (cosas[i], cantidades[i])
        fw_draw_debug_text(linea, 8, 112 + i * 10, fw_rgb(200, 200, 160))
    linea = "velocidad %d" % int(fw_cvar_get("velocidad"))
    fw_draw_debug_text(linea, 230, ALTO - 12, fw_rgb(150, 160, 180))
    fw_draw_debug_text("tecla junto al 1: consola", 8, ALTO - 12, fw_rgb(150, 160, 180))


if not fw_init("85 - Consola", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
preparar_consola()

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    leer_comandos()
    mover()
    dibujar()

fw_shutdown()
