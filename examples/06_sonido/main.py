"""Ejemplo 06 - Sonido: efectos y musica
El juego de las monedas (ejemplo 05) ahora suena:
  - cada moneda hace "bling" con tono al azar y paneo segun su posicion
  - musica de fondo en loop, con fundido de entrada
  M = pausar/reanudar musica, +/- = volumen general.
Novedades: fw_sound_load, fw_sound_play_ex (volumen, paneo, tono),
fw_music_load/play/pause/resume, fw_audio_set_master_volume, fw_random_float.
Sin placa de sonido el juego funciona igual, en silencio.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

if not fw_init("06 - Sonido", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)

fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)

slime = fw_texture_load("assets/slime.png")
moneda = fw_texture_load("assets/moneda.png")
piso = fw_texture_load("assets/piso.png")
bling = fw_sound_load("assets/moneda.wav")
musica = fw_music_load("assets/musica.wav")
if not (slime and moneda and piso and bling and musica):
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

fw_music_set_volume(0.5)
fw_music_play(musica, True, 2.0)                # loop, 2 s de fundido

monedas = [[40, 40], [120, 30], [200, 50], [280, 40], [80, 140], [240, 130]]
visible = [True] * len(monedas)
x, y = 152.0, 90.0
flip, juntadas, pausada = FW_FLIP_NONE, 0, False

while fw_frame():
    # --- Controles de audio ---
    if fw_was_key_pressed(FW_KEY_M):
        pausada = not pausada
        fw_music_pause() if pausada else fw_music_resume()
    vol = fw_audio_master_volume()
    if fw_was_key_pressed(FW_KEY_KP_PLUS) or fw_was_key_pressed(FW_KEY_EQUALS):
        fw_audio_set_master_volume(vol + 0.1)
    if fw_was_key_pressed(FW_KEY_KP_MINUS) or fw_was_key_pressed(FW_KEY_MINUS):
        fw_audio_set_master_volume(vol - 0.1)

    # --- Movimiento (igual que el ejemplo 05) ---
    ax = fw_axis_x()
    x += ax * 90 * fw_delta()
    y += fw_axis_y() * 90 * fw_delta()
    if ax < 0: flip = FW_FLIP_H
    if ax > 0: flip = FW_FLIP_NONE

    for ty in range(0, fw_screen_height(), 16):
        for tx in range(0, fw_screen_width(), 16):
            fw_draw_texture(piso, tx, ty)

    t = fw_time()
    for i, (mx, my) in enumerate(monedas):
        if not visible[i]:
            continue
        if fw_circles_overlap(x + 8, y + 8, 7, mx + 8, my + 8, 6):
            visible[i] = False
            juntadas += 1
            # paneo: -1 (izquierda) .. +1 (derecha) segun donde esta la moneda
            pan = (mx + 8) / fw_screen_width() * 2 - 1
            fw_sound_play_ex(bling, 0.8, pan, fw_random_float(0.9, 1.2), False)
            continue
        fw_draw_texture_ex(moneda, 0, 0, 0, 0, mx, my, 16, 16, 8, 8,
                           t * 90 + i * 30, FW_FLIP_NONE, FW_WHITE)
    if not any(visible):                        # ronda completa: festejo mas agudo
        fw_sound_play_ex(bling, 1.0, 0, 1.5, False)
        visible = [True] * len(monedas)

    fw_draw_frame(slime, 16, 16, int(t * 8), x, y, flip)

    estado = "pausa" if pausada else "on"
    fw_draw_debug_text(f"Monedas: {juntadas}   Volumen: {round(fw_audio_master_volume() * 100)}%   Musica: {estado}",
                       4, 4, FW_WHITE)
    fw_draw_debug_text("M: musica   +/-: volumen", 4, 170, FW_GRAY)

fw_shutdown()
