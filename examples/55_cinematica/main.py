"""Ejemplo 55 - Una escena de cine

Al empezar, la intro: franjas negras, la camara va hasta el rey, tiembla,
el rey camina hasta el caballero y habla. El guion esta en
assets/intro.txt (un paso por linea): se cambia sin recompilar. El juego
solo hace lo suyo cuando la escena se lo pide (eventos) y le avisa cuando
termino (senales). Despues se juega: la camara vuelve a seguir al heroe.

  Espacio / click    saltar la escena
  R                  verla de nuevo
  WASD               caminar (cuando termino)
  Esc                salir

Novedades: fw_cutscene_create, fw_cutscene_load, fw_cutscene_free,
fw_cutscene_play, fw_cutscene_stop, fw_cutscene_skip,
fw_cutscene_playing, fw_cutscene_finished, fw_cutscene_step,
fw_cutscene_step_count, fw_cutscene_time, fw_cutscene_signal,
fw_cutscene_event, fw_cutscene_camera, fw_cutscene_set_font,
fw_cutscene_draw, fw_cutscene_text.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 640
ALTO_PANTALLA = 360
ANCHO_MUNDO = 960
ALTO_MUNDO = 540
BALDOSA = 60
VELOCIDAD = 150.0

heroe_x = 200.0
heroe_y = 300.0
rey_x = 0.0
rey_y = 0.0
rey_despierto = False
rey_caminando = False


def poner_rey_en_su_trono():
    global rey_x, rey_y, rey_despierto, rey_caminando
    rey_x = 760
    rey_y = 210
    rey_despierto = False
    rey_caminando = False


def atender_eventos():
    """Lo que la escena le pide al juego."""
    global rey_despierto, rey_caminando
    evento = fw_cutscene_event(intro)
    while evento:
        if evento == "rey_despierta":
            rey_despierto = True
        if evento == "rey_camina":
            rey_caminando = True
        if evento == "rey_vuelve":
            poner_rey_en_su_trono()
        evento = fw_cutscene_event(intro)


def mover_rey(dt):
    """El rey camina hasta el caballero; al llegar, se lo dice a la escena."""
    global rey_x, rey_y, rey_caminando
    if not rey_caminando:
        return
    distancia = fw_distance(rey_x, rey_y, heroe_x + 60, heroe_y)
    if distancia < 4:
        rey_caminando = False
        fw_cutscene_signal(intro, "rey_llego")
        return
    paso = fw_clamp(90 * dt, 0, distancia)
    rey_x += (heroe_x + 60 - rey_x) / distancia * paso
    rey_y += (heroe_y - rey_y) / distancia * paso


def mover_heroe(dt):
    global heroe_x, heroe_y
    dx = 0
    dy = 0
    if fw_is_key_down(FW_KEY_A): dx -= 1
    if fw_is_key_down(FW_KEY_D): dx += 1
    if fw_is_key_down(FW_KEY_W): dy -= 1
    if fw_is_key_down(FW_KEY_S): dy += 1
    heroe_x = fw_clamp(heroe_x + dx * VELOCIDAD * dt, 20, ANCHO_MUNDO - 20)
    heroe_y = fw_clamp(heroe_y + dy * VELOCIDAD * dt, 40, ALTO_MUNDO - 10)


def dibujar_mundo():
    for fila in range(ALTO_MUNDO // BALDOSA):
        for col in range(ANCHO_MUNDO // BALDOSA):
            tono = 46 if (fila + col) % 2 == 0 else 40
            color = fw_rgb(tono, tono, tono + 8)
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color)
    fw_fill_rect(720, 150, 80, 40, fw_rgb(90, 60, 40))                 # el trono
    # figuras al triple, con los pies en (x, y): el rey 16x16, el caballero 16x28
    tinte = FW_WHITE if rey_despierto else fw_rgb(110, 110, 130)
    fw_draw_texture_ex(esqueleto, 0, 0, 16, 16, rey_x - 24, rey_y - 48, 48, 48, 0, 0, 0,
                       FW_FLIP_H, tinte)
    fw_draw_texture_ex(caballero, 0, 0, 16, 28, heroe_x - 24, heroe_y - 84, 48, 84, 0, 0, 0,
                       FW_FLIP_NONE, FW_WHITE)


def dibujar_estado():
    if fw_cutscene_playing(intro):
        linea = "escena: paso %d de %d   %.1f s   (Espacio: saltar)" % (
            fw_cutscene_step(intro) + 1, fw_cutscene_step_count(intro), fw_cutscene_time(intro))
    else:
        linea = "jugando   (R: ver la escena de nuevo)"
    fw_draw_text(letra, linea, 10, 8, fw_rgb(150, 150, 160))


if not fw_init("55 - Escena de cine", ANCHO_PANTALLA, ALTO_PANTALLA, 0):
    sys.exit(1)
letra = fw_font_load("assets/DejaVuSans.ttf", 16)
caballero = fw_texture_load("assets/caballero.png")
esqueleto = fw_texture_load("assets/esqueleto.png")
intro = fw_cutscene_load("assets/intro.txt")
if not intro:
    fw_log(FW_LOG_ERROR, fw_last_error())   # dice en que linea esta el error
    fw_shutdown()
    sys.exit(1)
fw_cutscene_set_font(intro, letra)
poner_rey_en_su_trono()
fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO)
fw_cutscene_play(intro)

while fw_frame():
    dt = fw_delta()
    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    saltar = fw_was_key_pressed(FW_KEY_SPACE) or fw_was_mouse_pressed(FW_MOUSE_LEFT)
    if saltar and fw_cutscene_playing(intro):
        fw_cutscene_skip(intro)
    if fw_was_key_pressed(FW_KEY_R):
        fw_cutscene_stop(intro)
        heroe_x = 200
        heroe_y = 300
        poner_rey_en_su_trono()
        fw_cutscene_play(intro)

    # logica: durante la escena, el juego solo hace lo que ella pide
    atender_eventos()
    mover_rey(dt)
    if not fw_cutscene_playing(intro):
        mover_heroe(dt)

    # dibujo
    fw_clear(FW_BLACK)
    if not fw_cutscene_camera(intro):
        fw_camera_follow(heroe_x, heroe_y - 40, 6)
    dibujar_mundo()
    fw_camera_reset()
    fw_cutscene_draw(intro)
    dibujar_estado()

fw_cutscene_free(intro)
fw_shutdown()
