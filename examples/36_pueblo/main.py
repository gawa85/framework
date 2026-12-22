"""Ejemplo 36 - Pueblo y dialogos

Un pueblo con cuatro vecinos para hablar. Las charlas tienen opciones que
dependen de lo que ya paso (oro, misiones, si tenes espada) y lo cambian.
Dos misiones: hierbas para la curandera y la gema del otro lado del rio.

  WASD / flechas     caminar
  E                  hablar con quien esta cerca
  En una charla      flechas o 1..9 eligen, Enter / Espacio / E siguen,
                     o con el mouse
  J                  diario de misiones

El mapa (assets/pueblo.txt) y las charlas (assets/dialogos.json) son
datos: se cambian sin recompilar. Las variables de las charlas y las
misiones viven en un solo FwData, que seria la partida guardada.

Novedades: fw_dialog_create, fw_dialog_load, fw_dialog_check_all,
fw_dialog_set_variables, fw_dialog_start, fw_dialog_is_active,
fw_dialog_update, fw_dialog_draw, fw_dialog_next_event, fw_quests_create,
fw_quest_define, fw_quest_advance, fw_quest_state, fw_quest_progress,
fw_quest_goal, fw_quest_title, fw_quest_description, fw_quest_count,
fw_quest_id, fw_quests_next_change.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA, ALTO_PANTALLA = 480, 270    # pantalla logica
CASILLA = 16            # pixeles
VELOCIDAD = 80          # pixeles por segundo
MEDIO_CUERPO = 5        # el jugador ocupa 10 x 10 pixeles
ALCANCE_CHARLA = 24     # pixeles para poder hablar
PISABLE = ".,="         # pasto, camino, puente
DURACION_AVISO = 3      # segundos


class Vecino:
    def __init__(self, nombre, letra, nodo, color):
        self.nombre = nombre
        self.letra = letra      # donde esta en el mapa
        self.nodo = nodo        # donde empieza su charla
        self.color = color
        self.x = 0.0
        self.y = 0.0


vecinos = []
mapa = 0
estado = 0          # variables de las charlas y misiones
charla = 0
misiones = 0
jugador_x = jugador_y = 0.0
hierbas = []        # (x, y) de cada una
cofre_x = cofre_y = 0.0
cofre_abierto = False
diario_abierto = False
aviso = ""          # cartel de arriba (misiones)
aviso_tiempo = 0.0


def cargar_mapa():
    """Las letras del mapa marcan donde va cada cosa; despues queda pasto."""
    global mapa, jugador_x, jugador_y, cofre_x, cofre_y
    mapa = fw_grid_load("assets/pueblo.txt")
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA)
    fw_grid_set_color(mapa, ".", fw_rgb(78, 120, 60))
    fw_grid_set_color(mapa, ",", fw_rgb(150, 125, 85))
    fw_grid_set_color(mapa, "#", fw_rgb(120, 70, 50))
    fw_grid_set_color(mapa, "T", fw_rgb(35, 70, 35))
    fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 160))
    fw_grid_set_color(mapa, "=", fw_rgb(120, 90, 60))
    for fila in range(fw_grid_rows(mapa)):
        for col in range(fw_grid_cols(mapa)):
            letra = chr(fw_grid_get(mapa, col, fila))
            x = fw_grid_cell_x(mapa, col, fila)
            y = fw_grid_cell_y(mapa, col, fila)
            for vecino in vecinos:
                if vecino.letra != letra:
                    continue
                vecino.x = x
                vecino.y = y
                fw_grid_set(mapa, col, fila, ord(","))
            if letra == "@":
                jugador_x = x
                jugador_y = y
                fw_grid_set(mapa, col, fila, ord("."))
            if letra == "*":
                hierbas.append((x, y))
                fw_grid_set(mapa, col, fila, ord("."))
            if letra == "C":
                cofre_x = x
                cofre_y = y
                fw_grid_set(mapa, col, fila, ord("."))


def cargar_historia():
    """Las charlas y las misiones comparten las variables."""
    global estado, charla, misiones
    estado = fw_data_create()
    fw_data_set_number(estado, "oro", 0)
    libro = fw_data_load("assets/dialogos.json")
    charla = fw_dialog_create()
    fw_dialog_set_variables(charla, estado)
    fw_dialog_load(charla, libro, "nodos")
    fw_data_free(libro)
    if fw_dialog_check_all(charla) > 0:
        print("Ojo con dialogos.json:", fw_last_error())

    misiones = fw_quests_create(estado)
    fw_quest_define(misiones, "hierbas", "Hierbas para la curandera",
                    "Junta hierbas en el prado del sur.", 3)
    fw_quest_define(misiones, "gema", "La gema del pueblo",
                    "Busca el cofre del otro lado del rio.", 1)


def puede_pararse(x, y):
    """Las cuatro esquinas del cuerpo tienen que caer en piso, y sin pisar a nadie."""
    for esquina in range(4):
        esquina_x = x - MEDIO_CUERPO + (esquina % 2) * 2 * MEDIO_CUERPO
        esquina_y = y - MEDIO_CUERPO + (esquina // 2) * 2 * MEDIO_CUERPO
        col = fw_grid_col_at(mapa, esquina_x, esquina_y)
        fila = fw_grid_row_at(mapa, esquina_x, esquina_y)
        if not fw_grid_is(mapa, col, fila, PISABLE):
            return False
    for vecino in vecinos:
        if fw_distance(x, y, vecino.x, vecino.y) < CASILLA - 2:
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


def vecino_cercano():
    """El vecino mas cercano a distancia de charla, o -1."""
    cercano = -1
    mejor = ALCANCE_CHARLA
    for i, vecino in enumerate(vecinos):
        distancia = fw_distance(jugador_x, jugador_y, vecino.x, vecino.y)
        if distancia < mejor:
            mejor = distancia
            cercano = i
    return cercano


def recoger_cosas():
    """Hierbas y cofre: solo sirven con la mision empezada."""
    global cofre_abierto
    if fw_quest_state(misiones, "hierbas") == FW_QUEST_ACTIVE:
        for hierba in list(hierbas):
            x, y = hierba
            if fw_distance(jugador_x, jugador_y, x, y) > 10:
                continue
            fw_quest_advance(misiones, "hierbas", 1)
            fw_popup_add(x, y - 8, "+1 hierba", FW_GREEN)
            hierbas.remove(hierba)
    sobre_el_cofre = fw_distance(jugador_x, jugador_y, cofre_x, cofre_y) < 12
    if sobre_el_cofre and not cofre_abierto and fw_quest_state(misiones, "gema") == FW_QUEST_ACTIVE:
        cofre_abierto = True
        fw_quest_advance(misiones, "gema", 1)
        fw_popup_add(cofre_x, cofre_y - 8, "La gema!", FW_YELLOW)


def mostrar_aviso(texto):
    global aviso, aviso_tiempo
    aviso = texto
    aviso_tiempo = DURACION_AVISO


def atender_eventos():
    """Lo que la charla no sabe hacer sola lo pide con 'emit'."""
    evento = fw_dialog_next_event(charla)
    while evento != "":
        if evento == "abrir_puente":
            vecinos[2].y -= CASILLA                         # el guardia se corre
        if evento == "fiesta":
            mostrar_aviso("Fiesta en el pueblo!")
        evento = fw_dialog_next_event(charla)


def avisar_misiones():
    """Las misiones avisan cuando cambian (por el juego o por una charla)."""
    cambio = fw_quests_next_change(misiones)
    while cambio != "":
        estado_mision = fw_quest_state(misiones, cambio)
        titulo = fw_quest_title(misiones, cambio)
        texto = ""
        if estado_mision == FW_QUEST_ACTIVE:
            texto = f"Mision nueva: {titulo}"
        if estado_mision == FW_QUEST_READY:
            texto = "Listo! Volve a entregarla"
        if estado_mision == FW_QUEST_DONE:
            texto = f"Mision cumplida: {titulo}"
        if texto != "":
            mostrar_aviso(texto)
        cambio = fw_quests_next_change(misiones)


def dibujar_mundo():
    fw_clear(FW_BLACK)
    fw_grid_draw(mapa)
    for x, y in hierbas:
        fw_fill_circle(x, y, 4, fw_rgb(60, 190, 70))
        fw_fill_circle(x, y - 2, 2, FW_WHITE)
    color_cofre = fw_rgb(150, 100, 40)
    if cofre_abierto:
        color_cofre = fw_rgb(70, 50, 30)
    fw_fill_rect(cofre_x - 6, cofre_y - 4, 12, 9, color_cofre)
    for vecino in vecinos:
        fw_fill_rect(vecino.x - 6, vecino.y - 7, 12, 14, vecino.color)
        ancho = fw_text_width(FW_NONE, vecino.nombre)
        fw_draw_debug_text(vecino.nombre, vecino.x - ancho / 2, vecino.y - 18, FW_WHITE)
    fw_fill_rect(jugador_x - MEDIO_CUERPO, jugador_y - MEDIO_CUERPO, 10, 10, fw_rgb(60, 140, 255))
    fw_popup_draw()


def dibujar_diario():
    """Las misiones con su estado y, si tienen contador, cuanto falta."""
    NOMBRE_ESTADO = ["", "en curso", "para entregar", "cumplida", "fallida"]
    x = 90
    y = 40
    fw_fill_rect(x, y, 300, 130, fw_rgba(20, 18, 30, 235))
    fw_draw_rect(x, y, 300, 130, fw_rgb(240, 200, 110))
    fw_draw_debug_text("DIARIO", x + 8, y + 8, fw_rgb(240, 200, 110))
    y += 24
    anotadas = 0
    for i in range(fw_quest_count(misiones)):
        mision = fw_quest_id(misiones, i)
        estado_mision = fw_quest_state(misiones, mision)
        if estado_mision == FW_QUEST_NONE:
            continue
        titulo = fw_quest_title(misiones, mision)
        fw_draw_debug_text(f"{titulo} ({NOMBRE_ESTADO[estado_mision]})", x + 8, y, FW_WHITE)
        y += 11
        texto = fw_quest_description(misiones, mision)
        if fw_quest_goal(misiones, mision) > 1:
            texto += f" {fw_quest_progress(misiones, mision)}/{fw_quest_goal(misiones, mision)}"
        fw_draw_debug_text(texto, x + 16, y, fw_rgb(190, 185, 170))
        y += 16
        anotadas += 1
    if anotadas == 0:
        fw_draw_debug_text("Nada todavia. Habla con la gente.", x + 8, y, fw_rgb(190, 185, 170))


def dibujar_interfaz():
    oro = fw_data_get_number(estado, "oro", 0)
    espada = "si" if fw_data_get_bool(estado, "espada", False) else "no"
    fw_fill_rect(0, 256, ANCHO_PANTALLA, 14, FW_BLACK)
    fw_draw_debug_text(f"Oro {oro:.0f}   Espada: {espada}", 6, 259, fw_rgb(240, 210, 120))
    fw_draw_debug_text("E: hablar   J: diario", 300, 259, fw_rgb(160, 160, 160))
    cercano = vecino_cercano()
    if cercano >= 0 and not fw_dialog_is_active(charla):
        vecino = vecinos[cercano]
        fw_draw_debug_text("E", vecino.x - 4, vecino.y - 30, FW_YELLOW)
    if aviso_tiempo > 0:
        ancho = fw_text_width(FW_NONE, aviso)
        x = (ANCHO_PANTALLA - ancho) / 2
        fw_fill_rect(x - 8, 6, ancho + 16, 18, fw_rgba(20, 18, 30, 220))
        fw_draw_debug_text(aviso, x, 11, fw_rgb(255, 230, 140))
    if diario_abierto:
        dibujar_diario()
    fw_dialog_draw(charla, FW_NONE, 8, 160, ANCHO_PANTALLA - 16, 92)


if not fw_init("36 - Pueblo y dialogos", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX)
vecinos = [
    Vecino("Curandera", "c", "curandera", fw_rgb(170, 90, 200)),
    Vecino("Herrero",   "h", "herrero",   fw_rgb(90, 90, 100)),
    Vecino("Guardia",   "g", "guardia",   fw_rgb(200, 60, 60)),
    Vecino("Alcalde",   "a", "alcalde",   fw_rgb(230, 190, 60)),
]
cargar_mapa()
cargar_historia()

while fw_frame():
    dt = fw_delta()

    # entrada: mientras hay charla, la caja se queda con las teclas
    hablando = fw_dialog_update(charla)
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if not hablando:
        cercano = vecino_cercano()
        if fw_was_key_pressed(FW_KEY_J):
            diario_abierto = not diario_abierto
        if fw_was_key_pressed(FW_KEY_E) and cercano >= 0:
            diario_abierto = False
            fw_dialog_start(charla, vecinos[cercano].nodo)

    # logica
    if not hablando:
        mover_jugador(dt)
    recoger_cosas()
    atender_eventos()
    avisar_misiones()
    aviso_tiempo -= dt

    # dibujo
    dibujar_mundo()

    # interfaz
    dibujar_interfaz()

fw_shutdown()
