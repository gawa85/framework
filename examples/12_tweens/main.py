"""Ejemplo 12 - Tweens: animaciones con curvas suaves
A la izquierda, un menu que ENTRA animado: el titulo cae y rebota, los
botones se deslizan uno tras otro y el boton elegido "late".
A la derecha, todas las curvas (FW_EASE_*) lado a lado para compararlas.
Controles: Arriba/Abajo elegir, Espacio repetir la entrada.
Novedades: fw_tween_create / fw_tween_value / fw_tween_set_delay /
fw_tween_restart, repeticion ONCE / PINGPONG, fw_ease + fw_lerp.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

TEXTOS = ["Jugar", "Opciones", "Salir"]
CURVAS = ["LINEAR", "IN_QUAD", "OUT_QUAD", "IN_OUT_QUAD", "IN_CUBIC", "OUT_CUBIC",
          "IN_OUT_CUBIC", "IN_OUT_SINE", "OUT_BACK", "OUT_ELASTIC", "OUT_BOUNCE"]

if not fw_init("12 - Tweens", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(22, 24, 44))

titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 30)
letra = fw_font_load("assets/DejaVuSans.ttf", 14)
if not (titulo and letra):
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

# Entrada del menu: cada tween va de un valor a otro con su curva
caida = fw_tween_create(-50, 40, 1.2, FW_EASE_OUT_BOUNCE, FW_TWEEN_ONCE)
botones = []
for i in range(len(TEXTOS)):
    b = fw_tween_create(-160, 40, 0.7, FW_EASE_OUT_BACK, FW_TWEEN_ONCE)
    fw_tween_set_delay(b, 0.5 + i * 0.15)          # uno detras del otro
    botones.append(b)
latido = fw_tween_create(0, 6, 0.5, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG)
brillo = fw_tween_create(90, 255, 0.8, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG)

# Demo de curvas: un solo tween de 0 a 1 que va y vuelve;
# cada fila le aplica su curva con fw_ease
demo = fw_tween_create(0, 1, 1.6, FW_EASE_LINEAR, FW_TWEEN_PINGPONG)

elegido = 0

while fw_frame():
    if fw_was_key_pressed(FW_KEY_SPACE):
        fw_tween_restart(caida)
        for b in botones:
            fw_tween_restart(b)                    # respeta la demora
    if fw_was_key_pressed(FW_KEY_DOWN): elegido = (elegido + 1) % len(TEXTOS)
    if fw_was_key_pressed(FW_KEY_UP): elegido = (elegido - 1) % len(TEXTOS)

    # --- Menu animado ---
    fw_draw_text(titulo, "TWEENS", 40, fw_tween_value(caida), FW_YELLOW)
    for i, texto in enumerate(TEXTOS):
        x, y = fw_tween_value(botones[i]), 110 + i * 40
        crece = fw_tween_value(latido) if i == elegido else 0
        fondo = fw_rgba(70, 110, 220, int(fw_tween_value(brillo))) if i == elegido else fw_rgba(60, 60, 90, 200)
        fw_fill_rect(x - crece, y - crece / 2, 140 + crece * 2, 28 + crece, fondo)
        fw_draw_text_aligned(letra, texto, x + 70, y + 6, FW_ALIGN_CENTER, FW_WHITE)
    fw_draw_debug_text("Espacio: repetir", 40, 248, FW_GRAY)

    # --- Todas las curvas ---
    t = fw_tween_value(demo)
    fw_draw_line(250, 20, 250, 258, fw_rgb(60, 60, 90))
    fw_draw_line(460, 20, 460, 258, fw_rgb(60, 60, 90))
    for e, nombre in enumerate(CURVAS):
        y = 26 + e * 21.5
        fw_draw_debug_text(nombre, 254, y - 10, FW_GRAY)
        fw_draw_line(250, y + 4, 460, y + 4, fw_rgb(40, 40, 64))
        fw_fill_circle(fw_lerp(256, 454, fw_ease(e, t)), y + 4, 4, fw_hsv(e * 32, 0.6, 1, 1))
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
