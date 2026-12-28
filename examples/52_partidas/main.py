"""Ejemplo 52 - Partidas guardadas en ranuras

Junta las monedas y guarda cuando quieras en una de tres ranuras. A la
derecha esta cada ranura con su ficha: nombre, fecha y tiempo jugado. Al
abrir el ejemplo sigue solo desde la partida mas nueva. Las partidas
quedan en la carpeta del usuario (fw_save_path), no junto al programa.

  WASD       caminar
  1 2 3      elegir ranura
  G          guardar en la ranura          C   cargar
  B          borrar la ranura              N   partida nueva
  P          pausa (el reloj de juego no cuenta)
  Esc        salir

Novedades: fw_savegame_set_folder, fw_savegame_set_version,
fw_savegame_write, fw_savegame_read, fw_savegame_exists,
fw_savegame_delete, fw_savegame_latest, fw_savegame_label,
fw_savegame_date, fw_savegame_playtime, fw_savegame_version,
fw_savegame_clock, fw_savegame_set_clock, fw_savegame_pause,
fw_format_time.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 640
ALTO_PANTALLA = 360
SALA = 340               # lado de la sala donde se camina
RANURAS = 3
MONEDAS = 8
VELOCIDAD = 140.0
VERSION_PARTIDA = 1      # si cambia lo que se guarda, se sube

MONEDA_X = [60, 280, 170, 40, 300, 120, 230, 190]
MONEDA_Y = [50, 60, 120, 230, 250, 300, 190, 40]

heroe_x = 0.0
heroe_y = 0.0
tomada = [False] * MONEDAS
ranura = 1
en_pausa = False
aviso = ""
tiempo_aviso = 0.0


def avisar(texto):
    global aviso, tiempo_aviso
    aviso = texto
    tiempo_aviso = 2


def monedas_juntadas():
    return sum(1 for t in tomada if t)


def partida_nueva():
    global heroe_x, heroe_y
    heroe_x = SALA / 2
    heroe_y = SALA / 2
    for i in range(MONEDAS):
        tomada[i] = False
    fw_savegame_set_clock(0)


def guardar():
    """Todo lo que hace falta para seguir jugando va a un FwData."""
    datos = fw_data_create()
    fw_data_set_number(datos, "heroe.x", heroe_x)
    fw_data_set_number(datos, "heroe.y", heroe_y)
    for i in range(MONEDAS):
        fw_data_set_bool(datos, "monedas.m%d" % i, tomada[i])
    nombre = "Monedas: %d de %d" % (monedas_juntadas(), MONEDAS)
    if fw_savegame_write(ranura, datos, nombre):
        avisar("Guardado")
    else:
        avisar(fw_last_error())
    fw_data_free(datos)


def cargar(cual):
    global heroe_x, heroe_y, ranura
    datos = fw_savegame_read(cual)    # el reloj de juego sigue desde ahi
    if not datos:
        avisar("No hay nada en esa ranura")
        return
    heroe_x = fw_data_get_number(datos, "heroe.x", SALA / 2)
    heroe_y = fw_data_get_number(datos, "heroe.y", SALA / 2)
    for i in range(MONEDAS):
        tomada[i] = fw_data_get_bool(datos, "monedas.m%d" % i, False)
    fw_data_free(datos)
    ranura = cual
    avisar("Cargada")


def mover_heroe(dt):
    global heroe_x, heroe_y
    dx = 0
    dy = 0
    if fw_is_key_down(FW_KEY_A): dx -= 1
    if fw_is_key_down(FW_KEY_D): dx += 1
    if fw_is_key_down(FW_KEY_W): dy -= 1
    if fw_is_key_down(FW_KEY_S): dy += 1
    heroe_x = fw_clamp(heroe_x + dx * VELOCIDAD * dt, 10, SALA - 10)
    heroe_y = fw_clamp(heroe_y + dy * VELOCIDAD * dt, 10, SALA - 10)
    for i in range(MONEDAS):
        if not tomada[i] and fw_distance(heroe_x, heroe_y, MONEDA_X[i], MONEDA_Y[i]) < 16:
            tomada[i] = True


def leer_teclas():
    global ranura, en_pausa
    if fw_was_key_pressed(FW_KEY_1): ranura = 1
    if fw_was_key_pressed(FW_KEY_2): ranura = 2
    if fw_was_key_pressed(FW_KEY_3): ranura = 3
    if fw_was_key_pressed(FW_KEY_G):
        guardar()
    if fw_was_key_pressed(FW_KEY_C):
        cargar(ranura)
    if fw_was_key_pressed(FW_KEY_B) and fw_savegame_delete(ranura):
        avisar("Ranura borrada")
    if fw_was_key_pressed(FW_KEY_N):
        partida_nueva()
        avisar("Partida nueva")
    if fw_was_key_pressed(FW_KEY_P):
        en_pausa = not en_pausa
        fw_savegame_pause(en_pausa)


def dibujar_sala():
    fw_fill_rect(10, 10, SALA, SALA, fw_rgb(40, 44, 56))
    for i in range(MONEDAS):
        if not tomada[i]:
            fw_fill_circle(10 + MONEDA_X[i], 10 + MONEDA_Y[i], 7, fw_rgb(240, 200, 60))
    fw_fill_circle(10 + heroe_x, 10 + heroe_y, 10, fw_rgb(120, 200, 255))


def dibujar_ranuras():
    """Una ficha por ranura: se leen sin cargar la partida entera."""
    x = SALA + 30
    ultima = fw_savegame_latest(RANURAS)
    for i in range(1, RANURAS + 1):
        y = 20 + (i - 1) * 80
        borde = fw_rgb(120, 200, 255) if i == ranura else fw_rgb(70, 74, 90)
        fw_draw_rect(x, y, 250, 70, borde)
        titulo = "Ranura %d%s" % (i, "  (la mas nueva)" if i == ultima else "")
        fw_draw_text(letra, titulo, x + 10, y + 6, borde)
        if not fw_savegame_exists(i):
            fw_draw_text(letra, "vacia", x + 10, y + 28, fw_rgb(90, 90, 100))
            continue
        linea = "%s   jugado %s" % (fw_savegame_date(i), fw_format_time(fw_savegame_playtime(i)))
        fw_draw_text(letra, fw_savegame_label(i), x + 10, y + 26, FW_WHITE)
        fw_draw_text(letra, linea, x + 10, y + 46, fw_rgb(160, 160, 170))


def dibujar_estado():
    linea = "Monedas %d/%d   reloj %s%s" % (monedas_juntadas(), MONEDAS,
                                              fw_format_time(fw_savegame_clock()),
                                              "  (pausa)" if en_pausa else "")
    fw_draw_text(letra, linea, SALA + 30, 270, FW_WHITE)
    fw_draw_text(letra, "1-3 ranura  G guardar  C cargar", SALA + 30, 300, fw_rgb(130, 130, 140))
    fw_draw_text(letra, "B borrar  N nueva  P pausa", SALA + 30, 320, fw_rgb(130, 130, 140))
    if tiempo_aviso > 0:
        fw_draw_text(letra, aviso, 20, 20, fw_rgb(255, 230, 160))


if not fw_init("52 - Partidas guardadas", ANCHO_PANTALLA, ALTO_PANTALLA, 0):
    sys.exit(1)
letra = fw_font_load("assets/DejaVuSans.ttf", 15)
fw_savegame_set_folder(fw_save_path("fw-ejemplos", "52_partidas"))
fw_savegame_set_version(VERSION_PARTIDA)

# seguir desde la mas nueva, si hay
partida_nueva()
ultima = fw_savegame_latest(RANURAS)
if ultima > 0:
    cargar(ultima)

while fw_frame():
    dt = fw_delta()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    leer_teclas()
    if not en_pausa:
        mover_heroe(dt)
    tiempo_aviso -= dt

    fw_clear(fw_rgb(20, 22, 28))
    dibujar_sala()
    dibujar_ranuras()
    dibujar_estado()

fw_shutdown()
