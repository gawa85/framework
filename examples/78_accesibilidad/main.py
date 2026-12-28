"""Ejemplo 78 - Accesibilidad: daltonismo, letra, subtitulos, temblor y destellos

Un tablero donde el color importa (enemigos rojos, aliados verdes, gemas
de colores) y una guardiana que habla. Cada opcion de accesibilidad se
prueba con una tecla; el motor las aplica solo a todo el juego.

  1  corregir colores (rojo, verde, azul)   2  simular como lo ve
  T  tamano de letra      S  subtitulos     C  carteles de sonidos
  M  temblor              F  destellos      Espacio  golpe   Esc  salir

Los pasos suenan a la izquierda y a la derecha: con los carteles prendidos
se escribe de que lado vienen.

Novedades: fw_access_set_colorblind, fw_access_simulate_colorblind,
fw_access_set_text_scale, fw_access_set_shake, fw_access_set_flashes,
fw_subtitle_show, fw_subtitles_set_enabled, fw_subtitles_set_captions,
fw_subtitles_set_font, fw_sound_set_caption.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270

TIPOS = ["no", "rojo", "verde", "azul"]
LETRAS = [1.0, 1.25, 1.5, 2.0]
NIVELES = [1.0, 0.5, 0.0]

FRASES_GUARDIANA = [
    "Los rojos son enemigos; los verdes, de los nuestros.",
    "Si no los distinguis, proba la tecla 1.",
    "Escucha: alguien camina cerca.",
    "La gema dorada abre la puerta del norte.",
]

COLORES_GEMAS = [(220, 50, 40), (60, 180, 70), (240, 200, 40), (240, 130, 30),
                 (50, 110, 230), (160, 70, 200)]

letra = 0
pasos = 0
golpe = 0
corregir = 0
simular = 0
tamano = 0
temblor = 0
destellos = 0
subtitulos = True
carteles = False
reloj_frase = 0.0
frase = 0
reloj_pasos = 0.0
pasos_izquierda = True


def dibujar_tablero():
    fw_fill_rect(20, 20, 260, 170, fw_rgb(36, 34, 40))
    fw_draw_rect(20, 20, 260, 170, fw_rgb(90, 86, 96))
    for i in range(12):
        x = 40 + (i * 53) % 220
        y = 40 + (i * 37) % 130
        color = fw_rgb(220, 50, 40) if i % 2 == 0 else fw_rgb(60, 180, 70)
        fw_fill_circle(x, y, 6, color)
    for i, (r, g, b) in enumerate(COLORES_GEMAS):
        fw_fill_rect(30 + i * 42, 200, 30, 20, fw_rgb(r, g, b))


def dibujar_panel():
    if simular > 0:
        lineas = ["Simula: %s (2)" % TIPOS[simular]]
    else:
        lineas = ["Corrige: %s (1)" % TIPOS[corregir]]
    lineas.append("Letra: %.0f%% (T)" % (LETRAS[tamano] * 100))
    lineas.append("Subtitulos: %s (S)" % ("si" if subtitulos else "no"))
    lineas.append("Carteles: %s (C)" % ("si" if carteles else "no"))
    lineas.append("Temblor: %.0f%% (M)" % (NIVELES[temblor] * 100))
    lineas.append("Destellos: %.0f%% (F)" % (NIVELES[destellos] * 100))
    y = 20
    for linea in lineas:
        fw_draw_text(letra, linea, 300, y, FW_WHITE)
        y += fw_text_line_height(letra)


def teclas():
    global corregir, simular, tamano, subtitulos, carteles, temblor, destellos
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_1):
        corregir = (corregir + 1) % 4
        simular = 0
        fw_access_set_colorblind(corregir, 1)
    if fw_was_key_pressed(FW_KEY_2):
        simular = (simular + 1) % 4
        corregir = 0
        fw_access_simulate_colorblind(simular)
    if fw_was_key_pressed(FW_KEY_T):
        tamano = (tamano + 1) % 4
        fw_access_set_text_scale(LETRAS[tamano])
    if fw_was_key_pressed(FW_KEY_S):
        subtitulos = not subtitulos
        fw_subtitles_set_enabled(subtitulos)
    if fw_was_key_pressed(FW_KEY_C):
        carteles = not carteles
        fw_subtitles_set_captions(carteles)
    if fw_was_key_pressed(FW_KEY_M):
        temblor = (temblor + 1) % 3
        fw_access_set_shake(NIVELES[temblor])
    if fw_was_key_pressed(FW_KEY_F):
        destellos = (destellos + 1) % 3
        fw_access_set_flashes(NIVELES[destellos])
    if fw_was_key_pressed(FW_KEY_SPACE):
        fw_camera_shake(6, 0.4)
        fw_post_flash(fw_rgba(255, 255, 255, 200), 0.25)
        fw_sound_play(golpe)


def sonidos_y_frases():
    """La guardiana habla cada tanto y alguien camina, de un lado y del otro"""
    global reloj_frase, frase, reloj_pasos, pasos_izquierda
    reloj_frase -= fw_delta()
    if reloj_frase <= 0:
        fw_subtitle_show("Guardiana", FRASES_GUARDIANA[frase], 3.5)
        frase = (frase + 1) % len(FRASES_GUARDIANA)
        reloj_frase = 4
    reloj_pasos -= fw_delta()
    if reloj_pasos <= 0:
        lado = -1.0 if pasos_izquierda else 1.0
        fw_sound_play_ex(pasos, 0.6, lado, 1, False)
        pasos_izquierda = not pasos_izquierda
        reloj_pasos = 2.5


if not fw_init("78 - Accesibilidad", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE | FW_INIT_SHADERS):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
letra = fw_font_load("assets/DejaVuSans.ttf", 11)
fw_subtitles_set_font(letra)
pasos = fw_sound_synth("wave=brown lowpass=500 duration=0.12 release=0.1")
golpe = fw_sound_synth("wave=noise lowpass=900 duration=0.25 release=0.2")
fw_sound_set_caption(pasos, "[pasos]")
fw_sound_set_caption(golpe, "[golpe seco]")

while fw_frame():
    teclas()
    sonidos_y_frases()
    fw_clear(fw_rgb(18, 16, 22))
    dibujar_tablero()
    dibujar_panel()

fw_shutdown()
