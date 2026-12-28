"""Ejemplo 65 - Niveles de LDtk

LDtk es un editor de niveles gratuito (ldtk.io). Su proyecto (.ldtk) se
carga como un mapa mas: las capas de tiles se dibujan con
fw_tilemap_draw, la capa IntGrid "Suelo" da las colisiones (1 = agua) y
las entidades (Jugador, Moneda, Cartel) son objetos con sus campos como
propiedades. El proyecto tiene dos niveles; Tab pasa al otro.
assets/generar_nivel.py arma assets/nivel.ldtk; uno hecho en LDtk se
carga igual.

  Flechas / WASD   caminar
  Tab              otro nivel
  Esc              salir

Novedades: fw_tilemap_load_ldtk (y las capas IntGrid como valores en
fw_tilemap_layer_to_grid).
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
PROYECTO = "assets/nivel.ldtk"
VELOCIDAD = 90


class Moneda:
    def __init__(self, x, y, valor):
        self.x = x
        self.y = y
        self.valor = valor
        self.juntada = False


mapa = 0
suelo = 0                    # '1' agua, '2' arena, '3' pasto
monedas = []
heroe_x = 0.0
heroe_y = 0.0
cartel_x = 0.0
cartel_y = 0.0
cartel_texto = ""
nivel_actual = 0
puntos = 0


def cantidad_de_niveles():
    """Los nombres de los niveles estan en el mismo .ldtk (es JSON)"""
    datos = fw_data_load(PROYECTO)
    cantidad = fw_data_count(datos, "levels")
    fw_data_free(datos)
    return cantidad


def nombre_de_nivel(indice):
    datos = fw_data_load(PROYECTO)
    nombre = fw_data_get_text(datos, "levels[%d].identifier" % indice, "")
    fw_data_free(datos)
    return nombre


def leer_entidades():
    """Las entidades del nivel: donde arranca el jugador, monedas y el cartel"""
    global heroe_x, heroe_y, cartel_x, cartel_y, cartel_texto
    monedas.clear()
    cartel_texto = ""
    for i in range(fw_tilemap_object_count(mapa)):
        tipo = fw_tilemap_object_type(mapa, i)
        x = fw_tilemap_object_x(mapa, i) + fw_tilemap_object_w(mapa, i) / 2
        y = fw_tilemap_object_y(mapa, i) + fw_tilemap_object_h(mapa, i)
        if tipo == "Jugador":
            heroe_x, heroe_y = x, y
        if tipo == "Moneda":
            monedas.append(Moneda(x, y - 8, int(fw_tilemap_object_property(mapa, i, "valor"))))
        if tipo == "Cartel":
            cartel_x, cartel_y = x, y - 8
            cartel_texto = fw_tilemap_object_property(mapa, i, "texto")


def cargar_nivel(indice):
    global mapa, suelo, nivel_actual
    nombre = nombre_de_nivel(indice)
    if mapa:
        fw_tilemap_free(mapa)
    if suelo:
        fw_grid_free(suelo)
    mapa = fw_tilemap_load_ldtk(PROYECTO, nombre)
    suelo = fw_tilemap_layer_to_grid(mapa, fw_tilemap_layer_find(mapa, "Suelo"))
    fw_grid_set_cell_size(suelo, fw_tilemap_tile_width(mapa), fw_tilemap_tile_height(mapa))
    nivel_actual = indice
    leer_entidades()


def se_puede_pisar(x, y):
    col = fw_grid_col_at(suelo, x, y)
    fila = fw_grid_row_at(suelo, x, y)
    return fw_grid_inside(suelo, col, fila) and not fw_grid_is(suelo, col, fila, "1")


def mover_heroe(dt):
    global heroe_x, heroe_y
    nuevo_x = heroe_x + fw_axis_x() * VELOCIDAD * dt
    nuevo_y = heroe_y + fw_axis_y() * VELOCIDAD * dt
    if se_puede_pisar(nuevo_x, heroe_y):
        heroe_x = nuevo_x
    if se_puede_pisar(heroe_x, nuevo_y):
        heroe_y = nuevo_y


def juntar_monedas():
    global puntos
    for m in monedas:
        if not m.juntada and fw_distance(heroe_x, heroe_y - 8, m.x, m.y) < 12:
            m.juntada = True
            puntos += m.valor


def dibujar_mundo():
    fw_tilemap_draw(mapa)
    for m in monedas:
        if not m.juntada:
            fw_draw_texture(imagen_moneda, m.x - 8, m.y - 8)
    if cartel_texto:
        fw_fill_rect(cartel_x - 6, cartel_y - 6, 12, 10, fw_rgb(150, 100, 50))
        fw_fill_rect(cartel_x - 1, cartel_y + 4, 2, 6, fw_rgb(110, 70, 40))
    cuadro = 0
    if fw_axis_x() != 0 or fw_axis_y() != 0:
        cuadro = int(fw_time() * 8) % 4
    fw_draw_frame(hoja_heroe, 16, 24, cuadro, heroe_x - 8, heroe_y - 22, FW_FLIP_NONE)


def dibujar_datos():
    fw_fill_rect(0, 0, ANCHO, 26, fw_rgba(0, 0, 0, 170))
    linea = "%s  (nivel %d de %d: %s)" % (fw_tilemap_property(mapa, "titulo"), nivel_actual + 1,
                                         cantidad_de_niveles(),
                                         fw_tilemap_property(mapa, "identifier"))
    fw_draw_debug_text(linea, 4, 4, FW_WHITE)
    linea = "puntos %d   capas %d   entidades %d" % (puntos, fw_tilemap_layer_count(mapa),
                                                     fw_tilemap_object_count(mapa))
    fw_draw_debug_text(linea, 4, 15, fw_rgb(240, 220, 120))
    if cartel_texto and fw_distance(heroe_x, heroe_y, cartel_x, cartel_y) < 28:
        fw_fill_rect(80, ALTO - 50, ANCHO - 160, 22, fw_rgba(0, 0, 0, 200))
        fw_draw_debug_text(cartel_texto, 90, ALTO - 43, fw_rgb(255, 240, 200))
    fw_fill_rect(0, ALTO - 14, ANCHO, 14, fw_rgba(0, 0, 0, 150))
    fw_draw_debug_text("WASD caminar   Tab otro nivel", 4, ALTO - 11, fw_rgb(220, 220, 230))


if not fw_init("65 - Niveles de LDtk", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX)
hoja_heroe = fw_texture_load("assets/heroe.png")
imagen_moneda = fw_texture_load("assets/moneda.png")
cargar_nivel(0)
if not mapa:
    print("No se pudo cargar el nivel:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_TAB):
        cargar_nivel((nivel_actual + 1) % cantidad_de_niveles())
    mover_heroe(fw_delta())
    juntar_monedas()

    fw_clear(fw_rgb(30, 42, 68))
    fw_camera_set(heroe_x, heroe_y, 1, 0)
    fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), fw_tilemap_height(mapa))
    dibujar_mundo()
    fw_camera_reset()
    dibujar_datos()

fw_shutdown()
