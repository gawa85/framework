"""Ejemplo 16 - Choques entre cuerpos
Un nivel hecho solo con cuerpos (sin mapa de Tiled) para ver el modulo solo:
 - SOLIDOS: piso, escalon, cajas apiladas con gravedad, una plataforma
   que se mueve con un tween y un ascensor "solo desde arriba" con velocidad.
   Parado encima de algo que se mueve, viajas con el.
 - CONTACTOS con etiqueta: monedas (se juntan) y un enemigo (pisalo desde
   arriba; si te toca de costado volves al inicio).
 - CAPAS: el enemigo es un fantasma para las cajas (las atraviesa), pero no
   para el piso ni para vos.
F1 muestra las cajas de colision. Novedades: fw_body_set_solid,
fw_body_set_layers, fw_body_set_tag, fw_body_ground, fw_body_contact_*,
fw_body_find_contact.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

# Etiquetas (numeros del juego, el motor no les da significado)
JUGADOR, ENEMIGO, MONEDA, MUNDO, CAJA, PLATAFORMA = range(1, 7)
NOMBRES = {MUNDO: "piso", CAJA: "una caja", PLATAFORMA: "una plataforma"}
# Capas (bits)
CAPA_MUNDO, CAPA_CAJAS, CAPA_JUGADOR, CAPA_ENEMIGOS, CAPA_ITEMS = 1, 2, 4, 8, 16
TODAS = 0xFFFFFFFF


def solido(x, y, w, h, modo, tag):
    b = fw_body_create(x, y, w, h)
    fw_body_set_solid(b, modo)
    fw_body_set_tag(b, tag)
    fw_body_set_layers(b, CAPA_MUNDO, TODAS)
    return b


def dibujar(b, color):
    if b:
        fw_fill_rect(fw_body_x(b), fw_body_y(b), fw_body_w(b), fw_body_h(b), color)


if not fw_init("16 - Choques entre cuerpos", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(30, 34, 52))

# Mundo: solidos quietos
piso = solido(0, 164, 320, 16, FW_SOLID_FULL, MUNDO)
escalon = solido(230, 132, 90, 32, FW_SOLID_FULL, MUNDO)
solido(-10, -100, 10, 280, FW_SOLID_FULL, MUNDO)          # paredes invisibles
solido(320, -100, 10, 280, FW_SOLID_FULL, MUNDO)

# Plataforma movida con un tween (por posicion) y ascensor por velocidad
plataforma = solido(60, 112, 48, 6, FW_SOLID_FULL, PLATAFORMA)
ida_vuelta = fw_tween_create(50, 160, 3, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG)
ascensor = solido(185, 60, 36, 4, FW_SOLID_TOP, PLATAFORMA)
fw_body_set_velocity_y(ascensor, 30)

# Cajas: solidas y con gravedad, se apilan solas
cajas = []
for i in range(3):
    c = fw_body_create(20 + i * 3, 60 + i * 30, 14, 14)
    fw_body_set_solid(c, FW_SOLID_FULL)
    fw_body_set_gravity(c, 900, 400)
    fw_body_set_tag(c, CAJA)
    fw_body_set_layers(c, CAPA_CAJAS, CAPA_MUNDO | CAPA_CAJAS)
    cajas.append(c)

# Monedas: no solidas, solo se detectan
monedas = []
for x, y in [(24, 30), (80, 95), (130, 95), (200, 40), (270, 110), (300, 110)]:
    m = fw_body_create(x, y, 6, 6)
    fw_body_set_tag(m, MONEDA)
    fw_body_set_layers(m, CAPA_ITEMS, CAPA_JUGADOR)
    monedas.append(m)
total = len(monedas)

# Enemigo: choca con el mundo, atraviesa las cajas
enemigo = fw_body_create(150, 140, 12, 12)
fw_body_set_gravity(enemigo, 900, 400)
fw_body_set_tag(enemigo, ENEMIGO)
fw_body_set_layers(enemigo, CAPA_ENEMIGOS, CAPA_MUNDO | CAPA_JUGADOR)
direccion = -1

# Jugador
yo = fw_body_create(180, 140, 10, 14)
fw_body_set_gravity(yo, 900, 400)
fw_body_set_tag(yo, JUGADOR)
fw_body_set_layers(yo, CAPA_JUGADOR, TODAS)
fw_body_set_jump_assist(yo, 0.1, 0.12)
for tecla in (FW_KEY_LEFT, FW_KEY_A):
    fw_action_bind_key("izquierda", tecla)
fw_action_bind_axis("izquierda", FW_AXIS_LEFT_X, -1)
for tecla in (FW_KEY_RIGHT, FW_KEY_D):
    fw_action_bind_key("derecha", tecla)
fw_action_bind_axis("derecha", FW_AXIS_LEFT_X, +1)
fw_action_bind_key("saltar", FW_KEY_SPACE)
fw_action_bind_pad("saltar", FW_PAD_A)

juntadas = 0

while fw_frame():
    # Mover las plataformas
    fw_body_set_position(plataforma, fw_tween_value(ida_vuelta), 112)
    if fw_body_y(ascensor) < 60: fw_body_set_velocity_y(ascensor, 30)
    if fw_body_y(ascensor) > 128: fw_body_set_velocity_y(ascensor, -30)

    # Jugador
    fw_body_set_velocity_x(yo, fw_action_axis("izquierda", "derecha") * 100)
    if fw_action_pressed("saltar"): fw_body_jump(yo, 300)
    if fw_action_released("saltar"): fw_body_cut_jump(yo, 0.45)

    # Monedas: las que empezamos a tocar este frame
    for i in range(fw_body_contact_count(yo)):
        otro = fw_body_contact(yo, i)
        if fw_body_contact_began(yo, i) and fw_body_tag(otro) == MONEDA:
            monedas.remove(otro)
            fw_body_free(otro)
            juntadas += 1

    # Enemigo: patrulla y se da vuelta contra las paredes
    if enemigo:
        if fw_body_on_wall(enemigo):
            direccion = -direccion
        fw_body_set_velocity_x(enemigo, direccion * 40)
        if fw_body_find_contact(yo, ENEMIGO):
            if fw_body_vy(yo) > 0 and fw_body_y(yo) + 14 <= fw_body_y(enemigo) + 6:
                fw_body_free(enemigo)                  # pisado
                enemigo = 0
                fw_body_set_velocity_y(yo, -220)
            else:
                fw_body_set_position(yo, 180, 140)     # tocado: al inicio
                fw_body_set_velocity(yo, 0, 0)

    # Dibujar
    dibujar(piso, fw_rgb(70, 80, 110))
    dibujar(escalon, fw_rgb(70, 80, 110))
    dibujar(plataforma, fw_rgb(120, 200, 255))
    dibujar(ascensor, fw_rgb(255, 200, 90))
    for c in cajas: dibujar(c, fw_rgb(170, 110, 60))
    for m in monedas: dibujar(m, fw_rgb(255, 220, 40))
    dibujar(enemigo, fw_rgba(230, 80, 90, 200))
    dibujar(yo, fw_rgb(120, 240, 140))

    pisando = fw_body_ground(yo)
    if pisando:
        que = NOMBRES.get(fw_body_tag(pisando), "?")
    else:
        que = "?" if fw_body_on_floor(yo) else "nada"
    fw_draw_debug_text(f"Monedas {juntadas}/{total}   pisando: {que}", 4, 4, FW_WHITE)
    fw_draw_debug_text("F1: cajas de colision", 4, 170, fw_rgb(150, 150, 170))
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
