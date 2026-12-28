"""Ejemplo 49 - El sonido de cada lugar

Afuera llueve y sopla el viento. Al entrar a la cripta la lluvia se apaga
de a poco, aparece un zumbido grave, caen gotas de un lado o del otro y
todo tiene eco. Parado en el estanque el sonido se oye apagado, como bajo
el agua. No hay archivos de sonido: cada uno sale de una receta de texto.

  WASD / flechas   mover al caballero (el oido va con el)
  Espacio          un espadazo, para oir el eco de cada lugar
  Esc              salir

Arte: 0x72, "16x16 DungeonTileset II" (CC0).

Novedades: fw_sound_synth, fw_audio_set_reverb, fw_audio_set_muffle,
fw_audio_reverb, fw_audio_reverb_room, fw_audio_muffle, fw_ambience_zone,
fw_ambience_zone_cells, fw_ambience_set_default, fw_ambience_clear,
fw_ambience_loop, fw_ambience_random, fw_ambience_reverb, fw_ambience_muffle,
fw_ambience_set_fade, fw_ambience_current, fw_ambience_level,
fw_ambience_set_volume.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 320
ALTO_PANTALLA = 192
ZOOM_VENTANA = 4
BALDOSA = 16
VELOCIDAD = 60           # pixeles por segundo
FUNDIDO = 2              # segundos que tarda en cambiar el sonido

# '.' afuera, '#' pared, 'c' cripta, '~' estanque
MAPA = (
    "....................\n"
    "....................\n"
    "..........##########\n"
    "..........#cccccccc#\n"
    "..........#cccccccc#\n"
    "...........ccc~~~cc#\n"
    "..........#ccc~~~cc#\n"
    "..........#cccccccc#\n"
    "..........##########\n"
    "....................\n"
    "....................\n"
    "....................\n"
)

# Recetas: capas separadas por "|" (ver fw_audio.h)
LLUVIA = ("wave=noise lowpass=3000 highpass=500 crackle=50 duration=2 "
          "volume=0.3 loop")
VIENTO = "wave=brown lowpass=500 wobble=0.4 duration=4 volume=0.6 loop"
ZUMBIDO = "wave=brown lowpass=120 duration=3 volume=0.5 loop"
GOTA = ("wave=sine freq=900 freq_end=1700 duration=0.08 release=0.06 "
        "volume=0.5")
BURBUJA = "wave=sine freq=250 freq_end=600 duration=0.07 volume=0.5"
ESPADA = ("wave=noise lowpass=4000 highpass=1500 duration=0.18 attack=0.02 "
          "release=0.15 volume=0.6|wave=saw freq=300 freq_end=120 duration=0.12 "
          "volume=0.25")

caballero_x = 60.0
caballero_y = 90.0


def preparar_sonidos():
    global espadazo
    # afuera es la zona por defecto: suena donde no hay otra
    fw_ambience_zone("afuera", 0, 0, ANCHO_PANTALLA, ALTO_PANTALLA)
    fw_ambience_loop("afuera", fw_sound_synth(LLUVIA), 0.8)
    fw_ambience_loop("afuera", fw_sound_synth(VIENTO), 0.6)
    fw_ambience_reverb("afuera", 0.05, 0.2)
    fw_ambience_set_default("afuera")

    # las zonas creadas despues ganan: la cripta y, adentro, el estanque
    fw_ambience_zone_cells("cripta", mapa, "c")
    fw_ambience_loop("cripta", fw_sound_synth(ZUMBIDO), 0.7)
    fw_ambience_random("cripta", fw_sound_synth(GOTA), 0.6, 2.0, 0.8)
    fw_ambience_reverb("cripta", 0.7, 0.9)

    fw_ambience_zone_cells("estanque", mapa, "~")
    fw_ambience_loop("estanque", fw_sound_synth(ZUMBIDO), 0.9)
    fw_ambience_random("estanque", fw_sound_synth(BURBUJA), 0.3, 1.0, 0.7)
    fw_ambience_reverb("estanque", 0.4, 0.6)
    fw_ambience_muffle("estanque", 0.85)

    fw_ambience_set_fade(FUNDIDO)
    fw_ambience_set_volume(0.9)           # todo el ambiente, un poco mas bajo
    espadazo = fw_sound_synth(ESPADA)


def se_puede_pisar(x, y):
    return not fw_grid_is(mapa, fw_grid_col_at(mapa, x, y), fw_grid_row_at(mapa, x, y), "#")


def mover_caballero(dt):
    global caballero_x, caballero_y
    nuevo_x = fw_clamp(caballero_x + fw_axis_x() * VELOCIDAD * dt, 8, ANCHO_PANTALLA - 8)
    nuevo_y = fw_clamp(caballero_y + fw_axis_y() * VELOCIDAD * dt, 20, ALTO_PANTALLA - 2)
    if se_puede_pisar(nuevo_x, caballero_y):
        caballero_x = nuevo_x
    if se_puede_pisar(caballero_x, nuevo_y):
        caballero_y = nuevo_y
    camina = fw_axis_x() != 0 or fw_axis_y() != 0
    fw_anim_play(caballero, "correr" if camina else "quieto")
    # el oido va con el caballero, no con la camara
    fw_audio_set_listener(caballero_x, caballero_y)


def dibujar_mapa():
    for fila in range(fw_grid_rows(mapa)):
        for col in range(fw_grid_cols(mapa)):
            tipo = fw_grid_get(mapa, col, fila)
            color = fw_rgb(52, 64, 48) if (col + fila) % 2 else fw_rgb(46, 58, 44)
            if tipo == ord("#"):
                color = fw_rgb(70, 64, 72)
            if tipo == ord("c"):
                color = fw_rgb(40, 36, 44) if (col + fila) % 2 else fw_rgb(34, 30, 38)
            if tipo == ord("~"):
                color = fw_rgb(24, 40, 62)
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color)


def dibujar_nivel(zona, y):
    """Una barra con el nivel de cada zona: se ve el fundido."""
    nivel = fw_ambience_level(zona)
    fw_draw_debug_text(zona, 4, y, fw_rgb(200, 200, 210))
    fw_fill_rect(76, y, 60, 7, fw_rgb(30, 30, 40))
    fw_fill_rect(76, y, 60 * nivel, 7, fw_rgb(120, 170, 220))


def dibujar_interfaz():
    texto = "en: %s  eco %.2f  apagado %.2f" % (fw_ambience_current(), fw_audio_reverb(),
                                              fw_audio_muffle())
    fw_draw_debug_text(texto, 4, 4, FW_WHITE)
    dibujar_nivel("afuera", 150)
    dibujar_nivel("cripta", 160)
    dibujar_nivel("estanque", 170)
    fw_draw_debug_text("Espacio: espadazo", 4, 182, fw_rgb(160, 160, 170))


if not fw_init("49 - Sonido ambiente", ANCHO_PANTALLA * ZOOM_VENTANA, ALTO_PANTALLA * ZOOM_VENTANA, 0):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL)
mapa = fw_grid_from_text(MAPA)
fw_grid_set_cell_size(mapa, BALDOSA, BALDOSA)
hoja_caballero = fw_texture_load("assets/caballero.png")
caballero = fw_anim_create(hoja_caballero, 16, 28)
fw_anim_add(caballero, "quieto", 0, 4, 6, FW_TRUE)
fw_anim_add(caballero, "correr", 4, 4, 12, FW_TRUE)
fw_anim_set_origin(caballero, 8, 28)
preparar_sonidos()

while fw_frame():
    dt = fw_delta()

    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_SPACE):
        fw_sound_play_at(espadazo, caballero_x, caballero_y)

    # logica
    mover_caballero(dt)

    # dibujo
    fw_clear(FW_BLACK)
    dibujar_mapa()
    fw_anim_draw(caballero, round(caballero_x), round(caballero_y), FW_FLIP_NONE)

    # interfaz
    dibujar_interfaz()

fw_ambience_clear()
fw_shutdown()
