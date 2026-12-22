"""Ejemplo 44 - Personajes por capas y paredes que se aclaran

Un caballero camina por una cripta isometrica dibujada con arte de verdad
(de Flare, CC-BY-SA 3.0): baldosas de distintos tamanos y un personaje
armado con cuatro imagenes (piernas, pecho, cabeza, espada) que se mueven
juntas. Cuando pasa detras de una pared, la pared se vuelve transparente.

  WASD / flechas   caminar
  Click            golpe
  T                tinte: normal, rojo, fantasma
  + / -            mas grande / mas chico
  V                paredes que se aclaran: si / no
  Esc              salir

Las baldosas vienen en assets/mazmorra.json: cada una con su recorte y su
punto de apoyo (el piso es un rombo; una pared, mucho mas alta). Las capas
del personaje copian la animacion de la primera con fw_anim_sync; la
espada va detras del cuerpo cuando mira hacia arriba o a la izquierda.

Novedades: fw_tileset_load, fw_tileset_set_variant_list,
fw_tileset_set_autotile_list, fw_anim_sync, fw_anim_set_tint,
fw_anim_set_scale, fw_anim_scale, fw_iso_set_reveal.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 1280
ALTO_PANTALLA = 720
ANCHO_CASILLA = 96       # pixeles del rombo
ALTO_CASILLA = 48
VELOCIDAD = 3.5          # casillas por segundo
CANTIDAD_CAPAS = 4
CAMINABLE = ".x"         # piso y huesos
ALTURA_REVELAR = 45      # pixeles: el pecho del personaje
RADIO_REVELAR = 70       # pixeles alrededor de ese punto
OPACIDAD_PARED = 0.3

# N=1 E=2 S=4 O=8: que pieza de pared va segun sus vecinas (0 = columna suelta)
PAREDES = "110,66,66,66,66,64,66,64,66,64,65,65,66,64,65,66"

PLANO = ("##############\n"
        "#............#\n"
        "#..x.........#\n"
        "#....#...#...#\n"
        "#............#\n"
        "#.........x..#\n"
        "#............#\n"
        "#....#...#...#\n"
        "#..x.........#\n"
        "#............#\n"
        "#............#\n"
        "##############")

# De abajo hacia arriba; la espada es la ultima
ARCHIVOS = [
    "assets/heroe_leather_pants.json",
    "assets/heroe_leather_chest.json",
    "assets/heroe_head_short.json",
    "assets/heroe_longsword.json",
]
ESPADA = 3

NOMBRES_TINTE = ["normal", "rojo", "fantasma"]

sala = 0
baldosas = 0
capas = []
heroe_col = 6.5
heroe_fila = 5.5
golpeando = False
tinte = 0               # 0 normal, 1 rojo, 2 fantasma
escala = 1.0
revelar = True


def preparar_sala():
    global sala, baldosas
    sala = fw_grid_from_text(PLANO)
    fw_grid_set_shape(sala, FW_GRID_ISO)
    fw_grid_set_cell_size(sala, ANCHO_CASILLA, ALTO_CASILLA)

    baldosas = fw_tileset_load("assets/mazmorra.json")
    fw_tileset_set_variant_list(baldosas, ".", "16,17,18,19,36,37,38")
    fw_tileset_set_variant_list(baldosas, "x", "176,177,178,179")
    fw_tileset_set_autotile_list(baldosas, "#", PAREDES, FW_AUTOTILE_EDGES, "#")
    fw_tileset_set_under(baldosas, "x#", ord("."))   # piso abajo de huesos y paredes
    fw_tileset_set_raised(baldosas, "#", True)        # altas: se ordenan con el personaje


def preparar_heroe():
    for archivo in ARCHIVOS:
        capas.append(fw_anim_load_aseprite(archivo))
    fw_anim_play(capas[0], "quieto")


def mover(paso_col, paso_fila):
    """Mueve si la casilla de destino se camina: primero en columnas, despues en filas."""
    global heroe_col, heroe_fila
    if fw_grid_is(sala, math.floor(heroe_col + paso_col), math.floor(heroe_fila), CAMINABLE):
        heroe_col += paso_col
    if fw_grid_is(sala, math.floor(heroe_col), math.floor(heroe_fila + paso_fila), CAMINABLE):
        heroe_fila += paso_fila


def mover_heroe(dt):
    """Solo se mueve la primera capa: las demas la copian."""
    global golpeando
    lider = capas[0]
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        fw_anim_play(lider, "golpe")
        fw_anim_restart(lider)
        golpeando = True
    if golpeando and fw_anim_finished(lider):
        golpeando = False
    if golpeando:
        return
    derecha = fw_axis_x()
    abajo = fw_axis_y()
    if derecha == 0 and abajo == 0:
        fw_anim_play(lider, "quieto")
        return
    fw_anim_play(lider, "correr")
    fw_anim_face(lider, derecha, abajo)              # hacia donde va en la pantalla

    # las flechas mueven en la pantalla: hay que pasarlas a la grilla
    paso_col = derecha + abajo
    paso_fila = abajo - derecha
    largo = math.sqrt(paso_col * paso_col + paso_fila * paso_fila)
    mover(paso_col / largo * VELOCIDAD * dt, paso_fila / largo * VELOCIDAD * dt)


def color_del_tinte():
    if tinte == 1:
        return fw_rgb(255, 110, 110)
    if tinte == 2:
        return fw_rgba(170, 200, 255, 120)          # el alfa lo hace transparente
    return FW_WHITE


def cambiar_escala(cambio):
    global escala
    escala = min(2.0, max(0.5, escala + cambio))


def vestir_capas():
    for i in range(CANTIDAD_CAPAS):
        if i > 0:
            fw_anim_sync(capas[i], capas[0])         # misma animacion, momento y direccion
        fw_anim_set_tint(capas[i], color_del_tinte())
        fw_anim_set_scale(capas[i], escala)


def espada_atras():
    """Mirando hacia arriba o a la izquierda, la espada queda detras del cuerpo."""
    direccion = fw_anim_direction(capas[0])
    return FW_DIR_SOUTHWEST <= direccion <= FW_DIR_NORTH


def dibujar_heroe():
    # todas en el mismo lugar: se dibujan en el orden en que se piden
    col = heroe_col - 0.5
    fila = heroe_fila - 0.5
    if espada_atras():
        fw_iso_draw_anim(capas[ESPADA], col, fila, 0, FW_FLIP_NONE)
    for i in range(CANTIDAD_CAPAS):
        if i != ESPADA:
            fw_iso_draw_anim(capas[i], col, fila, 0, FW_FLIP_NONE)
    if not espada_atras():
        fw_iso_draw_anim(capas[ESPADA], col, fila, 0, FW_FLIP_NONE)


def dibujar_sala():
    fw_clear(fw_rgb(12, 10, 16))
    fw_tileset_draw(baldosas, sala)
    dibujar_heroe()
    # las paredes delante del pecho del personaje se dibujan transparentes
    if revelar:
        fw_iso_set_reveal(heroe_col - 0.5, heroe_fila - 0.5, ALTURA_REVELAR * escala,
                          RADIO_REVELAR * escala, OPACIDAD_PARED)
    else:
        fw_iso_set_reveal(0, 0, 0, 0, 1)             # radio 0: apagado


def dibujar_interfaz():
    fw_camera_reset()
    fw_fill_rect(0, 0, ANCHO_PANTALLA, 26, fw_rgba(0, 0, 0, 170))
    paredes = "normales"
    if revelar:
        paredes = "se aclaran"
    texto = (f"Tinte (T): {NOMBRES_TINTE[tinte]}   Escala (+/-): {fw_anim_scale(capas[0]):.2f}"
             f"   Paredes (V): {paredes}")
    fw_draw_debug_text(texto, 8, 9, FW_WHITE)
    fw_draw_debug_text("WASD caminar   Click golpe", 8, ALTO_PANTALLA - 16, fw_rgb(200, 200, 210))


if not fw_init("44 - Personajes por capas y paredes que se aclaran", ANCHO_PANTALLA,
               ALTO_PANTALLA, 0):
    sys.exit(1)
fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA)          # el mismo rombo que la grilla
preparar_sala()
preparar_heroe()
if not baldosas or not capas[0]:
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

while fw_frame():
    dt = fw_delta()

    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_T):
        tinte = (tinte + 1) % 3
    if fw_was_key_pressed(FW_KEY_V):
        revelar = not revelar
    if fw_was_key_pressed(FW_KEY_EQUALS) or fw_was_key_pressed(FW_KEY_KP_PLUS):
        cambiar_escala(0.25)
    if fw_was_key_pressed(FW_KEY_MINUS) or fw_was_key_pressed(FW_KEY_KP_MINUS):
        cambiar_escala(-0.25)

    # logica
    mover_heroe(dt)
    vestir_capas()
    x = fw_iso_to_world_x(heroe_col, heroe_fila, 0)
    y = fw_iso_to_world_y(heroe_col, heroe_fila, 0)
    fw_camera_set(x, y - 40, 1, 0)

    # dibujo
    dibujar_sala()

    # interfaz
    dibujar_interfaz()

fw_shutdown()
