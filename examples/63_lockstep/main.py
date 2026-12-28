"""Ejemplo 63 - Lockstep: estrategia en red

Dos ejercitos de 8 unidades. Por la red no viaja donde esta cada unidad:
solo las ordenes ("mover 120 80"). Las dos maquinas simulan lo mismo,
paso a paso, con numeros enteros, y comparan un resumen del estado para
saber que siguen iguales. Solo (S) el otro ejercito lo mueve un bot que
usa el azar dentro de los pasos: con la misma semilla hace lo mismo.

  S         jugar solo (contra el bot)
  H         ser servidor (puerto 5050); Enter arranca con los conectados
  J         unirse a un servidor en esta maquina (127.0.0.1)
  Click     mandar mis unidades ahi
  Esc       salir

Para probar en red: abrir dos veces el ejemplo, H en una y J en la otra,
y Enter en la del servidor.

Novedades: fw_lockstep_start, fw_lockstep_running, fw_lockstep_players,
fw_lockstep_me, fw_lockstep_seed, fw_lockstep_send, fw_lockstep_next_tick,
fw_lockstep_tick, fw_lockstep_command_count, fw_lockstep_command_player,
fw_lockstep_command_text, fw_lockstep_checksum, fw_lockstep_mix,
fw_lockstep_desync_tick, fw_lockstep_waiting, fw_lockstep_waiting_for,
fw_lockstep_alpha, fw_lockstep_player_left.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
PUERTO = 5050
PASOS = 20           # pasos de simulacion por segundo
DEMORA = 3           # las ordenes se ejecutan 3 pasos despues
EJERCITOS = 2
UNIDADES = 8
ESCALA = 16          # posiciones en 1/16 de pixel: enteros exactos
RAPIDEZ = 48         # 1/16 de pixel por paso

MENU, ESPERANDO, JUGANDO = 0, 1, 2


class Unidad:
    def __init__(self):
        self.x = self.y = 0                  # ahora (en 1/16 de pixel)
        self.antes_x = self.antes_y = 0      # en el paso anterior: para dibujar suave
        self.destino_x = self.destino_y = 0


tropas = [[Unidad() for _ in range(UNIDADES)] for _ in range(EJERCITOS)]
estado = MENU
hay_bot = False
resumen = 0


# ---- Simulacion: solo enteros, solo dentro de los pasos -------------------

def preparar_ejercitos():
    for e in range(EJERCITOS):
        for i, u in enumerate(tropas[e]):
            u.x = (60 + e * 360 + (i % 2) * 20) * ESCALA
            u.y = (60 + (i // 2) * 40) * ESCALA
            u.antes_x, u.antes_y = u.x, u.y
            u.destino_x, u.destino_y = u.x, u.y


def mandar(ejercito, x, y):
    """En formacion: dos columnas alrededor del punto"""
    for i, u in enumerate(tropas[ejercito]):
        u.destino_x = (x - 10 + (i % 2) * 20) * ESCALA
        u.destino_y = (y - 45 + (i // 2) * 30) * ESCALA


def acercar(desde, hasta):
    if hasta > desde + RAPIDEZ:
        return desde + RAPIDEZ
    if hasta < desde - RAPIDEZ:
        return desde - RAPIDEZ
    return hasta


def ejecutar_orden(jugador, orden):
    partes = orden.split()
    if len(partes) == 3 and partes[0] == "mover" and jugador < EJERCITOS:
        mandar(jugador, int(partes[1]), int(partes[2]))


def simular_paso():
    global resumen
    for i in range(fw_lockstep_command_count()):
        ejecutar_orden(fw_lockstep_command_player(i), fw_lockstep_command_text(i))
    if hay_bot and fw_lockstep_tick() % 40 == 0:            # el bot: azar dentro del paso
        x = fw_random_int(60, ANCHO - 60)                   # primero x y despues y, en lineas
        y = fw_random_int(90, ALTO - 50)                    # aparte: el orden tiene que ser fijo
        mandar(1, x, y)
    resumen = 0
    for e in range(EJERCITOS):
        for u in tropas[e]:
            u.antes_x, u.antes_y = u.x, u.y
            u.x = acercar(u.x, u.destino_x)
            u.y = acercar(u.y, u.destino_y)
            resumen = fw_lockstep_mix(resumen, u.x)
            resumen = fw_lockstep_mix(resumen, u.y)
    fw_lockstep_checksum(resumen)


# ---- Arranque y red ---------------------------------------------------------

def empezar():
    global hay_bot, estado
    fw_random_seed(fw_lockstep_seed())
    preparar_ejercitos()
    hay_bot = fw_lockstep_players() == 1
    estado = JUGANDO


def atender_menu():
    global estado
    if fw_was_key_pressed(FW_KEY_S):
        fw_lockstep_start(PASOS, DEMORA, 1234)
        empezar()
    if fw_was_key_pressed(FW_KEY_H) and fw_net_host(PUERTO, 3):
        estado = ESPERANDO
    if fw_was_key_pressed(FW_KEY_J) and fw_net_connect("127.0.0.1", PUERTO):
        estado = ESPERANDO


def atender_espera():
    while fw_net_poll() != FW_NET_NONE:
        pass
    if fw_net_is_host() and fw_was_key_pressed(FW_KEY_ENTER):
        fw_lockstep_start(PASOS, DEMORA, fw_random_int(1, 1000000))
        empezar()
    if not fw_net_is_host() and fw_lockstep_running():      # llego el aviso del servidor
        empezar()


# ---- Dibujo -------------------------------------------------------------------

def dibujar_unidades():
    alfa = fw_lockstep_alpha()
    for e in range(EJERCITOS):
        for u in tropas[e]:
            x = fw_lerp(u.antes_x, u.x, alfa) / ESCALA
            y = fw_lerp(u.antes_y, u.y, alfa) / ESCALA
            fw_fill_circle(x, y, 7, colores[e])
            fw_draw_circle(x, y, 7, fw_rgb(20, 20, 30))


def dibujar_datos():
    fw_fill_rect(0, 0, ANCHO, 26, fw_rgba(0, 0, 0, 170))
    linea = "paso %d   jugadores %d   yo %d   resumen %08X" % (
        fw_lockstep_tick(), fw_lockstep_players(), fw_lockstep_me(), resumen)
    fw_draw_debug_text(linea, 4, 4, FW_WHITE)
    aviso = "iguales en todas las maquinas"
    color = fw_rgb(150, 230, 150)
    if fw_lockstep_waiting():
        aviso = "esperando al jugador %d..." % fw_lockstep_waiting_for()
        color = fw_rgb(240, 220, 120)
    if fw_lockstep_player_left(1 - fw_lockstep_me()) and fw_lockstep_players() > 1:
        aviso = "el otro jugador se fue"
        color = fw_rgb(240, 220, 120)
    if fw_lockstep_desync_tick() >= 0:
        aviso = "DESINCRONIZADOS desde el paso %d" % fw_lockstep_desync_tick()
        color = fw_rgb(255, 90, 90)
    fw_draw_debug_text(aviso, 4, 15, color)


def dibujar_menu():
    fw_draw_debug_text("LOCKSTEP", 200, 70, FW_WHITE)
    if estado == MENU:
        fw_draw_debug_text("S  jugar solo (contra el bot)", 120, 110, fw_rgb(220, 220, 230))
        fw_draw_debug_text("H  ser servidor", 120, 126, fw_rgb(220, 220, 230))
        fw_draw_debug_text("J  unirse (127.0.0.1)", 120, 142, fw_rgb(220, 220, 230))
        return
    if fw_net_is_host():
        linea = "servidor: %d conectados. Enter para empezar" % fw_net_peer_count()
        fw_draw_debug_text(linea, 90, 120, fw_rgb(240, 220, 120))
        return
    texto = "conectando..."
    if fw_net_is_connected():
        texto = "conectado: esperando que empiece el servidor"
    fw_draw_debug_text(texto, 90, 120, fw_rgb(240, 220, 120))


if not fw_init("63 - Lockstep", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX)
colores = [fw_rgb(90, 140, 240), fw_rgb(224, 96, 74)]

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    fw_clear(fw_rgb(34, 44, 36))
    if estado == MENU:
        atender_menu()
    elif estado == ESPERANDO:
        atender_espera()
    if estado != JUGANDO:
        dibujar_menu()
        continue

    if fw_was_mouse_pressed(FW_MOUSE_LEFT):      # la orden viaja; no se mueve nada aca
        fw_lockstep_send("mover %d %d" % (int(fw_mouse_x()), int(fw_mouse_y())))
    while fw_net_poll() != FW_NET_NONE:
        pass
    while fw_lockstep_next_tick():
        simular_paso()
    dibujar_unidades()
    dibujar_datos()

fw_net_close()
fw_shutdown()
