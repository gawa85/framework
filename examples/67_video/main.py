"""Ejemplo 67 - Videos

Arranca con una intro en video a pantalla completa (con bandas si no
entra justo); Enter o Esc la saltean. Despues el mismo video se ve en una
tele, y se puede pausar, adelantar, atrasar y hacer que se repita. El
video es MPEG-1 (.mpg): assets/generar_video.py lo arma; uno propio se
pasa con ffmpeg (ver third_party/pl_mpeg/README.md).

  Enter / Esc      saltear la intro
  Espacio          pausa / sigue
  Izq / Der        un segundo atras / adelante
  L                repetir si / no
  I                ver la intro otra vez
  Esc              salir

Novedades: fw_video_load, fw_video_play, fw_video_update,
fw_video_draw_fit, fw_video_draw, fw_video_pause, fw_video_seek,
fw_video_set_loop, fw_video_finished, fw_video_time, fw_video_duration,
fw_texture_update.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
TELE_X = 112
TELE_Y = 46
BARRA_ANCHO = 256

video = 0
en_la_intro = True
repetir = False


def empezar_intro():
    global en_la_intro
    en_la_intro = True
    fw_video_set_loop(video, False)
    fw_video_stop(video)
    fw_video_play(video)


def pasar_a_la_tele():
    global en_la_intro
    en_la_intro = False
    fw_video_set_loop(video, repetir)
    fw_video_stop(video)
    fw_video_play(video)


def manejar_intro():
    saltear = fw_was_key_pressed(FW_KEY_ENTER) or fw_was_key_pressed(FW_KEY_ESCAPE)
    if saltear or fw_video_finished(video):
        pasar_a_la_tele()


def manejar_tele():
    global repetir
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_SPACE):
        if fw_video_playing(video):
            fw_video_pause(video)
        else:
            fw_video_play(video)
    if fw_was_key_pressed(FW_KEY_LEFT):
        fw_video_seek(video, fw_video_time(video) - 1)
    if fw_was_key_pressed(FW_KEY_RIGHT):
        fw_video_seek(video, fw_video_time(video) + 1)
    if fw_was_key_pressed(FW_KEY_L):
        repetir = not repetir
        fw_video_set_loop(video, repetir)
    if fw_was_key_pressed(FW_KEY_I):
        empezar_intro()


def dibujar_tele():
    fw_clear(fw_rgb(34, 30, 28))
    fw_fill_rect(TELE_X - 14, TELE_Y - 12, 256 + 28, 144 + 40, fw_rgb(70, 52, 40))
    fw_fill_rect(TELE_X - 4, TELE_Y - 4, 256 + 8, 144 + 8, fw_rgb(10, 10, 10))
    fw_video_draw(video, TELE_X, TELE_Y, 0, 0)

    # la barra de avance: lo que va del video
    avance = min(1.0, fw_video_time(video) / fw_video_duration(video))
    lleno = int(BARRA_ANCHO * avance)
    fw_fill_rect(TELE_X, TELE_Y + 152, BARRA_ANCHO, 6, fw_rgb(20, 16, 14))
    fw_fill_rect(TELE_X, TELE_Y + 152, lleno, 6, fw_rgb(200, 60, 50))

    estado = "andando" if fw_video_playing(video) else "en pausa"
    if fw_video_finished(video):
        estado = "termino"
    linea = "%.2f / %.2f s   cuadro %d   %s   repetir: %s" % (
        fw_video_time(video), fw_video_duration(video), fw_video_frame(video), estado,
        "si" if repetir else "no")
    fw_draw_debug_text(linea, 20, 228, fw_rgb(230, 220, 200))
    fw_draw_debug_text("Espacio pausa  Izq/Der saltar  L repetir  I intro", 20, 246,
                       fw_rgb(150, 140, 130))


if not fw_init("67 - Videos", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX)
video = fw_video_load("assets/intro.mpg")
if not video:
    print("No se pudo abrir el video:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
empezar_intro()

while fw_frame():
    if en_la_intro:
        manejar_intro()
    else:
        manejar_tele()
    fw_video_update(video, fw_delta())

    if en_la_intro:
        fw_clear(fw_rgb(0, 0, 0))
        fw_video_draw_fit(video, 0, 0, ANCHO, ALTO)
        fw_draw_debug_text("Enter: saltear", ANCHO - 120, ALTO - 12, fw_rgb(120, 120, 120))
    else:
        dibujar_tele()

fw_shutdown()
