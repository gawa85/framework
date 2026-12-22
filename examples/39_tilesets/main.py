"""Ejemplo 39 - Mapas con tilesets y autotiling

Una isla generada al azar, dibujada con imagenes en vez de colores: la
orilla del agua, el borde del pasto y los arboles se acomodan solos segun
las casillas vecinas. Se puede pintar encima y ver como se acomodan.

  Flechas / WASD   mover la camara
  1..5             elegir terreno (agua, arena, pasto, bosque, montana)
  Click            pintar
  Tab              vista cuadrada / isometrica
  R                otra isla
  Esc              salir

El mapa (FwGrid) dice QUE hay en cada casilla; el tileset dice COMO se
ve. Los dos tilesets de suelo (cuadrado e isometrico) tienen los cuadros
en el mismo orden, asi que las reglas se escriben una sola vez y cambiar
de vista es cambiar de tileset. Las hojas las dibuja
assets/generar_assets.py.

Novedades: fw_tileset_create, fw_tileset_set_variants,
fw_tileset_set_autotile, fw_tileset_set_animation, fw_tileset_set_raised,
fw_tileset_draw, fw_tileset_frame, fw_autotile_blob_mask.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

COLUMNAS = 64
FILAS = 48
VELOCIDAD_CAMARA = 220   # pixeles por segundo
PRIMER_PASTO = 16        # cuadros de las hojas de suelo (ver generar_assets.py)
PRIMER_AGUA = 64
PASOS_AGUA = 2
VELOCIDAD_AGUA = 2       # pasos por segundo

# Lo que se puede pintar, en el orden de las teclas 1..5
TERRENOS = "~:.T^"
NOMBRES = ["agua", "arena", "pasto", "bosque", "montana"]


class Vista:
    def __init__(self, suelo, objetos, ancho_casilla, alto_casilla):
        self.suelo = suelo
        self.objetos = objetos
        self.ancho_casilla = ancho_casilla
        self.alto_casilla = alto_casilla


isla = 0
cuadrada = None
isometrica = None
es_isometrica = False
terreno_elegido = 2             # indice en TERRENOS
camara_x, camara_y = 0.0, 0.0   # centro de la pantalla, en el mundo
semilla = 7


def configurar_suelo(suelo):
    """Las mismas reglas para las dos vistas: los cuadros estan en el mismo orden."""
    fw_tileset_set_variants(suelo, ":", 0, 4)
    # bosque y montana llevan pasto abajo: se unen con el pasto
    fw_tileset_set_autotile(suelo, ".T^", PRIMER_PASTO, FW_AUTOTILE_BLOB, ".T^")
    fw_tileset_set_autotile(suelo, "~", PRIMER_AGUA, FW_AUTOTILE_EDGES, "~")
    fw_tileset_set_animation(suelo, "~", PASOS_AGUA, VELOCIDAD_AGUA, 16)


def configurar_objetos(objetos):
    fw_tileset_set_variants(objetos, "T", 0, 3)
    fw_tileset_set_variants(objetos, "^", 3, 2)
    fw_tileset_set_raised(objetos, "T^", True)   # tapan lo que esta detras


def crear_vista(suelo, objetos, ancho, alto, alto_objeto):
    hoja_suelo = fw_texture_load(suelo)
    hoja_objetos = fw_texture_load(objetos)
    if not hoja_suelo or not hoja_objetos:
        return None
    vista = Vista(fw_tileset_create(hoja_suelo, ancho, alto),
                  fw_tileset_create(hoja_objetos, ancho, alto_objeto), ancho, alto)
    configurar_suelo(vista.suelo)
    configurar_objetos(vista.objetos)
    return vista


def generar_isla():
    fw_grid_generate(isla, semilla, 0.09, "~~~~~:::....TT^")


def vista_actual():
    if es_isometrica:
        return isometrica
    return cuadrada


def cambiar_vista():
    """Cambia la forma del mapa sin mover lo que se mira: misma casilla al centro."""
    global es_isometrica, camara_x, camara_y
    col = fw_grid_col_at(isla, camara_x, camara_y)
    fila = fw_grid_row_at(isla, camara_x, camara_y)
    es_isometrica = not es_isometrica
    forma = FW_GRID_SQUARE
    if es_isometrica:
        forma = FW_GRID_ISO
    vista = vista_actual()
    fw_grid_set_shape(isla, forma)
    fw_grid_set_cell_size(isla, vista.ancho_casilla, vista.alto_casilla)
    camara_x = fw_grid_cell_x(isla, col, fila)
    camara_y = fw_grid_cell_y(isla, col, fila)


def mover_camara(dt):
    global camara_x, camara_y
    camara_x += fw_axis_x() * VELOCIDAD_CAMARA * dt
    camara_y += fw_axis_y() * VELOCIDAD_CAMARA * dt


def pintar():
    """Pintar es cambiar el mapa: el tileset lee las vecinas al dibujar."""
    col = fw_grid_mouse_col(isla)
    fila = fw_grid_mouse_row(isla)
    if fw_grid_inside(isla, col, fila):
        fw_grid_set(isla, col, fila, ord(TERRENOS[terreno_elegido]))


def dibujar_isla():
    vista = vista_actual()
    fw_tileset_draw(vista.suelo, isla)
    fw_tileset_draw(vista.objetos, isla)
    col = fw_grid_mouse_col(isla)
    fila = fw_grid_mouse_row(isla)
    if fw_grid_inside(isla, col, fila):
        fw_grid_draw_cell(isla, col, fila, fw_rgba(255, 255, 255, 200), False)


def dibujar_detalle():
    """Que tile eligio el autotiling bajo el mouse y que vecinas tiene."""
    col = fw_grid_mouse_col(isla)
    fila = fw_grid_mouse_row(isla)
    if not fw_grid_inside(isla, col, fila):
        return
    cuadro = fw_tileset_frame(vista_actual().suelo, isla, col, fila)
    texto = f"Casilla {col},{fila}  tile {cuadro}"
    es_pasto = PRIMER_PASTO <= cuadro < PRIMER_PASTO + 47
    if es_pasto:
        vecinas = fw_autotile_blob_mask(cuadro - PRIMER_PASTO)
        texto = f"Casilla {col},{fila}  tile {cuadro}  vecinas {vecinas}"
    fw_draw_debug_text(texto, 4, 16, fw_rgb(230, 230, 200))


def dibujar_interfaz():
    vista = "cuadrada"
    if es_isometrica:
        vista = "isometrica"
    texto = f"Pintar: {terreno_elegido + 1} {NOMBRES[terreno_elegido]}   Vista: {vista}"
    fw_fill_rect(0, 0, 480, 28, fw_rgba(0, 0, 0, 150))
    fw_draw_debug_text(texto, 4, 4, FW_WHITE)
    dibujar_detalle()
    fw_fill_rect(0, 254, 480, 16, fw_rgba(0, 0, 0, 150))
    fw_draw_debug_text("1-5 terreno  Click pintar  Tab vista  R otra", 4, 258,
                       fw_rgb(220, 220, 230))


if not fw_init("39 - Tilesets y autotiling", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX)

cuadrada = crear_vista("assets/suelo.png", "assets/objetos.png", 16, 16, 24)
isometrica = crear_vista("assets/suelo_iso.png", "assets/objetos_iso.png", 32, 16, 40)
if not cuadrada or not isometrica:
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
isla = fw_grid_create(COLUMNAS, FILAS, ord("~"))
fw_grid_set_cell_size(isla, cuadrada.ancho_casilla, cuadrada.alto_casilla)
generar_isla()
camara_x = fw_grid_cell_x(isla, COLUMNAS // 2, FILAS // 2)
camara_y = fw_grid_cell_y(isla, COLUMNAS // 2, FILAS // 2)

while fw_frame():
    dt = fw_delta()

    # entrada
    for i in range(5):
        if fw_was_key_pressed(FW_KEY_1 + i):
            terreno_elegido = i
    if fw_was_key_pressed(FW_KEY_TAB):
        cambiar_vista()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_R):
        semilla += 1
        generar_isla()

    # logica
    mover_camara(dt)
    fw_camera_set(camara_x, camara_y, 1, 0)
    if fw_is_mouse_down(FW_MOUSE_LEFT):
        pintar()

    # dibujo
    fw_clear(fw_rgb(40, 70, 120))
    dibujar_isla()

    # interfaz
    fw_camera_reset()
    dibujar_interfaz()

fw_shutdown()
