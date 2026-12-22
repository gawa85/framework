"""Ejemplo 34 - Duelo en la cripta (combate de accion)

Un duelo contra el Centinela de ceniza en una cripta isometrica. Cada
ataque suyo se ve venir (se ilumina) y se contrarresta distinto.

  WASD / flechas     moverse
  Mouse              hacia donde mira
  Click izquierdo    tajo
  R                  golpe especial (lento, rompe el equilibrio)
  Click derecho      guardia (mantener)
  Q                  desviar (parry) justo antes del golpe
  Espacio            rodar (no te toca nada)
  F                  saltar (los barridos pasan por abajo)
  E                  bola de fuego (gasta mana)
  1                  tomar un frasco de vida
  Enter              empezar de nuevo

Tajo amarillo: se desvia o se bloquea. Mazazo rojo: no se bloquea, hay que
rodar. Barrido azul: se salta. La espalda del Centinela es su punto debil
y, aturdido (desviado o sin equilibrio), recibe golpes criticos.

Novedades: fw_move_set, fw_move_set_cost, fw_move_set_damage,
fw_move_set_low, fw_move_set_unblockable, fw_fighter_create,
fw_fighter_free, fw_fighter_set_position, fw_fighter_set_facing,
fw_fighter_facing, fw_fighter_set_resource, fw_fighter_resource,
fw_fighter_resource_max, fw_fighter_start, fw_fighter_phase,
fw_fighter_move, fw_fighter_phase_progress, fw_fighter_entered,
fw_fighter_is_free, fw_fighter_set_blocking, fw_fighter_is_blocking,
fw_fighter_set_guard, fw_fighter_set_weak_spot, fw_fighter_set_stagger,
fw_fighter_hit, fw_fighter_damage, fw_fighter_last_damage,
fw_fighter_last_multiplier, fw_fighter_health, fw_fighter_max_health,
fw_fighter_heal, fw_fighter_is_dead, fw_angle_difference, fw_rotate_towards.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA, ALTO_PANTALLA = 480, 270    # pantalla logica
ANCHO_CASILLA, ALTO_CASILLA = 32, 16        # pixeles del rombo
LADO_ARENA = 14             # casillas, con la pared del borde
VELOCIDAD_HEROE = 3.2       # casillas por segundo
VELOCIDAD_RODANDO = 7.0
VELOCIDAD_JEFE = 1.5
GIRO_JEFE = 110             # grados por segundo: por eso se le llega a la espalda
ALCANCE_HEROE = 1.5         # casillas
ALCANCE_JEFE = 1.8
FRENTE = 70                 # grados a cada lado: lo que alcanza un golpe
SEPARACION = 0.9            # casillas: no se pisan
FRASCOS = 3
CURA_FRASCO = 45
MAX_BOLAS = 8
VELOCIDAD_BOLA = 6.0
DANO_BOLA = 25
ALTO_SALTO = 18             # pixeles

# Movimientos: el numero es del juego, de 0 a 63
TAJO, ESPECIAL, RODAR, DESVIAR, SALTAR, HECHIZO = range(6)     # del heroe
JEFE_TAJO, JEFE_MAZAZO, JEFE_BARRIDO = range(6, 9)              # del Centinela


class Bola:
    def __init__(self, col, fila, paso_col, paso_fila):
        self.col = col
        self.fila = fila
        self.paso_col = paso_col        # casillas por segundo
        self.paso_fila = paso_fila


arena = 0
heroe = 0
jefe = 0
heroe_col = heroe_fila = 0.0
jefe_col = jefe_fila = 0.0
rodar_col = rodar_fila = 0.0    # hacia donde rueda
pausa_jefe = 0.0                # segundos hasta su proximo ataque
frascos_quedan = 0
bolas = []


def preparar_movimientos():
    #                      tipo                 prepara activo recupera (segundos)
    fw_move_set(TAJO,      FW_MOVE_ATTACK,      0.12, 0.12, 0.30)
    fw_move_set(ESPECIAL,  FW_MOVE_ATTACK,      0.45, 0.15, 0.50)
    fw_move_set(RODAR,     FW_MOVE_DODGE,       0.00, 0.35, 0.15)
    fw_move_set(DESVIAR,   FW_MOVE_PARRY,       0.05, 0.20, 0.40)
    fw_move_set(SALTAR,    FW_MOVE_JUMP,        0.05, 0.45, 0.10)
    fw_move_set(HECHIZO,   FW_MOVE_CAST,        0.30, 0.05, 0.30)
    fw_move_set_cost(TAJO, FW_RES_STAMINA, 18)
    fw_move_set_cost(ESPECIAL, FW_RES_STAMINA, 40)
    fw_move_set_cost(RODAR, FW_RES_STAMINA, 20)
    fw_move_set_cost(DESVIAR, FW_RES_STAMINA, 10)
    fw_move_set_cost(SALTAR, FW_RES_STAMINA, 15)
    fw_move_set_cost(HECHIZO, FW_RES_MANA, 30)
    fw_move_set_damage(TAJO, 12, 15)               # dano y dano al equilibrio
    fw_move_set_damage(ESPECIAL, 30, 45)

    fw_move_set(JEFE_TAJO,    FW_MOVE_ATTACK, 0.60, 0.15, 0.60)
    fw_move_set(JEFE_MAZAZO,  FW_MOVE_ATTACK, 1.00, 0.20, 0.90)
    fw_move_set(JEFE_BARRIDO, FW_MOVE_ATTACK, 0.70, 0.25, 0.70)
    fw_move_set_damage(JEFE_TAJO, 18, 20)
    fw_move_set_damage(JEFE_MAZAZO, 35, 40)
    fw_move_set_damage(JEFE_BARRIDO, 22, 20)
    fw_move_set_unblockable(JEFE_MAZAZO, FW_TRUE)
    fw_move_set_low(JEFE_BARRIDO, FW_TRUE)


def preparar_arena():
    """Una sala cuadrada con cuatro columnas."""
    global arena
    arena = fw_grid_create(LADO_ARENA, LADO_ARENA, ord("#"))
    fw_grid_set_shape(arena, FW_GRID_ISO)
    fw_grid_set_cell_size(arena, ANCHO_CASILLA, ALTO_CASILLA)
    fw_grid_fill_area(arena, 1, 1, LADO_ARENA - 2, LADO_ARENA - 2, ord("."))
    fw_grid_set(arena, 4, 4, ord("#"))
    fw_grid_set(arena, 9, 4, ord("#"))
    fw_grid_set(arena, 4, 9, ord("#"))
    fw_grid_set(arena, 9, 9, ord("#"))
    fw_grid_set_color(arena, ".", fw_rgb(62, 58, 66))
    fw_grid_set_color(arena, "#", fw_rgb(30, 28, 34))


def empezar_duelo():
    global heroe, jefe, heroe_col, heroe_fila, jefe_col, jefe_fila, pausa_jefe, frascos_quedan
    if heroe:
        fw_fighter_free(heroe)
        fw_fighter_free(jefe)
    heroe = fw_fighter_create(100)
    fw_fighter_set_resource(heroe, FW_RES_STAMINA, 100, 45, 0.5)    # max, por segundo, espera
    fw_fighter_set_resource(heroe, FW_RES_MANA, 100, 6, 1)
    fw_fighter_set_resource(heroe, FW_RES_POISE, 30, 20, 1)
    fw_fighter_set_stagger(heroe, 0.8, 1.5)
    fw_fighter_set_guard(heroe, 140, 0.15)        # arco de la guardia y cuanto dano pasa

    jefe = fw_fighter_create(300)
    fw_fighter_set_resource(jefe, FW_RES_POISE, 100, 15, 2)
    fw_fighter_set_stagger(jefe, 2.0, 3.0)        # aturdido 2 s, golpes por 3
    fw_fighter_set_weak_spot(jefe, 180, 100, 2)   # la espalda: dano doble

    heroe_col = 3.0
    heroe_fila = 10.0
    jefe_col = 9.5
    jefe_fila = 3.5
    fw_fighter_set_facing(jefe, fw_angle_to(jefe_col, jefe_fila, heroe_col, heroe_fila))
    pausa_jefe = 1.5
    frascos_quedan = FRASCOS
    bolas.clear()


def mostrar(col, fila, texto, color, escala):
    """Los numeros y avisos salen arriba de quien recibe."""
    x = fw_iso_to_world_x(col, fila, 0)
    y = fw_iso_to_world_y(col, fila, 34)
    fw_popup_add_ex(x, y, texto, color, escala)


def avisar(resultado, quien, col, fila):
    """Que paso con un golpe, en pantalla."""
    dano = int(fw_fighter_last_damage(quien) + 0.5)
    color = FW_RED if quien == heroe else FW_WHITE
    if resultado == FW_HIT_DODGED:
        mostrar(col, fila, "esquivado", fw_rgb(170, 170, 190), 1)
    elif resultado == FW_HIT_PARRIED:
        mostrar(col, fila, "desviado!", FW_YELLOW, 1.5)
        fw_camera_shake(3, 0.15)
    elif resultado == FW_HIT_BLOCKED:
        mostrar(col, fila, f"bloqueado {dano}", fw_rgb(140, 190, 255), 1)
    elif resultado in (FW_HIT_TAKEN, FW_HIT_STAGGERED, FW_HIT_KILLED):
        texto = f"{dano}"
        if fw_fighter_last_multiplier(quien) > 1:
            texto = f"{dano} critico!"
            color = fw_rgb(255, 150, 40)
        mostrar(col, fila, texto, color, 1 if resultado == FW_HIT_TAKEN else 1.5)
        if resultado == FW_HIT_STAGGERED:
            mostrar(col, fila - 0.6, "aturdido", fw_rgb(200, 200, 255), 1)
        fw_camera_shake(2 if resultado == FW_HIT_TAKEN else 5, 0.2)


def mover(col, fila, paso_col, paso_fila):
    """Mueve si la casilla de destino es piso: primero en columnas, despues en filas."""
    if fw_grid_is(arena, math.floor(col + paso_col), math.floor(fila), "."):
        col += paso_col
    if fw_grid_is(arena, math.floor(col), math.floor(fila + paso_fila), "."):
        fila += paso_fila
    return col, fila


def mover_heroe(dt):
    """Las flechas mueven en la pantalla: hay que pasarlas a columnas y filas."""
    global heroe_col, heroe_fila, rodar_col, rodar_fila
    derecha = fw_axis_x()
    abajo = fw_axis_y()
    paso_col = derecha + abajo
    paso_fila = abajo - derecha
    largo = math.hypot(paso_col, paso_fila)
    if largo > 0:
        paso_col /= largo
        paso_fila /= largo
    if fw_fighter_move(heroe) == RODAR:
        paso = VELOCIDAD_RODANDO * dt
        heroe_col, heroe_fila = mover(heroe_col, heroe_fila, rodar_col * paso, rodar_fila * paso)
        return
    velocidad = VELOCIDAD_HEROE
    if fw_fighter_is_blocking(heroe):
        velocidad = VELOCIDAD_HEROE / 2           # con la guardia, despacio
    elif not fw_fighter_is_free(heroe):
        return
    heroe_col, heroe_fila = mover(heroe_col, heroe_fila, paso_col * velocidad * dt,
                                  paso_fila * velocidad * dt)

    # para rodar: hacia donde camina o, quieto, hacia donde mira
    if largo > 0:
        rodar_col = paso_col
        rodar_fila = paso_fila
    else:
        rodar_col = fw_dir_x(fw_fighter_facing(heroe))
        rodar_fila = fw_dir_y(fw_fighter_facing(heroe))


def apuntar_heroe():
    """Mira hacia el mouse (no se puede girar en medio de un golpe)."""
    if not fw_fighter_is_free(heroe):
        return
    mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y())
    mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y())
    col = fw_iso_col_at(mouse_x, mouse_y)
    fila = fw_iso_row_at(mouse_x, mouse_y)
    fw_fighter_set_facing(heroe, fw_angle_to(heroe_col, heroe_fila, col, fila))


def tomar_frasco():
    global frascos_quedan
    if frascos_quedan == 0 or not fw_fighter_is_free(heroe):
        return
    frascos_quedan -= 1
    fw_fighter_heal(heroe, CURA_FRASCO)
    mostrar(heroe_col, heroe_fila, "+45", fw_rgb(90, 230, 110), 1)


def acciones_del_heroe():
    if fw_was_mouse_pressed(FW_MOUSE_LEFT):
        fw_fighter_start(heroe, TAJO)
    if fw_was_key_pressed(FW_KEY_R):
        fw_fighter_start(heroe, ESPECIAL)
    if fw_was_key_pressed(FW_KEY_Q):
        fw_fighter_start(heroe, DESVIAR)
    if fw_was_key_pressed(FW_KEY_SPACE):
        fw_fighter_start(heroe, RODAR)
    if fw_was_key_pressed(FW_KEY_F):
        fw_fighter_start(heroe, SALTAR)
    if fw_was_key_pressed(FW_KEY_E):
        fw_fighter_start(heroe, HECHIZO)
    if fw_was_key_pressed(FW_KEY_1):
        tomar_frasco()
    fw_fighter_set_blocking(heroe, fw_is_mouse_down(FW_MOUSE_RIGHT))


def alcanza(col, fila, atacante, otro_col, otro_fila, alcance):
    """El otro esta cerca y adelante (dentro del arco del golpe)."""
    if fw_distance(col, fila, otro_col, otro_fila) > alcance:
        return False
    hacia_el = fw_angle_to(col, fila, otro_col, otro_fila)
    desvio = fw_angle_difference(fw_fighter_facing(atacante), hacia_el)
    return abs(desvio) <= FRENTE


def lanzar_bola():
    if len(bolas) == MAX_BOLAS:
        return
    mira = fw_fighter_facing(heroe)
    col = heroe_col + fw_dir_x(mira) * 0.5
    fila = heroe_fila + fw_dir_y(mira) * 0.5
    bolas.append(Bola(col, fila, fw_dir_x(mira) * VELOCIDAD_BOLA, fw_dir_y(mira) * VELOCIDAD_BOLA))


def golpes_del_heroe():
    if fw_fighter_entered(heroe, FW_PHASE_ACTIVE) and fw_fighter_move(heroe) == HECHIZO:
        lanzar_bola()
    if not alcanza(heroe_col, heroe_fila, heroe, jefe_col, jefe_fila, ALCANCE_HEROE):
        return
    resultado = fw_fighter_hit(heroe, jefe)     # nada si no esta pegando o ya le pego
    avisar(resultado, jefe, jefe_col, jefe_fila)


def mover_bolas(dt):
    for bola in list(bolas):
        bola.col += bola.paso_col * dt
        bola.fila += bola.paso_fila * dt
        if not fw_grid_is(arena, math.floor(bola.col), math.floor(bola.fila), "."):
            bolas.remove(bola)                    # choco con una pared
            continue
        if fw_distance(bola.col, bola.fila, jefe_col, jefe_fila) < 0.6:
            resultado = fw_fighter_damage(jefe, bola.col, bola.fila, DANO_BOLA, 30, FW_FALSE)
            avisar(resultado, jefe, jefe_col, jefe_fila)
            bolas.remove(bola)


def pensar_jefe(dt):
    """Gira de a poco hacia el heroe, se acerca y ataca cada tanto."""
    global pausa_jefe, jefe_col, jefe_fila
    if fw_fighter_is_dead(jefe) or fw_fighter_is_dead(heroe):
        return
    hacia_heroe = fw_angle_to(jefe_col, jefe_fila, heroe_col, heroe_fila)
    fase = fw_fighter_phase(jefe)
    if fase == FW_PHASE_NONE or fase == FW_PHASE_WINDUP:
        mira = fw_rotate_towards(fw_fighter_facing(jefe), hacia_heroe, GIRO_JEFE * dt)
        fw_fighter_set_facing(jefe, mira)
    pausa_jefe -= dt
    if not fw_fighter_is_free(jefe):
        return
    distancia = fw_distance(jefe_col, jefe_fila, heroe_col, heroe_fila)
    if distancia > ALCANCE_JEFE - 0.3:
        paso = VELOCIDAD_JEFE * dt
        jefe_col, jefe_fila = mover(jefe_col, jefe_fila, fw_dir_x(hacia_heroe) * paso,
                                    fw_dir_y(hacia_heroe) * paso)
        return
    if pausa_jefe > 0:
        return
    ataque = fw_random_pick("50,25,25")         # tajo, mazazo, barrido
    fw_fighter_start(jefe, JEFE_TAJO + ataque)
    pausa_jefe = fw_random_float(0.3, 1.2)


def golpes_del_jefe():
    if not alcanza(jefe_col, jefe_fila, jefe, heroe_col, heroe_fila, ALCANCE_JEFE):
        return
    resultado = fw_fighter_hit(jefe, heroe)
    avisar(resultado, heroe, heroe_col, heroe_fila)
    if resultado == FW_HIT_PARRIED:
        avisar(resultado, jefe, jefe_col, jefe_fila)


def separar():
    """No se pisan: el heroe se corre."""
    global heroe_col, heroe_fila
    distancia = fw_distance(heroe_col, heroe_fila, jefe_col, jefe_fila)
    if distancia >= SEPARACION or distancia == 0:
        return
    falta = SEPARACION - distancia
    hacia_afuera = fw_angle_to(jefe_col, jefe_fila, heroe_col, heroe_fila)
    heroe_col, heroe_fila = mover(heroe_col, heroe_fila, fw_dir_x(hacia_afuera) * falta,
                                  fw_dir_y(hacia_afuera) * falta)


def color_del_jefe():
    """El color del Centinela avisa que ataque prepara."""
    normal = fw_rgb(120, 40, 40)
    fase = fw_fighter_phase(jefe)
    if fw_fighter_is_dead(jefe):
        return fw_rgb(50, 45, 45)
    if fase == FW_PHASE_STAGGER:
        return fw_rgb(130, 130, 170)
    if fase != FW_PHASE_WINDUP:
        return normal
    aviso = FW_YELLOW
    if fw_fighter_move(jefe) == JEFE_MAZAZO:
        aviso = FW_RED
    if fw_fighter_move(jefe) == JEFE_BARRIDO:
        aviso = fw_rgb(70, 140, 255)
    return fw_color_lerp(normal, aviso, fw_fighter_phase_progress(jefe))


def dibujar_arma(col, fila, luchador, z, color):
    """El arma (o el escudo) delante del luchador."""
    mira = fw_fighter_facing(luchador)
    distancia = 0.35
    if fw_fighter_phase(luchador) == FW_PHASE_ACTIVE:
        distancia = 0.7                           # estocada
    arma_col = col + fw_dir_x(mira) * distancia - 0.5
    arma_fila = fila + fw_dir_y(mira) * distancia - 0.5
    fw_iso_draw_box(arma_col, arma_fila, z + 8, 0.18, 6, color)


def dibujar_duelo():
    fw_clear(FW_BLACK)
    fw_grid_draw(arena)
    for fila in range(LADO_ARENA):
        for col in range(LADO_ARENA):
            if fw_grid_is(arena, col, fila, "#"):
                fw_iso_draw_box(col, fila, 0, 1, 14, fw_rgb(84, 76, 90))

    # el heroe salta con una curva: arriba a la mitad del salto
    z = 0
    if fw_fighter_move(heroe) == SALTAR and fw_fighter_phase(heroe) == FW_PHASE_ACTIVE:
        z = math.sin(fw_fighter_phase_progress(heroe) * math.pi) * ALTO_SALTO
    color_heroe = fw_rgb(70, 120, 230)
    if fw_fighter_move(heroe) == RODAR:
        color_heroe = fw_rgb(140, 170, 240)
    if fw_fighter_phase(heroe) == FW_PHASE_STAGGER:
        color_heroe = fw_rgb(130, 130, 170)
    if fw_fighter_is_dead(heroe):
        color_heroe = fw_rgb(40, 50, 80)
    # las cajas se dibujan desde el centro de la casilla: se corre media
    fw_iso_draw_box(heroe_col - 0.5, heroe_fila - 0.5, z, 0.4, 22, color_heroe)
    color_arma = fw_rgb(210, 210, 220)
    if fw_fighter_is_blocking(heroe) or fw_fighter_move(heroe) == DESVIAR:
        color_arma = fw_rgb(120, 200, 255)        # el escudo levantado
    dibujar_arma(heroe_col, heroe_fila, heroe, z, color_arma)

    fw_iso_draw_box(jefe_col - 0.5, jefe_fila - 0.5, 0, 0.7, 36, color_del_jefe())
    dibujar_arma(jefe_col, jefe_fila, jefe, 12, fw_rgb(90, 80, 70))

    for bola in bolas:
        fw_iso_draw_box(bola.col - 0.5, bola.fila - 0.5, 10, 0.2, 6, fw_rgb(255, 140, 40))
    fw_popup_draw()                               # tambien vacia la cola de cajas


def dibujar_orbe(centro_x, valor, maximo, color):
    """Un circulo lleno hasta la altura del valor: se recorta con fw_clip_set."""
    radio = 24
    centro_y = ALTO_PANTALLA - 30
    alto_lleno = int(2 * radio * valor / maximo)
    fw_fill_circle(centro_x, centro_y, radio, fw_color_lerp(color, FW_BLACK, 0.8))
    fw_clip_set(centro_x - radio, centro_y + radio - alto_lleno, 2 * radio, alto_lleno)
    fw_fill_circle(centro_x, centro_y, radio, color)
    fw_clip_reset()
    fw_draw_circle(centro_x, centro_y, radio, fw_rgb(150, 130, 100))


def dibujar_barra(x, y, ancho, valor, maximo, color):
    fw_fill_rect(x, y, ancho, 5, fw_rgb(30, 30, 30))
    fw_fill_rect(x, y, ancho * valor / maximo, 5, color)


def dibujar_interfaz():
    fw_camera_reset()
    dibujar_orbe(32, fw_fighter_health(heroe), fw_fighter_max_health(heroe), fw_rgb(200, 30, 40))
    mana = fw_fighter_resource(heroe, FW_RES_MANA)
    mana_maximo = fw_fighter_resource_max(heroe, FW_RES_MANA)
    dibujar_orbe(ANCHO_PANTALLA - 32, mana, mana_maximo, fw_rgb(40, 70, 210))

    aguante = fw_fighter_resource(heroe, FW_RES_STAMINA)
    aguante_maximo = fw_fighter_resource_max(heroe, FW_RES_STAMINA)
    dibujar_barra(ANCHO_PANTALLA / 2 - 80, ALTO_PANTALLA - 18, 160, aguante, aguante_maximo,
                  fw_rgb(80, 200, 90))
    texto = f"Frascos {frascos_quedan} (1)"
    fw_draw_debug_text(texto, ANCHO_PANTALLA / 2 - 56, ALTO_PANTALLA - 32, FW_WHITE)

    fw_draw_debug_text("Centinela de ceniza", ANCHO_PANTALLA / 2 - 76, 8, fw_rgb(230, 210, 160))
    dibujar_barra(ANCHO_PANTALLA / 2 - 100, 20, 200, fw_fighter_health(jefe),
                  fw_fighter_max_health(jefe), fw_rgb(190, 40, 40))
    fw_draw_debug_text("amarillo: Q o guardia   rojo: rodar   azul: saltar", 44, 32,
                       fw_rgb(150, 150, 160))

    final = None
    if fw_fighter_is_dead(jefe):
        final = "VICTORIA  -  Enter: otra vez"
    if fw_fighter_is_dead(heroe):
        final = "MORISTE  -  Enter: otra vez"
    if final:
        ancho = fw_text_width(FW_NONE, final)
        fw_draw_debug_text(final, (ANCHO_PANTALLA - ancho) / 2, ALTO_PANTALLA / 2 - 4, FW_WHITE)


if not fw_init("34 - Duelo en la cripta", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0):
    sys.exit(1)
fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX)
fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA)       # el mismo rombo que la grilla
fw_random_randomize()
preparar_movimientos()
preparar_arena()
empezar_duelo()

while fw_frame():
    dt = fw_delta()

    # camara: la arena entera, centrada (antes de leer el mouse)
    centro_x = fw_iso_to_world_x(LADO_ARENA / 2, LADO_ARENA / 2, 0)
    centro_y = fw_iso_to_world_y(LADO_ARENA / 2, LADO_ARENA / 2, 0)
    fw_camera_set(centro_x, centro_y + 10, 1, 0)

    # entrada
    if fw_was_key_pressed(FW_KEY_ENTER):
        empezar_duelo()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if not fw_fighter_is_dead(heroe):
        apuntar_heroe()
        acciones_del_heroe()

    # logica
    if not fw_fighter_is_dead(heroe):
        mover_heroe(dt)
    pensar_jefe(dt)
    separar()
    fw_fighter_set_position(heroe, heroe_col, heroe_fila)
    fw_fighter_set_position(jefe, jefe_col, jefe_fila)
    golpes_del_heroe()
    golpes_del_jefe()
    mover_bolas(dt)

    # dibujo
    dibujar_duelo()

    # interfaz
    dibujar_interfaz()

fw_shutdown()
