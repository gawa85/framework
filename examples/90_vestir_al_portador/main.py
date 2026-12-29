"""Ejemplo 90 - Vestir al portador: equipo por capas que se gasta y se repara

El portador (arte LPC) y lo que lleva puesto: cada pieza es una capa que se
dibuja con el cuerpo, asi que cambiarla le cambia el aspecto. Las piezas se
gastan con los golpes (unas duran mas que otras), se rompen y se reparan.

  Mouse          arrastrar piezas entre la mochila y lo puesto
  1 2 3 4 5      cambiar la pieza de cabeza, torso, piernas, espalda, arma
  G              recibir un golpe: se gasta lo que protege
  Espacio        pegar: se gasta el arma
  R              reparar todo
  Flechas        girar
  Esc            salir

Una pieza gastada se ve mas oscura; rota, casi negra, y no protege.

Novedades: fw_anim_attach, fw_anim_detach_all, fw_item_set_durability,
fw_item_wear, fw_item_repair, fw_item_durability, fw_item_max_durability,
fw_item_is_broken.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
LADO = 28              # pixeles de una casilla de inventario
PORTADOR_X = 120       # los pies
PORTADOR_Y = 200
ESCALA = 2.0
ESCALA_ICONO = 0.8
DESTELLO = 10          # cuadros que brilla al recibir un golpe
GASTO_ARMA = 6         # por golpe

CABEZA, TORSO, PIERNAS, ESPALDA, ARMA, RANURAS = range(6)

NOMBRES_RANURA = ["Cabeza", "Torso", "Piernas", "Espalda", "Arma"]

# En el icono se ve la parte de la figura que importa: los pies van mas abajo
# de la casilla cuanto mas arriba esta la pieza (pixeles desde arriba)
PIES_ICONO = [46, 36, 22, 34, 29]


class Pieza:
    """Cada pieza: su hoja (y la de atras, si tiene), a que profundidad va cada una
    (las de LPC), cuanto dura y cuanto protege"""
    def __init__(self, nombre, ranura, profundidad, profundidad_atras, durabilidad, proteccion):
        self.nombre = nombre
        self.ranura = ranura
        self.profundidad = profundidad
        self.profundidad_atras = profundidad_atras    # 0: no tiene hoja de atras
        self.durabilidad = durabilidad
        self.proteccion = proteccion


PIEZAS = [
    Pieza("capucha",      CABEZA,  130, 0,   30,  1),
    Pieza("capacete",     CABEZA,  130, 0,   90,  3),
    Pieza("yelmo",        CABEZA,  130, 0,   140, 4),
    Pieza("gran_yelmo",   CABEZA,  130, 0,   200, 5),
    Pieza("cuero",        TORSO,   60,  0,   80,  3),
    Pieza("cota",         TORSO,   55,  0,   150, 5),
    Pieza("coraza",       TORSO,   60,  0,   260, 8),
    Pieza("grebas",       PIERNAS, 15,  0,   180, 3),
    Pieza("capa",         ESPALDA, 85,  -5,  60,  1),
    Pieza("espada_vieja", ARMA,    140, -2,  60,  0),
    Pieza("espada_larga", ARMA,    140, -1,  160, 0),
    Pieza("hacha",        ARMA,    140, -2,  200, 0),
    Pieza("maza",         ARMA,    140, -2,  240, 0),
    Pieza("mayal",        ARMA,    140, -2,  120, 0),
]
CUANTAS_PIEZAS = len(PIEZAS)


class Dibujo:
    """Lo que se ve de cada pieza: puesta (pegada al cuerpo) y como icono"""
    def __init__(self):
        self.puesta = 0
        self.puesta_atras = 0
        self.icono = 0
        self.icono_atras = 0


portador = 0
dibujos = []
equipo = []
mochila = 0
angulo = 90             # hacia donde mira: 90 = abajo
golpeando = False
brillo = 0              # cuadros que le quedan
aviso = ""


def objeto(pieza):
    """El numero de objeto de una pieza (los objetos van de 1 en adelante)"""
    return pieza + 1


def cargar_hoja(nombre, sufijo):
    hoja = fw_anim_load_aseprite(f"assets/{nombre}{sufijo}.json")
    fw_anim_play(hoja, "quieto")
    return hoja


def preparar_piezas():
    for i in range(CUANTAS_PIEZAS):
        pieza = PIEZAS[i]
        dibujo = Dibujo()
        dibujo.puesta = cargar_hoja(pieza.nombre, "")
        dibujo.icono = fw_anim_copy(dibujo.puesta)
        fw_anim_set_scale(dibujo.icono, ESCALA_ICONO)
        fw_anim_play(dibujo.icono, "quieto")
        fw_anim_set_angle(dibujo.icono, 90)
        if pieza.profundidad_atras != 0:
            dibujo.puesta_atras = cargar_hoja(pieza.nombre, "_atras")
            dibujo.icono_atras = fw_anim_copy(dibujo.puesta_atras)
            fw_anim_attach(dibujo.icono, dibujo.icono_atras, pieza.profundidad_atras)
        dibujos.append(dibujo)
        fw_item_set_kind(objeto(i), pieza.ranura)
        fw_item_set_durability(objeto(i), pieza.durabilidad)


def preparar_inventarios():
    global mochila
    for ranura in range(RANURAS):
        lugar = fw_inv_create(1, 1)
        fw_inv_set_single(lugar, True)
        fw_inv_set_accept(lugar, 1 << ranura)
        fw_inv_set_layout(lugar, 250, 24 + ranura * (LADO + 8), LADO)
        equipo.append(lugar)
    fw_inv_set_colors(fw_rgb(34, 32, 38), fw_rgb(52, 48, 56), fw_rgba(90, 160, 90, 120),
                      fw_rgba(170, 60, 60, 120))
    mochila = fw_inv_create(3, 5)
    fw_inv_set_layout(mochila, 370, 24, LADO)
    # empieza con capucha, cuero y espada vieja; lo demas, en la mochila
    fw_inv_add(equipo[CABEZA], objeto(0))
    fw_inv_add(equipo[TORSO], objeto(4))
    fw_inv_add(equipo[ARMA], objeto(9))
    for i in range(CUANTAS_PIEZAS):
        if i != 0 and i != 4 and i != 9:
            fw_inv_add(mochila, objeto(i))


def color_de(item):
    """Lo que se gasto se ve: de su color a oscuro; rota, casi negra"""
    if fw_item_is_broken(item):
        return fw_rgb(110, 70, 60)
    queda = int(fw_item_durability(item))
    maximo = int(fw_item_max_durability(item))
    porciento = queda * 100 // maximo
    return fw_rgb(150 + porciento, 130 + porciento * 125 // 100, 120 + porciento * 135 // 100)


def puesta_en(ranura):
    """La pieza puesta en una ranura; 0 si esta vacia"""
    if fw_inv_count(equipo[ranura]) == 0:
        return 0
    return fw_inv_item(equipo[ranura], 0)


def vestir():
    """Se arma de nuevo cada cuadro: el cuerpo y encima (o detras) lo que lleva"""
    fw_anim_detach_all(portador)
    for ranura in range(RANURAS):
        item = puesta_en(ranura)
        if item == 0:
            continue
        pieza = PIEZAS[item - 1]
        dibujo = dibujos[item - 1]
        fw_anim_set_tint(dibujo.puesta, color_de(item))
        fw_anim_attach(portador, dibujo.puesta, pieza.profundidad)
        if dibujo.puesta_atras != 0:
            fw_anim_set_tint(dibujo.puesta_atras, color_de(item))
            fw_anim_attach(portador, dibujo.puesta_atras, pieza.profundidad_atras)


def cambiar_pieza(ranura):
    """Teclas 1 a 5: la siguiente pieza de esa ranura que haya en la mochila"""
    antes = puesta_en(ranura)
    siguiente = 0
    for paso in range(1, CUANTAS_PIEZAS + 1):
        if siguiente != 0:
            break
        item = (antes + paso - 1) % CUANTAS_PIEZAS + 1
        if PIEZAS[item - 1].ranura == ranura and fw_inv_contains(mochila, item):
            siguiente = item
    if siguiente == 0:
        return
    fw_inv_remove(mochila, siguiente)
    if antes != 0:
        fw_inv_remove(equipo[ranura], antes)
        fw_inv_add(mochila, antes)
    fw_inv_add(equipo[ranura], siguiente)


def proteccion_total():
    total = 0
    for ranura in range(ARMA):
        item = puesta_en(ranura)
        if item != 0 and not fw_item_is_broken(item):
            total += PIEZAS[item - 1].proteccion
    return total


def recibir_golpe():
    """Cada pieza que protege se gasta un poco; la que se rompe avisa"""
    global brillo, aviso
    brillo = DESTELLO
    for ranura in range(ARMA):
        item = puesta_en(ranura)
        if item == 0:
            continue
        gasto = fw_random_int(6, 14)
        if fw_item_wear(item, gasto):
            aviso = f"Se rompio: {PIEZAS[item - 1].nombre}"


def pegar():
    global golpeando, aviso
    if golpeando:
        return
    golpeando = True
    fw_anim_play(portador, "golpe")
    fw_anim_restart(portador)
    arma_puesta = puesta_en(ARMA)
    if arma_puesta != 0 and fw_item_wear(arma_puesta, GASTO_ARMA):
        aviso = f"Se rompio: {PIEZAS[arma_puesta - 1].nombre}"


def reparar_todo():
    global aviso
    for i in range(CUANTAS_PIEZAS):
        fw_item_repair(objeto(i), 0)
    aviso = "Todo reparado"


def teclas():
    global angulo
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()
    if fw_was_key_pressed(FW_KEY_1):      cambiar_pieza(CABEZA)
    if fw_was_key_pressed(FW_KEY_2):      cambiar_pieza(TORSO)
    if fw_was_key_pressed(FW_KEY_3):      cambiar_pieza(PIERNAS)
    if fw_was_key_pressed(FW_KEY_4):      cambiar_pieza(ESPALDA)
    if fw_was_key_pressed(FW_KEY_5):      cambiar_pieza(ARMA)
    if fw_was_key_pressed(FW_KEY_G):      recibir_golpe()
    if fw_was_key_pressed(FW_KEY_SPACE):  pegar()
    if fw_was_key_pressed(FW_KEY_R):      reparar_todo()
    if fw_was_key_pressed(FW_KEY_LEFT):   angulo -= 90
    if fw_was_key_pressed(FW_KEY_RIGHT):  angulo += 90


def mover_portador():
    global golpeando, brillo
    if golpeando and fw_anim_finished(portador):
        golpeando = False
        fw_anim_play(portador, "quieto")
    fw_anim_set_angle(portador, angulo)
    tinte = FW_WHITE
    if brillo > 0:
        brillo -= 1
        tinte = fw_rgb(255, 150, 140)
    fw_anim_set_tint(portador, tinte)


def dibujar_portador():
    fw_fill_rect(20, PORTADOR_Y - 6, 200, 12, fw_rgb(36, 34, 40))     # el piso
    vestir()
    fw_anim_draw(portador, PORTADOR_X, PORTADOR_Y, FW_FLIP_NONE)
    fw_draw_debug_text(f"Proteccion {proteccion_total()}", 20, 216, fw_rgb(200, 190, 170))


def dibujar_icono(item, x, y):
    """El icono de cada pieza (su hoja, sola, recortada a la casilla) y lo que le queda"""
    ranura = PIEZAS[item - 1].ranura
    fw_anim_set_tint(dibujos[item - 1].icono, color_de(item))
    fw_clip_set(int(x), int(y), LADO, LADO)
    fw_anim_draw(dibujos[item - 1].icono, x + LADO // 2, y + PIES_ICONO[ranura], FW_FLIP_NONE)
    fw_clip_reset()
    queda = int(fw_item_durability(item))
    maximo = int(fw_item_max_durability(item))
    lleno = (LADO - 4) * queda // maximo
    fw_fill_rect(x + 2, y + LADO - 3, LADO - 4, 2, fw_rgb(50, 20, 20))
    fw_fill_rect(x + 2, y + LADO - 3, lleno, 2, fw_rgb(200, 170, 80))


def dibujar_inventario(inventario):
    fw_inv_draw(inventario)
    for i in range(fw_inv_count(inventario)):
        item = fw_inv_item(inventario, i)
        dibujar_icono(item, fw_inv_item_x(inventario, item), fw_inv_item_y(inventario, item))


def dibujar_equipo():
    for ranura in range(RANURAS):
        dibujar_inventario(equipo[ranura])
        y = 24 + ranura * (LADO + 8) + 10
        fw_draw_debug_text(NOMBRES_RANURA[ranura], 284, y, fw_rgb(170, 160, 150))
    fw_draw_debug_text("Mochila", 370, 10, fw_rgb(170, 160, 150))
    dibujar_inventario(mochila)
    en_la_mano = fw_inv_held()
    if en_la_mano != 0:
        dibujar_icono(en_la_mano, fw_inv_held_x(), fw_inv_held_y())
    encima = fw_inv_hovered_item(mochila)
    for ranura in range(RANURAS):
        if encima == 0:
            encima = fw_inv_hovered_item(equipo[ranura])
    if encima != 0:
        linea = (f"{PIEZAS[encima - 1].nombre}  {int(fw_item_durability(encima))}/"
                 f"{int(fw_item_max_durability(encima))}")
        fw_draw_debug_text(linea, 250, 210, FW_WHITE)


def main():
    global portador
    if not fw_init("90 - Vestir al portador", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
        return 1
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
    portador = fw_anim_load_aseprite("assets/cuerpo.json")
    fw_anim_set_scale(portador, ESCALA)
    fw_anim_play(portador, "quieto")
    preparar_piezas()
    preparar_inventarios()

    while fw_frame():
        # entrada
        teclas()
        for ranura in range(RANURAS):
            fw_inv_update(equipo[ranura])
        fw_inv_update(mochila)

        # logica
        mover_portador()

        # dibujo
        fw_clear(fw_rgb(16, 15, 18))
        dibujar_portador()
        dibujar_equipo()

        # interfaz
        fw_draw_debug_text(aviso, 20, 10, fw_rgb(230, 150, 120))
        fw_draw_debug_text("G golpe   Espacio pegar   R reparar   1-5 cambiar",
                           20, ALTO - 14, fw_rgb(130, 130, 150))

    fw_shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
