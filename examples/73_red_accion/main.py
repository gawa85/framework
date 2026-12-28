"""Ejemplo 73 - Red de accion: sala, prediccion e interpolacion

Abrirlo dos (o mas) veces. Cada uno busca partidas en la red local; si no
encuentra ninguna, abre la suya (servidor) y los que vienen despues la
encuentran y entran. En la sala cada uno aprieta Enter cuando esta listo
y, con todos listos, el servidor arranca. En la arena cada uno mueve su
circulo: el servidor manda, cada cliente predice lo propio (no espera la
respuesta para moverse) y ve a los demas interpolados.

  Flechas / WASD   mover              L   lag simulado: 0, 100 o 250 ms
  Enter            listo (en la sala) P   perder el 10% de los paquetes
  Esc              salir              O   prediccion si / no

El aro es donde el servidor dice que esta cada uno. Sin prediccion el
propio circulo va detras del aro y se siente pesado; con prediccion va
adelante y el servidor lo alcanza.

Novedades: fw_link_host, fw_link_connect, fw_link_discover, fw_link_poll,
fw_link_event_peer, fw_link_event_address, fw_link_me, fw_link_ping,
fw_link_simulate, fw_link_peer_count, fw_link_peer, fw_lobby_set_name,
fw_lobby_set_ready, fw_lobby_count, fw_lobby_player, fw_lobby_name,
fw_lobby_is_ready, fw_lobby_all_ready, fw_lobby_start, fw_lobby_started,
fw_replica_set, fw_replica_remove, fw_replica_next_input,
fw_replica_input_buttons, fw_replica_send_input, fw_replica_pending_count,
fw_replica_pending_buttons, fw_replica_count, fw_replica_id, fw_replica_x,
fw_replica_y, fw_replica_latest_x, fw_replica_latest_y.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
PUERTO = 5000
PASOS = 60              # pasos por segundo, iguales en todos
VELOCIDAD = 120         # pixeles por segundo
RADIO = 10
MAX_JUGADORES = 33      # numeros de par: el servidor es el 1
TIEMPO_BUSCAR = 0.6     # segundos esperando respuestas de otras partidas

IZQUIERDA = 1
DERECHA = 2
ARRIBA = 4
ABAJO = 8

BUSCANDO = 0
SALA = 1
ARENA = 2

LAGS = [0, 100, 250]

fase = BUSCANDO
espera = TIEMPO_BUSCAR
listo = False
nombre_puesto = False
lag_elegido = 0
perdida = False
prediccion = True
jugador_x = [0.0] * MAX_JUGADORES      # servidor: la verdad
jugador_y = [0.0] * MAX_JUGADORES
hay_jugador = [False] * MAX_JUGADORES
mio_x = 0.0                            # cliente: lo propio, predicho
mio_y = 0.0


def color_de(par):
    if par % 4 == 1:
        return fw_rgb(240, 200, 60)
    if par % 4 == 2:
        return fw_rgb(90, 170, 250)
    if par % 4 == 3:
        return fw_rgb(240, 100, 90)
    return fw_rgb(120, 220, 120)


def botones_apretados():
    botones = 0
    if fw_is_key_down(FW_KEY_LEFT) or fw_is_key_down(FW_KEY_A):
        botones |= IZQUIERDA
    if fw_is_key_down(FW_KEY_RIGHT) or fw_is_key_down(FW_KEY_D):
        botones |= DERECHA
    if fw_is_key_down(FW_KEY_UP) or fw_is_key_down(FW_KEY_W):
        botones |= ARRIBA
    if fw_is_key_down(FW_KEY_DOWN) or fw_is_key_down(FW_KEY_S):
        botones |= ABAJO
    return botones


def mover(x, y, botones):
    """Un paso de movimiento: lo usan el servidor (la verdad) y el cliente (la prediccion)"""
    paso = VELOCIDAD / PASOS
    if botones & IZQUIERDA:
        x -= paso
    if botones & DERECHA:
        x += paso
    if botones & ARRIBA:
        y -= paso
    if botones & ABAJO:
        y += paso
    x = fw_clamp(x, RADIO, ANCHO - RADIO)
    y = fw_clamp(y, 40 + RADIO, ALTO - RADIO)
    return x, y


def agregar_jugador(par):
    hay_jugador[par] = True
    jugador_x[par] = 40.0 + par * 50
    jugador_y[par] = 150


def sacar_jugador(par):
    hay_jugador[par] = False
    fw_replica_remove(par)


def dejar_de_buscar():
    """Nadie contesto: se abre una partida; si el puerto ya esta tomado, hay una aca"""
    global fase
    if fw_link_host(PUERTO, 8, "Arena del ejemplo 73"):
        agregar_jugador(FW_LINK_SERVER)
    else:
        fw_link_connect("127.0.0.1", PUERTO)
    fase = SALA


def leer_red():
    global fase
    evento = fw_link_poll()
    while evento != FW_LINK_NONE:
        par = fw_link_event_peer()
        if evento == FW_LINK_FOUND and fase == BUSCANDO:
            fw_link_connect(fw_link_event_address(), 0)
            fase = SALA
        if evento == FW_LINK_CONNECTED and fw_link_is_host():
            agregar_jugador(par)
            if fase == ARENA:
                fw_lobby_start("arena")                 # para el que entra tarde
        if evento == FW_LINK_DISCONNECTED and fw_link_is_host():
            sacar_jugador(par)
        if evento == FW_LINK_DISCONNECTED and par == FW_LINK_SERVER:
            fw_quit()                                   # el servidor se fue
        evento = fw_link_poll()


def manejar_teclas():
    global lag_elegido, perdida, prediccion, listo
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_L):
        lag_elegido = (lag_elegido + 1) % 3
        fw_link_simulate(LAGS[lag_elegido], LAGS[lag_elegido] / 5, 10 if perdida else 0)
    if fw_was_key_pressed(FW_KEY_P):
        perdida = not perdida
        fw_link_simulate(LAGS[lag_elegido], LAGS[lag_elegido] / 5, 10 if perdida else 0)
    if fw_was_key_pressed(FW_KEY_O):
        prediccion = not prediccion
    if fase == SALA and fw_was_key_pressed(FW_KEY_ENTER):
        listo = not listo
        fw_lobby_set_ready(listo)


def actualizar_sala():
    global nombre_puesto, fase
    if not nombre_puesto and fw_link_me() != 0:
        fw_lobby_set_name("Jugador %d" % fw_link_me())
        nombre_puesto = True
    if fw_link_is_host() and fw_lobby_all_ready():
        fw_lobby_start("arena")
    if fw_lobby_started():
        fase = ARENA


def paso_servidor():
    """El servidor aplica las entradas de cada cliente, mueve lo suyo y manda la foto"""
    yo = FW_LINK_SERVER
    jugador_x[yo], jugador_y[yo] = mover(jugador_x[yo], jugador_y[yo], botones_apretados())
    for i in range(fw_link_peer_count()):
        par = fw_link_peer(i)
        while fw_replica_next_input(par):
            botones = fw_replica_input_buttons()
            jugador_x[par], jugador_y[par] = mover(jugador_x[par], jugador_y[par], botones)
    for par in range(1, MAX_JUGADORES):
        if hay_jugador[par]:
            fw_replica_set(par, jugador_x[par], jugador_y[par], 0, 0)


def paso_cliente():
    """El cliente manda lo que aprieta y predice: lo ultimo del servidor + lo no confirmado"""
    global mio_x, mio_y
    yo = fw_link_me()
    fw_replica_send_input(botones_apretados(), 0, 0)
    if not fw_replica_exists(yo):
        return
    mio_x = fw_replica_latest_x(yo)
    mio_y = fw_replica_latest_y(yo)
    for i in range(fw_replica_pending_count()):
        mio_x, mio_y = mover(mio_x, mio_y, fw_replica_pending_buttons(i))


def dibujar_sala():
    fw_draw_debug_text("SALA DE ESPERA", 180, 60, FW_WHITE)
    for i in range(fw_lobby_count()):
        par = fw_lobby_player(i)
        estado = "listo" if fw_lobby_is_ready(par) else "..."
        linea = "%-12s %s" % (fw_lobby_name(par), estado)
        fw_draw_debug_text(linea, 160, 90 + i * 14, color_de(par))
    fw_draw_debug_text("Enter: listo", 180, 220, fw_rgb(160, 160, 170))


def dibujar_jugador(id):
    x = fw_replica_x(id)
    y = fw_replica_y(id)
    propio = id == fw_link_me() and not fw_link_is_host()
    if propio and prediccion:
        x = mio_x
        y = mio_y
    if propio and not prediccion:
        x = fw_replica_latest_x(id)
        y = fw_replica_latest_y(id)
    fw_fill_circle(x, y, RADIO, color_de(id))
    fw_draw_circle(fw_replica_latest_x(id), fw_replica_latest_y(id), RADIO + 3, FW_WHITE)


def dibujar_arena():
    fw_fill_rect(0, 40, ANCHO, ALTO - 40, fw_rgb(30, 34, 44))
    for i in range(fw_replica_count()):
        dibujar_jugador(fw_replica_id(i))


def dibujar_estado():
    papel = "servidor" if fw_link_is_host() else "cliente"
    ping = 0 if fw_link_is_host() else fw_link_ping(FW_LINK_SERVER)
    linea = "%s %d  ping %3.0f ms  lag %3.0f  perdida %s  prediccion %s" % (
        papel, fw_link_me(), ping, LAGS[lag_elegido], "10%" if perdida else "no",
        "si" if prediccion else "no")
    fw_draw_debug_text(linea, 6, 8, FW_WHITE)
    linea = "sin confirmar: %d   L lag  P perdida  O prediccion" % fw_replica_pending_count()
    fw_draw_debug_text(linea, 6, 22, fw_rgb(160, 160, 170))


if not fw_init("73 - Red de accion", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
fw_set_fixed_step(PASOS)
fw_link_discover(PUERTO)

while fw_frame():
    leer_red()
    manejar_teclas()
    if fase == BUSCANDO:
        espera -= fw_delta()
        if espera <= 0:
            dejar_de_buscar()
    if fase == SALA:
        actualizar_sala()
    while fw_fixed_update():
        if fase == ARENA and fw_link_is_host():
            paso_servidor()
        if fase == ARENA and not fw_link_is_host():
            paso_cliente()
    fw_clear(fw_rgb(16, 18, 24))
    if fase == BUSCANDO:
        fw_draw_debug_text("buscando partidas...", 170, 130, FW_WHITE)
    if fase == SALA:
        dibujar_sala()
    if fase == ARENA:
        dibujar_arena()
    dibujar_estado()

fw_shutdown()
