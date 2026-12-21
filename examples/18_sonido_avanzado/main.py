"""Ejemplo 18 - Sonido avanzado: grupos, variacion, sonido en el espacio y
musica que cruza de una a otra.
 - Caminando (flechas / A D): pasos con variacion de tono y volumen.
 - La abeja zumba DONDE ESTA: se oye mas fuerte cerca y del lado en que esta.
 - Clic en el mundo: una campana suena en ese lugar.
 - A la derecha de la mitad la musica cruza a la de accion (y vuelve).
 - El panel regula grupos enteros (efectos, musica, interfaz), aunque ya suenen.
Novedades: fw_audio_set_group_volume, fw_sound_set_group,
fw_sound_set_variation, fw_sound_set_max_voices, fw_sound_play_at,
fw_voice_set_position, fw_audio_set_listener, fw_music_crossfade.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 960

if not fw_init("18 - Sonido avanzado", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(16, 18, 28))

paso = fw_sound_load("assets/paso.wav")
zumbido = fw_sound_load("assets/zumbido.wav")
campana = fw_sound_load("assets/campana.wav")
click = fw_sound_load("assets/click.wav")
calma = fw_music_load("assets/musica_calma.wav")
accion = fw_music_load("assets/musica_accion.wav")
if not all((paso, zumbido, campana, click, calma, accion)):
    print("Faltan sonidos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
fw_sound_set_variation(paso, 0.08, 0.2)      # cada paso suena un poco distinto
fw_sound_set_max_voices(paso, 3)
fw_sound_set_group(click, FW_AUDIO_UI)
fw_audio_set_hearing_range(260)

for tecla in (FW_KEY_LEFT, FW_KEY_A):
    fw_action_bind_key("izquierda", tecla)
for tecla in (FW_KEY_RIGHT, FW_KEY_D):
    fw_action_bind_key("derecha", tecla)
fw_camera_set_bounds(0, 0, ANCHO, 180)

x, reloj_pasos = 120.0, 0.0
abeja = fw_sound_play_ex(zumbido, 0.8, 0, 1, True)   # en loop
campanas = []                                       # (x, y, momento)
general, efectos, musica, interfaz = 1.0, 1.0, 0.7, 1.0
oyente_movil = True

while fw_frame():
    dt = fw_delta()
    mover = fw_action_axis("izquierda", "derecha")
    x = fw_clamp(x + mover * 90 * dt, 8, ANCHO - 8)
    reloj_pasos -= dt
    if mover != 0 and reloj_pasos <= 0:
        fw_sound_play_at(paso, x, 150)
        reloj_pasos = 0.28

    # La abeja da vueltas en la zona de la derecha y el zumbido la sigue
    t = fw_time()
    bx, by = 700 + math.cos(t * 0.7) * 160, 80 + math.sin(t * 1.4) * 30
    fw_voice_set_position(abeja, bx, by)

    # Musica segun la zona: cruzar a la otra (si ya suena, no hace nada)
    fw_music_crossfade(calma if x < ANCHO / 2 else accion, True, 1.5)

    fw_camera_follow(x, 90, 6)
    mx = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y())
    my = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y())
    if fw_was_mouse_pressed(FW_MOUSE_LEFT) and not fw_ui_is_hovered():
        fw_sound_play_at(campana, mx, my)
        campanas = campanas[-7:] + [(mx, my, t)]

    # Mundo
    fw_fill_rect(0, 0, ANCHO / 2, 180, fw_rgb(22, 34, 52))
    fw_fill_rect(ANCHO / 2, 0, ANCHO / 2, 180, fw_rgb(52, 24, 30))
    fw_fill_rect(0, 160, ANCHO, 20, fw_rgb(60, 64, 80))
    fw_draw_debug_text("zona calma", 200, 20, fw_rgb(120, 160, 220))
    fw_draw_debug_text("zona de accion", 640, 20, fw_rgb(230, 120, 120))
    lx, ly = (fw_camera_x(), fw_camera_y()) if oyente_movil else (ANCHO / 2, 90)
    fw_draw_circle(lx, ly, 260, fw_rgba(255, 255, 255, 30))   # hasta donde se oye
    fw_fill_circle(lx, ly, 2, FW_WHITE)
    for cx, cy, ct in campanas:
        edad = t - ct
        if edad < 1.2:
            fw_draw_circle(cx, cy, 4 + edad * 40, fw_rgba(255, 220, 120, int(255 * (1 - edad / 1.2))))
    fw_fill_circle(bx, by, 5, fw_rgb(250, 210, 60))
    fw_fill_rect(bx - 2, by - 1, 4, 2, fw_rgb(30, 30, 30))
    fw_fill_rect(x - 5, 146, 10, 14, fw_rgb(120, 230, 150))

    # Panel: grupos enteros
    fw_ui_begin("Volumen", 4, 4, 130)
    general = fw_ui_slider("General", general, 0, 1)
    efectos = fw_ui_slider("Efectos", efectos, 0, 1)
    musica = fw_ui_slider("Musica", musica, 0, 1)
    interfaz = fw_ui_slider("Interfaz", interfaz, 0, 1)
    movil = bool(fw_ui_checkbox("Oyente movil", oyente_movil))
    if fw_ui_button("Probar click"):
        fw_sound_play(click)
    fw_ui_end()
    fw_audio_set_master_volume(general)
    fw_audio_set_group_volume(FW_AUDIO_SFX, efectos)
    fw_audio_set_group_volume(FW_AUDIO_MUSIC, musica)
    fw_audio_set_group_volume(FW_AUDIO_UI, interfaz)
    if movil != oyente_movil:
        oyente_movil = movil
        fw_sound_play(click)
        if movil:
            fw_audio_listener_auto()                 # sigue a la camara
        else:
            fw_audio_set_listener(ANCHO / 2, 90)     # fijo en el centro del mundo
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
