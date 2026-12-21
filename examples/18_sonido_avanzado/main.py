"""Ejemplo 18 - Sonido avanzado

Un caminante recorre un mundo con dos zonas, una calma y una de accion,
mientras una abeja da vueltas zumbando del lado derecho.

  Flechas / A D   caminar (cada paso suena un poco distinto)
  Click           una campana suena en ese lugar del mundo
  Panel           volumen de cada grupo y oyente movil o fijo

El sonido tiene lugar en el mundo: la abeja se oye mas fuerte cerca y del
lado en que esta. Al pasar la mitad, la musica cruza a la de accion (y
vuelve). El panel regula grupos enteros (efectos, musica, interfaz),
aunque ya esten sonando.

Novedades: fw_audio_set_group_volume, fw_sound_set_group,
fw_sound_set_variation, fw_sound_set_max_voices, fw_sound_play_at,
fw_voice_set_position, fw_audio_set_listener, fw_music_crossfade.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_MUNDO = 960        # pixeles; en pantalla entran 320
ALTO_MUNDO = 180
VELOCIDAD = 90           # pixeles por segundo
ENTRE_PASOS = 0.28       # segundos entre un paso y el siguiente
ALCANCE_OIDO = 260       # pixeles: mas lejos no se oye
MAX_CAMPANAS = 8
DURACION_ONDA = 1.2      # segundos que se ve la onda de una campana

abeja = 0                # el zumbido que esta sonando
ahora = 0.0              # fw_time() de este frame
caminante_x = 120.0
reloj_pasos = 0.0        # cuanto falta para el proximo paso
abeja_x = 0.0
abeja_y = 0.0
campanas = []            # [(x, y, inicio), ...] las ultimas que sonaron, para dibujarlas
volumen_general = 1.0
volumen_efectos = 1.0
volumen_musica = 0.7
volumen_interfaz = 1.0
oyente_movil = True      # sigue a la camara o queda fijo


def cargar_sonidos():
    global paso, zumbido, campana, click, calma, accion
    paso = fw_sound_load("assets/paso.wav")
    zumbido = fw_sound_load("assets/zumbido.wav")
    campana = fw_sound_load("assets/campana.wav")
    click = fw_sound_load("assets/click.wav")
    calma = fw_music_load("assets/musica_calma.wav")
    accion = fw_music_load("assets/musica_accion.wav")
    return all((paso, zumbido, campana, click, calma, accion))


def preparar_sonidos():
    fw_sound_set_variation(paso, 0.08, 0.2)      # cada paso suena un poco distinto
    fw_sound_set_max_voices(paso, 3)
    fw_sound_set_group(click, FW_AUDIO_UI)
    fw_audio_set_hearing_range(ALCANCE_OIDO)


def preparar_teclas():
    fw_action_bind_key("izquierda", FW_KEY_LEFT)
    fw_action_bind_key("izquierda", FW_KEY_A)
    fw_action_bind_key("derecha", FW_KEY_RIGHT)
    fw_action_bind_key("derecha", FW_KEY_D)


def caminar(dt):
    """Los pasos suenan donde esta el caminante, no en el centro de la pantalla."""
    global caminante_x, reloj_pasos
    direccion = fw_action_axis("izquierda", "derecha")
    caminante_x = fw_clamp(caminante_x + direccion * VELOCIDAD * dt, 8, ANCHO_MUNDO - 8)

    reloj_pasos -= dt
    if direccion != 0 and reloj_pasos <= 0:
        fw_sound_play_at(paso, caminante_x, 150)
        reloj_pasos = ENTRE_PASOS


def mover_abeja():
    """La abeja da vueltas en la zona de la derecha y el zumbido la sigue."""
    global abeja_x, abeja_y
    abeja_x = 700 + math.cos(ahora * 0.7) * 160
    abeja_y = 80 + math.sin(ahora * 1.4) * 30
    fw_voice_set_position(abeja, abeja_x, abeja_y)


def elegir_musica():
    """Si la musica pedida ya suena, fw_music_crossfade no hace nada."""
    if caminante_x < ANCHO_MUNDO / 2:
        fw_music_crossfade(calma, True, 1.5)
    else:
        fw_music_crossfade(accion, True, 1.5)


def tocar_campana(x, y):
    """Con la lista llena, se olvida la mas vieja."""
    global campanas
    fw_sound_play_at(campana, x, y)
    campanas = campanas[-(MAX_CAMPANAS - 1):] + [(x, y, ahora)]


def dibujar_oyente():
    oyente_x = ANCHO_MUNDO / 2                    # fijo: el centro del mundo
    oyente_y = 90
    if oyente_movil:
        oyente_x = fw_camera_x()
        oyente_y = fw_camera_y()
    fw_draw_circle(oyente_x, oyente_y, ALCANCE_OIDO, fw_rgba(255, 255, 255, 30))
    fw_fill_circle(oyente_x, oyente_y, 2, FW_WHITE)


def dibujar_campanas():
    """Cada campana deja una onda que crece y se apaga."""
    for x, y, inicio in campanas:
        edad = ahora - inicio
        if edad >= DURACION_ONDA:
            continue
        radio = 4 + edad * 40
        opacidad = int(255 * (1 - edad / DURACION_ONDA))
        fw_draw_circle(x, y, radio, fw_rgba(255, 220, 120, opacidad))


def dibujar_mundo():
    fw_fill_rect(0, 0, ANCHO_MUNDO / 2, ALTO_MUNDO, fw_rgb(22, 34, 52))
    fw_fill_rect(ANCHO_MUNDO / 2, 0, ANCHO_MUNDO / 2, ALTO_MUNDO, fw_rgb(52, 24, 30))
    fw_fill_rect(0, 160, ANCHO_MUNDO, 20, fw_rgb(60, 64, 80))
    fw_draw_debug_text("zona calma", 200, 20, fw_rgb(120, 160, 220))
    fw_draw_debug_text("zona de accion", 640, 20, fw_rgb(230, 120, 120))

    dibujar_oyente()
    dibujar_campanas()

    # la abeja y el caminante
    fw_fill_circle(abeja_x, abeja_y, 5, fw_rgb(250, 210, 60))
    fw_fill_rect(abeja_x - 2, abeja_y - 1, 4, 2, fw_rgb(30, 30, 30))
    fw_fill_rect(caminante_x - 5, 146, 10, 14, fw_rgb(120, 230, 150))


def cambiar_oyente(movil):
    global oyente_movil
    oyente_movil = movil
    fw_sound_play(click)
    if movil:
        fw_audio_listener_auto()                    # sigue a la camara
    else:
        fw_audio_set_listener(ANCHO_MUNDO / 2, 90)  # fijo en el centro del mundo


def dibujar_panel():
    """El panel regula grupos enteros, aunque ya esten sonando."""
    global volumen_general, volumen_efectos, volumen_musica, volumen_interfaz
    fw_ui_begin("Volumen", 4, 4, 130)
    volumen_general = fw_ui_slider("General", volumen_general, 0, 1)
    volumen_efectos = fw_ui_slider("Efectos", volumen_efectos, 0, 1)
    volumen_musica = fw_ui_slider("Musica", volumen_musica, 0, 1)
    volumen_interfaz = fw_ui_slider("Interfaz", volumen_interfaz, 0, 1)
    movil = bool(fw_ui_checkbox("Oyente movil", oyente_movil))
    if fw_ui_button("Probar click"):
        fw_sound_play(click)
    fw_ui_end()

    fw_audio_set_master_volume(volumen_general)
    fw_audio_set_group_volume(FW_AUDIO_SFX, volumen_efectos)
    fw_audio_set_group_volume(FW_AUDIO_MUSIC, volumen_musica)
    fw_audio_set_group_volume(FW_AUDIO_UI, volumen_interfaz)
    if movil != oyente_movil:
        cambiar_oyente(movil)


if not fw_init("18 - Sonido avanzado", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(16, 18, 28))

if not cargar_sonidos():
    print("Faltan sonidos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
preparar_sonidos()
preparar_teclas()
fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO)
abeja = fw_sound_play_ex(zumbido, 0.8, 0, 1, True)     # en loop

while fw_frame():
    dt = fw_delta()
    ahora = fw_time()

    # logica
    caminar(dt)
    mover_abeja()
    elegir_musica()
    fw_camera_follow(caminante_x, 90, 6)

    # entrada: un click sobre el panel no hace sonar campanas
    mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y())
    mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y())
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) and not fw_ui_is_hovered():
        tocar_campana(mouse_x, mouse_y)

    # dibujo
    dibujar_mundo()

    # interfaz
    dibujar_panel()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
