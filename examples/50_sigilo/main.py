"""Ejemplo 50 - Sigilo: guardias que ven, oyen y piensan

Hay que llegar al cofre sin que te atrapen. Cada guardia mira hacia
adelante con un cono que las paredes tapan (fw_senses) y decide que hacer
con un cerebro de estados (fw_brain): patrulla, sospecha cuando algo le
llama la atencion, persigue cuando esta seguro y, si te pierde, busca en
el ultimo lugar donde te vio. Correr hace ruido; una piedra tirada lejos
los distrae.

  WASD / flechas   caminar
  Shift            correr (se oye de lejos)
  Click            tirar una piedra (ruido donde cae)
  Esc              salir

Arte: 0x72, "16x16 DungeonTileset II" (CC0).

Novedades: fw_brain_create, fw_brain_free, fw_brain_add_transition,
fw_brain_set_number, fw_brain_set_bool, fw_brain_number, fw_brain_update,
fw_brain_go, fw_brain_state, fw_brain_previous, fw_brain_is,
fw_brain_entered, fw_brain_time, fw_senses_create, fw_senses_free,
fw_senses_set_walls, fw_senses_set_near, fw_senses_set_memory,
fw_senses_set_alert_speed, fw_senses_set_view, fw_senses_update, fw_senses_sees,
fw_senses_heard, fw_senses_awareness, fw_senses_alerted, fw_senses_remembers,
fw_senses_last_x, fw_senses_last_y, fw_senses_last_age, fw_senses_forget,
fw_senses_noise, fw_senses_draw.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 320
ALTO_PANTALLA = 192
ZOOM_VENTANA = 4
BALDOSA = 16
CAMINAR = 35             # pixeles por segundo
CORRER = 70
RUIDO_CAMINAR = 24       # radio del ruido de un paso
RUIDO_CORRER = 110
RUIDO_PIEDRA = 150
PASO = 0.3               # segundos entre pasos
VISTA = 90               # alcance de la vista, en pixeles
ANGULO_VISTA = 80        # grados
ATRAPA = 11              # tan cerca te agarran
PISABLE = ".JT"

# '#' pared, 'J' donde empezas, 'T' el cofre
MAPA = (
    "####################\n"
    "#......#..........T#\n"
    "#......#...####....#\n"
    "#..##..#...#.......#\n"
    "#..##......#..##...#\n"
    "#..........#..##...#\n"
    "#.....######.......#\n"
    "#..................#\n"
    "#..####.....####...#\n"
    "#..#..........#....#\n"
    "#J.#..........#....#\n"
    "####################\n"
)


class Guardia:
    def __init__(self, ronda):
        self.x = 0.0
        self.y = 0.0
        self.mira = 0.0              # grados: 0 = derecha, 90 = abajo
        self.ronda = ronda           # casillas de la patrulla
        self.siguiente = 1
        self.cerebro = armar_cerebro()
        self.ojos = fw_senses_create(VISTA, ANGULO_VISTA, 1)
        fw_senses_set_walls(self.ojos, mapa, "#")
        fw_senses_set_near(self.ojos, 14)          # pegado a el, te nota aunque no mire
        fw_senses_set_memory(self.ojos, 10)
        fw_senses_set_alert_speed(self.ojos, 1.2, 0.2)
        self.anim = fw_anim_create(hoja_guardia, 16, 16)
        fw_anim_add(self.anim, "quieto", 0, 4, 5, FW_TRUE)
        fw_anim_add(self.anim, "correr", 4, 4, 9, FW_TRUE)
        fw_anim_set_origin(self.anim, 8, 14)


jugador_x = 0.0
jugador_y = 0.0
hasta_el_paso = 0.0
piedra_x = 0.0
piedra_y = 0.0
piedra_tiempo = 0.0      # segundos que se ve la onda de la piedra
cartel = ""
cartel_tiempo = 0.0


def centro(casilla):
    return casilla * BALDOSA + BALDOSA / 2.0


def es_pisable(x, y):
    return fw_grid_is(mapa, fw_grid_col_at(mapa, x, y), fw_grid_row_at(mapa, x, y), PISABLE)


def armar_cerebro():
    """El cerebro de un guardia: cuando pasa de un estado a otro."""
    cerebro = fw_brain_create("patrulla")
    fw_brain_add_transition(cerebro, "patrulla", "persigue", "alerta >= 1")
    fw_brain_add_transition(cerebro, "patrulla", "sospecha", "alerta > 0.3 || oye")
    fw_brain_add_transition(cerebro, "sospecha", "persigue", "alerta >= 1")
    fw_brain_add_transition(cerebro, "sospecha", "patrulla", "alerta < 0.1 && time > 3")
    fw_brain_add_transition(cerebro, "persigue", "busca", "!ve")
    fw_brain_add_transition(cerebro, "busca", "persigue", "ve && alerta >= 1")
    fw_brain_add_transition(cerebro, "busca", "sospecha", "oye")
    fw_brain_add_transition(cerebro, "busca", "patrulla", "time > 6 || !recuerda")
    return cerebro


def empezar():
    """Todos a su lugar: al empezar, al ser atrapado o al llegar al cofre."""
    global jugador_x, jugador_y
    jugador_x = centro(fw_grid_find_col(mapa, "J"))
    jugador_y = centro(fw_grid_find_row(mapa, "J"))
    for g in guardias:
        g.x = centro(g.ronda[0][0])
        g.y = centro(g.ronda[0][1])
        g.siguiente = 1
        g.mira = 0.0
        fw_senses_forget(g.ojos)
        fw_brain_go(g.cerebro, "patrulla")


def avisar(texto):
    global cartel, cartel_tiempo
    cartel = texto
    cartel_tiempo = 2.5


# ---- Jugador ----------------------------------------------------------------

def mover_jugador(dt):
    global jugador_x, jugador_y, hasta_el_paso
    corre = fw_is_key_down(FW_KEY_LSHIFT)
    velocidad = CORRER if corre else CAMINAR
    nuevo_x = jugador_x + fw_axis_x() * velocidad * dt
    nuevo_y = jugador_y + fw_axis_y() * velocidad * dt
    if es_pisable(nuevo_x, jugador_y):
        jugador_x = nuevo_x
    if es_pisable(jugador_x, nuevo_y):
        jugador_y = nuevo_y

    camina = fw_axis_x() != 0 or fw_axis_y() != 0
    fw_anim_play(caballero, "correr" if camina else "quieto")
    hasta_el_paso -= dt
    if camina and hasta_el_paso <= 0:           # cada paso hace ruido
        hasta_el_paso = PASO
        fw_senses_noise(jugador_x, jugador_y, RUIDO_CORRER if corre else RUIDO_CAMINAR)


def tirar_piedra():
    global piedra_x, piedra_y, piedra_tiempo
    piedra_x = fw_mouse_x()
    piedra_y = fw_mouse_y()
    piedra_tiempo = 0.6
    fw_senses_noise(piedra_x, piedra_y, RUIDO_PIEDRA)


# ---- Guardias ----------------------------------------------------------------

def caminar_hacia(g, x, y, velocidad, dt):
    """Camina hacia un punto por el mapa (A*), girando de a poco. True = llego."""
    distancia = fw_distance(g.x, g.y, x, y)
    if distancia < 2:
        return True
    paso_x = x
    paso_y = y
    desde_col = fw_grid_col_at(mapa, g.x, g.y)
    desde_fila = fw_grid_row_at(mapa, g.x, g.y)
    hasta_col = fw_grid_col_at(mapa, x, y)
    hasta_fila = fw_grid_row_at(mapa, x, y)
    pasos = fw_grid_find_path(mapa, desde_col, desde_fila, hasta_col, hasta_fila,
                              PISABLE, FW_FALSE)
    if pasos > 1:
        paso_x = centro(fw_path_col(0))
        paso_y = centro(fw_path_row(0))
    hacia = fw_angle_to(g.x, g.y, paso_x, paso_y)
    g.mira = fw_rotate_towards(g.mira, hacia, 360 * dt)
    avance = min(velocidad * dt, fw_distance(g.x, g.y, paso_x, paso_y))
    g.x += fw_dir_x(hacia) * avance
    g.y += fw_dir_y(hacia) * avance
    return False


def actuar(g, dt):
    """Lo que hace en cada estado."""
    ultimo_x = fw_senses_last_x(g.ojos)
    ultimo_y = fw_senses_last_y(g.ojos)
    camina = True

    if fw_brain_is(g.cerebro, "patrulla"):
        x = centro(g.ronda[g.siguiente][0])
        y = centro(g.ronda[g.siguiente][1])
        if caminar_hacia(g, x, y, 25, dt):
            g.siguiente = (g.siguiente + 1) % len(g.ronda)
    elif fw_brain_is(g.cerebro, "sospecha"):
        # primero se da vuelta a mirar; despues se acerca despacio
        hacia = fw_angle_to(g.x, g.y, ultimo_x, ultimo_y)
        g.mira = fw_rotate_towards(g.mira, hacia, 180 * dt)
        camina = fw_brain_time(g.cerebro) > 1
        if camina:
            caminar_hacia(g, ultimo_x, ultimo_y, 15, dt)
    elif fw_brain_is(g.cerebro, "persigue"):
        caminar_hacia(g, jugador_x, jugador_y, 52, dt)
    else:                                        # busca: va y mira alrededor
        if caminar_hacia(g, ultimo_x, ultimo_y, 32, dt):
            g.mira += 120 * dt
            camina = False
    fw_anim_play(g.anim, "correr" if camina else "quieto")

    # al entrar a un estado: persiguiendo mira mas lejos y mas abierto
    if fw_brain_entered(g.cerebro):
        if fw_brain_is(g.cerebro, "persigue"):
            fw_senses_set_view(g.ojos, VISTA * 1.4, 120)
            fw_camera_shake(1.5, 0.2)
        if fw_brain_is(g.cerebro, "patrulla"):
            fw_senses_set_view(g.ojos, VISTA, ANGULO_VISTA)


def pensar(g, dt):
    fw_senses_update(g.ojos, g.x, g.y, g.mira, jugador_x, jugador_y, dt)
    fw_brain_set_number(g.cerebro, "alerta", fw_senses_awareness(g.ojos))
    fw_brain_set_bool(g.cerebro, "ve", fw_senses_sees(g.ojos))
    fw_brain_set_bool(g.cerebro, "oye", fw_senses_heard(g.ojos))
    fw_brain_set_bool(g.cerebro, "recuerda", fw_senses_remembers(g.ojos))
    fw_brain_update(g.cerebro, dt)
    actuar(g, dt)
    if fw_distance(g.x, g.y, jugador_x, jugador_y) < ATRAPA:
        avisar("Te atraparon")
        empezar()


# ---- Dibujo ------------------------------------------------------------------

def dibujar_mapa():
    for fila in range(fw_grid_rows(mapa)):
        for col in range(fw_grid_cols(mapa)):
            tipo = fw_grid_get(mapa, col, fila)
            color = fw_rgb(44, 42, 50) if (col + fila) % 2 else fw_rgb(40, 38, 46)
            if tipo == ord("#"):
                color = fw_rgb(84, 78, 92)
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color)
            if tipo == ord("T"):
                fw_fill_rect(col * BALDOSA + 3, fila * BALDOSA + 5, 10, 8, fw_rgb(220, 170, 60))


def dibujar_guardia(g):
    """El cono va de verde (tranquilo) a rojo (seguro de que te vio)."""
    alerta = fw_senses_awareness(g.ojos)
    color = fw_color_lerp(fw_rgba(90, 200, 120, 45), fw_rgba(240, 60, 40, 90), alerta)
    fw_senses_draw(g.ojos, g.x, g.y, g.mira, color)
    espejo = FW_FLIP_H if fw_dir_x(g.mira) < 0 else FW_FLIP_NONE
    fw_anim_draw(g.anim, round(g.x), round(g.y), espejo)
    icono = ""
    icono_color = FW_YELLOW
    if fw_brain_is(g.cerebro, "sospecha"):
        icono = "?"
    if fw_brain_is(g.cerebro, "busca"):
        icono = "?"
        icono_color = fw_rgb(255, 150, 40)
    if fw_brain_is(g.cerebro, "persigue"):
        icono = "!"
        icono_color = fw_rgb(255, 60, 50)
    fw_draw_debug_text(icono, round(g.x) - 3, round(g.y) - 26, icono_color)


def dibujar_estado(indice):
    """Arriba, lo que piensa cada guardia."""
    g = guardias[indice]
    alerta = fw_brain_number(g.cerebro, "alerta")
    texto = "%d: %s <- %s %.2f" % (indice + 1, fw_brain_state(g.cerebro),
                                   fw_brain_previous(g.cerebro), alerta)
    color = fw_rgb(255, 90, 70) if fw_senses_alerted(g.ojos) else fw_rgb(200, 200, 210)
    fw_draw_debug_text(texto, 4, 2 + indice * 9, color)
    if fw_senses_remembers(g.ojos):
        texto = "hace %.1fs" % fw_senses_last_age(g.ojos)
        fw_draw_debug_text(texto, 240, 2 + indice * 9, fw_rgb(150, 150, 160))


def dibujar_interfaz():
    for i in range(len(guardias)):
        dibujar_estado(i)
    gris = fw_rgb(150, 150, 160)
    fw_draw_debug_text("Shift: correr  Click: piedra", 4, ALTO_PANTALLA - 10, gris)
    if cartel_tiempo > 0:
        fw_draw_debug_text(cartel, ANCHO_PANTALLA / 2 - 48, ALTO_PANTALLA / 2, FW_WHITE)
    if piedra_tiempo > 0:                       # la onda del ruido de la piedra
        radio = (0.6 - piedra_tiempo) * 60
        fw_draw_circle(piedra_x, piedra_y, radio, fw_rgba(255, 255, 255, 140))


if not fw_init("50 - Sigilo", ANCHO_PANTALLA * ZOOM_VENTANA, ALTO_PANTALLA * ZOOM_VENTANA, 0):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL)
mapa = fw_grid_from_text(MAPA)
fw_grid_set_cell_size(mapa, BALDOSA, BALDOSA)
hoja_caballero = fw_texture_load("assets/caballero.png")
hoja_guardia = fw_texture_load("assets/esqueleto.png")
caballero = fw_anim_create(hoja_caballero, 16, 28)
fw_anim_add(caballero, "quieto", 0, 4, 6, FW_TRUE)
fw_anim_add(caballero, "correr", 4, 4, 12, FW_TRUE)
fw_anim_set_origin(caballero, 8, 26)

guardias = [
    Guardia([(4, 7), (17, 7)]),                       # el del pasillo
    Guardia([(9, 1), (16, 1), (16, 5), (9, 5)]),      # el de las salas
]
empezar()

while fw_frame():
    dt = fw_delta()

    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        tirar_piedra()

    # logica
    mover_jugador(dt)
    for g in guardias:
        pensar(g, dt)
    if fw_grid_is(mapa, fw_grid_col_at(mapa, jugador_x, jugador_y),
                  fw_grid_row_at(mapa, jugador_x, jugador_y), "T"):
        avisar("El cofre es tuyo!")
        empezar()
    cartel_tiempo -= dt
    piedra_tiempo -= dt

    # dibujo
    fw_clear(FW_BLACK)
    dibujar_mapa()
    for g in guardias:
        dibujar_guardia(g)
    fw_anim_draw(caballero, round(jugador_x), round(jugador_y), FW_FLIP_NONE)

    # interfaz
    dibujar_interfaz()

for g in guardias:
    fw_brain_free(g.cerebro)
    fw_senses_free(g.ojos)
fw_shutdown()
