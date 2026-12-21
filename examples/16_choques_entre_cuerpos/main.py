"""Ejemplo 16 - Choques entre cuerpos

Un nivel hecho solo con cuerpos (sin mapa de Tiled) para ver el modulo solo.

  Flechas / A D / stick    caminar
  Espacio                  saltar (tambien el boton A del mando)
  F1                       ver las cajas de colision

 - SOLIDOS: piso, escalon, cajas apiladas con gravedad, una plataforma
   que se mueve con un tween y un ascensor "solo desde arriba" con velocidad.
   Parado encima de algo que se mueve, viajas con el.
 - CONTACTOS con etiqueta: monedas (se juntan) y un enemigo (pisalo desde
   arriba; si te toca de costado volves al inicio).
 - CAPAS: el enemigo es un fantasma para las cajas (las atraviesa), pero no
   para el piso ni para vos.

Novedades: fw_body_set_solid, fw_body_set_layers, fw_body_set_tag,
fw_body_ground, fw_body_contact_*, fw_body_find_contact.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_VISTA = 320      # pixeles del mundo que entran en la pantalla
ALTO_VISTA = 180

# Etiquetas: numeros del juego, el motor no les da significado
TAG_JUGADOR = 1
TAG_ENEMIGO = 2
TAG_MONEDA = 3
TAG_MUNDO = 4
TAG_CAJA = 5
TAG_PLATAFORMA = 6

# Capas: un bit cada una. Un cuerpo esta en una capa y choca con otras.
CAPA_MUNDO = 1
CAPA_CAJAS = 2
CAPA_JUGADOR = 4
CAPA_ENEMIGOS = 8
CAPA_ITEMS = 16
TODAS = 0xFFFFFFFF

TOTAL_CAJAS = 3
GRAVEDAD = 900         # pixeles por segundo, cada segundo
CAIDA_MAXIMA = 400     # pixeles por segundo
VELOCIDAD = 100        # del jugador, pixeles por segundo
SALTO = 300            # pixeles por segundo, hacia arriba
REBOTE = 220           # el salto que da al pisar al enemigo
COYOTE = 0.1           # segundos para saltar despues de dejar el borde
BUFFER = 0.12          # segundos que se recuerda un salto apretado antes de caer
SALTO_CORTO = 0.45     # al soltar, la subida queda en esta parte
INICIO_X = 180         # donde aparece el jugador
INICIO_Y = 140
ALTO_JUGADOR = 14
ALTO_ENEMIGO = 12
VELOCIDAD_ENEMIGO = 40
VELOCIDAD_ASCENSOR = 30
ASCENSOR_ARRIBA = 60   # el ascensor va y viene entre estas alturas
ASCENSOR_ABAJO = 128
ALTURA_PLATAFORMA = 112

piso = 0
escalon = 0
plataforma = 0                # se mueve por posicion, con un tween
ida_y_vuelta = 0              # la x de la plataforma
ascensor = 0                  # se mueve por velocidad
cajas = []
monedas = []                  # las que quedan por juntar
total_monedas = 0
enemigo = 0                   # 0 = ya pisado
direccion_enemigo = -1        # -1 izquierda, 1 derecha
jugador = 0
juntadas = 0


def crear_solido(x, y, ancho, alto, modo, etiqueta):
    cuerpo = fw_body_create(x, y, ancho, alto)
    fw_body_set_solid(cuerpo, modo)
    fw_body_set_tag(cuerpo, etiqueta)
    fw_body_set_layers(cuerpo, CAPA_MUNDO, TODAS)
    return cuerpo


def crear_mundo():
    """Solidos quietos, la plataforma y el ascensor (que solo frena desde arriba)."""
    global piso, escalon, plataforma, ida_y_vuelta, ascensor
    piso = crear_solido(0, 164, 320, 16, FW_SOLID_FULL, TAG_MUNDO)
    escalon = crear_solido(230, 132, 90, 32, FW_SOLID_FULL, TAG_MUNDO)
    crear_solido(-10, -100, 10, 280, FW_SOLID_FULL, TAG_MUNDO)    # paredes invisibles
    crear_solido(320, -100, 10, 280, FW_SOLID_FULL, TAG_MUNDO)

    plataforma = crear_solido(60, ALTURA_PLATAFORMA, 48, 6, FW_SOLID_FULL, TAG_PLATAFORMA)
    ida_y_vuelta = fw_tween_create(50, 160, 3, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG)
    ascensor = crear_solido(185, ASCENSOR_ARRIBA, 36, 4, FW_SOLID_TOP, TAG_PLATAFORMA)
    fw_body_set_velocity_y(ascensor, VELOCIDAD_ASCENSOR)


def crear_cajas():
    """Solidas y con gravedad: se apilan solas."""
    for i in range(TOTAL_CAJAS):
        caja = fw_body_create(20 + i * 3, 60 + i * 30, 14, 14)
        fw_body_set_solid(caja, FW_SOLID_FULL)
        fw_body_set_gravity(caja, GRAVEDAD, CAIDA_MAXIMA)
        fw_body_set_tag(caja, TAG_CAJA)
        fw_body_set_layers(caja, CAPA_CAJAS, CAPA_MUNDO | CAPA_CAJAS)
        cajas.append(caja)


def crear_monedas():
    """No son solidas: solo se detecta cuando el jugador las toca."""
    global total_monedas
    lugares = [(24, 30), (80, 95), (130, 95), (200, 40), (270, 110), (300, 110)]
    for x, y in lugares:
        moneda = fw_body_create(x, y, 6, 6)
        fw_body_set_tag(moneda, TAG_MONEDA)
        fw_body_set_layers(moneda, CAPA_ITEMS, CAPA_JUGADOR)
        monedas.append(moneda)
    total_monedas = len(monedas)


def crear_enemigo():
    """Choca con el mundo y con el jugador, pero atraviesa las cajas."""
    global enemigo
    enemigo = fw_body_create(150, 140, 12, ALTO_ENEMIGO)
    fw_body_set_gravity(enemigo, GRAVEDAD, CAIDA_MAXIMA)
    fw_body_set_tag(enemigo, TAG_ENEMIGO)
    fw_body_set_layers(enemigo, CAPA_ENEMIGOS, CAPA_MUNDO | CAPA_JUGADOR)


def crear_jugador():
    global jugador
    jugador = fw_body_create(INICIO_X, INICIO_Y, 10, ALTO_JUGADOR)
    fw_body_set_gravity(jugador, GRAVEDAD, CAIDA_MAXIMA)
    fw_body_set_tag(jugador, TAG_JUGADOR)
    fw_body_set_layers(jugador, CAPA_JUGADOR, TODAS)
    fw_body_set_jump_assist(jugador, COYOTE, BUFFER)


def definir_acciones():
    fw_action_bind_key("izquierda", FW_KEY_LEFT)
    fw_action_bind_key("izquierda", FW_KEY_A)
    fw_action_bind_axis("izquierda", FW_AXIS_LEFT_X, -1)

    fw_action_bind_key("derecha", FW_KEY_RIGHT)
    fw_action_bind_key("derecha", FW_KEY_D)
    fw_action_bind_axis("derecha", FW_AXIS_LEFT_X, +1)

    fw_action_bind_key("saltar", FW_KEY_SPACE)
    fw_action_bind_pad("saltar", FW_PAD_A)


def mover_plataformas():
    """La plataforma se pone en su lugar; al ascensor se le da vuelta la velocidad."""
    fw_body_set_position(plataforma, fw_tween_value(ida_y_vuelta), ALTURA_PLATAFORMA)
    if fw_body_y(ascensor) < ASCENSOR_ARRIBA:
        fw_body_set_velocity_y(ascensor, VELOCIDAD_ASCENSOR)
    if fw_body_y(ascensor) > ASCENSOR_ABAJO:
        fw_body_set_velocity_y(ascensor, -VELOCIDAD_ASCENSOR)


def mover_jugador():
    fw_body_set_velocity_x(jugador, fw_action_axis("izquierda", "derecha") * VELOCIDAD)
    if fw_action_pressed("saltar"):
        fw_body_jump(jugador, SALTO)
    if fw_action_released("saltar"):
        fw_body_cut_jump(jugador, SALTO_CORTO)


def juntar_monedas():
    """Solo cuentan las monedas que el jugador empezo a tocar en este frame."""
    global juntadas
    for i in range(fw_body_contact_count(jugador)):
        otro = fw_body_contact(jugador, i)
        if not fw_body_contact_began(jugador, i) or fw_body_tag(otro) != TAG_MONEDA:
            continue
        monedas.remove(otro)
        fw_body_free(otro)
        juntadas += 1


def mover_enemigo():
    """Patrulla y se da vuelta contra las paredes. Pisado desde arriba, se va;
    si toca al jugador de costado, el jugador vuelve al inicio."""
    global enemigo, direccion_enemigo
    if not enemigo:
        return
    if fw_body_on_wall(enemigo):
        direccion_enemigo = -direccion_enemigo
    fw_body_set_velocity_x(enemigo, direccion_enemigo * VELOCIDAD_ENEMIGO)
    if not fw_body_find_contact(jugador, TAG_ENEMIGO):
        return

    cayendo = fw_body_vy(jugador) > 0
    pies = fw_body_y(jugador) + ALTO_JUGADOR
    mitad_enemigo = fw_body_y(enemigo) + ALTO_ENEMIGO / 2
    if cayendo and pies <= mitad_enemigo:
        fw_body_free(enemigo)                           # pisado
        enemigo = 0
        fw_body_set_velocity_y(jugador, -REBOTE)
    else:
        fw_body_set_position(jugador, INICIO_X, INICIO_Y)
        fw_body_set_velocity(jugador, 0, 0)


def dibujar_cuerpo(cuerpo, color):
    if not cuerpo:
        return
    fw_fill_rect(fw_body_x(cuerpo), fw_body_y(cuerpo), fw_body_w(cuerpo), fw_body_h(cuerpo), color)


def dibujar_mundo():
    dibujar_cuerpo(piso, fw_rgb(70, 80, 110))
    dibujar_cuerpo(escalon, fw_rgb(70, 80, 110))
    dibujar_cuerpo(plataforma, fw_rgb(120, 200, 255))
    dibujar_cuerpo(ascensor, fw_rgb(255, 200, 90))
    for caja in cajas:
        dibujar_cuerpo(caja, fw_rgb(170, 110, 60))
    for moneda in monedas:
        dibujar_cuerpo(moneda, fw_rgb(255, 220, 40))
    dibujar_cuerpo(enemigo, fw_rgba(230, 80, 90, 200))
    dibujar_cuerpo(jugador, fw_rgb(120, 240, 140))


def nombre_de(etiqueta):
    nombres = {TAG_MUNDO: "piso", TAG_CAJA: "una caja", TAG_PLATAFORMA: "una plataforma"}
    return nombres.get(etiqueta, "?")


def que_pisa():
    """fw_body_ground dice sobre que cuerpo esta parado; "?" si esta en el piso
    pero no sobre un cuerpo."""
    pisando = fw_body_ground(jugador)
    if pisando:
        return nombre_de(fw_body_tag(pisando))
    if fw_body_on_floor(jugador):
        return "?"
    return "nada"


def dibujar_interfaz():
    texto = f"Monedas {juntadas}/{total_monedas}   pisando: {que_pisa()}"
    fw_draw_debug_text(texto, 4, 4, FW_WHITE)
    fw_draw_debug_text("F1: cajas de colision", 4, 170, fw_rgb(150, 150, 170))


if not fw_init("16 - Choques entre cuerpos", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(30, 34, 52))

crear_mundo()
crear_cajas()
crear_monedas()
crear_enemigo()
crear_jugador()
definir_acciones()

while fw_frame():
    # logica
    mover_plataformas()
    mover_jugador()
    juntar_monedas()
    mover_enemigo()

    # dibujo
    dibujar_mundo()

    # interfaz
    dibujar_interfaz()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
