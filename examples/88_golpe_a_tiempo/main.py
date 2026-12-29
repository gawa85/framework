"""Ejemplo 88 - Golpe a tiempo: la animacion sigue al combate

Un caballero (arte LPC) camina por un patio con un charco y prueba tres
golpes: liviano, normal y pesado. Los tres usan la misma animacion de la
hoja, pero cada uno dura lo que dicen su preparacion, su impacto y su
vuelta: la animacion no corre sola, el golpe la pone en su momento.
En el charco se refleja, aunque los cuadros de la hoja vengan recortados.

  Flechas / WASD   caminar
  Espacio          golpear
  1 / 2 / 3        golpe liviano / normal / pesado
  Esc              salir

La hoja (assets/caballero.json, con el formato de Aseprite) la arma
juegos/cripta/herramientas/armar_lpc.ps1 con piezas del LPC; los autores
estan en assets/CREDITOS.txt.

Novedades: fw_anim_set_progress, fw_anim_progress, fw_anim_length,
fw_water_reflect_anim.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180
CASILLA = 32       # pixeles
PASO = 1           # pixeles por cuadro al caminar
CADA_ONDA = 18     # cuadros entre ondas al caminar por el agua
FASES = 3          # preparacion, impacto, vuelta
ESCALA = 2         # pixeles de la barra por cuadro de golpe

# Cuantos cuadros (de 1/60 s) dura cada fase
GOLPES = [
    ("liviano", [6, 4, 8]),
    ("normal", [18, 6, 18]),
    ("pesado", [48, 9, 42]),
]

PATIO = ("..........\n"
         "..........\n"
         "......~~~.\n"
         ".....~~~~.\n"
         "......~~..\n"
         "..........")

caballero = 0
caballero_x = 100     # los pies, en pixeles
caballero_y = 110
charco = 0            # las casillas de agua
golpe_elegido = 1
golpeando = False
cuadros_golpe = 0     # cuadros desde que empezo el golpe
hasta_la_onda = 0     # cuadros hasta la proxima onda en el agua


def preparar_patio():
    global charco, caballero
    charco = fw_grid_from_text(PATIO)
    fw_grid_set_cell_size(charco, CASILLA, CASILLA)
    fw_water_setup(charco, "~")
    fw_water_set_color(fw_rgba(30, 50, 70, 170))
    caballero = fw_anim_load_aseprite("assets/caballero.json")
    fw_anim_play(caballero, "quieto")


def fase_del_golpe():
    """En que fase va el golpe (0 preparacion, 1 impacto, 2 vuelta; FASES si
    termino) y cuantos cuadros lleva en esa fase"""
    duraciones = GOLPES[golpe_elegido][1]
    cuadros = cuadros_golpe
    for fase in range(FASES):
        if cuadros < duraciones[fase]:
            return fase, cuadros
        cuadros = cuadros - duraciones[fase]
    return FASES, 0


def signo(valor):
    """-1, 0 o 1: en diagonal tambien un paso por eje, siempre pixeles enteros"""
    if valor > 0:
        return 1
    if valor < 0:
        return -1
    return 0


def caminar():
    global caballero_x, caballero_y, hasta_la_onda
    paso_x = signo(fw_axis_x())
    paso_y = signo(fw_axis_y())
    if paso_x == 0 and paso_y == 0:
        fw_anim_play(caballero, "quieto")
        return
    fw_anim_face(caballero, paso_x, paso_y)
    fw_anim_play(caballero, "caminar")
    caballero_x = fw_clamp(caballero_x + paso_x * PASO, 16, ANCHO - 16)
    caballero_y = fw_clamp(caballero_y + paso_y * PASO, 40, ALTO - 4)
    hasta_la_onda = hasta_la_onda - 1
    if hasta_la_onda <= 0 and fw_water_is_at(caballero_x, caballero_y):
        fw_water_ripple(caballero_x, caballero_y)
        hasta_la_onda = CADA_ONDA


def golpear():
    """La hoja tiene 6 cuadros de golpe: 2 de preparacion, 2 de impacto y 2 de
    vuelta. Cada fase recorre su tercio de la animacion, dure lo que dure."""
    global cuadros_golpe, golpeando
    cuadros_golpe = cuadros_golpe + 1
    fase, en_la_fase = fase_del_golpe()
    if fase == FASES:
        golpeando = False
        fw_anim_play(caballero, "quieto")
        return
    largo_fase = GOLPES[golpe_elegido][1][fase]
    hecho = fase * largo_fase + en_la_fase        # en partes de largo_fase
    fw_anim_set_progress(caballero, hecho / (FASES * largo_fase))


def teclas():
    global golpe_elegido, golpeando, cuadros_golpe
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_1):
        golpe_elegido = 0
    if fw_was_key_pressed(FW_KEY_2):
        golpe_elegido = 1
    if fw_was_key_pressed(FW_KEY_3):
        golpe_elegido = 2
    if fw_was_key_pressed(FW_KEY_SPACE) and not golpeando:
        golpeando = True
        cuadros_golpe = 0
        fw_anim_play(caballero, "golpe")
        fw_anim_restart(caballero)


def dibujar_patio():
    for fila in range(fw_grid_rows(charco)):
        for col in range(fw_grid_cols(charco)):
            piso = fw_rgb(46, 44, 50)
            if (col + fila) % 2 == 1:
                piso = fw_rgb(40, 38, 44)
            if fw_grid_is(charco, col, fila, "~"):
                piso = fw_rgb(18, 26, 36)
            fw_fill_rect(col * CASILLA, fila * CASILLA, CASILLA, CASILLA, piso)


def dibujar_caballero():
    fase, en_la_fase = fase_del_golpe()
    tinte = FW_WHITE
    if golpeando and fase == 1:
        tinte = fw_rgb(255, 225, 190)                 # el impacto destella
    fw_anim_set_tint(caballero, tinte)
    fw_water_begin()
    fw_water_reflect_anim(caballero, caballero_x, caballero_y)
    fw_water_end()
    fw_anim_draw(caballero, caballero_x, caballero_y, FW_FLIP_NONE)


def dibujar_fases():
    """Las tres fases del golpe elegido, a escala, y por donde va"""
    duraciones = GOLPES[golpe_elegido][1]
    colores = [fw_rgb(90, 110, 160), fw_rgb(230, 170, 80), fw_rgb(90, 140, 100)]
    x = 8
    for fase in range(FASES):
        fw_fill_rect(x, 20, duraciones[fase] * ESCALA, 6, colores[fase])
        x = x + duraciones[fase] * ESCALA
    if golpeando:
        fw_fill_rect(8 + cuadros_golpe * ESCALA, 17, 1, 12, FW_WHITE)


def dibujar_textos():
    nombre, duraciones = GOLPES[golpe_elegido]
    linea = f"golpe {nombre}: {duraciones[0]} + {duraciones[1]} + {duraciones[2]} cuadros"
    fw_draw_debug_text(linea, 8, 6, FW_WHITE)
    porcentaje = int(fw_anim_progress(caballero) * 100 + 0.5)
    largo_ms = int(fw_anim_length(caballero) * 1000 + 0.5)
    linea = f"{fw_anim_current(caballero)} {porcentaje}%  (en la hoja dura {largo_ms} ms)"
    fw_draw_debug_text(linea, 8, 32, fw_rgb(170, 180, 200))
    fw_draw_debug_text("Espacio golpe   1 2 3 cambia el golpe", 8, ALTO - 12,
                       fw_rgb(150, 160, 180))


if not fw_init("88 - Golpe a tiempo", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
preparar_patio()

while fw_frame():
    # entrada
    teclas()
    # logica
    if golpeando:
        golpear()
    else:
        caminar()
    # dibujo
    fw_clear(fw_rgb(20, 20, 24))
    dibujar_patio()
    dibujar_caballero()
    # interfaz
    dibujar_fases()
    dibujar_textos()

fw_grid_free(charco)
fw_shutdown()
