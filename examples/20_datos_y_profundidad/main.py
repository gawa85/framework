"""Ejemplo 20 - Datos (JSON) y orden por profundidad

Un personaje camina por un pueblo con arboles y casas y junta monedas.

  Flechas / WASD   caminar
  F5               guardar la partida (posicion, monedas, tiempo)
  F9               cargar la partida guardada
  R                recargar assets/mundo.json sin cerrar el juego

El mundo (arboles, casas, monedas) sale de assets/mundo.json: se edita a
mano y R lo recarga (contenido por datos). La partida es otro .json, en la
carpeta del usuario. Entre los arboles, el personaje pasa por delante o
por detras segun donde tiene los pies: fw_sort_depth(y de los pies).

Novedades: fw_data_* y fw_sort_begin / fw_sort_depth / fw_sort_end.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_MUNDO = 640
ALTO_MUNDO = 360
VELOCIDAD = 80           # pixeles por segundo
ALCANCE = 10             # pixeles: mas cerca, la moneda se junta

mundo = 0                # lo que se leyo de mundo.json
jugador_x = 0.0          # los pies del personaje
jugador_y = 0.0
tiempo = 0.0             # segundos jugados
juntadas = set()         # numeros de las monedas juntadas
mensaje = ""
segundos_mensaje = 0.0   # cuanto mas se ve el mensaje


def campo(datos, lista, i, nombre):
    """Un numero de un elemento de una lista: campo(mundo, "casas", 2, "x") lee "casas[2].x"."""
    return fw_data_get_number(datos, f"{lista}[{i}].{nombre}", 0)


def mostrar_mensaje(texto, segundos):
    global mensaje, segundos_mensaje
    mensaje = texto
    segundos_mensaje = segundos


def preparar_teclas():
    fw_action_bind_key("izquierda", FW_KEY_LEFT)
    fw_action_bind_key("izquierda", FW_KEY_A)
    fw_action_bind_key("derecha", FW_KEY_RIGHT)
    fw_action_bind_key("derecha", FW_KEY_D)
    fw_action_bind_key("arriba", FW_KEY_UP)
    fw_action_bind_key("arriba", FW_KEY_W)
    fw_action_bind_key("abajo", FW_KEY_DOWN)
    fw_action_bind_key("abajo", FW_KEY_S)


def contar_monedas():
    """Cuantas monedas hay en el mundo."""
    return fw_data_count(mundo, "monedas")


def mover_jugador(dt):
    global jugador_x, jugador_y
    avance = VELOCIDAD * dt
    direccion_x = fw_action_axis("izquierda", "derecha")    # -1, 0 o 1
    direccion_y = fw_action_axis("arriba", "abajo")
    jugador_x = fw_clamp(jugador_x + direccion_x * avance, 5, ANCHO_MUNDO - 5)
    jugador_y = fw_clamp(jugador_y + direccion_y * avance, 16, ALTO_MUNDO - 5)


def juntar_monedas(monedas):
    for i in range(monedas):
        x = campo(mundo, "monedas", i, "x")
        y = campo(mundo, "monedas", i, "y")
        if i not in juntadas and fw_distance(jugador_x, jugador_y, x, y) < ALCANCE:
            juntadas.add(i)


def guardar_partida(monedas):
    """La partida es un objeto JSON armado con caminos ("jugador.x", ...)."""
    partida = fw_data_create()
    fw_data_set_number(partida, "jugador.x", jugador_x)
    fw_data_set_number(partida, "jugador.y", jugador_y)
    fw_data_set_number(partida, "tiempo", tiempo)
    fw_data_set_list(partida, "monedas_juntadas")
    for i in sorted(juntadas):
        fw_data_set_number(partida, "monedas_juntadas[]", i)   # [] = agregar al final

    if fw_data_save(partida, archivo_partida):
        mostrar_mensaje("Partida guardada", 2)
    else:
        mostrar_mensaje("No se pudo guardar", 2)
    fw_data_free(partida)


def cargar_partida():
    global jugador_x, jugador_y, tiempo
    partida = fw_data_load(archivo_partida)
    if not partida:
        mostrar_mensaje("Todavia no hay partida guardada", 2)
        return
    jugador_x = fw_data_get_number(partida, "jugador.x", jugador_x)
    jugador_y = fw_data_get_number(partida, "jugador.y", jugador_y)
    tiempo = fw_data_get_number(partida, "tiempo", 0)

    juntadas.clear()
    for i in range(fw_data_count(partida, "monedas_juntadas")):
        moneda = int(fw_data_get_number(partida, f"monedas_juntadas[{i}]", 0))
        juntadas.add(moneda)
    fw_data_free(partida)
    mostrar_mensaje("Partida cargada", 2)


def recargar_mundo():
    """Si el archivo tiene un error, sigue el mundo de antes."""
    global mundo
    nuevo = fw_data_load("assets/mundo.json")
    if nuevo:
        fw_data_free(mundo)
        mundo = nuevo
        mostrar_mensaje("mundo.json recargado", 3)
    else:
        mostrar_mensaje(fw_last_error()[:100], 3)       # el error, hasta 100 letras


def color_de(nombre):
    """Con un nombre que no conoce, la casa queda gris."""
    if nombre == "rojo":
        return fw_rgb(170, 70, 60)
    if nombre == "azul":
        return fw_rgb(70, 100, 170)
    return fw_rgb(150, 150, 150)


def dibujar_casas():
    for i in range(fw_data_count(mundo, "casas")):
        x = campo(mundo, "casas", i, "x")
        y = campo(mundo, "casas", i, "y")
        ancho = campo(mundo, "casas", i, "w")
        alto = campo(mundo, "casas", i, "h")
        color = color_de(fw_data_get_text(mundo, f"casas[{i}].color", ""))

        fw_sort_depth(y + alto)                               # la base de la casa
        fw_fill_rect(x, y, ancho, alto, color)
        fw_fill_triangle(x - 4, y, x + ancho / 2, y - 18, x + ancho + 4, y, fw_rgb(90, 50, 40))
        fw_fill_rect(x + ancho / 2 - 5, y + alto - 14, 10, 14, fw_rgb(60, 40, 30))   # puerta


def dibujar_arbol(x, y):
    fw_fill_rect(x - 2, y - 14, 4, 14, fw_rgb(100, 70, 40))
    fw_fill_circle(x, y - 22, 12, fw_rgb(40, 120, 60))
    fw_fill_circle(x - 4, y - 25, 6, fw_rgb(60, 150, 80))


def dibujar_arboles():
    for i in range(fw_data_count(mundo, "arboles")):
        x = campo(mundo, "arboles", i, "x")
        y = campo(mundo, "arboles", i, "y")
        fw_sort_depth(y)                                      # los pies del arbol
        dibujar_arbol(x, y)


def dibujar_monedas(monedas):
    for i in range(monedas):
        if i in juntadas:
            continue
        x = campo(mundo, "monedas", i, "x")
        y = campo(mundo, "monedas", i, "y")
        fw_sort_depth(y)
        fw_fill_circle(x, y - 3, 3, fw_rgb(250, 210, 60))


def dibujar_jugador():
    fw_sort_depth(jugador_y)                                  # los pies del personaje
    fw_fill_rect(jugador_x - 5, jugador_y - 14, 10, 14, fw_rgb(60, 80, 200))
    fw_fill_circle(jugador_x, jugador_y - 17, 4, fw_rgb(240, 200, 160))


def dibujar_interfaz(monedas):
    fw_draw_debug_text(f"Monedas {len(juntadas)}/{monedas}   {tiempo:.0f} s", 4, 4, FW_WHITE)
    fw_draw_debug_text("F5 guardar  F9 cargar  R recargar mundo", 4, 170, fw_rgb(230, 240, 220))
    if segundos_mensaje > 0:
        fw_draw_debug_text(mensaje, 4, 16, FW_YELLOW)


if not fw_init("20 - Datos y profundidad", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(90, 140, 70))

mundo = fw_data_load("assets/mundo.json")
if not mundo:
    print(fw_last_error())
    fw_shutdown()
    sys.exit(1)
archivo_partida = fw_save_path("fw-ejemplos", "20_datos") + "partida.json"
jugador_x = fw_data_get_number(mundo, "inicio.x", 100)
jugador_y = fw_data_get_number(mundo, "inicio.y", 100)

preparar_teclas()
fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO)

while fw_frame():
    dt = fw_delta()
    tiempo += dt
    segundos_mensaje -= dt

    # logica
    mover_jugador(dt)
    monedas = contar_monedas()
    juntar_monedas(monedas)

    # entrada
    if fw_was_key_pressed(FW_KEY_F5):
        guardar_partida(monedas)
    if fw_was_key_pressed(FW_KEY_F9):
        cargar_partida()
    if fw_was_key_pressed(FW_KEY_R):
        recargar_mundo()

    # dibujo: lo de aca adentro se ordena por profundidad
    fw_camera_follow(jugador_x, jugador_y, 6)
    fw_sort_begin()
    dibujar_casas()
    dibujar_arboles()
    dibujar_monedas(monedas)
    dibujar_jugador()
    fw_sort_end()

    # interfaz, en coordenadas de pantalla
    fw_camera_reset()
    dibujar_interfaz(monedas)
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
