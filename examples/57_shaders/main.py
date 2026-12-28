"""Ejemplo 57 - Shaders de pixeles

Tres shaders escritos en HLSL (assets/*.hlsl) y compilados con
tools/shaders.py: el lago ondula, el caballero se pone rojo al recibir
un golpe y la pantalla entera puede verse como un televisor viejo.
Sin GPU que los acepte el ejemplo anda igual, sin los efectos.

  1         ondas en el lago (prender / apagar)
  Espacio   golpe al caballero
  3         televisor viejo
  B         blanco y negro (con el televisor)
  Esc       salir

Novedades: FW_INIT_SHADERS, fw_shader_supported, fw_shader_formats,
fw_shader_load, fw_shader_free, fw_shader_set, fw_shader_get,
fw_shader_begin, fw_shader_end, fw_shader_current,
fw_shader_screen_begin, fw_shader_screen_end.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 640
ALTO = 360
DURACION_GOLPE = 0.4

con_ondas = True
con_televisor = True
en_gris = False
tiempo_golpe = 0.0


def armar_lago():
    """El lago es una textura: se dibuja una vez con franjas de agua."""
    textura = fw_texture_create(360, 140)
    fw_target_set(textura)
    fw_clear(fw_rgb(30, 60, 110))
    for i in range(14):
        franja = fw_rgb(40, 80, 140) if i % 2 == 0 else fw_rgb(34, 68, 124)
        fw_fill_rect(0, i * 10, 360, 10, franja)
    fw_fill_circle(90, 70, 18, fw_rgb(230, 230, 180))      # la luna reflejada
    fw_target_set(FW_NONE)
    return textura


def dibujar_lago():
    if con_ondas:
        fw_shader_begin(ondas)
    fw_draw_texture(lago, 140, 170)
    fw_shader_end()


def dibujar_caballero():
    """El golpe se va apagando: el parametro 0 dice cuanto rojo."""
    cuanto = tiempo_golpe / DURACION_GOLPE
    fw_shader_set(golpe, 0, cuanto)
    if cuanto > 0:
        fw_shader_begin(golpe)
    fw_draw_texture_ex(caballero, 0, 0, 16, 28, 290, 70, 64, 112, 0, 0, 0, FW_FLIP_NONE, FW_WHITE)
    fw_shader_end()


def dibujar_ayuda():
    estado = "con shaders" if fw_shader_supported() else "SIN shaders (se ve normal)"
    linea = estado + "   1 ondas   Espacio golpe   3 televisor   B gris"
    fw_draw_text(letra, linea, 12, 10, fw_rgb(240, 230, 200))


if not fw_init("57 - Shaders", ANCHO, ALTO, FW_INIT_SHADERS):
    sys.exit(1)
letra = fw_font_load("assets/DejaVuSans.ttf", 14)
caballero = fw_texture_load("assets/caballero.png")
fw_texture_set_filter(caballero, FW_FILTER_NEAREST)
lago = armar_lago()
ondas = fw_shader_load("assets/ondas")
golpe = fw_shader_load("assets/golpe")
televisor = fw_shader_load("assets/televisor")
fw_shader_set(ondas, 0, 1.0)
fw_shader_set(golpe, 4, 1.0)              # p[1] = rojo: 4, 5, 6
fw_shader_set(golpe, 5, 0.1)
fw_shader_set(golpe, 6, 0.1)

while fw_frame():
    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_1):
        con_ondas = not con_ondas
    if fw_was_key_pressed(FW_KEY_3):
        con_televisor = not con_televisor
    if fw_was_key_pressed(FW_KEY_B):
        en_gris = not en_gris
        fw_shader_set(televisor, 0, 1.0 if en_gris else 0.0)
    if fw_was_key_pressed(FW_KEY_SPACE):
        tiempo_golpe = DURACION_GOLPE
    tiempo_golpe = fw_clamp(tiempo_golpe - fw_delta(), 0, DURACION_GOLPE)

    # dibujo: la escena pasa entera por el televisor
    if con_televisor:
        fw_shader_screen_begin()
    fw_clear(fw_rgb(20, 24, 20))
    fw_fill_rect(0, 150, ANCHO, ALTO - 150, fw_rgb(40, 60, 30))
    dibujar_lago()
    dibujar_caballero()
    dibujar_ayuda()
    fw_shader_screen_end(televisor)

fw_shutdown()
