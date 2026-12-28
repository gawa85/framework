"""Ejemplo 76 - Mundo procedural: biomas, ciudades con nombre y un pueblo

Todo sale de una semilla con nombre. El mundo (estilo Civilization) mezcla
dos ruidos, altura y humedad, y una tabla de biomas; los bordes se hunden
para que quede un continente. Las ciudades se reparten sin amontonarse y
cada una recibe un nombre inventado a partir de nombres de verdad. El
pueblo copia el estilo de una muestra chica (casas, puertas, calles,
arboles) alrededor de dos calles que se dejan puestas a mano.

  Tab  mundo / pueblo      S  otra semilla      Esc  salir

Novedades: fw_seed_text, fw_rng_create, fw_rng_seed, fw_scatter_grid,
fw_scatter_x, fw_scatter_y, fw_grid_biomes, fw_grid_synthesize,
fw_names_create, fw_names_make.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
ARRIBA = 20                # barra de texto
MUNDO_COLS = 96
MUNDO_FILAS = 50
CASILLA = 5
PUEBLO_COLS = 60
PUEBLO_FILAS = 31
CASILLA_PUEBLO = 8
CIUDADES = 14

# De lo mas bajo a lo mas alto; en cada renglon, de seco a humedo
BIOMAS = "~~~~|~~--|-aap|dppb|dpbs|mmbs|mmmn"

SEMILLAS_NOMBRE = ["Valle Hondo", "Costa Brava", "Tierra Rota", "Mar de Sal"]

LUGARES = ("Valparaiso, Valdivia, Varela, Avellaneda, Aldaba, Albarracin, Salamanca, "
           "Saladillo, Tandil, Tafi, Merlo, Mercedes, Junin, Jachal, Olavarria, Oran, "
           "Rauch, Rufino, Lobos, Lujan, Zarate, Zapala, Belen, Bragado, Chascomus")

MUESTRA_PUEBLO = ("..T....#....T.\n"
                  ".HHH...#.HHH..\n"
                  ".HdH...#.HdH..\n"
                  ".......#......\n"
                  "##############\n"
                  "...T...#..TT..\n"
                  ".HHHH..#......\n"
                  ".HddH..#.HHH..\n"
                  ".......#.HdH..\n"
                  "..TT...#......")

mundo = 0
pueblo = 0
muestra = 0
azar = 0
nombres = 0
semilla_elegida = 0
ver_pueblo = False
pueblo_ok = False
ciudades = []              # (columna, fila, nombre)


def colores():
    fw_grid_set_color(mundo, "~", fw_rgb(20, 46, 100))
    fw_grid_set_color(mundo, "-", fw_rgb(40, 86, 150))
    fw_grid_set_color(mundo, "a", fw_rgb(214, 196, 138))
    fw_grid_set_color(mundo, "d", fw_rgb(200, 170, 100))
    fw_grid_set_color(mundo, "p", fw_rgb(96, 158, 70))
    fw_grid_set_color(mundo, "b", fw_rgb(44, 112, 52))
    fw_grid_set_color(mundo, "s", fw_rgb(30, 86, 60))
    fw_grid_set_color(mundo, "m", fw_rgb(128, 118, 108))
    fw_grid_set_color(mundo, "n", fw_rgb(236, 236, 246))
    fw_grid_set_color(pueblo, ".", fw_rgb(84, 140, 64))
    fw_grid_set_color(pueblo, "T", fw_rgb(36, 92, 44))
    fw_grid_set_color(pueblo, "H", fw_rgb(150, 70, 50))
    fw_grid_set_color(pueblo, "d", fw_rgb(90, 50, 30))
    fw_grid_set_color(pueblo, "#", fw_rgb(170, 150, 120))
    fw_grid_set_color(pueblo, "?", fw_rgb(0, 0, 0))


def armar_mundo(semilla):
    fw_grid_biomes(mundo, semilla, 0.07, 0.8, BIOMAS)
    fw_rng_seed(azar, semilla)
    ciudades.clear()
    cuantas = fw_scatter_grid(mundo, azar, "pdb", 9, CIUDADES)
    for i in range(cuantas):
        col = fw_scatter_x(i)
        fila = fw_scatter_y(i)
        ciudades.append((col, fila, ""))
    for i in range(cuantas):
        col, fila, _ = ciudades[i]
        ciudades[i] = (col, fila, fw_names_make(nombres, azar, 4, 9))


def armar_pueblo(semilla):
    """Dos calles puestas a mano; el resto lo completa la muestra"""
    global pueblo_ok
    for fila in range(PUEBLO_FILAS):
        for col in range(PUEBLO_COLS):
            fw_grid_set(pueblo, col, fila, ord("?"))
    for col in range(PUEBLO_COLS):
        fw_grid_set(pueblo, col, 15, ord("#"))
    for fila in range(PUEBLO_FILAS):
        fw_grid_set(pueblo, 22, fila, ord("#"))
    pueblo_ok = fw_grid_synthesize(pueblo, muestra, semilla, ord("?"))


def armar_todo():
    semilla = fw_seed_text(SEMILLAS_NOMBRE[semilla_elegida])
    armar_mundo(semilla)
    armar_pueblo(semilla)


def dibujar_mundo():
    fw_grid_draw(mundo)
    for col, fila, nombre in ciudades:
        x = col * CASILLA + CASILLA / 2.0
        y = ARRIBA + fila * CASILLA + CASILLA / 2.0
        fw_fill_rect(x - 2, y - 2, 5, 5, fw_rgb(250, 230, 120))
        fw_draw_rect(x - 3, y - 3, 7, 7, fw_rgb(40, 20, 10))
        fw_draw_debug_text(nombre, x + 6, y - 2, fw_rgb(0, 0, 0))
        fw_draw_debug_text(nombre, x + 5, y - 3, FW_WHITE)


if not fw_init("76 - Mundo procedural", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
mundo = fw_grid_create(MUNDO_COLS, MUNDO_FILAS, ord("~"))
fw_grid_set_cell_size(mundo, CASILLA, CASILLA)
fw_grid_set_origin(mundo, 0, ARRIBA)
pueblo = fw_grid_create(PUEBLO_COLS, PUEBLO_FILAS, ord("?"))
fw_grid_set_cell_size(pueblo, CASILLA_PUEBLO, CASILLA_PUEBLO)
fw_grid_set_origin(pueblo, 0, ARRIBA)
muestra = fw_grid_from_text(MUESTRA_PUEBLO)
azar = fw_rng_create(1)
nombres = fw_names_create(LUGARES, 2)
colores()
armar_todo()

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_TAB):
        ver_pueblo = not ver_pueblo
    if fw_was_key_pressed(FW_KEY_S):
        semilla_elegida = (semilla_elegida + 1) % len(SEMILLAS_NOMBRE)
        armar_todo()
    fw_clear(fw_rgb(10, 12, 18))
    if ver_pueblo:
        fw_grid_draw(pueblo)
    else:
        dibujar_mundo()
    if ver_pueblo:
        vista = "pueblo" if pueblo_ok else "pueblo (no encajo)"
    else:
        vista = "mundo"
    nombre = SEMILLAS_NOMBRE[semilla_elegida]
    linea = 'semilla "%s" (%08X)   %s   Tab  S' % (nombre, fw_seed_text(nombre), vista)
    fw_draw_debug_text(linea, 6, 6, FW_WHITE)

fw_shutdown()
