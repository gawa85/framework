"""Ejemplo 29 - Red: varios jugadores moviendo su cuadrado.
Abrir el ejemplo dos (o mas) veces: el primero no encuentra a nadie y se
vuelve servidor; los demas se conectan a el. Flechas/WASD para moverse.
Para jugar entre dos computadoras, cambiar "localhost" por la IP del servidor.
Mensajes: el cliente manda "x y"; el servidor reenvia "id x y" a los demas.
Novedades: fw_net_host, fw_net_connect, fw_net_poll, fw_net_event_peer,
fw_net_event_text, fw_net_send, fw_net_broadcast, fw_net_is_host.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

PUERTO = 5000
otros = {}                                         # id -> (x, y); el servidor es el 0

if not fw_init("29 - Red", 640, 360, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_random_randomize()                              # cada ventana arranca en otro lugar
fw_net_connect("localhost", PUERTO)                # si no hay nadie, sere el servidor
x, y, envio = fw_random_float(40, 600), fw_random_float(40, 320), 0.0

while fw_frame():
    while True:
        ev = fw_net_poll()
        if ev == FW_NET_NONE:
            break
        de = fw_net_event_peer()
        if ev == FW_NET_DISCONNECTED and not fw_net_is_host() and not fw_net_is_connected():
            if fw_net_host(PUERTO, 8):
                print("Soy el servidor (puerto", PUERTO, ")")
        elif ev == FW_NET_CONNECTED:
            print("Conectado:", de)
        elif ev == FW_NET_DISCONNECTED and fw_net_is_host():
            otros.pop(de, None)
            fw_net_broadcast(f"{de} -9999 0")      # avisar que se fue
        elif ev == FW_NET_MESSAGE:
            partes = fw_net_event_text().split()
            if fw_net_is_host():                   # "x y": reenviar a los demas
                if len(partes) != 2:
                    continue
                ident, mx, my = de, float(partes[0]), float(partes[1])
                for i in range(fw_net_peer_count()):
                    if fw_net_peer(i) != de:
                        fw_net_send(fw_net_peer(i), f"{de} {mx:.0f} {my:.0f}")
            else:
                if len(partes) != 3:
                    continue
                ident, mx, my = int(partes[0]), float(partes[1]), float(partes[2])
            if mx > -9000:
                otros[ident] = (mx, my)
            else:
                otros.pop(ident, None)

    x = fw_clamp(x + fw_axis_x() * 150 * fw_delta(), 0, 620)
    y = fw_clamp(y + fw_axis_y() * 150 * fw_delta(), 0, 340)
    envio -= fw_delta()
    if envio <= 0 and fw_net_is_connected():       # 20 veces por segundo
        envio = 0.05
        if fw_net_is_host():
            fw_net_broadcast(f"0 {x:.0f} {y:.0f}")
        else:
            fw_net_send(FW_NET_SERVER, f"{x:.0f} {y:.0f}")

    fw_clear(fw_rgb(30, 34, 48))
    for ox, oy in otros.values():
        fw_fill_rect(ox, oy, 20, 20, fw_rgb(90, 160, 255))
    fw_fill_rect(x, y, 20, 20, fw_rgb(255, 200, 60))
    estado = "Servidor" if fw_net_is_host() else "Cliente" if fw_net_is_connected() else "Buscando..."
    fw_draw_debug_text(f"{estado} - {fw_net_peer_count()} conectados", 8, 8, FW_WHITE)
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
