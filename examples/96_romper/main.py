"""Ejemplo 96 - Romper: armas_cosas, materiales y atributos

Que se rompe y que no sale de los materiales, no de una tabla: el filo
corta lo mas blando que el (la enredadera, la caja) y contra la piedra se
mella; la maza rompe lo quebradizo (el vidrio de un golpe) y la piedra con
mucha fuerza; la reja oxidada cede antes que una nueva; con el puno el
vidrio se rompe, pero la mano sangra. La fuerza del golpe sale de los
atributos: fuerza por el peso del arma (y la destreza para el filo y la
punta). Los estados cambian los atributos: envenenado pierde fuerza; una
pocion la sube por unos segundos.

  Izq Der    elegir el blanco
  1 a 5      puno, daga, espada, hacha, maza
  Espacio    golpear
  A          afilar el arma
  V          te pega un dardo envenenado
  P          tomar una pocion de fuerza (10 segundos)
  Esc        salir

Novedades: fw_matter_strike, fw_matter_add_stat_effect, fw_matter_apply_stats.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180
ZOOM = 4
SE_VE_AVISO = 90        # cuadros que se ve lo que paso
BLANCOS = 6
ARMAS = 5

NOMBRE_BLANCO = ["caja", "puerta de roble", "reja oxidada", "ventana", "muro", "enredadera"]
MATERIAL_BLANCO = ["wood", "oak", "iron", "glass", "stone", "vine"]
NOMBRE_ARMA = ["puno", "daga", "espada", "hacha", "maza"]
MATERIAL_ARMA = ["", "steel", "steel", "steel", "iron"]
GOLPE_ARMA = [FW_STRIKE_BLUNT, FW_STRIKE_PIERCE, FW_STRIKE_CUT, FW_STRIKE_CUT, FW_STRIKE_BLUNT]
PESO_ARMA = [10, 5, 15, 25, 30]             # en decimas de kilo
COLOR_BLANCO = [(130, 95, 55), (95, 65, 40), (120, 70, 50), (150, 190, 210), (110, 105, 100),
                (50, 110, 60)]

leyes = 0
atributos = 0           # fuerza y destreza del heroe
heroe = 0
blancos_cosas = [0] * BLANCOS
armas_cosas = [0] * ARMAS     # el puno es el heroe mismo
blanco = 0              # indice en NOMBRE_BLANCO
arma = 4                # indice en NOMBRE_ARMA
aviso_tiempo = 0
aviso = ""


def avisar(texto):
    global aviso, aviso_tiempo
    aviso = texto
    aviso_tiempo = SE_VE_AVISO


def cuanto(cosa, estado):
    return int(fw_matter_state(leyes, cosa, estado) * 100.0)


def atributo(nombre):
    return int(fw_stats_get(atributos, nombre) + 0.5)


def preparar():
    """El roble: madera mas dura y pesada que la comun"""
    global leyes, heroe, atributos
    leyes = fw_matter_create()
    fw_matter_add_nature(leyes)
    fw_matter_set_property(leyes, "oak", "hardness", 0.6)
    fw_matter_set_property(leyes, "oak", "density", 0.35)
    fw_matter_set_property(leyes, "oak", "flammable", 0.5)
    fw_matter_set_property(leyes, "oak", "brittle", 0.1)
    for i in range(BLANCOS):
        blancos_cosas[i] = fw_matter_thing(leyes, MATERIAL_BLANCO[i])
    fw_matter_set_state(leyes, blancos_cosas[2], "rust", 0.8)
    heroe = fw_matter_thing(leyes, "flesh")
    armas_cosas[0] = heroe
    for i in range(1, ARMAS):
        armas_cosas[i] = fw_matter_thing(leyes, MATERIAL_ARMA[i])
    atributos = fw_stats_create()
    fw_stats_set_base(atributos, "strength", 10)
    fw_stats_set_base(atributos, "dexterity", 10)


def fuerza_del_golpe():
    """Fuerza por peso; el filo y la punta tambien piden destreza"""
    fuerza = atributo("strength")
    if GOLPE_ARMA[arma] != FW_STRIKE_BLUNT:
        fuerza = (fuerza + atributo("dexterity")) // 2
    return fuerza * PESO_ARMA[arma] / 100.0


def golpear():
    cosa = blancos_cosas[blanco]
    if cuanto(cosa, "broken") >= 100:
        avisar("Ya esta roto")
        return
    mellado = cuanto(armas_cosas[arma], "dull")
    sangre = cuanto(heroe, "bleeding")
    rompio = fw_matter_strike(leyes, cosa, armas_cosas[arma], fuerza_del_golpe(), GOLPE_ARMA[arma])
    if cuanto(cosa, "broken") >= 100:
        texto = f"Rompiste {NOMBRE_BLANCO[blanco]}"
    elif arma == 0 and cuanto(heroe, "bleeding") > sangre:
        texto = "Te sangra la mano"
    elif cuanto(armas_cosas[arma], "dull") > mellado + 2:
        texto = f"La {NOMBRE_ARMA[arma]} se mella contra {NOMBRE_BLANCO[blanco]}"
    elif int(rompio * 1000.0) < 20:
        texto = "Casi nada"
    else:
        texto = f"Golpe: {cuanto(cosa, 'broken')}% roto"
    avisar(texto)


def teclas():
    global blanco, arma
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()
    if fw_was_key_pressed(FW_KEY_LEFT):   blanco = (blanco + BLANCOS - 1) % BLANCOS
    if fw_was_key_pressed(FW_KEY_RIGHT):  blanco = (blanco + 1) % BLANCOS
    if fw_was_key_pressed(FW_KEY_1):      arma = 0
    if fw_was_key_pressed(FW_KEY_2):      arma = 1
    if fw_was_key_pressed(FW_KEY_3):      arma = 2
    if fw_was_key_pressed(FW_KEY_4):      arma = 3
    if fw_was_key_pressed(FW_KEY_5):      arma = 4
    if fw_was_key_pressed(FW_KEY_SPACE):  golpear()
    if fw_was_key_pressed(FW_KEY_A) and arma > 0:
        fw_matter_hit(leyes, armas_cosas[arma], "whetstone", 1)
        avisar("Afilada")
    if fw_was_key_pressed(FW_KEY_V):
        fw_matter_hit(leyes, heroe, "poison", 1)
        avisar("Un dardo envenenado: menos fuerza")
    if fw_was_key_pressed(FW_KEY_P):
        fw_stats_add(atributos, "pocion", "strength", 10, 0, 10)
        avisar("Pocion de fuerza")


def actualizar():
    global aviso_tiempo
    fw_matter_update(leyes, fw_delta())
    fw_matter_apply_stats(leyes, heroe, atributos)
    if aviso_tiempo > 0:
        aviso_tiempo -= 1


def dibujar_blancos():
    """Cada blanco con su color; las grietas crecen con lo roto, y roto es escombro"""
    for i in range(BLANCOS):
        x = 12 + i * 50
        roto = cuanto(blancos_cosas[i], "broken")
        color = fw_rgb(COLOR_BLANCO[i][0], COLOR_BLANCO[i][1], COLOR_BLANCO[i][2])
        if roto >= 100:
            for k in range(6):
                fw_fill_rect(x + k * 7, 100 + (k * 5) % 8, 6, 4, color)
        else:
            fw_fill_rect(x, 40, 40, 64, color)
            for k in range(roto // 15):
                fw_draw_line(x + 6 + k * 5, 44 + k * 7, x + 20 + k * 3, 60 + k * 6,
                             fw_rgb(20, 16, 14))
        if i == blanco:
            fw_draw_line(x, 110, x + 40, 110, fw_rgb(240, 240, 240))


def dibujar_interfaz():
    texto = f"{NOMBRE_BLANCO[blanco]}, roto {cuanto(blancos_cosas[blanco], 'broken')}%"
    fw_draw_debug_text(texto, 4, 4, fw_rgb(220, 220, 230))
    texto = (f"fuerza {atributo('strength')}  destreza {atributo('dexterity')}  "
             f"veneno {cuanto(heroe, 'poisoned')}")
    fw_draw_debug_text(texto, 4, 14, fw_rgb(220, 220, 230))
    if arma == 0:
        texto = f"puno, la mano sangra {cuanto(heroe, 'bleeding')}"
    else:
        texto = f"{NOMBRE_ARMA[arma]}, mellada {cuanto(armas_cosas[arma], 'dull')}"
    fw_draw_debug_text(texto, 4, 124, fw_rgb(220, 220, 230))
    if aviso_tiempo > 0:
        fw_draw_debug_text(aviso, 4, 140, fw_rgb(240, 200, 120))


def main():
    if not fw_init("96 - Romper", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE):
        return 1
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
    preparar()

    while fw_frame():
        # entrada
        teclas()

        # logica
        actualizar()

        # dibujo
        fw_clear(fw_rgb(18, 16, 20))
        dibujar_blancos()

        # interfaz
        dibujar_interfaz()

    fw_stats_free(atributos)
    fw_matter_free(leyes)
    fw_shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
