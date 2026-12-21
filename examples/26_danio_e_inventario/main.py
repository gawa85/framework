"""Ejemplo 26 - Numeros de dano e inventario con arrastrar y soltar (estilo Diablo)

Tres esqueletos a la izquierda y, a la derecha, el equipo y la mochila.

  Click en un esqueleto   pegarle
  Click en un objeto      agarrarlo (y otro click para soltarlo)
  Click derecho           tomar la pocion que esta bajo el mouse

- El dano sale flotando (fw_popup); los criticos salen grandes y
  amarillos. El arma equipada cambia el dano.
- Al morir, el esqueleto tira un objeto al piso: click para agarrarlo y
  llevarlo a la mochila. Cada objeto ocupa su tamano en casillas (la
  espada 1x3).
- Ranuras de equipo (arma, escudo, anillo, casco) que solo aceptan su tipo.
  Soltar sobre otro objeto los cambia. Soltar en el piso lo tira.
- Los esqueletos tambien pegan; el escudo y el casco restan dano.

Novedades: fw_popup_add/_ex/draw, fw_item_set_size/kind, fw_inv_create,
fw_inv_set_layout/single/accept, fw_inv_add, fw_inv_update, fw_inv_draw,
fw_inv_held/_x/_y, fw_inv_hold, fw_inv_release, fw_inv_hovered_item.
"""
import os, sys
from collections import namedtuple
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 480                 # pantalla logica
ALTO_PANTALLA = 270
PANEL_X = 260                        # de aca a la derecha: equipo y mochila
CASILLA_HOJA = 16                    # pixeles de una casilla en assets/objetos.png
CASILLA_MOCHILA = 20                 # pixeles de una casilla de la mochila
MAX_OBJETOS = 512                    # los numeros de objeto van de 1 a 511
MAX_PISO = 64                        # objetos tirados en el piso
CANTIDAD_ESQUELETOS = 3
VIDA_ESQUELETO = 40
REVIVE_EN = 3                        # segundos que tarda en volver un esqueleto
ALCANCE = 22                         # pixeles: el click le pega si cae asi de cerca
VIDA_MAXIMA = 100
CURA = 25                            # vida que da una pocion
PROBABILIDAD_CRITICO = 0.15          # un critico hace dano doble
PROBABILIDAD_CRITICO_ANILLO = 0.35   # y con el anillo puesto
HEROE_X = 125                        # donde salen los numeros de dano del heroe
HEROE_Y = 190

# Clases: a que ranura de equipo puede ir cada objeto (0..31)
CLASE_VARIOS, CLASE_ARMA, CLASE_ESCUDO, CLASE_ANILLO, CLASE_CASCO, CLASE_POCION = range(6)

# Tipos: lo que es cada objeto
ESPADA, HACHA, ESCUDO, POCION, ANILLO, CASCO = range(6)
TIPOS_DE_OBJETO = 6

# nombre: el que se ve con el mouse encima; hoja_x: donde empieza su icono en
# objetos.png; columnas y filas: lo que ocupa en la mochila
TipoDeObjeto = namedtuple("TipoDeObjeto", "nombre hoja_x columnas filas clase")
TIPOS = [
    TipoDeObjeto("Espada (6-10)",           0, 1, 3, CLASE_ARMA),
    TipoDeObjeto("Hacha (9-16)",           16, 2, 3, CLASE_ARMA),
    TipoDeObjeto("Escudo (-2 dano)",       48, 2, 2, CLASE_ESCUDO),
    TipoDeObjeto("Pocion (+25 vida)",      80, 1, 1, CLASE_POCION),
    TipoDeObjeto("Anillo (+20% critico)",  96, 1, 1, CLASE_ANILLO),
    TipoDeObjeto("Casco (-1 dano)",       112, 2, 2, CLASE_CASCO),
]

# Ranuras de equipo: cada una acepta una sola clase
RANURA_ARMA, RANURA_ESCUDO, RANURA_ANILLO, RANURA_CASCO = range(4)
CANTIDAD_RANURAS = 4
TITULO_RANURA = ["Arma", "Escudo", "Anillo", "Casco"]
CLASE_RANURA = [CLASE_ARMA, CLASE_ESCUDO, CLASE_ANILLO, CLASE_CASCO]


class Esqueleto:
    def __init__(self, x, y):
        self.x = x                  # los pies, en pantalla
        self.y = y
        self.vida = VIDA_ESQUELETO
        self.revive_en = 0          # segundos que faltan para que vuelva; 0 o menos: vivo


