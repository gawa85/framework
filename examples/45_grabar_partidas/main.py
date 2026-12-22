"""Ejemplo 45 - Grabar y repetir partidas, entrada simulada

Juntar monedas con un circulo. Se puede grabar una partida y verla otra
vez identica (las monedas salen en los mismos lugares porque la semilla
del azar tambien se graba), o dejar jugar a un piloto automatico que
aprieta las flechas con fw_input_simulate_key, como si fuera una persona.
Si se graba mientras juega el piloto, la grabacion es suya.

  Flechas / WASD   mover
  G                empezar / terminar de grabar (partida.rec)
  R                repetir la ultima grabacion (Esc la corta)
  P                piloto automatico si / no
  Esc              salir

Para probar un juego sin tocarlo: FW_RECORD=partida.rec graba desde que
arranca y FW_REPLAY=partida.rec la repite y sale solo al terminar.

Novedades: fw_record_start, fw_record_stop, fw_record_is_active,
fw_record_frames, fw_replay_start, fw_replay_stop, fw_replay_is_active,
fw_replay_frame, fw_replay_length, fw_replay_live_key,
fw_input_simulate_key.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 480     # pantalla logica
ALTO_PANTALLA = 270
VELOCIDAD = 130          # pixeles por segundo
RADIO_JUGADOR = 8
RADIO_MONEDA = 5
MONEDAS = 5
ARCHIVO = "partida.rec"
DIRECCIONES = 4

# Las flechas que aprieta el piloto
FLECHAS = [FW_KEY_RIGHT, FW_KEY_LEFT, FW_KEY_DOWN, FW_KEY_UP]

jugador_x, jugador_y = 0.0, 0.0
monedas_x = [0.0] * MONEDAS
monedas_y = [0.0] * MONEDAS
puntos = 0
tiempo = 0.0
piloto = False
sostenidas = [False] * DIRECCIONES   # flechas que el piloto tiene apretadas


def poner_moneda(i):
    monedas_x[i] = fw_random_float(20, ANCHO_PANTALLA - 20)
    monedas_y[i] = fw_random_float(40, ALTO_PANTALLA - 20)


def empezar_partida():
    """Todo vuelve al principio: grabar y repetir arrancan desde aca."""
    global jugador_x, jugador_y, puntos, tiempo
    fw_random_randomize()                # grabando, la semilla queda en el archivo
    jugador_x = ANCHO_PANTALLA / 2
    jugador_y = ALTO_PANTALLA / 2
    puntos = 0
    tiempo = 0.0
    for i in range(MONEDAS):
        poner_moneda(i)


def grabar():
    if fw_record_is_active():
        fw_record_stop()
        return
    if fw_record_start(ARCHIVO):
        empezar_partida()


def apretar(direccion, quiere):
    """El piloto suelta lo que tenia apretado: la repeticion trae su propia entrada."""
    if sostenidas[direccion] == quiere:
        return
    fw_input_simulate_key(FLECHAS[direccion], quiere)   # llega en el proximo frame
    sostenidas[direccion] = quiere


def repetir():
    global piloto
    piloto = False
    for d in range(DIRECCIONES):
        apretar(d, False)
    if fw_replay_start(ARCHIVO):
        empezar_partida()


def pilotear():
    """Va hacia la moneda mas cercana apretando flechas, como una persona."""
    cercana = 0
    for i in range(1, MONEDAS):
        d = fw_distance(jugador_x, jugador_y, monedas_x[i], monedas_y[i])
        if d < fw_distance(jugador_x, jugador_y, monedas_x[cercana], monedas_y[cercana]):
            cercana = i
    dx = monedas_x[cercana] - jugador_x
    dy = monedas_y[cercana] - jugador_y
    apretar(0, dx > 3)
    apretar(1, dx < -3)
    apretar(2, dy > 3)
    apretar(3, dy < -3)


def mover_jugador(dt):
    global jugador_x, jugador_y
    jugador_x += fw_axis_x() * VELOCIDAD * dt
    jugador_y += fw_axis_y() * VELOCIDAD * dt
    jugador_x = fw_clamp(jugador_x, RADIO_JUGADOR, ANCHO_PANTALLA - RADIO_JUGADOR)
    jugador_y = fw_clamp(jugador_y, 30, ALTO_PANTALLA - RADIO_JUGADOR)


def juntar_monedas():
    global puntos
    for i in range(MONEDAS):
        distancia = fw_distance(jugador_x, jugador_y, monedas_x[i], monedas_y[i])
        if distancia < RADIO_JUGADOR + RADIO_MONEDA:
            puntos += 1
            poner_moneda(i)


def dibujar_juego():
    fw_clear(fw_rgb(24, 28, 36))
    for i in range(MONEDAS):
        fw_fill_circle(monedas_x[i], monedas_y[i], RADIO_MONEDA, fw_rgb(250, 210, 60))
    color = fw_rgb(90, 150, 255)
    if piloto:
        color = fw_rgb(120, 220, 140)
    fw_fill_circle(jugador_x, jugador_y, RADIO_JUGADOR, color)


def dibujar_interfaz():
    fw_fill_rect(0, 0, ANCHO_PANTALLA, 26, fw_rgba(0, 0, 0, 150))
    fw_draw_debug_text(f"Puntos {puntos}   Tiempo {tiempo:.1f}", 4, 4, FW_WHITE)
    if fw_record_is_active():
        texto = f"GRABANDO  {fw_record_frames()} frames  (G termina)"
        fw_draw_debug_text(texto, 4, 15, FW_RED)
    elif fw_replay_is_active():
        texto = f"REPITIENDO  {fw_replay_frame()} / {fw_replay_length()}  (Esc corta)"
        fw_draw_debug_text(texto, 4, 15, fw_rgb(120, 200, 255))
    else:
        fw_draw_debug_text("G grabar   R repetir   P piloto", 4, 15, fw_rgb(180, 180, 190))


if not fw_init("45 - Grabar y repetir partidas", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX)
empezar_partida()

while fw_frame():
    dt = fw_delta()

    # entrada: repitiendo, el teclado real no le llega al juego
    if fw_replay_is_active():
        if fw_replay_live_key() == FW_KEY_ESCAPE:
            fw_replay_stop()
    else:
        if fw_was_key_pressed(FW_KEY_ESCAPE):
            fw_quit()
        if fw_was_key_pressed(FW_KEY_G):
            grabar()
        if fw_was_key_pressed(FW_KEY_R):
            repetir()
        if fw_was_key_pressed(FW_KEY_P):
            piloto = not piloto
        if piloto:
            pilotear()
        else:
            for d in range(DIRECCIONES):
                apretar(d, False)

    # logica
    tiempo += dt
    mover_jugador(dt)
    juntar_monedas()

    # dibujo
    dibujar_juego()

    # interfaz
    dibujar_interfaz()

fw_shutdown()
