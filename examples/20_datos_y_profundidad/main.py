"""Ejemplo 20 - Datos (JSON) y orden por profundidad
 - El mundo (arboles, casas, monedas) sale de assets/mundo.json: se edita
   a mano y R lo recarga sin cerrar el juego (contenido por datos).
 - F5 guarda la partida y F9 la carga (posicion, monedas, tiempo) en un
   .json en la carpeta del usuario.
 - Caminando entre los arboles, el personaje pasa por delante o por detras
   segun donde tiene los pies: fw_sort_depth(y de los pies).
Novedades: fw_data_* y fw_sort_begin / fw_sort_depth / fw_sort_end.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

COLORES = {"rojo": (170, 70, 60), "azul": (70, 100, 170)}


def dibujar_arbol(x, y):
    fw_fill_rect(x - 2, y - 14, 4, 14, fw_rgb(100, 70, 40))
    fw_fill_circle(x, y - 22, 12, fw_rgb(40, 120, 60))
    fw_fill_circle(x - 4, y - 25, 6, fw_rgb(60, 150, 80))


def num(datos, camino):
    return fw_data_get_number(datos, camino, 0)


if not fw_init("20 - Datos y profundidad", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(90, 140, 70))

mundo = fw_data_load("assets/mundo.json")
if not mundo:
    print(fw_last_error())
    fw_shutdown()
    sys.exit(1)
partida = fw_save_path("fw-ejemplos", "20_datos") + "partida.json"
x, y = num(mundo, "inicio.x"), num(mundo, "inicio.y")
tiempo, aviso, mensaje = 0.0, 0.0, ""
juntadas = set()

for nombre, teclas in (("izq", (FW_KEY_LEFT, FW_KEY_A)), ("der", (FW_KEY_RIGHT, FW_KEY_D)),
                       ("arr", (FW_KEY_UP, FW_KEY_W)), ("aba", (FW_KEY_DOWN, FW_KEY_S))):
    for t in teclas:
        fw_action_bind_key(nombre, t)
fw_camera_set_bounds(0, 0, 640, 360)

while fw_frame():
    dt = fw_delta()
    tiempo += dt
    aviso -= dt
    x = fw_clamp(x + fw_action_axis("izq", "der") * 80 * dt, 5, 635)
    y = fw_clamp(y + fw_action_axis("arr", "aba") * 80 * dt, 16, 355)
    total = fw_data_count(mundo, "monedas")
    for i in range(total):
        if i not in juntadas and fw_distance(x, y, num(mundo, f"monedas[{i}].x"), num(mundo, f"monedas[{i}].y")) < 10:
            juntadas.add(i)

    # Guardar: un objeto JSON armado con caminos
    if fw_was_key_pressed(FW_KEY_F5):
        p = fw_data_create()
        fw_data_set_number(p, "jugador.x", x)
        fw_data_set_number(p, "jugador.y", y)
        fw_data_set_number(p, "tiempo", tiempo)
        fw_data_set_list(p, "monedas_juntadas")
        for i in sorted(juntadas):
            fw_data_set_number(p, "monedas_juntadas[]", i)
        mensaje = "Partida guardada" if fw_data_save(p, partida) else "No se pudo guardar"
        fw_data_free(p)
        aviso = 2
    # Cargar
    if fw_was_key_pressed(FW_KEY_F9):
        p = fw_data_load(partida)
        if p:
            x = fw_data_get_number(p, "jugador.x", x)
            y = fw_data_get_number(p, "jugador.y", y)
            tiempo = fw_data_get_number(p, "tiempo", 0)
            juntadas = {int(num(p, f"monedas_juntadas[{i}]")) for i in range(fw_data_count(p, "monedas_juntadas"))}
            fw_data_free(p)
            mensaje = "Partida cargada"
        else:
            mensaje = "Todavia no hay partida guardada"
        aviso = 2
    # Recargar el contenido
    if fw_was_key_pressed(FW_KEY_R):
        nuevo = fw_data_load("assets/mundo.json")
        if nuevo:
            fw_data_free(mundo)
            mundo, mensaje = nuevo, "mundo.json recargado"
        else:
            mensaje = fw_last_error()[:100]
        aviso = 3

    fw_camera_follow(x, y, 6)
    fw_sort_begin()                              # todo lo de aca se ordena por profundidad
    for i in range(fw_data_count(mundo, "casas")):
        c = f"casas[{i}]"
        cx, cy, cw, ch = (num(mundo, f"{c}.{k}") for k in "xywh")
        fw_sort_depth(cy + ch)                   # la base de la casa
        fw_fill_rect(cx, cy, cw, ch, fw_rgb(*COLORES.get(fw_data_get_text(mundo, c + ".color", ""), (150, 150, 150))))
        fw_fill_triangle(cx - 4, cy, cx + cw / 2, cy - 18, cx + cw + 4, cy, fw_rgb(90, 50, 40))
        fw_fill_rect(cx + cw / 2 - 5, cy + ch - 14, 10, 14, fw_rgb(60, 40, 30))
    for i in range(fw_data_count(mundo, "arboles")):
        ax, ay = num(mundo, f"arboles[{i}].x"), num(mundo, f"arboles[{i}].y")
        fw_sort_depth(ay)                        # los pies del arbol
        dibujar_arbol(ax, ay)
    for i in range(total):
        if i not in juntadas:
            mx, my = num(mundo, f"monedas[{i}].x"), num(mundo, f"monedas[{i}].y")
            fw_sort_depth(my)
            fw_fill_circle(mx, my - 3, 3, fw_rgb(250, 210, 60))
    fw_sort_depth(y)                             # los pies del personaje
    fw_fill_rect(x - 5, y - 14, 10, 14, fw_rgb(60, 80, 200))
    fw_fill_circle(x, y - 17, 4, fw_rgb(240, 200, 160))
    fw_sort_end()

    fw_camera_reset()
    fw_draw_debug_text(f"Monedas {len(juntadas)}/{total}   {tiempo:.0f} s", 4, 4, FW_WHITE)
    fw_draw_debug_text("F5 guardar  F9 cargar  R recargar mundo", 4, 170, fw_rgb(230, 240, 220))
    if aviso > 0:
        fw_draw_debug_text(mensaje, 4, 16, FW_YELLOW)
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