tipo_de = [0] * MAX_OBJETOS     # cada objeto es un numero; aca su tipo
siguiente_objeto = 1
iconos = 0                      # hoja con los iconos de los objetos
hoja_heroe = 0
hoja_esqueleto = 0
mochila = 0
ranuras = []
esqueletos = [Esqueleto(50, 100), Esqueleto(125, 80), Esqueleto(200, 100)]
piso = []                       # objetos tirados: [(objeto, x, y), ...]
vida = VIDA_MAXIMA              # la del heroe
proximo_golpe = 2.0             # segundos hasta que pegue un esqueleto


def nuevo_objeto(tipo):
    """Al llegar a MAX_OBJETOS los numeros vuelven a empezar; el 0 es "ninguno"."""
    global siguiente_objeto
    objeto = siguiente_objeto % MAX_OBJETOS
    if objeto == 0:
        siguiente_objeto += 1
        objeto = siguiente_objeto % MAX_OBJETOS
    siguiente_objeto += 1
    tipo_de[objeto] = tipo
    fw_item_set_size(objeto, TIPOS[tipo].columnas, TIPOS[tipo].filas)
    fw_item_set_kind(objeto, TIPOS[tipo].clase)
    return objeto


def dibujar_icono(objeto, x, y, ancho, alto):
    """El icono entra en el rectangulo, centrado y sin deformarse."""
    tipo = TIPOS[tipo_de[objeto]]
    ancho_hoja = tipo.columnas * CASILLA_HOJA
    alto_hoja = tipo.filas * CASILLA_HOJA
    escala = min(ancho / ancho_hoja, alto / alto_hoja)
    ancho_final = ancho_hoja * escala
    alto_final = alto_hoja * escala
    izquierda = x + (ancho - ancho_final) / 2
    arriba = y + (alto - alto_final) / 2
    fw_draw_texture_ex(iconos, tipo.hoja_x, 0, ancho_hoja, alto_hoja,
                       izquierda, arriba, ancho_final, alto_final, 0, 0, 0, FW_FLIP_NONE, FW_WHITE)


def equipado(ranura):
    """El tipo de lo que esta puesto en una ranura (-1 si esta vacia)."""
    objeto = fw_inv_item(ranuras[ranura], 0)
    if objeto == 0:
        return -1
    return tipo_de[objeto]


def mouse_en_panel():
    return fw_mouse_x() >= PANEL_X


def apunta_a(esqueleto):
    """El mouse apunta al cuerpo del esqueleto (que esta un poco arriba de los pies)."""
    return fw_distance(fw_mouse_x(), fw_mouse_y(), esqueleto.x, esqueleto.y - 24) <= ALCANCE


def tirar_al_piso(objeto, x, y):
    """Quien llama se fija antes que haya lugar."""
    piso.append((objeto, x, y))


def preparar_inventario():
    global mochila
    mochila = fw_inv_create(10, 6)
    fw_inv_set_layout(mochila, 270, 140, CASILLA_MOCHILA)
    for i in range(CANTIDAD_RANURAS):
        ranura = fw_inv_create(1, 1)
        fw_inv_set_layout(ranura, 272 + i * 52, 40, 40)
        fw_inv_set_single(ranura, True)                  # un objeto, de cualquier tamano
        fw_inv_set_accept(ranura, 1 << CLASE_RANURA[i])
        ranuras.append(ranura)
    fw_inv_add(ranuras[RANURA_ARMA], nuevo_objeto(ESPADA))
    fw_inv_add(mochila, nuevo_objeto(POCION))
    fw_inv_add(mochila, nuevo_objeto(POCION))
    fw_inv_add(mochila, nuevo_objeto(ESCUDO))


def usar_pocion(objeto):
    global vida
    if objeto == 0 or tipo_de[objeto] != POCION:
        return
    fw_inv_remove(mochila, objeto)
    vida = min(VIDA_MAXIMA, vida + CURA)
    fw_popup_add(HEROE_X, HEROE_Y, "+25", fw_rgb(90, 230, 110))


def levantar_del_piso():
    """Levanta el objeto del piso que esta bajo el mouse (el de mas arriba)."""
    for i in range(len(piso) - 1, -1, -1):
        objeto, x, y = piso[i]
        if fw_distance(fw_mouse_x(), fw_mouse_y(), x, y) < 12:
            fw_inv_hold(objeto)
            piso[i] = piso[-1]                  # el ultimo ocupa su lugar
            piso.pop()
            return True
    return False


