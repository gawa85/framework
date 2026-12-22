"""Ejemplo 48 - Clima que cambia y agua que refleja

Un patio de noche con charcos y barro. El caballero se refleja en el agua
(fw_water: la imagen espejada se ondula y se tine), deja ondas al pisarla
y huellas en el barro (fw_decal). El clima cambia de a poco: lluvia
inclinada por el viento, niebla en bancos que se mueven y tormenta con
relampagos que iluminan todo un instante (fw_weather).

  WASD / flechas   mover al caballero
  1                despejado
  2                lluvia
  3                tormenta (lluvia, viento y relampagos)
  4                niebla
  L                un relampago ahora
  Esc              salir

Arte: 0x72, "16x16 DungeonTileset II" (CC0).

Novedades: fw_weather_set_rain, fw_weather_set_wind, fw_weather_set_fog,
fw_weather_set_storm, fw_weather_set_transition, fw_weather_lightning,
fw_weather_lightning_level, fw_weather_lightning_started, fw_weather_draw,
fw_water_setup, fw_water_set_color, fw_water_set_waves, fw_water_is_at,
fw_water_ripple, fw_water_begin, fw_water_reflect, fw_water_end.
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
EN_EL_AGUA = 0.6         # el agua y el barro frenan
CAMBIO_CLIMA = 3         # segundos que tarda en cambiar
PASO = 0.3               # segundos entre pisadas
FAROL_X = 100
FAROL_PIE = 52

# '~' agua, ',' barro, '.' piedra
MAPA = (
    "....................\n"
    "....................\n"
    "...~~~~.......,,,...\n"
    "..~~~~~~~....,,,,,..\n"
    "..~~~~~~~.....,,,...\n"
    "...~~~~~............\n"
    "....................\n"
    "..........~~~~~.....\n"
    ".........~~~~~~~....\n"
    "..........~~~~~.....\n"
    "....................\n"
    "....................\n"
)

CLIMAS = ["despejado", "lluvia", "tormenta", "niebla"]

mapa = None
hoja_caballero = None
caballero = None
caballero_x, caballero_y = 120.0, 122.0
hasta_el_paso = 0.0
clima = 0
cartel = 0.0             # segundos que queda el cartel del trueno


def cambiar_clima(nuevo):
    global clima
    clima = nuevo
    fw_weather_set_rain(0.5 if clima == 1 else 1.0 if clima == 2 else 0)
    fw_weather_set_wind(-0.6 if clima == 2 else -0.15)
    fw_weather_set_fog(0.9 if clima == 3 else 0.3 if clima == 2 else 0, fw_rgb(70, 76, 92))
    fw_weather_set_storm(10 if clima == 2 else 0)


def en_el_mapa(x, y, tipos):
    return fw_grid_is(mapa, fw_grid_col_at(mapa, x, y), fw_grid_row_at(mapa, x, y), tipos)


def mover_caballero(dt):
    """Caminar: el agua deja ondas y el barro huellas."""
    global caballero_x, caballero_y, hasta_el_paso
    frena = EN_EL_AGUA if en_el_mapa(caballero_x, caballero_y, "~,") else 1
    caballero_x += fw_axis_x() * VELOCIDAD * frena * dt
    caballero_y += fw_axis_y() * VELOCIDAD * frena * dt
    caballero_x = fw_clamp(caballero_x, 8, ANCHO_PANTALLA - 8)
    caballero_y = fw_clamp(caballero_y, 28, ALTO_PANTALLA - 2)
    camina = fw_axis_x() != 0 or fw_axis_y() != 0
    fw_anim_play(caballero, "correr" if camina else "quieto")

    hasta_el_paso -= dt
    if camina and hasta_el_paso <= 0:
        hasta_el_paso = PASO
        if fw_water_is_at(caballero_x, caballero_y):
            fw_water_ripple(caballero_x, caballero_y)
        elif en_el_mapa(caballero_x, caballero_y, ","):
            fw_decal_splat(caballero_x, caballero_y, 1, fw_rgba(40, 28, 16, 200))


def dibujar_piso():
    for fila in range(fw_grid_rows(mapa)):
        for col in range(fw_grid_cols(mapa)):
            tipo = chr(fw_grid_get(mapa, col, fila))
            color = fw_rgb(64, 62, 66) if (col + fila) % 2 else fw_rgb(56, 54, 60)
            if tipo == "~":
                color = fw_rgb(30, 42, 62)
            if tipo == ",":
                color = fw_rgb(58, 44, 30)
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color)
            if tipo == ".":
                fw_fill_rect(col * BALDOSA, fila * BALDOSA + BALDOSA - 1, BALDOSA, 1, fw_rgb(40, 38, 44))


def dibujar_farol(x, pie):
    """Un farol: un poste y una llama."""
    fw_fill_rect(x - 1, pie - 30, 3, 30, fw_rgb(30, 28, 32))
    fw_fill_rect(x - 3, pie - 36, 7, 6, fw_rgb(250, 190, 90))


def dibujar_reflejos():
    """Lo que se ve en el agua: el caballero y el farol, espejados."""
    fw_water_begin()
    fw_water_reflect(hoja_caballero, fw_anim_frame(caballero) * 16.0, 0, 16, 28,
                     round(caballero_x) - 8, round(caballero_y) - 28, 16, 28, FW_FLIP_NONE, FW_WHITE)
    fw_fill_rect(FAROL_X - 1, FAROL_PIE, 3, 30, fw_rgb(30, 28, 32))          # el farol, al reves
    fw_fill_rect(FAROL_X - 3, FAROL_PIE + 30, 7, 6, fw_rgb(250, 190, 90))
    fw_water_end()


def dibujar_luces():
    # el relampago aclara la noche
    relampago = fw_weather_lightning_level()
    luz = int(44 + 170 * relampago)
    fw_light_set_ambient(fw_rgb(luz, luz, int(min(255, luz * 1.3))))
    fw_light_add(FAROL_X, FAROL_PIE - 33, 80, fw_rgba(255, 180, 100, 255))
    fw_light_add(caballero_x, caballero_y - 10, 50, fw_rgba(150, 150, 190, 160))
    fw_light_draw()


def dibujar_interfaz():
    fw_draw_debug_text("clima: %s (1-4, L)" % CLIMAS[clima], 4, 4, FW_WHITE)
    if cartel > 0:
        fw_draw_debug_text("TRUENO", ANCHO_PANTALLA - 52, 4, fw_rgb(220, 220, 255))


if not fw_init("48 - Clima y agua", ANCHO_PANTALLA * ZOOM_VENTANA, ALTO_PANTALLA * ZOOM_VENTANA, 0):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL)
mapa = fw_grid_from_text(MAPA)
fw_grid_set_cell_size(mapa, BALDOSA, BALDOSA)
hoja_caballero = fw_texture_load("assets/caballero.png")
caballero = fw_anim_create(hoja_caballero, 16, 28)
fw_anim_add(caballero, "quieto", 0, 4, 6, FW_TRUE)
fw_anim_add(caballero, "correr", 4, 4, 12, FW_TRUE)
fw_anim_set_origin(caballero, 8, 28)

fw_water_setup(mapa, "~")
fw_water_set_color(fw_rgba(150, 175, 215, 190))
fw_water_set_waves(1, 6, 4)
fw_decal_setup(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA)
fw_weather_set_transition(CAMBIO_CLIMA)
cambiar_clima(1)
fw_post_set_vignette(0.8, fw_rgb(4, 4, 10))

while fw_frame():
    dt = fw_delta()

    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_1):
        cambiar_clima(0)
    if fw_was_key_pressed(FW_KEY_2):
        cambiar_clima(1)
    if fw_was_key_pressed(FW_KEY_3):
        cambiar_clima(2)
    if fw_was_key_pressed(FW_KEY_4):
        cambiar_clima(3)
    if fw_was_key_pressed(FW_KEY_L):
        fw_weather_lightning()

    # logica
    mover_caballero(dt)
    if fw_weather_lightning_started():
        cartel = 1
    cartel -= dt

    # dibujo
    fw_clear(FW_BLACK)
    dibujar_piso()
    fw_decal_draw()
    dibujar_reflejos()
    dibujar_farol(FAROL_X, FAROL_PIE)
    fw_anim_draw(caballero, round(caballero_x), round(caballero_y), FW_FLIP_NONE)
    dibujar_luces()
    fw_weather_draw()
    fw_post_draw()

    # interfaz
    dibujar_interfaz()

fw_shutdown()
