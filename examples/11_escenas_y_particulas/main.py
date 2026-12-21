"""Ejemplo 11 - Escenas y particulas

Un mini juego completo: MENU -> JUEGO -> (PAUSA) -> FIN -> MENU.
Esquiva los meteoros y junta monedas.

  Flechas / WASD / stick   mover al slime
  Enter                    jugar / volver al menu
  P o Escape               pausa
  Q (en pausa)             salir al menu

Novedades: fw_scene_go / fw_scene_current / fw_scene_entered (pantallas
con fundido), fw_scene_push / fw_scene_pop / fw_scene_below (pausa encima
del juego congelado), fw_emitter_* (nieve, fuego, explosiones, brillos,
humo) y fw_set_time_scale(0) para congelar todo.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

# las escenas son numeros; MENU = 0 es la inicial
MENU, JUEGO, PAUSA, FIN = range(4)

ANCHO = 320                 # pantalla logica
ALTO = 180
CANTIDAD_METEOROS = 7
VELOCIDAD = 120             # del jugador, en pixeles por segundo
VIDAS_INICIALES = 3
PUNTOS_MONEDA = 5
TIEMPO_INVENCIBLE = 1.0     # segundos sin recibir golpes tras un choque
ESPERA_ENTRE_FUEGOS = 0.4   # segundos entre fuegos artificiales


class Meteoro:
    def __init__(self):
        self.x = 0.0
        self.y = 0.0
        self.velocidad = 0.0    # pixeles por segundo, hacia abajo
        self.radio = 0.0


meteoros = [Meteoro() for _ in range(CANTIDAD_METEOROS)]
jugador_x = 0.0         # esquina del slime
jugador_y = 0.0
flip = FW_FLIP_NONE     # hacia donde mira el slime
moneda_x = 0.0
moneda_y = 0.0
vidas = 0
puntos = 0
mejor_puntaje = 0
invencible = 0.0        # segundos que le quedan sin recibir golpes
espera_fuegos = 0.0     # segundos hasta el proximo fuego artificial

slime = 0
moneda = 0
titulo = 0
letra = 0

nieve = 0
fuego_izquierdo = 0
fuego_derecho = 0
explosion = 0
brillos = 0
humo = 0
fuegos_artificiales = 0


def nuevo_meteoro(meteoro):
    """Arriba de la pantalla, a una altura al azar para que no caigan todos juntos."""
    meteoro.radio = fw_random_float(5, 11)
    meteoro.x = fw_random_float(10, 310)
    meteoro.y = -meteoro.radio - fw_random_float(0, 160)
    meteoro.velocidad = fw_random_float(40, 90)


def nueva_moneda():
    global moneda_x, moneda_y
    moneda_x = fw_random_float(16, 296)
    moneda_y = fw_random_float(40, 150)


def cargar_archivos():
    global slime, moneda, titulo, letra
    slime = fw_texture_load("assets/slime.png")
    moneda = fw_texture_load("assets/moneda.png")
    titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 26)
    letra = fw_font_load("assets/DejaVuSans.ttf", 11)
    return slime and moneda and titulo and letra


def crear_particulas():
    """Cada emisor sale de un preset y, si hace falta, se ajusta."""
    global nieve, fuego_izquierdo, fuego_derecho, explosion, brillos, humo, fuegos_artificiales
    nieve = fw_emitter_create(FW_PARTICLES_SNOW)
    fw_emitter_set_position(nieve, 160, -5)
    fuego_izquierdo = fw_emitter_create(FW_PARTICLES_FIRE)
    fw_emitter_set_position(fuego_izquierdo, 40, 120)
    fuego_derecho = fw_emitter_create(FW_PARTICLES_FIRE)
    fw_emitter_set_position(fuego_derecho, 280, 120)
    explosion = fw_emitter_create(FW_PARTICLES_EXPLOSION)
    brillos = fw_emitter_create(FW_PARTICLES_SPARKLE)

    humo = fw_emitter_create(FW_PARTICLES_SMOKE)
    fw_emitter_set_rate(humo, 0)          # sin emision propia: lo manejamos a mano
    fw_emitter_set_life(humo, 0.4, 0.8)

    fuegos_artificiales = fw_emitter_create(FW_PARTICLES_EXPLOSION)
    fw_emitter_set_gravity(fuegos_artificiales, 0, 40)
    fw_emitter_set_life(fuegos_artificiales, 0.8, 1.4)


def empezar_partida():
    global jugador_x, jugador_y, vidas, puntos, invencible, flip
    jugador_x = 152.0
    jugador_y = 150.0
    vidas = VIDAS_INICIALES
    puntos = 0
    invencible = 0.0
    flip = FW_FLIP_NONE
    for meteoro in meteoros:
        nuevo_meteoro(meteoro)
    nueva_moneda()
    fw_emitter_clear(explosion)
    fw_emitter_clear(brillos)
    fw_emitter_clear(humo)


def mover_jugador():
    global jugador_x, jugador_y, flip, invencible
    eje_x = fw_axis_x()
    eje_y = fw_axis_y()
    paso = VELOCIDAD * fw_delta()
    jugador_x = fw_clamp(jugador_x + eje_x * paso, 0, 304)
    jugador_y = fw_clamp(jugador_y + eje_y * paso, 20, 164)
    if eje_x < 0:
        flip = FW_FLIP_H
    if eje_x > 0:
        flip = FW_FLIP_NONE

    # estela de brillos al moverse
    if eje_x != 0 or eje_y != 0:
        fw_emitter_set_position(brillos, jugador_x + 8, jugador_y + 14)
        fw_emitter_burst(brillos, 1)
    if invencible > 0:
        invencible -= fw_delta()


def mover_meteoros():
    global puntos, vidas, invencible
    for meteoro in meteoros:
        meteoro.y += meteoro.velocidad * fw_delta()

        # un mismo emisor deja humo detras de todos
        if fw_random_int(0, 2) == 0:
            fw_emitter_set_position(humo, meteoro.x, meteoro.y - meteoro.radio)
            fw_emitter_burst(humo, 1)

        # el que sale por abajo vuelve a caer y da un punto
        if meteoro.y - meteoro.radio > ALTO:
            nuevo_meteoro(meteoro)
            puntos += 1

        choca = fw_circles_overlap(jugador_x + 8, jugador_y + 10, 6,
                                   meteoro.x, meteoro.y, meteoro.radio)
        if invencible <= 0 and choca:
            fw_emitter_set_position(explosion, meteoro.x, meteoro.y)
            fw_emitter_burst(explosion, 60)
            nuevo_meteoro(meteoro)
            vidas -= 1
            invencible = TIEMPO_INVENCIBLE
            if vidas == 0:
                fw_scene_go(FIN)


def juntar_moneda():
    global puntos
    centro_x = moneda_x + 8
    centro_y = moneda_y + 8
    if not fw_circles_overlap(jugador_x + 8, jugador_y + 10, 8, centro_x, centro_y, 7):
        return
    fw_emitter_set_position(brillos, centro_x, centro_y)
    fw_emitter_burst(brillos, 30)
    puntos += PUNTOS_MONEDA
    nueva_moneda()


def dibujar_juego():
    fw_draw_texture(moneda, moneda_x, moneda_y)
    fw_emitter_draw(humo)
    for meteoro in meteoros:
        radio = meteoro.radio
        fw_fill_circle(meteoro.x, meteoro.y, radio, fw_rgb(120, 80, 60))
        # un reflejo mas claro arriba a la izquierda
        reflejo_x = meteoro.x - radio * 0.3
        reflejo_y = meteoro.y - radio * 0.3
        fw_fill_circle(reflejo_x, reflejo_y, radio * 0.4, fw_rgb(150, 105, 80))

    # parpadea mientras es invencible
    visible = invencible <= 0 or int(fw_time() * 12) % 2 == 0
    if visible:
        cuadro = int(fw_time() * 8) % 4
        fw_draw_frame(slime, 16, 16, cuadro, jugador_x, jugador_y, flip)
    fw_emitter_draw(brillos)
    fw_emitter_draw(explosion)

    fw_draw_text(letra, f"Puntos: {puntos}", 6, 4, FW_WHITE)
    for i in range(vidas):
        fw_fill_circle(306 - i * 12, 11, 4, FW_RED)


def escena_menu():
    fw_emitter_draw(nieve)
    fw_fill_rect(36, 120, 8, 30, fw_rgb(90, 60, 40))       # antorchas
    fw_fill_rect(276, 120, 8, 30, fw_rgb(90, 60, 40))
    fw_emitter_draw(fuego_izquierdo)
    fw_emitter_draw(fuego_derecho)
    fw_draw_text_aligned(titulo, "METEOROS", 160, 40, FW_ALIGN_CENTER, FW_YELLOW)

    # parpadea: medio segundo si, medio segundo no
    if int(fw_scene_time() * 2) % 2 == 0:
        fw_draw_text_aligned(letra, "Enter para jugar", 160, 100, FW_ALIGN_CENTER, FW_WHITE)
    if mejor_puntaje > 0:
        texto = f"Record: {mejor_puntaje}"
        fw_draw_text_aligned(letra, texto, 160, 150, FW_ALIGN_CENTER, FW_GRAY)

    if fw_was_key_pressed(FW_KEY_ENTER):
        fw_scene_go(JUEGO)
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()


def escena_juego():
    # solo al llegar desde el menu o el fin, no al volver de la pausa
    if fw_scene_entered():
        empezar_partida()
    mover_jugador()
    mover_meteoros()
    juntar_moneda()
    dibujar_juego()

    if fw_was_key_pressed(FW_KEY_P) or fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_set_time_scale(0)            # congela movimiento y particulas
        fw_scene_push(PAUSA)


def escena_pausa():
    if fw_scene_below() == JUEGO:       # la escena que quedo abajo de la pausa
        dibujar_juego()                 # congelada: fw_set_time_scale(0)
    fw_fill_rect(0, 0, ANCHO, ALTO, fw_rgba(0, 0, 0, 150))
    fw_draw_text_aligned(titulo, "PAUSA", 160, 60, FW_ALIGN_CENTER, FW_WHITE)
    fw_draw_text_aligned(letra, "P: seguir   Q: salir al menu", 160, 105, FW_ALIGN_CENTER, FW_GRAY)

    if fw_was_key_pressed(FW_KEY_P) or fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_set_time_scale(1)
        fw_scene_pop()
    elif fw_was_key_pressed(FW_KEY_Q):
        fw_set_time_scale(1)
        fw_scene_go(MENU)


def lanzar_fuego_artificial():
    """Un fuego artificial de un color al azar, en un lugar al azar."""
    color = fw_hsv(fw_random_float(0, 360), 0.7, 1, 1)
    apagado = color & 0xFFFFFF00            # el mismo color, transparente
    fw_emitter_set_colors(fuegos_artificiales, color, apagado)
    fw_emitter_set_position(fuegos_artificiales, fw_random_float(40, 280), fw_random_float(30, 90))
    fw_emitter_burst(fuegos_artificiales, 50)


def escena_fin():
    global mejor_puntaje, espera_fuegos
    if fw_scene_entered() and puntos > mejor_puntaje:
        mejor_puntaje = puntos

    espera_fuegos -= fw_delta()
    if espera_fuegos <= 0:
        espera_fuegos = ESPERA_ENTRE_FUEGOS
        lanzar_fuego_artificial()
    fw_emitter_draw(fuegos_artificiales)

    texto = f"Puntos: {puntos}   Record: {mejor_puntaje}"
    fw_draw_text_aligned(titulo, "FIN", 160, 50, FW_ALIGN_CENTER, FW_RED)
    fw_draw_text_aligned(letra, texto, 160, 100, FW_ALIGN_CENTER, FW_WHITE)
    fw_draw_text_aligned(letra, "Enter: volver al menu", 160, 130, FW_ALIGN_CENTER, FW_GRAY)

    if fw_was_key_pressed(FW_KEY_ENTER):
        fw_scene_go(MENU)


if not fw_init("11 - Escenas y particulas", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(16, 18, 36))

if not cargar_archivos():
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
crear_particulas()

# cada frame corre solo la escena actual
while fw_frame():
    escena = fw_scene_current()
    if escena == MENU:
        escena_menu()
    elif escena == JUEGO:
        escena_juego()
    elif escena == PAUSA:
        escena_pausa()
    elif escena == FIN:
        escena_fin()

fw_shutdown()
