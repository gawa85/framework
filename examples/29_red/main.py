"""Ejemplo 29 - Red: varios jugadores moviendo su cuadrado

Cada ventana es un jugador: el cuadrado propio es amarillo y los de los
demas, azules. Abrir el ejemplo dos (o mas) veces: el primero no encuentra
a nadie y se vuelve servidor; los demas se conectan a el.

  Flechas / WASD   mover el cuadrado

Para jugar entre dos computadoras, cambiar "localhost" por la IP del servidor.
Mensajes: el cliente manda "x y"; el servidor reenvia "id x y" a los demas
(y "id -9999 0" cuando alguien se va).

Novedades: fw_net_host, fw_net_connect, fw_net_poll, fw_net_event_peer,
fw_net_event_text, fw_net_send, fw_net_broadcast, fw_net_is_host, fw_random_randomize.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

PUERTO = 5000
MAX_CLIENTES = 8
LADO = 20                # del cuadrado, en pixeles
VELOCIDAD = 150          # pixeles por segundo
INTERVALO_ENVIO = 0.05   # segundos: la posicion se manda 20 veces por segundo
FUERA = -9999            # x que avisa "este jugador se fue"

jugador_x = jugador_y = 0.0     # el cuadrado propio
espera_envio = 0.0              # segundos hasta el proximo envio
otros = {}                      # los cuadrados de los demas: id -> (x, y); el servidor es el 0


def hacerse_servidor():
    """Nadie contesto en el puerto: este programa pasa a ser el servidor."""
    if fw_net_host(PUERTO, MAX_CLIENTES):
        print(f"Soy el servidor (puerto {PUERTO})")


def anotar_otro(id_jugador, x, y):
    if x > -9000:                       # FUERA: se fue
        otros[id_jugador] = (x, y)
    else:
        otros.pop(id_jugador, None)


def se_fue(quien):
    """Solo el servidor: un cliente se desconecto y se les avisa a los demas."""
    otros.pop(quien, None)
    fw_net_broadcast(f"{quien} {FUERA} 0")


def recibir(quien, texto):
    partes = texto.split()
    if fw_net_is_host():
        # de un cliente llega "x y": se le agrega quien es y se reenvia a los demas
        if len(partes) != 2:
            return
        id_jugador = quien
        x = float(partes[0])
        y = float(partes[1])
        mensaje = f"{id_jugador} {x:.0f} {y:.0f}"
        for i in range(fw_net_peer_count()):
            if fw_net_peer(i) != quien:
                fw_net_send(fw_net_peer(i), mensaje)
    else:
        # del servidor llega "id x y"
        if len(partes) != 3:
            return
        id_jugador = int(partes[0])
        x = float(partes[1])
        y = float(partes[2])
    anotar_otro(id_jugador, x, y)


def atender_red():
    while True:
        evento = fw_net_poll()
        if evento == FW_NET_NONE:
            break
        quien = fw_net_event_peer()
        if evento == FW_NET_DISCONNECTED and not fw_net_is_host() and not fw_net_is_connected():
            hacerse_servidor()
        elif evento == FW_NET_CONNECTED:
            print(f"Conectado: {quien}")
        elif evento == FW_NET_DISCONNECTED and fw_net_is_host():
            se_fue(quien)
        elif evento == FW_NET_MESSAGE:
            recibir(quien, fw_net_event_text())


def mover():
    global jugador_x, jugador_y
    jugador_x = fw_clamp(jugador_x + fw_axis_x() * VELOCIDAD * fw_delta(), 0, 640 - LADO)
    jugador_y = fw_clamp(jugador_y + fw_axis_y() * VELOCIDAD * fw_delta(), 0, 360 - LADO)


def enviar_posicion():
    global espera_envio
    espera_envio -= fw_delta()
    if espera_envio > 0 or not fw_net_is_connected():
        return
    espera_envio = INTERVALO_ENVIO

    if fw_net_is_host():
        # el servidor es el 0
        fw_net_broadcast(f"0 {jugador_x:.0f} {jugador_y:.0f}")
    else:
        fw_net_send(FW_NET_SERVER, f"{jugador_x:.0f} {jugador_y:.0f}")


def dibujar_jugadores():
    for x, y in otros.values():
        fw_fill_rect(x, y, LADO, LADO, fw_rgb(90, 160, 255))
    fw_fill_rect(jugador_x, jugador_y, LADO, LADO, fw_rgb(255, 200, 60))


def dibujar_interfaz():
    estado = "Buscando..."
    if fw_net_is_host():
        estado = "Servidor"
    elif fw_net_is_connected():
        estado = "Cliente"

    texto = f"{estado} - {fw_net_peer_count()} conectados"
    fw_draw_debug_text(texto, 8, 8, FW_WHITE)


if not fw_init("29 - Red", 640, 360, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_random_randomize()                     # cada ventana arranca en otro lugar
fw_net_connect("localhost", PUERTO)       # si no hay nadie, sere el servidor
jugador_x = fw_random_float(40, 600)
jugador_y = fw_random_float(40, 320)

while fw_frame():
    # red
    atender_red()

    # entrada
    mover()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # logica
    enviar_posicion()

    # dibujo
    fw_clear(fw_rgb(30, 34, 48))
    dibujar_jugadores()

    # interfaz
    dibujar_interfaz()

fw_shutdown()
