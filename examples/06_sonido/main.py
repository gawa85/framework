"""Ejemplo 06 - Sonido: efectos y musica

El juego de las monedas (ejemplo 05) ahora suena: cada moneda hace "bling"
con un tono al azar y se escucha del lado donde esta; de fondo hay musica
en loop, que entra de a poco.

  Flechas / WASD / stick   mover al slime
  M                        pausar o seguir la musica
  + / -                    subir o bajar el volumen general

Sin placa de sonido el juego funciona igual, en silencio.

Novedades: fw_sound_load, fw_sound_play_ex (volumen, paneo, tono),
fw_music_load/play/pause/resume, fw_audio_set_master_volume, fw_random_float.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

MONEDAS = 6
TAM = 16                    # lado de cada imagen, en pixeles
MEDIO = 8                   # mitad de TAM: del borde al centro
VELOCIDAD = 90              # del slime, en pixeles por segundo
RADIO_SLIME = 7             # para ver si toca una moneda
RADIO_MONEDA = 6
CUADROS_POR_SEGUNDO = 8     # de la animacion del slime
PASO_VOLUMEN = 0.1          # lo que cambia el volumen con + o -

# donde esta cada moneda (su esquina de arriba a la izquierda)
MONEDA_X = [40, 120, 200, 280, 80, 240]
MONEDA_Y = [40, 30, 50, 40, 140, 130]

imagen_slime = 0            # tira de 4 cuadros de 16x16
imagen_moneda = 0
imagen_piso = 0
sonido_moneda = 0           # el "bling"
musica = 0
x, y = 152.0, 90.0          # posicion del slime
volteo = FW_FLIP_NONE       # FW_FLIP_H cuando mira a la izquierda
visible = [True] * MONEDAS
juntadas = 0                # monedas juntadas en total
musica_pausada = False


def cargar_archivos():
    global imagen_slime, imagen_moneda, imagen_piso, sonido_moneda, musica
    imagen_slime = fw_texture_load("assets/slime.png")
    imagen_moneda = fw_texture_load("assets/moneda.png")
    imagen_piso = fw_texture_load("assets/piso.png")
    sonido_moneda = fw_sound_load("assets/moneda.wav")
    musica = fw_music_load("assets/musica.wav")
    return imagen_slime and imagen_moneda and imagen_piso and sonido_moneda and musica


def atender_teclas_de_audio():
    global musica_pausada
    if fw_was_key_pressed(FW_KEY_M):
        musica_pausada = not musica_pausada
        if musica_pausada:
            fw_music_pause()
        else:
            fw_music_resume()

    # el "+" del teclado principal comparte la tecla con el "="
    subir = fw_was_key_pressed(FW_KEY_KP_PLUS) or fw_was_key_pressed(FW_KEY_EQUALS)
    bajar = fw_was_key_pressed(FW_KEY_KP_MINUS) or fw_was_key_pressed(FW_KEY_MINUS)
    volumen = fw_audio_master_volume()
    if subir:
        fw_audio_set_master_volume(volumen + PASO_VOLUMEN)
    if bajar:
        fw_audio_set_master_volume(volumen - PASO_VOLUMEN)


def mover_slime():
    """Igual que en el ejemplo 05."""
    global x, y, volteo
    direccion_x = fw_axis_x()
    x += direccion_x * VELOCIDAD * fw_delta()
    y += fw_axis_y() * VELOCIDAD * fw_delta()
    if direccion_x < 0:
        volteo = FW_FLIP_H
    if direccion_x > 0:
        volteo = FW_FLIP_NONE


def juntar_monedas():
    """Cada moneda juntada suena con un tono distinto y del lado donde esta."""
    global juntadas
    for i in range(MONEDAS):
        if not visible[i]:
            continue
        centro_x = MONEDA_X[i] + MEDIO
        centro_y = MONEDA_Y[i] + MEDIO
        if fw_circles_overlap(x + MEDIO, y + MEDIO, RADIO_SLIME,
                              centro_x, centro_y, RADIO_MONEDA):
            visible[i] = False
            juntadas += 1
            # paneo: de -1 (izquierda) a +1 (derecha)
            paneo = centro_x / fw_screen_width() * 2 - 1
            tono = fw_random_float(0.9, 1.2)
            fw_sound_play_ex(sonido_moneda, 0.8, paneo, tono, False)


def reponer_monedas():
    """Ronda completa: un bling mas agudo de festejo y vuelven todas."""
    if any(visible):
        return
    fw_sound_play_ex(sonido_moneda, 1.0, 0, 1.5, False)
    for i in range(MONEDAS):
        visible[i] = True


def dibujar_piso():
    for baldosa_y in range(0, fw_screen_height(), TAM):
        for baldosa_x in range(0, fw_screen_width(), TAM):
            fw_draw_texture(imagen_piso, baldosa_x, baldosa_y)


def dibujar_monedas(tiempo):
    """Aca solo giran, sobre su centro."""
    for i in range(MONEDAS):
        if not visible[i]:
            continue
        angulo = tiempo * 90 + i * 30       # grados
        fw_draw_texture_ex(imagen_moneda, 0, 0, 0, 0,
                           MONEDA_X[i], MONEDA_Y[i], TAM, TAM,
                           MEDIO, MEDIO, angulo,
                           FW_FLIP_NONE, FW_WHITE)


def dibujar_interfaz():
    volumen = round(fw_audio_master_volume() * 100)     # en porcentaje
    estado_musica = "pausa" if musica_pausada else "on"
    fw_draw_debug_text(f"Monedas: {juntadas}   Volumen: {volumen}%   Musica: {estado_musica}",
                       4, 4, FW_WHITE)
    fw_draw_debug_text("M: musica   +/-: volumen", 4, 170, FW_GRAY)


if not fw_init("06 - Sonido", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
if not cargar_archivos():
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

fw_music_set_volume(0.5)
fw_music_play(musica, True, 2.0)        # en loop, entra en 2 segundos

while fw_frame():
    # entrada
    atender_teclas_de_audio()

    # logica
    mover_slime()
    juntar_monedas()

    # dibujo
    dibujar_piso()
    tiempo = fw_time()
    dibujar_monedas(tiempo)
    reponer_monedas()       # las repuestas se ven desde el frame que viene
    cuadro = int(tiempo * CUADROS_POR_SEGUNDO)
    fw_draw_frame(imagen_slime, TAM, TAM, cuadro, x, y, volteo)

    # interfaz
    dibujar_interfaz()

fw_shutdown()
