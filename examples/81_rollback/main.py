"""Ejemplo 81 - Rollback: pelea en red sin esperar al otro

Dos luchadores en una arena. El jugador 2 "llega tarde": sus botones
tardan unos frames, como en una red con demora. El motor adivina lo que
hizo (lo mismo que antes), simula igual, y cuando llegan sus botones de
verdad vuelve atras y corrige en el mismo cuadro. Arriba se ve cuantas
correcciones hubo y cuantos frames tuvo que rehacer.

  Jugador 1: A D mover, W saltar, F golpe
  Jugador 2: flechas, Enter golpe
  L  demora del jugador 2 (0, 4 u 8 frames)
  H  ser servidor    C  conectarse a esta PC (en red cada uno usa A D W F)
  Esc  salir

Novedades: fw_rollback_start, fw_rollback_set_input, fw_rollback_next_frame,
fw_rollback_input, fw_rollback_get, fw_rollback_set, fw_rollback_random,
fw_rollback_resimulating, fw_rollback_set_lag, fw_rollback_rollbacks,
fw_rollback_last_depth, fw_rollback_confirmed_frame, fw_rollback_me.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180
PUERTO = 5300
DEMORA = 2
PISO = 140

# Botones: un bit cada uno
IZQUIERDA = 1
DERECHA = 2
SALTO = 4
GOLPE = 8

# El estado vive en el motor: 5 enteros por luchador
X = 0
Y = 1
VY = 2
VIDA = 3
ESPERA = 4
CAMPOS = 5
ESTADO = CAMPOS * 2

DEMORAS = [0, 4, 8]
demora = 1
golpe = 0


def campo(jugador, cual):
    return fw_rollback_get(jugador * CAMPOS + cual)


def poner(jugador, cual, valor):
    fw_rollback_set(jugador * CAMPOS + cual, valor)


def empezar_sin_red():
    fw_rollback_start(2, DEMORA, ESTADO)
    fw_rollback_set_lag(1, DEMORAS[demora])


def botones_jugador_1():
    b = 0
    if fw_is_key_down(FW_KEY_A):
        b |= IZQUIERDA
    if fw_is_key_down(FW_KEY_D):
        b |= DERECHA
    if fw_is_key_down(FW_KEY_W):
        b |= SALTO
    if fw_is_key_down(FW_KEY_F):
        b |= GOLPE
    return b


def botones_jugador_2():
    b = 0
    if fw_is_key_down(FW_KEY_LEFT):
        b |= IZQUIERDA
    if fw_is_key_down(FW_KEY_RIGHT):
        b |= DERECHA
    if fw_is_key_down(FW_KEY_UP):
        b |= SALTO
    if fw_is_key_down(FW_KEY_ENTER):
        b |= GOLPE
    return b


# ---- La simulacion: solo enteros, solo con lo que guarda el motor ----
def mover(j, botones):
    x = campo(j, X)
    if botones & IZQUIERDA:
        x -= 2
    if botones & DERECHA:
        x += 2
    if x < 10:
        x = 10
    if x > ANCHO - 26:
        x = ANCHO - 26
    poner(j, X, x)
    y = campo(j, Y)
    vy = campo(j, VY)
    if (botones & SALTO) and y == PISO:
        vy = -7
    y += vy
    vy += 1
    if y >= PISO:
        y = PISO
        vy = 0
    poner(j, Y, y)
    poner(j, VY, vy)


def pegar(j, botones):
    otro = 1 - j
    espera = campo(j, ESPERA)
    if espera > 0:
        poner(j, ESPERA, espera - 1)
        return
    if not (botones & GOLPE):
        return
    poner(j, ESPERA, 20)
    distancia = campo(otro, X) - campo(j, X)
    if distancia < -28 or distancia > 28:
        return
    dano = 10 + fw_rollback_random(6)
    poner(otro, VIDA, campo(otro, VIDA) - dano)
    if distancia > 0:
        poner(otro, X, campo(otro, X) + 12)
    else:
        poner(otro, X, campo(otro, X) - 12)
    if not fw_rollback_resimulating():      # al corregir no se repite el sonido
        fw_sound_play(golpe)


def simular_frame():
    if fw_rollback_frame() == 0:
        for j in range(2):
            poner(j, X, 80 + j * 140)
            poner(j, Y, PISO)
            poner(j, VIDA, 100)
    for j in range(2):
        mover(j, fw_rollback_input(j))
    for j in range(2):
        pegar(j, fw_rollback_input(j))
    for j in range(2):
        if campo(j, VIDA) <= 0:
            poner(j, VIDA, 100)


# ---- Teclas y red ----
def teclas():
    global demora
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_L) and not fw_net_is_connected():
        demora = (demora + 1) % 3
        fw_rollback_set_lag(1, DEMORAS[demora])
    if fw_was_key_pressed(FW_KEY_H):
        fw_rollback_stop()
        fw_net_host(PUERTO, 1)
    if fw_was_key_pressed(FW_KEY_C):
        fw_rollback_stop()
        fw_net_connect("127.0.0.1", PUERTO)
    evento = fw_net_poll()
    while evento != FW_NET_NONE:
        if evento == FW_NET_CONNECTED and fw_net_is_host():
            fw_rollback_start(2, DEMORA, ESTADO)
        evento = fw_net_poll()


def dar_botones():
    if fw_net_is_connected():
        fw_rollback_set_input(fw_rollback_me(), botones_jugador_1())
        return
    fw_rollback_set_input(0, botones_jugador_1())
    fw_rollback_set_input(1, botones_jugador_2())


# ---- Dibujo ----
def dibujar_luchador(j, color):
    x = campo(j, X)
    y = campo(j, Y)
    fw_fill_rect(x, y - 24, 16, 24, color)
    if campo(j, ESPERA) > 14:
        fw_fill_rect(x - 8, y - 16, 32, 4, FW_WHITE)
    barra = campo(j, VIDA)
    fw_fill_rect(10.0 + j * 170, 28, barra * 1.4, 6, color)


def dibujar_datos():
    if fw_net_is_connected():
        linea = "en red: soy el jugador %d" % (fw_rollback_me() + 1)
    else:
        linea = "demora del jugador 2: %d frames (L)" % DEMORAS[demora]
    fw_draw_debug_text(linea, 4, 4, FW_WHITE)
    linea = "correcciones %d (la ultima rehizo %d)" % (fw_rollback_rollbacks(),
                                                     fw_rollback_last_depth())
    fw_draw_debug_text(linea, 4, 14, fw_rgb(200, 200, 120))
    adivinados = fw_rollback_frame() + 1 - fw_rollback_confirmed_frame()
    linea = "frames adivinados ahora: %d" % adivinados
    fw_draw_debug_text(linea, 4, 44, fw_rgb(160, 160, 160))
    if fw_rollback_waiting():
        fw_draw_debug_text("esperando al otro...", 4, 164, fw_rgb(250, 150, 120))


if not fw_init("81 - Rollback", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
golpe = fw_sound_synth("wave=noise lowpass=1200 duration=0.08 release=0.06")
empezar_sin_red()

while fw_frame():
    teclas()
    dar_botones()
    while fw_rollback_next_frame():
        simular_frame()
    fw_clear(fw_rgb(24, 22, 30))
    fw_fill_rect(0, PISO, ANCHO, ALTO - PISO, fw_rgb(60, 50, 44))
    if fw_rollback_running():
        dibujar_luchador(0, fw_rgb(90, 160, 240))
        dibujar_luchador(1, fw_rgb(240, 110, 90))
    dibujar_datos()

fw_net_close()
fw_shutdown()
