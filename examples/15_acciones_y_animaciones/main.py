"""Ejemplo 15 - Acciones, animaciones con nombre, ayudas de salto y depuracion

Cuatro piezas del motor sobre el nivel del ejemplo 13.

  Flechas / A D / stick    caminar
  Espacio                  saltar (tambien el boton A del mando)
  C                        cambiar la tecla de saltar
  F1                       panel de depuracion

 - ACCIONES: el codigo pregunta por "saltar" o "derecha", no por teclas;
   cada accion junta teclado, joystick y stick.
 - ANIMACIONES con nombre: "quieto", "caminar", "aire".
 - AYUDAS DE SALTO: coyote (saltar apenas dejaste el borde), buffer (un
   salto apretado justo antes de caer no se pierde) y salto corto al soltar.
 - F1: panel de depuracion (cajas de colision y estado de cada modulo).

Novedades: fw_action_*, fw_anim_*, fw_body_set_jump_assist / fw_body_jump /
fw_body_cut_jump, fw_debug_is_enabled.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_VISTA = 320      # pixeles del mundo que entran en la pantalla
ALTO_VISTA = 180
ANCHO_HEROE = 10       # el cuerpo que choca, mas chico que el dibujo
ALTO_HEROE = 20
ANCHO_CUADRO = 16      # cada cuadro de heroe.png
ALTO_CUADRO = 24
GRAVEDAD = 900         # pixeles por segundo, cada segundo
CAIDA_MAXIMA = 400     # pixeles por segundo
VELOCIDAD = 110        # pixeles por segundo
SALTO = 330            # pixeles por segundo, hacia arriba
COYOTE = 0.1           # segundos para saltar despues de dejar el borde
BUFFER = 0.12          # segundos que se recuerda un salto apretado antes de caer
SALTO_CORTO = 0.45     # al soltar, la subida queda en esta parte

mapa = 0
imagen_heroe = 0              # 4 cuadros de 16x24
animacion = 0                 # elige el cuadro de imagen_heroe
heroe = 0                     # el cuerpo: gravedad y choques
inicio_x = inicio_y = 0.0     # objeto "inicio" del mapa
direccion = 0.0               # -1 izquierda, 1 derecha, 0 quieto
espejo = FW_FLIP_NONE         # el dibujo mira a la derecha
esperando_tecla = False       # despues de C, hasta que se apriete otra


def definir_acciones():
    """Las acciones se definen una vez; despues el juego solo pregunta por nombre."""
    fw_action_bind_key("izquierda", FW_KEY_LEFT)
    fw_action_bind_key("izquierda", FW_KEY_A)
    fw_action_bind_pad("izquierda", FW_PAD_DPAD_LEFT)
    fw_action_bind_axis("izquierda", FW_AXIS_LEFT_X, -1)

    fw_action_bind_key("derecha", FW_KEY_RIGHT)
    fw_action_bind_key("derecha", FW_KEY_D)
    fw_action_bind_pad("derecha", FW_PAD_DPAD_RIGHT)
    fw_action_bind_axis("derecha", FW_AXIS_LEFT_X, +1)

    fw_action_bind_key("saltar", FW_KEY_SPACE)
    fw_action_bind_pad("saltar", FW_PAD_A)


def definir_animaciones():
    """nombre, primer cuadro, cuantos cuadros, cuadros por segundo, se repite"""
    global animacion
    animacion = fw_anim_create(imagen_heroe, ANCHO_CUADRO, ALTO_CUADRO)
    fw_anim_add(animacion, "quieto", 0, 1, 1, True)
    fw_anim_add(animacion, "caminar", 0, 4, 10, True)
    fw_anim_add(animacion, "aire", 1, 1, 1, True)


def crear_heroe():
    global heroe, inicio_x, inicio_y
    inicio = fw_tilemap_object_find(mapa, "inicio")
    inicio_x = fw_tilemap_object_x(mapa, inicio)
    inicio_y = fw_tilemap_object_y(mapa, inicio)
    heroe = fw_body_create(inicio_x, inicio_y, ANCHO_HEROE, ALTO_HEROE)
    fw_body_set_gravity(heroe, GRAVEDAD, CAIDA_MAXIMA)
    suelo = fw_tilemap_layer_find(mapa, "suelo")
    plataformas = fw_tilemap_layer_find(mapa, "plataformas")
    fw_body_set_tilemap(heroe, mapa, suelo, plataformas)
    fw_body_set_jump_assist(heroe, COYOTE, BUFFER)


def cambiar_tecla_de_saltar():
    """Despues de C, la proxima tecla que se apriete pasa a ser la de saltar."""
    global esperando_tecla
    if not esperando_tecla:
        if fw_was_key_pressed(FW_KEY_C):
            esperando_tecla = True
        return
    tecla = fw_last_key_pressed()
    if tecla == FW_KEY_UNKNOWN or tecla == FW_KEY_C:
        return
    fw_action_clear("saltar")
    fw_action_bind_key("saltar", tecla)
    fw_action_bind_pad("saltar", FW_PAD_A)      # el mando no se pierde
    esperando_tecla = False


def mover_heroe():
    """Solo acciones: aca no aparece ninguna tecla."""
    global direccion, espejo
    direccion = fw_action_axis("izquierda", "derecha")
    fw_body_set_velocity_x(heroe, direccion * VELOCIDAD)
    if direccion < 0:
        espejo = FW_FLIP_H
    if direccion > 0:
        espejo = FW_FLIP_NONE
    if fw_action_pressed("saltar"):
        fw_body_jump(heroe, SALTO)              # salta si puede, ahora o enseguida
    if fw_action_released("saltar"):
        fw_body_cut_jump(heroe, SALTO_CORTO)


def elegir_animacion():
    """fw_anim_play no reinicia la animacion si ya es la que se esta viendo."""
    if not fw_body_on_floor(heroe):
        fw_anim_play(animacion, "aire")
    elif direccion != 0:
        fw_anim_play(animacion, "caminar")
    else:
        fw_anim_play(animacion, "quieto")


def dibujar_interfaz():
    fw_camera_reset()
    fw_fill_rect(0, 166, ANCHO_VISTA, 14, fw_rgba(0, 0, 0, 140))
    if esperando_tecla:
        fw_draw_debug_text("Apreta la nueva tecla de SALTAR...", 4, 169, FW_WHITE)
    elif fw_debug_is_enabled():         # el panel de F1 lo pone el motor solo
        fw_draw_debug_text("F1: ocultar depuracion   C: tecla de saltar", 4, 169, FW_WHITE)
    else:
        fw_draw_debug_text("F1: depuracion   C: tecla de saltar", 4, 169, FW_WHITE)


if not fw_init("15 - Acciones y animaciones", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(120, 180, 230))

mapa = fw_tilemap_load("assets/nivel.tmx")
imagen_heroe = fw_texture_load("assets/heroe.png")
if not mapa or not imagen_heroe:
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
definir_acciones()
definir_animaciones()
crear_heroe()
fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa))

while fw_frame():
    # entrada
    cambiar_tecla_de_saltar()
    mover_heroe()

    # logica
    if fw_body_y(heroe) > fw_tilemap_height(mapa):
        fw_body_set_position(heroe, inicio_x, inicio_y)     # se cayo en un pozo
    elegir_animacion()
    fw_camera_follow(fw_body_x(heroe) + ANCHO_HEROE / 2, fw_body_y(heroe) + ALTO_HEROE / 2, 8)

    # dibujo: el dibujo es mas grande que el cuerpo, se corre para centrarlo
    fw_tilemap_draw(mapa)
    fw_anim_draw(animacion, fw_body_x(heroe) - 3, fw_body_y(heroe) - 4, espejo)

    # interfaz
    dibujar_interfaz()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
