"""Ejemplo 04 - Mover con teclado, mouse y gamepad
Flechas / WASD / stick izquierdo mueven el cuadrado.
Shift = correr, Espacio o boton A = cambiar color,
click izquierdo = teletransportar al mouse, Escape = salir.
Novedades: fw_axis_x/y, fw_is_key_down, fw_was_key_pressed,
mouse (posicion y botones) y gamepad.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

if not fw_init("04 - Mover con teclado", 800, 600, FW_INIT_RESIZABLE):
    sys.exit(1)

fw_set_logical_size(400, 300, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(20, 24, 40))

x, y, lado = 188.0, 138.0, 24
tono = 200                      # color del jugador (0..360)

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # Movimiento: un solo calculo sirve para teclado y gamepad
    velocidad = 120
    if fw_is_key_down(FW_KEY_LSHIFT) or fw_is_key_down(FW_KEY_RSHIFT):
        velocidad = 240
    x += fw_axis_x() * velocidad * fw_delta()
    y += fw_axis_y() * velocidad * fw_delta()

    # Cambiar color: una vez por pulsacion (pressed), no mientras se mantiene
    if fw_was_key_pressed(FW_KEY_SPACE) or fw_was_pad_pressed(0, FW_PAD_A):
        tono += 60

    # Click: el cuadrado salta a donde esta el mouse
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        x = fw_mouse_x() - lado / 2
        y = fw_mouse_y() - lado / 2

    # No salir de la pantalla
    x = max(0, min(x, fw_screen_width() - lado))
    y = max(0, min(y, fw_screen_height() - lado))

    fw_fill_rect(x, y, lado, lado, fw_hsv(tono, 0.7, 1, 1))
    fw_draw_circle(fw_mouse_x(), fw_mouse_y(), 4, FW_WHITE)

    fw_draw_debug_text("Flechas/WASD: mover  Shift: correr", 6, 6, FW_WHITE)
    fw_draw_debug_text("Espacio: color  Click: saltar  Esc: salir", 6, 18, FW_WHITE)
    estado = "conectado" if fw_pad_is_connected(0) else "no conectado"
    fw_draw_debug_text(f"Gamepad: {estado}", 6, 286, FW_GRAY)

fw_shutdown()