def golpear(esqueleto):
    arma = equipado(RANURA_ARMA)
    if arma == HACHA:
        dano = fw_random_int(9, 16)
    elif arma == ESPADA:
        dano = fw_random_int(6, 10)
    else:
        dano = fw_random_int(1, 3)              # a pinas

    probabilidad = PROBABILIDAD_CRITICO
    if equipado(RANURA_ANILLO) == ANILLO:
        probabilidad = PROBABILIDAD_CRITICO_ANILLO
    critico = fw_random_float(0, 1) < probabilidad

    if critico:
        dano *= 2
        fw_popup_add_ex(esqueleto.x, esqueleto.y - 40, f"{dano}!", FW_YELLOW, 2)
    else:
        fw_popup_add(esqueleto.x, esqueleto.y - 40, f"{dano}", FW_WHITE)

    esqueleto.vida -= dano
    if esqueleto.vida <= 0:
        esqueleto.revive_en = REVIVE_EN
        if len(piso) < MAX_PISO:
            objeto = nuevo_objeto(fw_random_int(0, TIPOS_DE_OBJETO - 1))
            tirar_al_piso(objeto, esqueleto.x, esqueleto.y - 6)


def pegar():
    """Le pega al primer esqueleto vivo que esta bajo el mouse."""
    for esqueleto in esqueletos:
        if esqueleto.revive_en <= 0 and apunta_a(esqueleto):
            golpear(esqueleto)
            return True
    return False


def click_en_el_mundo():
    """Un click fuera del panel: tirar lo que esta en la mano, levantar o pegar."""
    if fw_inv_held():
        if len(piso) < MAX_PISO:
            tirar_al_piso(fw_inv_release(), fw_mouse_x(), fw_mouse_y())
        else:
            fw_inv_return_held()                # piso lleno: vuelve a donde estaba
        return
    if not levantar_del_piso():
        pegar()


def esqueletos_pegan(dt):
    """De vez en cuando pega un esqueleto al azar, si esta vivo."""
    global proximo_golpe, vida
    proximo_golpe -= dt
    if proximo_golpe > 0:
        return
    proximo_golpe = fw_random_float(1.2, 2.5)
    i = fw_random_int(0, CANTIDAD_ESQUELETOS - 1)
    if esqueletos[i].revive_en > 0:
        return

    dano = fw_random_int(3, 7)
    if equipado(RANURA_ESCUDO) == ESCUDO:
        dano -= 2
    if equipado(RANURA_CASCO) == CASCO:
        dano -= 1
    if dano < 1:
        dano = 1
    vida -= dano

    fw_popup_add(HEROE_X, HEROE_Y, f"-{dano}", FW_RED)
    if vida <= 0:
        vida = VIDA_MAXIMA
        fw_popup_add_ex(HEROE_X, HEROE_Y - 20, "De nuevo!", fw_rgb(150, 200, 255), 2)


def revivir_esqueletos(dt):
    for esqueleto in esqueletos:
        if esqueleto.revive_en <= 0:
            continue
        esqueleto.revive_en -= dt
        if esqueleto.revive_en <= 0:
            esqueleto.vida = VIDA_ESQUELETO


def dibujar_mundo():
    """El piso, los esqueletos, el heroe y su vida."""
    fw_clear(fw_rgb(70, 88, 60))
    for objeto, x, y in piso:
        fw_fill_circle(x, y + 6, 9, fw_rgba(0, 0, 0, 60))          # sombra
        dibujar_icono(objeto, x - 10, y - 12, 20, 20)

    for esqueleto in esqueletos:
        if esqueleto.revive_en > 0:
            continue
        tinte = FW_WHITE
        if not mouse_en_panel() and apunta_a(esqueleto):
            tinte = fw_rgb(255, 200, 200)       # rojizo: se le puede pegar
        x = esqueleto.x
        y = esqueleto.y
        fw_draw_texture_ex(hoja_esqueleto, 0, 0, 24, 32, x - 24, y - 58, 48, 64,
                           0, 0, 0, FW_FLIP_NONE, tinte)
        fw_fill_rect(x - 15, y + 8, 30, 3, fw_rgb(60, 20, 20))
        fw_fill_rect(x - 15, y + 8, 30 * esqueleto.vida / VIDA_ESQUELETO, 3, FW_RED)

    # el heroe, de espaldas (fila 4 de la hoja: mirando al norte)
    fw_draw_texture_ex(hoja_heroe, 0, 4 * 32, 24, 32, HEROE_X - 24, HEROE_Y - 18, 48, 64,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE)
    fw_fill_rect(10, 255, VIDA_MAXIMA, 8, fw_rgb(60, 20, 20))
    fw_fill_rect(10, 255, vida, 8, FW_RED)
    fw_draw_debug_text("Vida", 114, 255, FW_WHITE)
    fw_popup_draw()


