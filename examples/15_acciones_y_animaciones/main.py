"""Ejemplo 15 - Acciones, animaciones con nombre, ayudas de salto y depuracion
Demo de cuatro piezas del motor sobre el nivel del ejemplo 13:
 - ACCIONES: el codigo pregunta por "saltar" o "derecha", no por teclas;
   cada accion junta teclado, joystick y stick. C cambia la tecla de saltar.
 - ANIMACIONES con nombre: "quieto", "caminar", "aire".
 - AYUDAS DE SALTO: coyote (saltar apenas dejaste el borde), buffer (un
   salto apretado justo antes de caer no se pierde) y salto corto al soltar.
 - F1: panel de depuracion (cajas de colision y estado de cada modulo).
Novedades: fw_action_*, fw_anim_*, fw_body_set_jump_assist / fw_body_jump /
fw_body_cut_jump, fw_debug_*.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

if not fw_init("15 - Acciones y animaciones", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(120, 180, 230))

mapa = fw_tilemap_load("assets/nivel.tmx")
hoja = fw_texture_load("assets/heroe.png")          # 4 cuadros 16x24
if not (mapa and hoja):
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

# 1) Acciones: se definen una vez
for tecla in (FW_KEY_LEFT, FW_KEY_A):
    fw_action_bind_key("izquierda", tecla)
fw_action_bind_pad("izquierda", FW_PAD_DPAD_LEFT)
fw_action_bind_axis("izquierda", FW_AXIS_LEFT_X, -1)
for tecla in (FW_KEY_RIGHT, FW_KEY_D):
    fw_action_bind_key("derecha", tecla)
fw_action_bind_pad("derecha", FW_PAD_DPAD_RIGHT)
fw_action_bind_axis("derecha", FW_AXIS_LEFT_X, +1)
fw_action_bind_key("saltar", FW_KEY_SPACE)
fw_action_bind_pad("saltar", FW_PAD_A)

# 2) Animaciones con nombre
heroe = fw_anim_create(hoja, 16, 24)
fw_anim_add(heroe, "quieto", 0, 1, 1, True)
fw_anim_add(heroe, "caminar", 0, 4, 10, True)
fw_anim_add(heroe, "aire", 1, 1, 1, True)

# 3) Cuerpo con ayudas de salto
ini = fw_tilemap_object_find(mapa, "inicio")
inicio = (fw_tilemap_object_x(mapa, ini), fw_tilemap_object_y(mapa, ini))
yo = fw_body_create(*inicio, 10, 20)
fw_body_set_gravity(yo, 900, 400)
fw_body_set_tilemap(yo, mapa, fw_tilemap_layer_find(mapa, "suelo"), fw_tilemap_layer_find(mapa, "plataformas"))
fw_body_set_jump_assist(yo, 0.1, 0.12)
fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa))

flip, esperando_tecla = FW_FLIP_NONE, False

while fw_frame():
    # Cambiar la tecla de saltar: la proxima que se apriete
    if esperando_tecla:
        k = fw_last_key_pressed()
        if k not in (FW_KEY_UNKNOWN, FW_KEY_C):
            fw_action_clear("saltar")
            fw_action_bind_key("saltar", k)
            fw_action_bind_pad("saltar", FW_PAD_A)
            esperando_tecla = False
    elif fw_was_key_pressed(FW_KEY_C):
        esperando_tecla = True

    # Moverse y saltar: solo acciones
    mover = fw_action_axis("izquierda", "derecha")
    fw_body_set_velocity_x(yo, mover * 110)
    if mover < 0: flip = FW_FLIP_H
    if mover > 0: flip = FW_FLIP_NONE
    if fw_action_pressed("saltar"): fw_body_jump(yo, 330)
    if fw_action_released("saltar"): fw_body_cut_jump(yo, 0.45)
    if fw_body_y(yo) > fw_tilemap_height(mapa):
        fw_body_set_position(yo, *inicio)

    # Animacion segun el estado (no reinicia si no cambia)
    if not fw_body_on_floor(yo):
        fw_anim_play(heroe, "aire")
    else:
        fw_anim_play(heroe, "caminar" if mover else "quieto")

    fw_camera_follow(fw_body_x(yo) + 5, fw_body_y(yo) + 10, 8)
    fw_tilemap_draw(mapa)
    fw_anim_draw(heroe, fw_body_x(yo) - 3, fw_body_y(yo) - 4, flip)

    fw_camera_reset()
    fw_fill_rect(0, 166, 320, 14, fw_rgba(0, 0, 0, 140))
    texto = "Apreta la nueva tecla de SALTAR..." if esperando_tecla else "F1: depuracion   C: tecla de saltar"
    fw_draw_debug_text(texto, 4, 169, FW_WHITE)
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

fw_shutdown()
