"""Ejemplo 66 - Animacion por huesos

El caballero viene de DragonBones (assets/caballero_ske.json + atlas):
huesos, piezas y tres animaciones. El motor interpola las llaves, mezcla
una animacion con la siguiente y avisa cuando pasa un "paso" o un
"golpe". El tentaculo de la derecha esta armado en codigo: siete huesos
encadenados y una animacion de llaves de giro. El casco mira al mouse
(un desvio sumado a la animacion) y el arma se cambia sin tocar la
animacion. assets/generar_caballero.py arma los archivos.

  A / D        caminar
  J            atacar (si la punta del arma llega, el tentaculo se encoge)
  1 / 2        espada / hacha
  Tab          ver los huesos
  Esc          salir

Novedades: fw_skeleton_load_dragonbones, fw_skeleton_create,
fw_skeleton_add_bone, fw_skeleton_add_part, fw_skeleton_key_turn,
fw_skeleton_key_scale, fw_skeleton_play, fw_skeleton_update,
fw_skeleton_draw, fw_skeleton_poll_event, fw_skeleton_bone_x,
fw_skeleton_bone_offset, fw_skeleton_set_display.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
PISO = 214
ESCALA = 3
VELOCIDAD = 70
TENTACULO_X = 400
SEGMENTOS = 7
LARGO_SEGMENTO = 13

# giro de cada llave; cada hueso del tentaculo arranca una llave mas adelante
ONDAS = [0, 14, 0, -14]

caballero = 0
tentaculo = 0
caballero_x = 150.0
mirando_izquierda = False
ver_huesos = False
pasos = 0
golpes_dados = 0
destello = 0                 # cuadros que queda la chispa
chispa_x = 0.0
chispa_y = 0.0


def armar_tentaculo():
    """El tentaculo en codigo: una cadena de huesos, cada uno con su pedazo"""
    global tentaculo
    segmento = fw_texture_load("assets/segmento.png")
    padre = ""
    tentaculo = fw_skeleton_create()
    for i in range(SEGMENTOS):
        nombre = "s%d" % i
        largo = 0 if i == 0 else LARGO_SEGMENTO
        giro = -90 if i == 0 else 0            # el primero apunta arriba
        fw_skeleton_add_bone(tentaculo, nombre, padre, largo, 0, giro, LARGO_SEGMENTO)
        fw_skeleton_add_part(tentaculo, nombre, nombre, segmento, 0, 0, 16, 10, 7, 0, 0)
        for llave in range(5):
            giro_llave = ONDAS[(llave + i) % 4]
            fw_skeleton_key_turn(tentaculo, "ondular", nombre, llave * 0.5, giro_llave)
        padre = nombre
    # encogerse: la base se aplasta y vuelve
    fw_skeleton_key_scale(tentaculo, "doler", "s0", 0, 1, 1)
    fw_skeleton_key_scale(tentaculo, "doler", "s0", 0.125, 0.5, 1.25)
    fw_skeleton_key_scale(tentaculo, "doler", "s0", 0.5, 1, 1)
    fw_skeleton_play(tentaculo, "ondular", True)


def atacando():
    es_ataque = fw_skeleton_animation(caballero) == "atacar"
    return es_ataque and not fw_skeleton_finished(caballero)


def mover_caballero(dt):
    global caballero_x, mirando_izquierda
    if fw_was_key_pressed(FW_KEY_J) and not atacando():
        fw_skeleton_play(caballero, "atacar", False)
    if atacando():
        return
    eje = fw_axis_x()
    if eje != 0:
        caballero_x = fw_clamp(caballero_x + eje * VELOCIDAD * dt, 40, ANCHO - 40)
        mirando_izquierda = eje < 0
        fw_skeleton_play(caballero, "caminar", True)
    else:
        fw_skeleton_play(caballero, "quieto", True)


def mirar_al_mouse():
    """El casco mira al mouse: un giro que se suma a lo que haga la animacion"""
    casco_x = fw_skeleton_bone_x(caballero, "cabeza", 0)
    casco_y = fw_skeleton_bone_y(caballero, "cabeza", 0)
    angulo = fw_angle_to(casco_x, casco_y, fw_mouse_x(), fw_mouse_y())
    if mirando_izquierda:
        angulo = 180 - angulo
    giro = fw_clamp(fw_angle_difference(0, angulo), -25, 25)
    fw_skeleton_bone_offset(caballero, "cabeza", 0, 0, giro)


def leer_avisos():
    """Los avisos de la animacion: pasos y el momento del golpe"""
    global pasos, golpes_dados, destello, chispa_x, chispa_y
    aviso = fw_skeleton_poll_event(caballero)
    while aviso:
        if aviso == "paso":
            pasos += 1
        if aviso == "golpe":
            chispa_x = fw_skeleton_bone_x(caballero, "arma", 1)
            chispa_y = fw_skeleton_bone_y(caballero, "arma", 1)
            destello = 12
            distancia = chispa_x - TENTACULO_X
            if -50 < distancia < 50:
                golpes_dados += 1
                fw_skeleton_play(tentaculo, "doler", False)
        aviso = fw_skeleton_poll_event(caballero)
    if fw_skeleton_animation(tentaculo) == "doler" and fw_skeleton_finished(tentaculo):
        fw_skeleton_play(tentaculo, "ondular", True)


def dibujar():
    fw_clear(fw_rgb(26, 22, 30))
    fw_fill_rect(0, PISO, ANCHO, ALTO - PISO, fw_rgb(44, 36, 40))
    fw_draw_line(0, PISO, ANCHO, PISO, fw_rgb(80, 64, 66))
    fw_skeleton_draw(tentaculo, TENTACULO_X, PISO, ESCALA - 1, False)
    fw_skeleton_draw(caballero, caballero_x, PISO, ESCALA, mirando_izquierda)
    if ver_huesos:
        fw_skeleton_draw_bones(caballero, fw_rgb(255, 230, 60))
        fw_skeleton_draw_bones(tentaculo, fw_rgb(120, 255, 120))
    if destello > 0:
        fw_fill_circle(chispa_x, chispa_y, destello * 0.5, fw_rgb(255, 240, 160))

    linea = "animacion %-8s  pasos %d  golpes %d" % (fw_skeleton_animation(caballero), pasos,
                                                     golpes_dados)
    fw_draw_debug_text(linea, 6, 6, fw_rgb(230, 220, 200))
    fw_draw_debug_text("A/D caminar  J atacar  1/2 arma  Tab huesos", 6, ALTO - 14,
                       fw_rgb(150, 140, 130))


if not fw_init("66 - Animacion por huesos", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX)
caballero = fw_skeleton_load_dragonbones("assets/caballero_ske.json", "")
if not caballero:
    print("No se pudo cargar el caballero:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
armar_tentaculo()

while fw_frame():
    dt = fw_delta()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_TAB):
        ver_huesos = not ver_huesos
    if fw_was_key_pressed(FW_KEY_1):
        fw_skeleton_set_display(caballero, "arma", 0)
    if fw_was_key_pressed(FW_KEY_2):
        fw_skeleton_set_display(caballero, "arma", 1)
    mover_caballero(dt)
    fw_skeleton_update(caballero, dt)
    fw_skeleton_update(tentaculo, dt)
    mirar_al_mouse()
    leer_avisos()
    if destello > 0:
        destello -= 1
    dibujar()

fw_shutdown()
