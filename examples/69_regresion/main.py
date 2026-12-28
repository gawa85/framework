"""Ejemplo 69 - Pruebas visuales

Una escena quieta: F5 guarda como se ve (la referencia) y F6 compara lo
que se ve ahora contra ella. Si algo cambio (la caja se movio, un color
vario) dice cuantos pixeles, donde, y muestra la imagen de diferencias
(gris lo igual, magenta lo distinto). La tolerancia deja pasar cambios
chicos de color. Es lo que hace tools/pruebas_visuales.py con partidas
grabadas, para que un cambio en el motor no rompa algo sin que se note.

  F5               guardar la referencia
  F6               comparar con la referencia
  Flechas          mover la caja
  C                cambiar apenas el color del cielo
  T                tolerancia: 0, 8, 32
  Esc              salir

Novedades: fw_snapshot_save, fw_snapshot_compare, fw_snapshot_diff_x,
fw_snapshot_diff_y, fw_snapshot_diff_w, fw_snapshot_diff_h,
fw_snapshot_max_delta (y FW_COMPARE para las pruebas sin tocar el juego).
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
TOLERANCIAS = [0, 8, 32]

ruta_referencia = ""
ruta_diferencias = ""
imagen_diferencias = 0
caja_x = 300
caja_y = 150
tono_cielo = 0
tolerancia_elegida = 0
resultado = "F5 guarda la referencia"
zona = ""


def dibujar_escena():
    fw_clear(fw_rgb(40, 60 + tono_cielo, 110))
    fw_fill_rect(0, 200, ANCHO, 70, fw_rgb(50, 90, 50))
    fw_fill_circle(80, 60, 26, fw_rgb(250, 230, 150))
    fw_fill_rect(120, 140, 60, 60, fw_rgb(120, 70, 50))
    fw_fill_rect(140, 170, 16, 30, fw_rgb(60, 36, 24))
    fw_fill_rect(caja_x, caja_y, 40, 40, fw_rgb(200, 160, 60))
    fw_draw_rect(caja_x, caja_y, 40, 40, fw_rgb(90, 60, 20))


def guardar_referencia():
    global resultado, zona
    if fw_snapshot_save(ruta_referencia):
        resultado = "referencia guardada"
    else:
        resultado = "no se pudo guardar: " + fw_last_error()
    zona = ""


def comparar():
    global resultado, zona, imagen_diferencias
    tolerancia = TOLERANCIAS[tolerancia_elegida]
    distintos = fw_snapshot_compare(ruta_referencia, tolerancia, ruta_diferencias)
    zona = ""
    if distintos < 0:
        resultado = "error: " + fw_last_error()
        return
    if distintos == 0:
        resultado = "IGUAL (cambio maximo %d)" % fw_snapshot_max_delta()
    else:
        resultado = "DISTINTO: %d pixeles (cambio maximo %d)" % (distintos, fw_snapshot_max_delta())
        x = fw_snapshot_diff_x()
        y = fw_snapshot_diff_y()
        zona = "en x %d y %d, %d x %d" % (x, y, fw_snapshot_diff_w(), fw_snapshot_diff_h())
    if imagen_diferencias:
        fw_texture_free(imagen_diferencias)
    imagen_diferencias = fw_texture_load(ruta_diferencias)


def manejar_teclas():
    global caja_x, caja_y, tono_cielo, tolerancia_elegida
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_LEFT):
        caja_x -= 8
    if fw_was_key_pressed(FW_KEY_RIGHT):
        caja_x += 8
    if fw_was_key_pressed(FW_KEY_UP):
        caja_y -= 8
    if fw_was_key_pressed(FW_KEY_DOWN):
        caja_y += 8
    if fw_was_key_pressed(FW_KEY_C):
        tono_cielo = (tono_cielo + 6) % 30
    if fw_was_key_pressed(FW_KEY_T):
        tolerancia_elegida = (tolerancia_elegida + 1) % 3


def dibujar_panel():
    fw_fill_rect(0, 0, ANCHO, 40, fw_rgba(0, 0, 0, 190))
    fw_draw_debug_text(resultado, 8, 6, fw_rgb(240, 230, 200))
    fw_draw_debug_text(zona, 8, 17, fw_rgb(240, 140, 220))
    linea = "tolerancia %d" % TOLERANCIAS[tolerancia_elegida]
    fw_draw_debug_text(linea, 8, 28, fw_rgb(160, 160, 180))
    if imagen_diferencias:
        fw_fill_rect(ANCHO - 126, 44, 124, 72, fw_rgb(0, 0, 0))
        fw_draw_texture_ex(imagen_diferencias, 0, 0, 0, 0, ANCHO - 124, 46, 120, 68, 0, 0, 0,
                           FW_FLIP_NONE, FW_WHITE)
    fw_draw_debug_text("F5 guardar  F6 comparar  flechas caja  C color  T tolerancia", 8, ALTO - 12,
                       fw_rgb(230, 230, 230))


if not fw_init("69 - Pruebas visuales", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX)
carpeta = fw_save_path("fw-ejemplos", "69_regresion")
ruta_referencia = carpeta + "referencia.png"
ruta_diferencias = carpeta + "diferencias.png"

while fw_frame():
    manejar_teclas()
    dibujar_escena()
    # se captura la escena sola: el panel de arriba cambia con cada resultado
    if fw_was_key_pressed(FW_KEY_F5):
        guardar_referencia()
    if fw_was_key_pressed(FW_KEY_F6):
        comparar()
    dibujar_panel()

fw_shutdown()
