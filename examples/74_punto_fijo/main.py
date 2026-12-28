"""Ejemplo 74 - Punto fijo: la misma partida en cualquier maquina

Dos copias de la misma simulacion, con los mismos numeros al azar: 60
bichos que giran, rebotan en las paredes, cada tanto miran al centro y no
lo pisan. La de la izquierda usa punto fijo (fw_fx_*, solo enteros); la de
la derecha, float. Arriba esta el resumen de cada una: el de punto fijo
da lo mismo en C, Python y Pascal (y en cualquier computadora); el de
float cambia con el lenguaje (Python cuenta con double) y con la maquina.
En una partida en lockstep esa diferencia termina siendo otra partida.

  Espacio  pausa      R  empezar de nuevo      Esc  salir

Al salir se escribe el resumen en la consola, para comparar.
Para que de igual en todos los lenguajes: dividir con fw_fx_div o
multiplicar con fw_fx_mul (el / de Python redondea distinto que el de C).

Novedades: fw_fx_int, fw_fx_ratio, fw_fx_mul, fw_fx_div, fw_fx_sin,
fw_fx_cos, fw_fx_atan2, fw_fx_angle_diff, fw_fx_distance, fw_fx_to_float,
fw_fx_text, fw_fx_signature, FW_FX_ONE.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
BICHOS = 60
MUNDO_W = 220
MUNDO_H = 200
CENTRO_X = 110
CENTRO_Y = 100
SEMILLA = 7

# La copia con punto fijo: todo en 1/65536
fijo_x = [0] * BICHOS
fijo_y = [0] * BICHOS
fijo_angulo = [0] * BICHOS
fijo_velocidad = [0] * BICHOS
fijo_giro = [0] * BICHOS

# La copia con float (en Python, double)
flot_x = [0.0] * BICHOS
flot_y = [0.0] * BICHOS
flot_angulo = [0.0] * BICHOS
flot_velocidad = [0.0] * BICHOS
flot_giro = [0.0] * BICHOS

pasos = 0
pausa = False


def empezar():
    """Los mismos numeros al azar para las dos copias (cada uno en su linea)"""
    global pasos
    fw_random_seed(SEMILLA)
    for i in range(BICHOS):
        x = fw_random_int(10, MUNDO_W - 10)
        y = fw_random_int(10, MUNDO_H - 10)
        angulo = fw_random_int(0, 359)
        velocidad = fw_random_int(5, 15)          # decimas de pixel por paso
        giro = fw_random_int(-20, 20)             # decimas de grado por paso
        fijo_x[i] = fw_fx_int(x)
        fijo_y[i] = fw_fx_int(y)
        fijo_angulo[i] = fw_fx_int(angulo)
        fijo_velocidad[i] = fw_fx_ratio(velocidad, 10)
        fijo_giro[i] = fw_fx_ratio(giro, 10)
        flot_x[i] = float(x)
        flot_y[i] = float(y)
        flot_angulo[i] = float(angulo)
        flot_velocidad[i] = velocidad / 10.0
        flot_giro[i] = giro / 10.0
    pasos = 0


def paso_fijo(i):
    vuelta = fw_fx_int(360)
    fijo_angulo[i] += fijo_giro[i]
    if pasos % 20 == 0:
        dx = fw_fx_int(CENTRO_X) - fijo_x[i]
        dy = fw_fx_int(CENTRO_Y) - fijo_y[i]
        hacia_centro = fw_fx_atan2(dy, dx)
        diferencia = fw_fx_angle_diff(fijo_angulo[i], hacia_centro)
        fijo_angulo[i] += fw_fx_mul(diferencia, fw_fx_ratio(1, 4))
    if fijo_angulo[i] >= vuelta:
        fijo_angulo[i] -= vuelta
    if fijo_angulo[i] < 0:
        fijo_angulo[i] += vuelta
    fijo_x[i] += fw_fx_mul(fw_fx_cos(fijo_angulo[i]), fijo_velocidad[i])
    fijo_y[i] += fw_fx_mul(fw_fx_sin(fijo_angulo[i]), fijo_velocidad[i])
    if fijo_x[i] < 0 or fijo_x[i] > fw_fx_int(MUNDO_W):
        fijo_x[i] = -fijo_x[i] if fijo_x[i] < 0 else fw_fx_int(2 * MUNDO_W) - fijo_x[i]
        fijo_angulo[i] = fw_fx_int(180) - fijo_angulo[i]
    if fijo_y[i] < 0 or fijo_y[i] > fw_fx_int(MUNDO_H):
        fijo_y[i] = -fijo_y[i] if fijo_y[i] < 0 else fw_fx_int(2 * MUNDO_H) - fijo_y[i]
        fijo_angulo[i] = -fijo_angulo[i]
    distancia = fw_fx_distance(fijo_x[i], fijo_y[i], fw_fx_int(CENTRO_X), fw_fx_int(CENTRO_Y))
    if 0 < distancia < fw_fx_int(20):                     # el centro empuja
        fijo_x[i] += fw_fx_div(fijo_x[i] - fw_fx_int(CENTRO_X), distancia)
        fijo_y[i] += fw_fx_div(fijo_y[i] - fw_fx_int(CENTRO_Y), distancia)


def paso_float(i):
    """Lo mismo, con float"""
    flot_angulo[i] += flot_giro[i]
    if pasos % 20 == 0:
        dx = CENTRO_X - flot_x[i]
        dy = CENTRO_Y - flot_y[i]
        hacia_centro = math.atan2(dy, dx) * 180 / math.pi
        diferencia = math.fmod(hacia_centro - flot_angulo[i] + 540, 360) - 180
        flot_angulo[i] += diferencia / 4
    if flot_angulo[i] >= 360:
        flot_angulo[i] -= 360
    if flot_angulo[i] < 0:
        flot_angulo[i] += 360
    flot_x[i] += math.cos(flot_angulo[i] * math.pi / 180) * flot_velocidad[i]
    flot_y[i] += math.sin(flot_angulo[i] * math.pi / 180) * flot_velocidad[i]
    if flot_x[i] < 0 or flot_x[i] > MUNDO_W:
        flot_x[i] = -flot_x[i] if flot_x[i] < 0 else 2 * MUNDO_W - flot_x[i]
        flot_angulo[i] = 180 - flot_angulo[i]
    if flot_y[i] < 0 or flot_y[i] > MUNDO_H:
        flot_y[i] = -flot_y[i] if flot_y[i] < 0 else 2 * MUNDO_H - flot_y[i]
        flot_angulo[i] = -flot_angulo[i]
    dx = flot_x[i] - CENTRO_X
    dy = flot_y[i] - CENTRO_Y
    distancia = math.sqrt(dx * dx + dy * dy)
    if 0 < distancia < 20:
        flot_x[i] += dx / distancia
        flot_y[i] += dy / distancia


def resumen_fijo():
    resumen = 0
    for i in range(BICHOS):
        resumen = fw_lockstep_mix(resumen, fijo_x[i])
        resumen = fw_lockstep_mix(resumen, fijo_y[i])
    return resumen


def resumen_float():
    resumen = 0
    for i in range(BICHOS):
        resumen = fw_lockstep_mix(resumen, int(flot_x[i] * 1000))
        resumen = fw_lockstep_mix(resumen, int(flot_y[i] * 1000))
    return resumen


def dibujar_mundo(izquierda, titulo, resumen, fijo):
    fw_fill_rect(izquierda, 50, MUNDO_W, MUNDO_H, fw_rgb(26, 30, 40))
    fw_draw_circle(izquierda + CENTRO_X, 50 + CENTRO_Y, 20, fw_rgb(70, 70, 90))
    for i in range(BICHOS):
        x = fw_fx_to_float(fijo_x[i]) if fijo else flot_x[i]
        y = fw_fx_to_float(fijo_y[i]) if fijo else flot_y[i]
        color = fw_hsv(i * 6.0, 0.6, 1, 1)
        fw_fill_rect(izquierda + x - 1, 50 + y - 1, 3, 3, color)
    fw_draw_debug_text("%s  %08X" % (titulo, resumen), izquierda, 34, FW_WHITE)


if not fw_init("74 - Punto fijo", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
empezar()

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_SPACE):
        pausa = not pausa
    if fw_was_key_pressed(FW_KEY_R):
        empezar()
    if not pausa:
        for i in range(BICHOS):
            paso_fijo(i)
        for i in range(BICHOS):
            paso_float(i)
        pasos += 1
    fw_clear(fw_rgb(12, 14, 20))
    linea = "paso %d   firma %08X   x del primero %s" % (pasos, fw_fx_signature(),
                                                         fw_fx_text(fijo_x[0], 3))
    fw_draw_debug_text(linea, 10, 10, fw_rgb(170, 170, 180))
    dibujar_mundo(10, "punto fijo", resumen_fijo(), True)
    dibujar_mundo(250, "float     ", resumen_float(), False)
    fw_draw_debug_text("Espacio pausa   R de nuevo", 10, 256, fw_rgb(120, 120, 130))

print("fijo %08X float %08X" % (resumen_fijo(), resumen_float()))
fw_shutdown()