def dibujar_panel():
    """Equipo y mochila, con el icono de cada objeto encima de su casilla."""
    fw_fill_rect(PANEL_X, 0, ANCHO_PANTALLA - PANEL_X, ALTO_PANTALLA, fw_rgb(40, 34, 46))
    fw_draw_debug_text("Equipo", 270, 10, FW_WHITE)
    for i in range(CANTIDAD_RANURAS):
        fw_inv_draw(ranuras[i])
        titulo = TITULO_RANURA[i]
        centro = 292 + i * 52
        fw_draw_debug_text(titulo, centro - fw_text_width(FW_NONE, titulo) / 2, 86,
                           fw_rgb(170, 160, 180))
        objeto = fw_inv_item(ranuras[i], 0)
        if objeto:
            x = fw_inv_item_x(ranuras[i], objeto)
            y = fw_inv_item_y(ranuras[i], objeto)
            dibujar_icono(objeto, x + 3, y + 3, 34, 34)

    fw_draw_debug_text("Mochila", 270, 124, FW_WHITE)
    fw_inv_draw(mochila)
    for i in range(fw_inv_count(mochila)):
        objeto = fw_inv_item(mochila, i)
        dibujar_icono(objeto, fw_inv_item_x(mochila, objeto), fw_inv_item_y(mochila, objeto),
                      fw_inv_item_w(mochila, objeto), fw_inv_item_h(mochila, objeto))


def dibujar_nombre(objeto):
    """El nombre en un recuadro junto al mouse, sin salirse por la derecha."""
    nombre = TIPOS[tipo_de[objeto]].nombre
    ancho = fw_text_width(FW_NONE, nombre) + 6
    x = min(fw_mouse_x() + 8, ANCHO_PANTALLA - ancho)
    y = fw_mouse_y()
    fw_fill_rect(x, y + 10, ancho, 12, fw_rgba(0, 0, 0, 200))
    fw_draw_debug_text(nombre, x + 3, y + 12, FW_YELLOW)


def dibujar_mano(bajo_mouse):
    """Lo que esta en la mano, o si no el nombre de lo que esta bajo el mouse."""
    en_la_mano = fw_inv_held()
    if en_la_mano:
        tipo = TIPOS[tipo_de[en_la_mano]]
        ancho = tipo.columnas * CASILLA_MOCHILA
        alto = tipo.filas * CASILLA_MOCHILA
        dibujar_icono(en_la_mano, fw_inv_held_x(), fw_inv_held_y(), ancho, alto)
        return

    encima = bajo_mouse
    for i in range(CANTIDAD_RANURAS):
        if encima != 0:
            break
        encima = fw_inv_hovered_item(ranuras[i])
    if encima:
        dibujar_nombre(encima)


if not fw_init("26 - Dano e inventario", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX)
iconos = fw_texture_load("assets/objetos.png")
hoja_heroe = fw_texture_load("assets/heroe.png")
hoja_esqueleto = fw_texture_load("assets/esqueleto.png")
if not iconos or not hoja_heroe or not hoja_esqueleto:
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
preparar_inventario()

while fw_frame():
    dt = fw_delta()

    # entrada: primero el inventario (agarrar, soltar, cambiar)
    fw_inv_update(mochila)
    for ranura in ranuras:
        fw_inv_update(ranura)
    bajo_mouse = fw_inv_hovered_item(mochila)
    if fw_was_mouse_pressed(FW_MOUSE_RIGHT):
        usar_pocion(bajo_mouse)
    if not mouse_en_panel() and fw_was_mouse_pressed(FW_MOUSE_LEFT):
        click_en_el_mundo()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # logica
    esqueletos_pegan(dt)
    revivir_esqueletos(dt)

    # dibujo
    dibujar_mundo()

    # interfaz
    dibujar_panel()
    dibujar_mano(bajo_mouse)
    fw_draw_debug_text("Click: pegar / agarrar", 4, 4, fw_rgb(220, 230, 210))
    fw_draw_debug_text("Der: tomar pocion", 4, 14, fw_rgb(220, 230, 210))

fw_shutdown()
