"""Ejemplo 35 - Equipo y habilidades

Oleadas de esqueletos en una arena isometrica. Lo que sueltan se equipa
al pisarlo y cambia las estadisticas del heroe; las habilidades tienen
tiempo de recarga y dos de ellas son mejoras que duran unos segundos.

  WASD / flechas     moverse
  Mouse              hacia donde mira
  Click izquierdo    tajo
  1                  torbellino: pega a todos alrededor y los empuja
  2                  embestida: corre hacia adelante sin que lo toquen
  3                  grito de guerra: +50 % de fuerza por 6 segundos
  4                  piel de piedra: +40 % de armadura por 5 segundos
  Enter              empezar de nuevo

Las estadisticas (fuerza, armadura, velocidad) salen de fw_stats: base +
equipo + mejoras. Cada frame se le pasan al luchador (ataque y armadura).

Novedades: fw_stats_create, fw_stats_set_base, fw_stats_get, fw_stats_add,
fw_stats_remove, fw_stats_time_left, fw_stats_source_count,
fw_stats_source_name, fw_move_set_cooldown, fw_fighter_cooldown,
fw_move_set_knockback, fw_fighter_push_x, fw_fighter_push_y,
fw_fighter_set_attack_multiplier, fw_fighter_set_armor, fw_time_freeze.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA, ALTO_PANTALLA = 480, 270    # pantalla logica
ANCHO_CASILLA, ALTO_CASILLA = 32, 16        # pixeles del rombo
LADO_ARENA = 16             # casillas, con la pared del borde
MAX_ESQUELETOS = 12
MAX_PISO = 16               # objetos tirados
ALCANCE_TAJO = 1.5          # casillas
ALCANCE_TORBELLINO = 1.8
ALCANCE_ESQUELETO = 1.2
FRENTE = 70                 # grados a cada lado: lo que alcanza un tajo
VELOCIDAD_ESQUELETO = 1.3   # casillas por segundo
VELOCIDAD_EMBESTIDA = 9.0
SEPARACION = 0.8            # casillas: no se pisan
FUERZA_BASE = 10            # con 10 el ataque vale x1
IMPACTO = 0.06              # segundos quieto al pegar fuerte

# Movimientos (de 0 a 63)
TAJO, TORBELLINO, EMBESTIDA, GRITO, PIEL, GOLPE_ESQUELETO = range(6)

# Las habilidades de las teclas 1 a 4
HABILIDAD = [TORBELLINO, EMBESTIDA, GRITO, PIEL]
NOMBRE_HABILIDAD = ["Torb", "Emb", "Grit", "Piel"]

# Equipo: cada objeto va en una ranura y modifica una o dos estadisticas
ARMA, ARMADURA, ANILLO = range(3)
RANURAS = 3
NOMBRE_RANURA = ["Arma", "Armadura", "Anillo"]


class Objeto:
    def __init__(self, nombre, ranura, estadistica, suma, porcentaje, otra=None, otra_porcentaje=0):
        self.nombre = nombre        # tambien es el nombre de la fuente en fw_stats
        self.ranura = ranura
        self.estadistica = estadistica
        self.suma = suma
        self.porcentaje = porcentaje
        self.otra = otra            # segunda estadistica (o None)
        self.otra_porcentaje = otra_porcentaje


CATALOGO = [
    Objeto("Espada oxidada",    ARMA,     "fuerza",    2,    0),
    Objeto("Hacha pesada",      ARMA,     "fuerza",    7,    0,    "velocidad", -0.15),
    Objeto("Cota de malla",     ARMADURA, "armadura",  0.15, 0),
    Objeto("Peto de hierro",    ARMADURA, "armadura",  0.30, 0,    "velocidad", -0.10),
    Objeto("Anillo del viento", ANILLO,   "velocidad", 0,    0.25),
    Objeto("Anillo de furia",   ANILLO,   "fuerza",    0,    0.20),
]


class Esqueleto:
    def __init__(self, luchador, col, fila):
        self.luchador = luchador
        self.col = col
        self.fila = fila
        self.pausa = fw_random_float(0.5, 1.5)     # segundos hasta que pueda volver a atacar


class ObjetoEnElPiso:
    def __init__(self, objeto, col, fila):
        self.objeto = objeto
        self.col = col
        self.fila = fila


arena = 0
heroe = 0
estadisticas = 0
heroe_col = heroe_fila = 0.0
equipado = [-1] * RANURAS       # numero de objeto, -1 si nada
esqueletos = []
piso = []
oleada = 0


def preparar_movimientos():
    #                            tipo              prepara activo recupera (segundos)
    fw_move_set(TAJO,            FW_MOVE_ATTACK,   0.10, 0.12, 0.25)
    fw_move_set(TORBELLINO,      FW_MOVE_ATTACK,   0.15, 0.40, 0.30)
    fw_move_set(EMBESTIDA,       FW_MOVE_DODGE,    0.00, 0.25, 0.10)
    fw_move_set(GRITO,           FW_MOVE_CAST,     0.20, 0.05, 0.20)
    fw_move_set(PIEL,            FW_MOVE_CAST,     0.20, 0.05, 0.20)
    fw_move_set(GOLPE_ESQUELETO, FW_MOVE_ATTACK,   0.50, 0.10, 0.60)
    fw_move_set_damage(TAJO, 10, 20)
    fw_move_set_damage(TORBELLINO, 14, 40)
    fw_move_set_damage(GOLPE_ESQUELETO, 8, 10)
    fw_move_set_knockback(TAJO, 0.4)               # casillas que empuja
    fw_move_set_knockback(TORBELLINO, 1.8)
    fw_move_set_cooldown(TORBELLINO, 4)            # segundos hasta poder repetirla
    fw_move_set_cooldown(EMBESTIDA, 2.5)
    fw_move_set_cooldown(GRITO, 12)
    fw_move_set_cooldown(PIEL, 15)


def preparar_arena():
    """Una sala cuadrada con cuatro columnas."""
    global arena
    arena = fw_grid_create(LADO_ARENA, LADO_ARENA, ord("#"))
    fw_grid_set_shape(arena, FW_GRID_ISO)
    fw_grid_set_cell_size(arena, ANCHO_CASILLA, ALTO_CASILLA)
    fw_grid_fill_area(arena, 1, 1, LADO_ARENA - 2, LADO_ARENA - 2, ord("."))
    fw_grid_set(arena, 5, 5, ord("#"))
    fw_grid_set(arena, 10, 5, ord("#"))
    fw_grid_set(arena, 5, 10, ord("#"))
    fw_grid_set(arena, 10, 10, ord("#"))
    fw_grid_set_color(arena, ".", fw_rgb(66, 62, 56))
    fw_grid_set_color(arena, "#", fw_rgb(30, 28, 26))


def mostrar(col, fila, texto, color):
    """Los numeros y avisos salen arriba de quien recibe."""
    x = fw_iso_to_world_x(col, fila, 0)
    y = fw_iso_to_world_y(col, fila, 30)
    fw_popup_add(x, y, texto, color)


def equipar(objeto):
    nuevo = CATALOGO[objeto]
    anterior = equipado[nuevo.ranura]
    if anterior >= 0:
        fw_stats_remove(estadisticas, CATALOGO[anterior].nombre)     # todo lo del anterior
    fw_stats_add(estadisticas, nuevo.nombre, nuevo.estadistica,
                 nuevo.suma, nuevo.porcentaje, 0)                  # 0 segundos: para siempre
    if nuevo.otra:
        fw_stats_add(estadisticas, nuevo.nombre, nuevo.otra, 0, nuevo.otra_porcentaje, 0)
    equipado[nuevo.ranura] = objeto
    mostrar(heroe_col, heroe_fila, nuevo.nombre, fw_rgb(240, 210, 120))


def nueva_oleada():
    global oleada
    oleada += 1
    cantidad = min(1 + oleada, MAX_ESQUELETOS)
    for esqueleto in esqueletos:
        fw_fighter_free(esqueleto.luchador)
    esqueletos.clear()
    for i in range(cantidad):
        luchador = fw_fighter_create(25 + 5 * oleada)
        # entran por los cuatro lados
        a_lo_largo = 2 + (i * 5) % (LADO_ARENA - 4)
        lados_col = [a_lo_largo, a_lo_largo, 1.5, LADO_ARENA - 1.5]
        lados_fila = [1.5, LADO_ARENA - 1.5, a_lo_largo, a_lo_largo]
        esqueletos.append(Esqueleto(luchador, lados_col[i % 4], lados_fila[i % 4]))


def empezar():
    global heroe, estadisticas, heroe_col, heroe_fila, oleada
    if heroe:
        fw_fighter_free(heroe)
        fw_stats_free(estadisticas)
    heroe = fw_fighter_create(100)
    fw_fighter_set_resource(heroe, FW_RES_POISE, 40, 20, 1)
    estadisticas = fw_stats_create()
    fw_stats_set_base(estadisticas, "fuerza", FUERZA_BASE)
    fw_stats_set_base(estadisticas, "armadura", 0)
    fw_stats_set_base(estadisticas, "velocidad", 3.2)        # casillas por segundo
    for i in range(RANURAS):
        equipado[i] = -1
    equipar(0)                                              # arranca con la espada oxidada
    heroe_col = LADO_ARENA / 2
    heroe_fila = LADO_ARENA / 2
    piso.clear()
    oleada = 0
    nueva_oleada()


def aplicar_estadisticas():
    """Las estadisticas mandan: ataque y armadura del luchador."""
    fuerza = fw_stats_get(estadisticas, "fuerza")
    fw_fighter_set_attack_multiplier(heroe, fuerza / FUERZA_BASE)
    fw_fighter_set_armor(heroe, fw_stats_get(estadisticas, "armadura"))


def mover(col, fila, paso_col, paso_fila):
    """Mueve si la casilla de destino es piso: primero en columnas, despues en filas."""
    if fw_grid_is(arena, math.floor(col + paso_col), math.floor(fila), "."):
        col += paso_col
    if fw_grid_is(arena, math.floor(col), math.floor(fila + paso_fila), "."):
        fila += paso_fila
    return col, fila


def usar_habilidad(numero):
    movimiento = HABILIDAD[numero]
    if not fw_fighter_start(heroe, movimiento):
        return                                      # ocupado o recargando
    if movimiento == GRITO:
        fw_stats_add(estadisticas, "Grito de guerra", "fuerza", 0, 0.5, 6)
        mostrar(heroe_col, heroe_fila, "+50% fuerza", FW_YELLOW)
    if movimiento == PIEL:
        fw_stats_add(estadisticas, "Piel de piedra", "armadura", 0.4, 0, 5)
        mostrar(heroe_col, heroe_fila, "+40% armadura", fw_rgb(160, 200, 255))


def mover_heroe(dt):
    """Las flechas mueven en la pantalla: hay que pasarlas a columnas y filas."""
    global heroe_col, heroe_fila
    mira = fw_fighter_facing(heroe)
    if fw_fighter_move(heroe) == EMBESTIDA:
        paso = VELOCIDAD_EMBESTIDA * dt
        paso_col = fw_dir_x(mira) * paso
        paso_fila = fw_dir_y(mira) * paso
        heroe_col, heroe_fila = mover(heroe_col, heroe_fila, paso_col, paso_fila)
        return
    if not fw_fighter_is_free(heroe):
        return
    derecha = fw_axis_x()
    abajo = fw_axis_y()
    paso_col = derecha + abajo
    paso_fila = abajo - derecha
    largo = math.hypot(paso_col, paso_fila)
    if largo == 0:
        return
    paso = fw_stats_get(estadisticas, "velocidad") * dt / largo
    heroe_col, heroe_fila = mover(heroe_col, heroe_fila, paso_col * paso, paso_fila * paso)


def apuntar_heroe():
    """Mira hacia el mouse (no se puede girar en medio de un golpe)."""
    if not fw_fighter_is_free(heroe):
        return
    mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y())
    mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y())
    col = fw_iso_col_at(mouse_x, mouse_y)
    fila = fw_iso_row_at(mouse_x, mouse_y)
    fw_fighter_set_facing(heroe, fw_angle_to(heroe_col, heroe_fila, col, fila))


def soltar_botin(col, fila):
    if len(piso) == MAX_PISO or fw_random_pick("60,40") == 0:
        return                                      # 40 % de las veces suelta algo
    piso.append(ObjetoEnElPiso(fw_random_int(0, len(CATALOGO) - 1), col, fila))


def levantar_objetos():
    for objeto in list(piso):
        if fw_distance(heroe_col, heroe_fila, objeto.col, objeto.fila) > 0.6:
            continue
        equipar(objeto.objeto)
        piso.remove(objeto)


def golpear(esqueleto):
    """Pega si corresponde y muestra el resultado."""
    resultado = fw_fighter_hit(heroe, esqueleto.luchador)
    if resultado == FW_HIT_NONE:
        return
    dano = int(fw_fighter_last_damage(esqueleto.luchador) + 0.5)
    mostrar(esqueleto.col, esqueleto.fila, f"{dano}", FW_WHITE)
    if resultado == FW_HIT_STAGGERED or fw_fighter_move(heroe) == TORBELLINO:
        fw_time_freeze(IMPACTO)                     # los golpes fuertes se sienten
    if resultado == FW_HIT_KILLED:
        soltar_botin(esqueleto.col, esqueleto.fila)


def golpes_del_heroe():
    movimiento = fw_fighter_move(heroe)
    for esqueleto in esqueletos:
        if fw_fighter_is_dead(esqueleto.luchador):
            continue
        distancia = fw_distance(heroe_col, heroe_fila, esqueleto.col, esqueleto.fila)
        if movimiento == TORBELLINO and distancia <= ALCANCE_TORBELLINO:
            golpear(esqueleto)                      # para todos lados
        if movimiento != TAJO or distancia > ALCANCE_TAJO:
            continue
        hacia_el = fw_angle_to(heroe_col, heroe_fila, esqueleto.col, esqueleto.fila)
        if abs(fw_angle_difference(fw_fighter_facing(heroe), hacia_el)) <= FRENTE:
            golpear(esqueleto)


def pensar_esqueleto(esqueleto, dt):
    """Se acerca, ataca cada tanto y vuela si lo empujan."""
    luchador = esqueleto.luchador
    empuje_col = fw_fighter_push_x(luchador)
    empuje_fila = fw_fighter_push_y(luchador)
    esqueleto.col, esqueleto.fila = mover(esqueleto.col, esqueleto.fila, empuje_col, empuje_fila)
    if fw_fighter_is_dead(luchador) or fw_fighter_is_dead(heroe):
        return
    hacia_heroe = fw_angle_to(esqueleto.col, esqueleto.fila, heroe_col, heroe_fila)
    distancia = fw_distance(esqueleto.col, esqueleto.fila, heroe_col, heroe_fila)
    esqueleto.pausa -= dt
    if fw_fighter_phase(luchador) == FW_PHASE_ACTIVE and distancia <= ALCANCE_ESQUELETO + 0.3:
        resultado = fw_fighter_hit(luchador, heroe)
        if resultado in (FW_HIT_TAKEN, FW_HIT_STAGGERED):
            dano = int(fw_fighter_last_damage(heroe) + 0.5)
            mostrar(heroe_col, heroe_fila, f"-{dano}", FW_RED)
    if not fw_fighter_is_free(luchador):
        return
    fw_fighter_set_facing(luchador, hacia_heroe)
    if distancia > ALCANCE_ESQUELETO:
        paso = VELOCIDAD_ESQUELETO * dt
        paso_col = fw_dir_x(hacia_heroe) * paso
        paso_fila = fw_dir_y(hacia_heroe) * paso
        esqueleto.col, esqueleto.fila = mover(esqueleto.col, esqueleto.fila, paso_col, paso_fila)
        return
    if esqueleto.pausa > 0:
        return
    fw_fighter_start(luchador, GOLPE_ESQUELETO)
    esqueleto.pausa = fw_random_float(0.8, 1.8)


def separar():
    """Nadie se pisa: cada esqueleto se corre del heroe y de los otros."""
    for uno in esqueletos:
        if fw_fighter_is_dead(uno.luchador):
            continue
        otros = [(heroe_col, heroe_fila)]
        otros += [(otro.col, otro.fila) for otro in esqueletos
                  if otro is not uno and not fw_fighter_is_dead(otro.luchador)]
        for otro_col, otro_fila in otros:
            distancia = fw_distance(uno.col, uno.fila, otro_col, otro_fila)
            if distancia >= SEPARACION or distancia == 0:
                continue
            falta = (SEPARACION - distancia) / 2
            afuera = fw_angle_to(otro_col, otro_fila, uno.col, uno.fila)
            paso_col = fw_dir_x(afuera) * falta
            paso_fila = fw_dir_y(afuera) * falta
            uno.col, uno.fila = mover(uno.col, uno.fila, paso_col, paso_fila)


def oleada_terminada():
    return all(fw_fighter_is_dead(esqueleto.luchador) for esqueleto in esqueletos)


def dibujar_arena():
    fw_clear(FW_BLACK)
    fw_grid_draw(arena)
    for fila in range(LADO_ARENA):
        for col in range(LADO_ARENA):
            if fw_grid_is(arena, col, fila, "#"):
                fw_iso_draw_box(col, fila, 0, 1, 14, fw_rgb(90, 82, 72))
    color_ranura = [fw_rgb(220, 220, 230), fw_rgb(120, 160, 220), fw_rgb(240, 200, 60)]
    for objeto in piso:
        color = color_ranura[CATALOGO[objeto.objeto].ranura]
        fw_iso_draw_box(objeto.col - 0.5, objeto.fila - 0.5, 0, 0.25, 5, color)
    for esqueleto in esqueletos:
        if fw_fighter_is_dead(esqueleto.luchador):
            continue
        color = fw_rgb(215, 208, 190)
        if fw_fighter_phase(esqueleto.luchador) == FW_PHASE_WINDUP:
            avance = fw_fighter_phase_progress(esqueleto.luchador)
            color = fw_color_lerp(color, FW_RED, avance)     # avisa que va a pegar
        fw_iso_draw_box(esqueleto.col - 0.5, esqueleto.fila - 0.5, 0, 0.35, 20, color)

    # el heroe, y si gira, ocho cuchillas alrededor
    color_heroe = fw_rgb(70, 120, 230)
    if fw_stats_time_left(estadisticas, "Piel de piedra") > 0:
        color_heroe = fw_rgb(150, 150, 160)
    fw_iso_draw_box(heroe_col - 0.5, heroe_fila - 0.5, 0, 0.4, 22, color_heroe)
    if fw_fighter_move(heroe) == TORBELLINO and fw_fighter_phase(heroe) == FW_PHASE_ACTIVE:
        giro = fw_fighter_phase_progress(heroe) * 360
        for k in range(8):
            angulo = giro + k * 45
            col = heroe_col + fw_dir_x(angulo) * 1.2 - 0.5
            fila = heroe_fila + fw_dir_y(angulo) * 1.2 - 0.5
            fw_iso_draw_box(col, fila, 8, 0.15, 4, fw_rgb(230, 230, 240))
    fw_popup_draw()                                 # tambien vacia la cola de cajas


def dibujar_habilidades():
    """Las cuatro habilidades: oscuras mientras se recargan."""
    lado = 36
    x = ANCHO_PANTALLA / 2 - 2 * (lado + 4)
    y = ALTO_PANTALLA - lado - 6
    for i in range(len(HABILIDAD)):
        casilla_x = x + i * (lado + 4)
        fw_fill_rect(casilla_x, y, lado, lado, fw_rgb(60, 50, 40))
        falta = fw_fighter_cooldown(heroe, HABILIDAD[i])
        if falta > 0:
            fw_fill_rect(casilla_x, y, lado, lado, fw_rgba(0, 0, 0, 170))
            fw_draw_debug_text(f"{math.ceil(falta)}", casilla_x + 14, y + 16, fw_rgb(200, 200, 200))
        else:
            fw_draw_debug_text(NOMBRE_HABILIDAD[i], casilla_x + 2, y + 16, FW_WHITE)
        fw_draw_debug_text(f"{i + 1}", casilla_x + 2, y + 2, FW_YELLOW)
        fw_draw_rect(casilla_x, y, lado, lado, fw_rgb(150, 130, 100))


def dibujar_panel():
    """Estadisticas, equipo y mejoras activas, a la izquierda."""
    y = 8
    fw_draw_debug_text(f"Oleada {oleada}", 8, y, fw_rgb(230, 210, 160))
    y += 14
    fw_draw_debug_text(f"Vida {fw_fighter_health(heroe):.0f}", 8, y, FW_RED)
    y += 10
    fw_draw_debug_text(f"Fuerza {fw_stats_get(estadisticas, 'fuerza'):.1f}", 8, y, FW_WHITE)
    y += 10
    armadura = fw_stats_get(estadisticas, "armadura") * 100
    fw_draw_debug_text(f"Armadura {armadura:.0f}%", 8, y, FW_WHITE)
    y += 10
    fw_draw_debug_text(f"Velocidad {fw_stats_get(estadisticas, 'velocidad'):.1f}", 8, y, FW_WHITE)
    y += 14
    for i in range(RANURAS):
        nombre = "-"
        if equipado[i] >= 0:
            nombre = CATALOGO[equipado[i]].nombre
        fw_draw_debug_text(f"{NOMBRE_RANURA[i]}: {nombre}", 8, y, fw_rgb(200, 190, 170))
        y += 10
    # las fuentes con tiempo son las mejoras de las habilidades
    y += 4
    for i in range(fw_stats_source_count(estadisticas)):
        fuente = fw_stats_source_name(estadisticas, i)
        falta = fw_stats_time_left(estadisticas, fuente)
        if falta <= 0:
            continue
        fw_draw_debug_text(f"{fuente} {falta:.1f} s", 8, y, FW_YELLOW)
        y += 10


def dibujar_interfaz():
    fw_camera_reset()
    dibujar_panel()
    dibujar_habilidades()
    if fw_fighter_is_dead(heroe):
        final = "CAISTE  -  Enter: otra vez"
        ancho = fw_text_width(FW_NONE, final)
        fw_draw_debug_text(final, (ANCHO_PANTALLA - ancho) / 2, ALTO_PANTALLA / 2 - 4, FW_WHITE)


if not fw_init("35 - Equipo y habilidades", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX)
fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA)       # el mismo rombo que la grilla
fw_random_randomize()
preparar_movimientos()
preparar_arena()
empezar()

while fw_frame():
    dt = fw_delta()

    # camara: la arena entera, corrida a la derecha (a la izquierda va el panel)
    centro_x = fw_iso_to_world_x(LADO_ARENA / 2, LADO_ARENA / 2, 0)
    centro_y = fw_iso_to_world_y(LADO_ARENA / 2, LADO_ARENA / 2, 0)
    fw_camera_set(centro_x - 40, centro_y + 6, 0.9, 0)

    # entrada
    if fw_was_key_pressed(FW_KEY_ENTER):
        empezar()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if not fw_fighter_is_dead(heroe):
        apuntar_heroe()
        if fw_was_mouse_pressed(FW_MOUSE_LEFT):
            fw_fighter_start(heroe, TAJO)
        if fw_was_key_pressed(FW_KEY_1):
            usar_habilidad(0)
        if fw_was_key_pressed(FW_KEY_2):
            usar_habilidad(1)
        if fw_was_key_pressed(FW_KEY_3):
            usar_habilidad(2)
        if fw_was_key_pressed(FW_KEY_4):
            usar_habilidad(3)

    # logica
    aplicar_estadisticas()
    if not fw_fighter_is_dead(heroe):
        mover_heroe(dt)
    for esqueleto in esqueletos:
        pensar_esqueleto(esqueleto, dt)
    separar()
    fw_fighter_set_position(heroe, heroe_col, heroe_fila)
    for esqueleto in esqueletos:
        fw_fighter_set_position(esqueleto.luchador, esqueleto.col, esqueleto.fila)
    golpes_del_heroe()
    levantar_objetos()
    if oleada_terminada():
        nueva_oleada()

    # dibujo
    dibujar_arena()

    # interfaz
    dibujar_interfaz()

fw_shutdown()
