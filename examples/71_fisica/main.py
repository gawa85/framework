"""Ejemplo 71 - Fisica con rotacion y uniones

Cuerpos rigidos que giran: una piramide de cajas, un auto con ruedas a
motor, un puente de tablas unidas por pines (se rompe si le pegan fuerte),
una bola de demolicion colgada de una cadena y un canion. Los golpes
fuertes sacan chispas. Todo lo mueve el motor; el juego solo dibuja.

  Izquierda / Derecha   manejar el auto
  Espacio               disparar el canion
  Mouse (arrastrar)     agarrar cualquier cuerpo
  B                     ver las lineas de la fisica
  R                     armar todo de nuevo
  Esc                   salir

Novedades: fw_rigid_set_gravity, fw_rigid_box, fw_rigid_circle,
fw_rigid_polygon, fw_rigid_draw, fw_rigid_draw_world, fw_rigid_clear,
fw_rigid_set_bounce, fw_rigid_set_velocity, fw_rigid_at, fw_rigid_count,
fw_rigid_hit_count, fw_rigid_hit_speed, fw_rigid_hit_x, fw_rigid_hit_y,
fw_joint_pin, fw_joint_distance, fw_joint_mouse, fw_joint_set_target,
fw_joint_set_motor, fw_joint_set_break_force, fw_joint_broken,
fw_joint_draw, fw_joint_free.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
TABLAS = 8
ESLABONES = 5
VELOCIDAD_AUTO = 720
TORQUE_AUTO = 3000
ALTURA_CADENA = 36
MAX_CHISPAS = 16

cuerpos = []          # (rigido, relleno)
uniones = []
motor_trasero = 0
motor_delantero = 0
mano = 0
chispas = [[0.0, 0.0, 0] for _ in range(MAX_CHISPAS)]   # x, y, vida
golpes = 0
disparos = 0
ver_lineas = False


def agregar(rigido, relleno):
    cuerpos.append((rigido, relleno))
    return rigido


def unir(union_nueva):
    uniones.append(union_nueva)
    return union_nueva


def armar_escenario():
    piedra = fw_rgb(70, 64, 60)
    agregar(fw_rigid_box(ANCHO / 2, ALTO - 10, ANCHO, 20, 0), piedra)
    agregar(fw_rigid_box(5, ALTO / 2, 10, ALTO, 0), piedra)
    agregar(fw_rigid_box(ANCHO - 5, ALTO / 2, 10, ALTO, 0), piedra)
    agregar(fw_rigid_polygon(130, 250, "-30,0 30,0 30,-14", 0), piedra)   # rampa


def armar_piramide():
    madera = fw_rgb(150, 100, 56)
    for fila in range(5):
        for i in range(5 - fila):
            x = 380 + (i - (4 - fila) * 0.5) * 17
            y = 242 - fila * 16.5
            agregar(fw_rigid_box(x, y, 16, 16, 1), madera)


def armar_auto():
    global motor_trasero, motor_delantero
    chasis = agregar(fw_rigid_box(50, 226, 44, 10, 1), fw_rgb(170, 50, 40))
    trasera = agregar(fw_rigid_circle(36, 238, 8, 1), fw_rgb(40, 40, 44))
    delantera = agregar(fw_rigid_circle(64, 238, 8, 1), fw_rgb(40, 40, 44))
    fw_rigid_set_friction(trasera, 1.2)
    fw_rigid_set_friction(delantera, 1.2)
    motor_trasero = unir(fw_joint_pin(chasis, trasera, 36, 238))
    motor_delantero = unir(fw_joint_pin(chasis, delantera, 64, 238))


def armar_puente():
    piedra = fw_rgb(90, 84, 78)
    tabla = fw_rgb(120, 84, 50)
    agregar(fw_rigid_box(185, 215, 10, 70, 0), piedra)
    agregar(fw_rigid_box(305, 215, 10, 70, 0), piedra)
    ancho_tabla = 100.0 / TABLAS
    anterior = 0
    for i in range(TABLAS):
        x = 195 + (i + 0.5) * ancho_tabla
        actual = agregar(fw_rigid_box(x, 182, ancho_tabla - 1, 4, 1), tabla)
        pin = unir(fw_joint_pin(anterior, actual, 195 + i * ancho_tabla, 182))
        fw_joint_set_break_force(pin, 2500)
        anterior = actual
    ultimo = unir(fw_joint_pin(anterior, 0, 295, 182))
    fw_joint_set_break_force(ultimo, 2500)
    agregar(fw_rigid_circle(250, 160, 7, 1), fw_rgb(90, 140, 170))


def armar_bola_de_demolicion():
    anterior = 0
    x = 240
    for i in range(ESLABONES):
        siguiente_x = 240 - (i + 1) * 15.0
        gris = fw_rgb(120, 120, 130)
        eslabon = agregar(fw_rigid_circle(siguiente_x, ALTURA_CADENA, 2, 0.5), gris)
        y = ALTURA_CADENA
        unir(fw_joint_distance(anterior, x, y, eslabon, siguiente_x, y))
        anterior = eslabon
        x = siguiente_x
    bola = agregar(fw_rigid_circle(x - 12, ALTURA_CADENA, 10, 6), fw_rgb(50, 50, 56))
    unir(fw_joint_distance(anterior, x, ALTURA_CADENA, bola, x - 12, ALTURA_CADENA))


def armar_todo():
    global mano, disparos
    fw_rigid_clear()
    cuerpos.clear()
    uniones.clear()
    mano = 0
    disparos = 0
    fw_rigid_set_gravity(0, 600)
    armar_escenario()
    armar_piramide()
    armar_auto()
    armar_puente()
    armar_bola_de_demolicion()


def disparar():
    global disparos
    bala = agregar(fw_rigid_circle(30, 120, 5, 8), fw_rgb(30, 30, 30))
    fw_rigid_set_bounce(bala, 0.3)
    fw_rigid_set_velocity(bala, 420, -120 + disparos * 40)
    disparos = (disparos + 1) % 4


def manejar_auto():
    eje = 0
    if fw_is_key_down(FW_KEY_RIGHT):
        eje = eje + 1
    if fw_is_key_down(FW_KEY_LEFT):
        eje = eje - 1
    torque = TORQUE_AUTO if eje != 0 else 50            # sin teclas: frena un poco
    fw_joint_set_motor(motor_trasero, eje * VELOCIDAD_AUTO, torque)
    fw_joint_set_motor(motor_delantero, eje * VELOCIDAD_AUTO, torque)


def manejar_mouse():
    global mano
    x = fw_mouse_x()
    y = fw_mouse_y()
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        tocado = fw_rigid_at(x, y)
        if tocado and fw_rigid_mass(tocado) > 0:
            mano = fw_joint_mouse(tocado, x, y, 0)
    if mano and fw_joint_is_valid(mano):
        fw_joint_set_target(mano, x, y)
    if fw_was_mouse_released(FW_MOUSE_LEFT) and mano:
        fw_joint_free(mano)
        mano = 0


def juntar_chispas():
    global golpes
    for i in range(fw_rigid_hit_count()):
        if fw_rigid_hit_speed(i) < 150:
            continue
        golpes += 1
        chispa = chispas[golpes % MAX_CHISPAS]
        chispa[0] = fw_rigid_hit_x(i)
        chispa[1] = fw_rigid_hit_y(i)
        chispa[2] = 12


def dibujar():
    fw_clear(fw_rgb(28, 26, 32))
    borde = fw_rgba(0, 0, 0, 160)
    for rigido, relleno in cuerpos:
        fw_rigid_draw(rigido, relleno, borde)
    for union in uniones:
        es_cadena = fw_joint_type(union) == FW_JOINT_TYPE_DISTANCE
        if es_cadena:
            fw_joint_draw(union, fw_rgb(150, 150, 160))
    if mano:
        fw_joint_draw(mano, fw_rgb(250, 220, 120))
    for chispa in chispas:
        if chispa[2] <= 0:
            continue
        fw_fill_circle(chispa[0], chispa[1], chispa[2] * 0.5, fw_rgb(255, 210, 120))
        chispa[2] -= 1
    if ver_lineas:
        fw_rigid_draw_world(fw_rgb(120, 255, 140))


def dibujar_ayuda():
    rotas = 0
    for union in uniones:
        if fw_joint_broken(union):
            rotas += 1
    total = fw_rigid_count()
    linea = "cuerpos %d  golpes fuertes %d  uniones rotas %d" % (total, golpes, rotas)
    fw_draw_debug_text(linea, 14, 8, fw_rgb(220, 210, 190))
    gris = fw_rgb(170, 160, 150)
    fw_draw_debug_text("Flechas auto  Espacio canion  Mouse agarrar", 14, ALTO - 18, gris)
    fw_draw_debug_text("B lineas  R de nuevo  Esc salir", 14, ALTO - 9, gris)


if not fw_init("71 - Fisica con rotacion y uniones", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX)
armar_todo()

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_R):
        armar_todo()
    if fw_was_key_pressed(FW_KEY_SPACE):
        disparar()
    if fw_was_key_pressed(FW_KEY_B):
        ver_lineas = not ver_lineas
    manejar_auto()
    manejar_mouse()
    juntar_chispas()
    dibujar()
    dibujar_ayuda()

fw_shutdown()
