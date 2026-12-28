"""Ejemplo 84 - Caja negra: que queda cuando el juego se cae o se cuelga

Con FW_INIT_BLACKBOX el motor graba la partida y vigila. Si el juego se
cae o deja de responder, escribe un informe (motivo, pila de llamadas,
ultimos mensajes, notas del juego) y la partida hasta ese momento, para
repetirla con FW_REPLAY. Al abrir el juego otra vez, muestra el informe.

  flechas  mover el cuadrado              I  escribir un informe ya mismo
  1        romper el juego (un error)     2  colgarlo 5 segundos
  Enter    cerrar el informe              Esc  salir

Novedades: FW_INIT_BLACKBOX, fw_blackbox_note, fw_blackbox_report,
fw_blackbox_pending, fw_blackbox_pending_text, fw_blackbox_dismiss,
fw_blackbox_set_hang_seconds.
"""
import os
import sys
import traceback
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180

x = 150.0
y = 90.0
aviso = 0.0


def romper():
    nada = 0
    return 10 // nada                # dividir por cero: un error de Python


def mover(dt):
    global x, y
    if fw_is_key_down(FW_KEY_LEFT):
        x = x - 80 * dt
    if fw_is_key_down(FW_KEY_RIGHT):
        x = x + 80 * dt
    if fw_is_key_down(FW_KEY_UP):
        y = y - 80 * dt
    if fw_is_key_down(FW_KEY_DOWN):
        y = y + 80 * dt
    fw_blackbox_note("posicion", "%d, %d" % (int(x), int(y)))
    fw_blackbox_note("zona", "oeste" if x < ANCHO / 2 else "este")


def teclas():
    global aviso
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_1):
        romper()
    if fw_was_key_pressed(FW_KEY_2):
        fw_sleep_ms(5000)            # el vigilante avisa a los 3 segundos
    if fw_was_key_pressed(FW_KEY_I):
        fw_blackbox_report("el jugador aviso un problema")
        aviso = 3


def mostrar_informe():
    fw_clear(fw_rgb(40, 16, 16))
    fw_draw_debug_text("La vez anterior el juego termino mal:", 8, 6, fw_rgb(255, 200, 120))
    informe = fw_blackbox_pending_text()
    fw_draw_text_wrapped(FW_NONE, informe, 8, 20, ANCHO - 16, FW_ALIGN_LEFT, FW_WHITE)
    fw_draw_debug_text("Enter: seguir", 8, ALTO - 12, fw_rgb(255, 200, 120))
    if fw_was_key_pressed(FW_KEY_ENTER):
        fw_blackbox_dismiss()


def dibujar():
    fw_clear(fw_rgb(16, 20, 28))
    fw_draw_line(ANCHO / 2, 0, ANCHO / 2, ALTO, fw_rgb(40, 50, 70))
    fw_fill_rect(x - 6, y - 6, 12, 12, fw_rgb(120, 200, 255))
    fw_draw_debug_text("1: romper  2: colgar  I: informe", 8, 6, FW_WHITE)
    estado = "caja negra: vigilando" if fw_blackbox_running() else "caja negra: apagada"
    fw_draw_debug_text(estado, 8, 18, fw_rgb(140, 220, 140))
    if aviso > 0:
        fw_draw_debug_text("informe escrito en la carpeta cajanegra", 8, ALTO - 12, FW_YELLOW)


def jugar():
    global aviso
    while fw_frame():
        if fw_blackbox_pending():
            mostrar_informe()
            continue
        dt = fw_delta()
        aviso = aviso - dt
        teclas()
        mover(dt)
        dibujar()


if not fw_init("84 - Caja negra", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE | FW_INIT_BLACKBOX):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
fw_blackbox_set_hang_seconds(3)
fw_blackbox_note("version", "1.0 de prueba")

try:
    jugar()
except Exception:
    # Los errores de Python los atrapa Python: se le pasan a la caja negra
    fw_blackbox_report("error de Python:\n" + traceback.format_exc())
    fw_shutdown()
    sys.exit(1)

fw_shutdown()
