"""Ejemplo 77 - Multitud: 600 unidades, vecinos con grilla y caminos en hilos

Cada unidad se aparta de las que tiene pegadas. Para saber cuales son, en
vez de comparar cada una contra las otras 599 (360.000 cuentas por frame)
se pregunta a una grilla espacial, que solo mira las celdas de al lado.
Con un clic, todas buscan camino hasta ahi: son 600 busquedas A* que hacen
los otros nucleos del procesador mientras el juego sigue andando; cada
unidad sale cuando su camino esta listo.

  Clic  ir ahi      B  vecinos por fuerza bruta (comparar)
  H     con o sin hilos      Esc  salir

Al repetir una partida grabada los tiempos no se muestran (cambian en
cada maquina) y los caminos se hacen al pedirlos, para que de lo mismo.

Novedades: fw_space_create, fw_space_set, fw_space_query_radius,
fw_space_result, fw_path_request, fw_job_done, fw_job_path_length,
fw_job_path_col, fw_job_path_row, fw_job_free, fw_jobs_pending,
fw_jobs_set_threads, fw_jobs_threads.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
ARRIBA = 22                # barra de texto
COLUMNAS = 120
FILAS = 62
CASILLA = 4
UNIDADES = 600
CERCA = 3                  # a menos de esto, se apartan


class Unidad:
    def __init__(self, x, y):
        self.x = x             # en pixeles
        self.y = y
        self.camino = 0        # 0 = quieta
        self.paso = 0


mapa = 0
espacio = 0
unidades = []
empuje_x = []
empuje_y = []
fuerza_bruta = False
con_hilos = True
destino_col = -1
destino_fila = -1


def signo(valor):
    if valor > 0:
        return 1
    if valor < 0:
        return -1
    return 0


def columna_de(x):
    return x // CASILLA


def fila_de(y):
    return (y - ARRIBA) // CASILLA


def libre(x, y):
    col = columna_de(x)
    fila = fila_de(y)
    if col < 0 or fila < 0 or col >= COLUMNAS or fila >= FILAS:
        return False
    return fw_grid_get(mapa, col, fila) == ord(".")


def armar_mapa():
    global mapa
    mapa = fw_grid_create(COLUMNAS, FILAS, ord("."))
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA)
    fw_grid_set_origin(mapa, 0, ARRIBA)
    fw_grid_biomes(mapa, 3, 0.09, 0, "....|....|....|..##")
    fw_grid_set_color(mapa, ".", fw_rgb(34, 40, 34))
    fw_grid_set_color(mapa, "#", fw_rgb(90, 84, 76))

    azar = fw_rng_create(77)
    cantidad = fw_scatter_grid(mapa, azar, ".", 2.7, UNIDADES)
    for i in range(cantidad):
        x = int(fw_scatter_x(i)) * CASILLA + 2
        y = ARRIBA + int(fw_scatter_y(i)) * CASILLA + 2
        unidades.append(Unidad(x, y))
        empuje_x.append(0)
        empuje_y.append(0)
    fw_rng_free(azar)


def apartar(i, j):
    """Cuanto se aparta la unidad i de la otra j (de a un pixel por eje)"""
    dx = unidades[i].x - unidades[j].x
    dy = unidades[i].y - unidades[j].y
    if dx == 0 and dy == 0:
        dx = signo(i - j)
    empuje_x[i] += signo(dx)
    empuje_y[i] += signo(dy)


def calcular_empujes():
    for i, u in enumerate(unidades):
        empuje_x[i] = 0
        empuje_y[i] = 0
        if fuerza_bruta:
            for j, otra in enumerate(unidades):
                dx = u.x - otra.x
                dy = u.y - otra.y
                if j != i and dx * dx + dy * dy <= CERCA * CERCA:
                    apartar(i, j)
        else:
            n = fw_space_query_radius(espacio, u.x, u.y, CERCA)
            for k in range(n):
                j = fw_space_result(k)
                if j != i:
                    apartar(i, j)


def seguir_camino(u):
    """Un pixel hacia el centro de la proxima casilla del camino"""
    if u.camino == 0 or not fw_job_done(u.camino):
        return
    if u.paso >= fw_job_path_length(u.camino):
        fw_job_free(u.camino)
        u.camino = 0
        return
    x = fw_job_path_col(u.camino, u.paso) * CASILLA + 2
    y = ARRIBA + fw_job_path_row(u.camino, u.paso) * CASILLA + 2
    u.x += signo(x - u.x)
    u.y += signo(y - u.y)
    if u.x == x and u.y == y:
        u.paso += 1


def mover():
    for i, u in enumerate(unidades):
        nx = u.x + signo(empuje_x[i])
        ny = u.y + signo(empuje_y[i])
        if libre(nx, u.y):
            u.x = nx
        if libre(u.x, ny):
            u.y = ny
        seguir_camino(u)
        fw_space_set(espacio, i, u.x, u.y, 0)


def mandar_a(col, fila):
    global destino_col, destino_fila
    if col < 0 or fila < 0 or col >= COLUMNAS or fila >= FILAS:
        return
    if fw_grid_get(mapa, col, fila) != ord("."):
        return
    destino_col = col
    destino_fila = fila
    for u in unidades:
        if u.camino != 0:
            fw_job_free(u.camino)
        u.camino = fw_path_request(mapa, columna_de(u.x), fila_de(u.y), col, fila, ".", True)
        u.paso = 0


def dibujar():
    fw_grid_draw(mapa)
    if destino_col >= 0:
        x = destino_col * CASILLA
        y = ARRIBA + destino_fila * CASILLA
        fw_draw_rect(x - 3, y - 3, CASILLA + 6, CASILLA + 6, fw_rgb(250, 90, 60))
    for u in unidades:
        color = fw_rgb(200, 200, 210)
        if u.camino != 0:
            color = fw_rgb(250, 210, 90)
        fw_fill_rect(u.x - 1, u.y - 1, 2, 2, color)


def escribir_estado():
    tiempo = "--"
    if not fw_replay_is_active():
        tiempo = "%.2f ms" % fw_profile_ms("vecinos")
    modo = "fuerza bruta" if fuerza_bruta else "grilla"
    linea = "%d unidades   vecinos: %s %s   (B)" % (len(unidades), modo, tiempo)
    fw_draw_debug_text(linea, 4, 2, FW_WHITE)
    pendientes = fw_jobs_pending()
    hilos = fw_jobs_threads()
    linea = "caminos por hacer: %d   hilos: %d (H)   clic: ir" % (pendientes, hilos)
    fw_draw_debug_text(linea, 4, 12, FW_WHITE)


if not fw_init("77 - Multitud", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
armar_mapa()
espacio = fw_space_create(8)
for i, u in enumerate(unidades):
    fw_space_set(espacio, i, u.x, u.y, 0)

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_B):
        fuerza_bruta = not fuerza_bruta
    if fw_was_key_pressed(FW_KEY_H):
        con_hilos = not con_hilos
        fw_jobs_set_threads(-1 if con_hilos else 0)
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        mandar_a(columna_de(int(fw_mouse_x())), fila_de(int(fw_mouse_y())))

    fw_profile_begin("vecinos")
    calcular_empujes()
    fw_profile_end()
    mover()

    fw_clear(fw_rgb(12, 14, 12))
    dibujar()
    escribir_estado()

fw_shutdown()
