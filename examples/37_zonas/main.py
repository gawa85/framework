"""Ejemplo 37 - Zonas que recuerdan

Un pueblo, una casa y una cueva. Las puertas llevan de una zona a otra
con un fundido. Lo que se hace en cada zona queda: las monedas juntadas
no vuelven, el cofre sigue abierto y la reja de la cueva sigue levantada.

  WASD / flechas     caminar
  E                  abrir el cofre o mover la palanca (al lado)
  F5                 guardar la partida
  F9                 cargar la partida

Las zonas, sus puntos de llegada y sus puertas estan en assets/zonas.json;
los mapas son texto. Todo lo de las zonas vive en un FwData: guardar es
escribirlo en un archivo y cargar es copiar lo leido adentro.

Novedades: fw_world_create, fw_world_load, fw_world_set_entity_tag,
fw_world_enter, fw_world_entered, fw_world_first_visit, fw_world_zone,
fw_world_grid, fw_world_spawn_col, fw_world_spawn_row, fw_world_take_link,
fw_world_changing, fw_world_mark, fw_world_is_marked, fw_world_zone_count,
fw_world_zone_name, fw_world_visited, fw_world_store, fw_world_restore,
fw_data_copy.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA, ALTO_PANTALLA = 480, 270    # pantalla logica
CASILLA = 16            # pixeles
VELOCIDAD = 80          # pixeles por segundo
MEDIO_CUERPO = 5        # el jugador ocupa 10 x 10 pixeles
PISABLE = ".DES"        # piso, puerta, entrada de la cueva, salida
VALOR_MONEDA = 1
MONEDAS_COFRE = 10
DURACION_AVISO = 2      # segundos

mundo = 0
estado = 0              # la partida entera
mapa = 0                # el de la zona actual (es del mundo)
jugador_x = jugador_y = 0.0
archivo = ""
aviso = ""
aviso_tiempo = 0.0


def mostrar_aviso(texto):
    global aviso, aviso_tiempo
    aviso = texto
    aviso_tiempo = DURACION_AVISO


def pintar_mapa():
    """Los colores son del dibujo, no de la partida: se ponen al entrar."""
    piso = fw_rgb(78, 120, 60)                      # pasto del pueblo
    if fw_world_zone(mundo) == "casa":
        piso = fw_rgb(120, 90, 60)
    if fw_world_zone(mundo) == "cueva":
        piso = fw_rgb(70, 66, 74)
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA)
    fw_grid_set_color(mapa, ".",  piso)
    fw_grid_set_color(mapa, " ",  FW_BLACK)
    fw_grid_set_color(mapa, "#",  fw_rgb(110, 75, 55))
    fw_grid_set_color(mapa, "M",  fw_rgb(95, 90, 85))
    fw_grid_set_color(mapa, "T",  fw_rgb(35, 70, 35))
    fw_grid_set_color(mapa, "DS", fw_rgb(200, 160, 90))
    fw_grid_set_color(mapa, "E",  fw_rgb(20, 18, 24))
    fw_grid_set_color(mapa, "|",  fw_rgb(150, 150, 160))
    fw_grid_set_color(mapa, "C",  fw_rgb(200, 150, 40))
    fw_grid_set_color(mapa, "c",  fw_rgb(90, 60, 30))
    fw_grid_set_color(mapa, "L",  piso)


def crear_monedas():
    """La primera vez: las 'o' del mapa se vuelven monedas de la zona."""
    for fila in range(fw_grid_rows(mapa)):
        for col in range(fw_grid_cols(mapa)):
            if not fw_grid_is(mapa, col, fila, "o"):
                continue
            x = fw_grid_cell_x(mapa, col, fila)
            y = fw_grid_cell_y(mapa, col, fila)
            moneda = fw_entity_create(x - 3, y - 3, 6, 6)
            fw_entity_add_tag(moneda, "zona")              # el mundo la guarda con la zona
            fw_entity_add_tag(moneda, "moneda")
            fw_entity_set(moneda, "valor", VALOR_MONEDA)
            fw_grid_set(mapa, col, fila, ord("."))


def preparar_zona():
    """Primer frame en una zona: mapa, lugar de llegada y, si es nueva, lo que tiene."""
    global mapa, jugador_x, jugador_y
    mapa = fw_world_grid(mundo)
    pintar_mapa()
    if fw_world_spawn_col(mundo) >= 0:
        jugador_x = fw_grid_cell_x(mapa, fw_world_spawn_col(mundo), fw_world_spawn_row(mundo))
        jugador_y = fw_grid_cell_y(mapa, fw_world_spawn_col(mundo), fw_world_spawn_row(mundo))
    if fw_world_first_visit(mundo):
        crear_monedas()


def puede_pararse(x, y):
    for esquina in range(4):
        esquina_x = x - MEDIO_CUERPO + (esquina % 2) * 2 * MEDIO_CUERPO
        esquina_y = y - MEDIO_CUERPO + (esquina // 2) * 2 * MEDIO_CUERPO
        col = fw_grid_col_at(mapa, esquina_x, esquina_y)
        fila = fw_grid_row_at(mapa, esquina_x, esquina_y)
        if not fw_grid_is(mapa, col, fila, PISABLE):
            return False
    return True


def mover_jugador(dt):
    global jugador_x, jugador_y
    paso_x = fw_axis_x() * VELOCIDAD * dt
    paso_y = fw_axis_y() * VELOCIDAD * dt
    if puede_pararse(jugador_x + paso_x, jugador_y):
        jugador_x += paso_x
    if puede_pararse(jugador_x, jugador_y + paso_y):
        jugador_y += paso_y


def juntar_monedas():
    moneda = fw_entity_nearest(jugador_x, jugador_y, "moneda", 9)
    if moneda == FW_NONE:
        return
    total = fw_data_get_number(estado, "monedas", 0) + fw_entity_get(moneda, "valor")
    fw_data_set_number(estado, "monedas", total)
    fw_entity_destroy(moneda)


def cosa_al_lado(cosas):
    """Lo que hay en las cuatro casillas de al lado que sea de 'cosas': (letra, col, fila)."""
    col = fw_grid_col_at(mapa, jugador_x, jugador_y)
    fila = fw_grid_row_at(mapa, jugador_x, jugador_y)
    for paso_col, paso_fila in [(1, 0), (-1, 0), (0, 1), (0, -1)]:
        col_cosa = col + paso_col
        fila_cosa = fila + paso_fila
        if fw_grid_is(mapa, col_cosa, fila_cosa, cosas):
            return chr(fw_grid_get(mapa, col_cosa, fila_cosa)), col_cosa, fila_cosa
    return "", 0, 0


def usar_cosa():
    """El cofre queda abierto en el mapa; la palanca, en una marca de la zona."""
    cosa, col, fila = cosa_al_lado("CL")
    if cosa == "C":
        fw_grid_set(mapa, col, fila, ord("c"))
        total = fw_data_get_number(estado, "monedas", 0) + MONEDAS_COFRE
        fw_data_set_number(estado, "monedas", total)
        mostrar_aviso("El cofre tenia 10 monedas")
    if cosa == "L" and not fw_world_is_marked(mundo, "palanca"):
        fw_world_mark(mundo, "palanca")
        col_reja = fw_grid_find_col(mapa, "|")
        fila_reja = fw_grid_find_row(mapa, "|")
        fw_grid_set(mapa, col_reja, fila_reja, ord("."))
        mostrar_aviso("Se escucha una reja que sube")


def guardar():
    fw_world_store(mundo)                           # la zona actual pasa al FwData
    fw_data_set_number(estado, "jugador.x", jugador_x)
    fw_data_set_number(estado, "jugador.y", jugador_y)
    if fw_data_save(estado, archivo):
        mostrar_aviso("Partida guardada")


def cargar():
    global jugador_x, jugador_y
    leida = fw_data_load(archivo)
    if leida == FW_NONE:
        mostrar_aviso("No hay partida guardada")
        return
    fw_data_copy(estado, "", leida, "")             # el mismo FwData, con lo leido
    fw_data_free(leida)
    fw_world_restore(mundo)
    jugador_x = fw_data_get_number(estado, "jugador.x", jugador_x)
    jugador_y = fw_data_get_number(estado, "jugador.y", jugador_y)
    mostrar_aviso("Partida cargada")


def dibujar_zona():
    fw_clear(FW_BLACK)
    fw_grid_draw(mapa)
    col_palanca = fw_grid_find_col(mapa, "L")
    if col_palanca >= 0:
        x = fw_grid_cell_x(mapa, col_palanca, fw_grid_find_row(mapa, "L"))
        y = fw_grid_cell_y(mapa, col_palanca, fw_grid_find_row(mapa, "L"))
        punta_x = x - 5
        if fw_world_is_marked(mundo, "palanca"):
            punta_x = x + 5
        fw_draw_line(x, y + 5, punta_x, y - 5, fw_rgb(200, 200, 210))
        fw_fill_rect(x - 4, y + 3, 8, 4, fw_rgb(90, 90, 100))
    moneda = fw_entity_next(FW_NONE, "moneda")
    while moneda != FW_NONE:
        fw_fill_circle(fw_entity_x(moneda) + 3, fw_entity_y(moneda) + 3, 3, fw_rgb(250, 210, 60))
        moneda = fw_entity_next(moneda, "moneda")
    fw_fill_rect(jugador_x - MEDIO_CUERPO, jugador_y - MEDIO_CUERPO, 10, 10, fw_rgb(60, 140, 255))


def dibujar_interfaz():
    """Arriba: donde estoy y las monedas. Abajo: las zonas ya visitadas."""
    monedas = fw_data_get_number(estado, "monedas", 0)
    fw_fill_rect(0, 256, ANCHO_PANTALLA, 14, FW_BLACK)
    texto = f"{fw_world_zone(mundo)}   Monedas: {monedas:.0f}"
    fw_draw_debug_text(texto, 6, 259, fw_rgb(240, 210, 120))
    x = 250
    fw_draw_debug_text("Visitadas:", x, 259, fw_rgb(160, 160, 160))
    x += 88
    for i in range(fw_world_zone_count(mundo)):
        zona = fw_world_zone_name(mundo, i)
        if not fw_world_visited(mundo, zona):
            continue
        fw_draw_debug_text(zona, x, 259, FW_WHITE)
        x += fw_text_width(FW_NONE, zona) + 8
    cosa, col, fila = cosa_al_lado("CL")
    if cosa != "":
        fw_draw_debug_text("E", jugador_x - 4, jugador_y - 18, FW_YELLOW)
    if aviso_tiempo > 0:
        ancho = fw_text_width(FW_NONE, aviso)
        aviso_x = (ANCHO_PANTALLA - ancho) / 2
        fw_fill_rect(aviso_x - 8, 6, ancho + 16, 18, fw_rgba(20, 18, 30, 220))
        fw_draw_debug_text(aviso, aviso_x, 11, fw_rgb(255, 230, 140))


if not fw_init("37 - Zonas que recuerdan", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX)
archivo = fw_save_path("fw", "ejemplo37") + "zonas.json"
estado = fw_data_create()
mundo = fw_world_create(estado)
zonas = fw_data_load("assets/zonas.json")
if not fw_world_load(mundo, zonas, ""):
    print("Ojo con zonas.json:", fw_last_error())
fw_data_free(zonas)
fw_world_set_entity_tag(mundo, "zona")
fw_world_enter(mundo, "pueblo", "inicio")

while fw_frame():
    dt = fw_delta()
    if fw_world_entered(mundo):
        preparar_zona()

    # entrada: durante el fundido no se hace nada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if not fw_world_changing(mundo):
        if fw_was_key_pressed(FW_KEY_E):
            usar_cosa()
        if fw_was_key_pressed(FW_KEY_F5):
            guardar()
        if fw_was_key_pressed(FW_KEY_F9):
            cargar()

    # logica
    if not fw_world_changing(mundo):
        mover_jugador(dt)
    juntar_monedas()
    col = fw_grid_col_at(mapa, jugador_x, jugador_y)
    fila = fw_grid_row_at(mapa, jugador_x, jugador_y)
    fw_world_take_link(mundo, col, fila)            # pisar una puerta
    aviso_tiempo -= dt

    # dibujo
    dibujar_zona()

    # interfaz
    dibujar_interfaz()

fw_shutdown()
