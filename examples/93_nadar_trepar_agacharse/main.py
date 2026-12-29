"""Ejemplo 93 - Nadar, trepar, agacharse

Un explorador en un patio con un estanque hondo, un puente, una
enredadera y unos muretes. Donde esta decide la postura: en el agua nada
(lento, gasta aguante), en la enredadera trepa, y en el piso puede
agacharse. Cada postura deja hacer distintas cosas: nadando o trepando no
se usa el mandoble ni el arco, si la daga o la magia. Un arquero tira cada
dos segundos: agachado detras de un murete, la flecha pega en el murete.
Lo que uno lleva pesa, y depende del terreno: con cuero se nada comodo, con
cota de malla con esfuerzo (y en el cieno espeso no), con placas uno se
hunde. Las placas trepan con esfuerzo la enredadera y comodas la ladera de
roca. El barro frena. Quieto en el agua tambien se cansa: sin aguante, uno
se hunde y vuelve a la orilla.

  Flechas    caminar (un paso por casilla)
  C          agacharse / pararse
  1 2 3 4    daga, mandoble, arco, magia
  A          cambiar la armadura (ninguna, cuero, cota, placas)
  Espacio    usar el arma
  Esc        salir

Novedades: fw_stance_create, fw_stance_free, fw_stance_set_terrain,
fw_stance_terrain, fw_stance_set_cover, fw_stance_set_speed,
fw_stance_set_stamina, fw_stance_set_allowed, fw_stance_speed,
fw_stance_stamina, fw_stance_allowed, fw_stance_allows, fw_stance_at,
fw_stance_covered, fw_stance_set_max_load, fw_stance_max_load,
fw_stance_set_load_effect, fw_stance_load_level, fw_stance_can_carry,
fw_stance_speed_loaded, fw_stance_stamina_loaded, fw_stance_set_ease,
fw_stance_ease, fw_stance_ease_at.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180
ZOOM = 4
LADO = 16               # pixeles de una casilla
CUADROS_PASO = 8        # cuadros que tarda un paso de pie
AGUANTE_MAXIMO = 60
CADA_FLECHA = 120       # cuadros entre flecha y flecha
SE_VE_FLECHA = 12       # cuadros que se ve la flecha
SE_VE_AVISO = 60        # cuadros que se ve lo que paso
CADA_BRAZADA = 30       # cuadros entre brazada y brazada, quieto en el agua

# '#' pared, '~' agua honda, 'o' cieno, '-' puente, '%' enredadera, '^' ladera de roca,
# ',' barro, '=' murete, 'A' el arquero
PATIO = (
    "####################\n"
    "#.....^%%..........#\n"
    "#.....^%%..~~~~~...#\n"
    "#..=..^%%..~~~~~...#\n"
    "#..=.......~~-~~...#\n"
    "#..........~~-~~.A.#\n"
    "#......=...~~-~~...#\n"
    "#......,,,.ooooo...#\n"
    "#......,,,.........#\n"
    "####################\n")

NOMBRE_POSTURA = ["de pie", "agachado", "nadando", "trepando"]
NOMBRE_ARMA = ["daga", "mandoble", "arco", "magia"]
USA_ARMA = [FW_CAN_ONE_HAND, FW_CAN_TWO_HANDS, FW_CAN_BOW, FW_CAN_CAST]
PESO_ARMA = [1, 3, 1, 1]                    # kilos
NOMBRE_ARMADURA = ["sin armadura", "cuero", "cota", "placas"]
PESO_ARMADURA = [0, 4, 10, 25]

patio = 0               # el mapa
reglas = 0              # que postura da cada casilla y que deja hacer
col = 4                 # donde esta el explorador
fila = 8
agachado = 0            # pidio agacharse (1) o no (0)
espera = 0              # cuadros que faltan para poder dar otro paso
aguante = AGUANTE_MAXIMO
arma = 0                # indice en NOMBRE_ARMA
armadura = 1            # indice en NOMBRE_ARMADURA
cuadro = 0              # cuadros desde que empezo
flecha = 0              # cuadros que le quedan a la flecha en pantalla
flecha_col = 0          # donde pego la flecha
flecha_fila = 0
aviso_tiempo = 0        # cuadros que le quedan al aviso
aviso = ""              # lo ultimo que paso
golpes = 0              # flechas que le pegaron
orilla_col = 4          # la ultima casilla seca que piso
orilla_fila = 8


def preparar_reglas():
    global reglas
    reglas = fw_stance_create()
    fw_stance_set_terrain(reglas, "~o", FW_STANCE_SWIM)
    fw_stance_set_terrain(reglas, "%^", FW_STANCE_CLIMB)
    fw_stance_set_ease(reglas, "o", 0.6)                 # cieno: espeso, sostiene menos
    fw_stance_set_ease(reglas, ",", 0.6)                 # barro: frena
    fw_stance_set_ease(reglas, "^", 1.6)                 # ladera: mas facil que la enredadera
    fw_stance_set_cover(reglas, "=")
    fw_stance_set_stamina(reglas, FW_STANCE_SWIM, 4)      # puntos por paso, en este ejemplo
    fw_stance_set_stamina(reglas, FW_STANCE_CLIMB, 3)


def postura():
    return fw_stance_at(reglas, patio, col, fila, agachado)


def carga():
    """Los kilos que lleva encima"""
    return PESO_ARMADURA[armadura] + PESO_ARMA[arma]


def avisar(texto):
    global aviso, aviso_tiempo
    aviso = texto
    aviso_tiempo = SE_VE_AVISO


def hundirse():
    """Sin aguante en el agua: se hunde y sale como puede a la orilla"""
    global col, fila, aguante
    col = orilla_col
    fila = orilla_fila
    aguante = 0
    avisar("Te hundiste: volves a la orilla")


def caminar(dc, df):
    """Un paso hacia (dc, df) si se puede pisar y alcanza el aguante"""
    global aguante, col, fila, espera, orilla_col, orilla_fila
    destino_col = col + dc
    destino_fila = fila + df
    if fw_grid_is(patio, destino_col, destino_fila, "#=A"):
        return
    destino = fw_stance_at(reglas, patio, destino_col, destino_fila, agachado)
    facil = fw_stance_ease_at(reglas, patio, destino_col, destino_fila)
    esfuerzo = fw_stance_load_level(reglas, destino, carga(), facil)
    if esfuerzo == FW_LOAD_TOO_MUCH:
        if destino == FW_STANCE_SWIM:
            avisar(f"Con {NOMBRE_ARMADURA[armadura]} te hundis")
        else:
            avisar(f"Con {NOMBRE_ARMADURA[armadura]} no se trepa")
        return
    gasto = int(fw_stance_stamina_loaded(reglas, destino, carga(), facil))
    if gasto > aguante:
        if postura() == FW_STANCE_SWIM:
            hundirse()
        else:
            avisar("Sin aguante: hay que descansar")
        return
    if esfuerzo == FW_LOAD_STRAIN:
        avisar("Con este peso cuesta")
    aguante -= gasto
    col = destino_col
    fila = destino_fila
    if destino <= FW_STANCE_CROUCH:
        orilla_col = col
        orilla_fila = fila
    espera = int(CUADROS_PASO / fw_stance_speed_loaded(reglas, destino, carga(), facil))


def usar_arma():
    if fw_stance_allows(reglas, postura(), USA_ARMA[arma]):
        texto = f"Usa {NOMBRE_ARMA[arma]} {NOMBRE_POSTURA[postura()]}"
    else:
        texto = f"No se puede usar {NOMBRE_ARMA[arma]} {NOMBRE_POSTURA[postura()]}"
    avisar(texto)


def cambiar_armadura():
    """Nadando o trepando no hay como sacarse ni ponerse nada"""
    global armadura
    if postura() >= FW_STANCE_SWIM:
        avisar("Asi no se cambia la armadura")
        return
    armadura = (armadura + 1) % 4


def teclas():
    global agachado, arma
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()
    if fw_was_key_pressed(FW_KEY_C):      agachado = 1 - agachado
    if fw_was_key_pressed(FW_KEY_1):      arma = 0
    if fw_was_key_pressed(FW_KEY_2):      arma = 1
    if fw_was_key_pressed(FW_KEY_3):      arma = 2
    if fw_was_key_pressed(FW_KEY_4):      arma = 3
    if fw_was_key_pressed(FW_KEY_A):      cambiar_armadura()
    if fw_was_key_pressed(FW_KEY_SPACE):  usar_arma()
    if espera > 0:
        return
    if fw_is_key_down(FW_KEY_LEFT):       caminar(-1, 0)
    elif fw_is_key_down(FW_KEY_RIGHT):    caminar(1, 0)
    elif fw_is_key_down(FW_KEY_UP):       caminar(0, -1)
    elif fw_is_key_down(FW_KEY_DOWN):     caminar(0, 1)


def tirar_flecha():
    """El arquero tira: si el explorador esta tapado, pega en el murete"""
    global flecha, flecha_col, flecha_fila, golpes
    arquero_col = fw_grid_find_col(patio, "A")
    arquero_fila = fw_grid_find_row(patio, "A")
    flecha = SE_VE_FLECHA
    flecha_col = col
    flecha_fila = fila
    if fw_stance_covered(reglas, patio, col, fila, arquero_col, arquero_fila, agachado):
        avisar("La flecha pega en el murete")
        return
    golpes += 1
    avisar("La flecha te alcanza")


def actualizar():
    global cuadro, espera, aguante, flecha, aviso_tiempo
    cuadro += 1
    if espera > 0:
        espera -= 1
    if postura() <= FW_STANCE_CROUCH and aguante < AGUANTE_MAXIMO and cuadro % 4 == 0:
        aguante += 1                                # en el piso se recupera
    if postura() == FW_STANCE_SWIM and espera == 0 and cuadro % CADA_BRAZADA == 0:
        facil = fw_stance_ease_at(reglas, patio, col, fila)
        aguante -= int(fw_stance_stamina_loaded(reglas, FW_STANCE_SWIM, carga(), facil)) // 2
        if aguante <= 0:
            hundirse()                              # quieto en el agua tambien cansa
    if cuadro % CADA_FLECHA == 0:
        tirar_flecha()
    if flecha > 0:
        flecha -= 1
    if aviso_tiempo > 0:
        aviso_tiempo -= 1


def color_de(casilla):
    if casilla == ord("#"): return fw_rgb(60, 56, 64)
    if casilla == ord("~"): return fw_rgb(30, 60, 110)
    if casilla == ord("o"): return fw_rgb(50, 60, 40)
    if casilla == ord("^"): return fw_rgb(90, 84, 70)
    if casilla == ord(","): return fw_rgb(60, 48, 34)
    if casilla == ord("-"): return fw_rgb(110, 80, 50)
    if casilla == ord("%"): return fw_rgb(40, 100, 50)
    if casilla == ord("="): return fw_rgb(120, 112, 100)
    return fw_rgb(34, 34, 40)


def dibujar_patio():
    for f in range(fw_grid_rows(patio)):
        for c in range(fw_grid_cols(patio)):
            fw_fill_rect(c * LADO, f * LADO, LADO, LADO, color_de(fw_grid_get(patio, c, f)))
    arquero_col = fw_grid_find_col(patio, "A")
    arquero_fila = fw_grid_find_row(patio, "A")
    fw_fill_rect(arquero_col * LADO + 4, arquero_fila * LADO + 2, 8, 12, fw_rgb(170, 60, 50))


def dibujar_explorador():
    """De pie, entero; agachado, la mitad; nadando, solo la cabeza; trepando, con los brazos"""
    x = col * LADO
    y = fila * LADO
    color = fw_rgb(230, 200, 140)
    ahora = postura()
    if ahora == FW_STANCE_STAND:
        fw_fill_rect(x + 5, y + 2, 6, 13, color)
    if ahora == FW_STANCE_CROUCH:
        fw_fill_rect(x + 4, y + 8, 8, 7, color)
    if ahora == FW_STANCE_SWIM:
        fw_fill_rect(x + 5, y + 6, 6, 5, color)
    if ahora == FW_STANCE_CLIMB:
        fw_fill_rect(x + 5, y + 3, 6, 12, color)
        fw_fill_rect(x + 2, y + 2, 12, 2, color)


def dibujar_flecha():
    if flecha <= 0:
        return
    desde_x = fw_grid_find_col(patio, "A") * LADO + 8.0
    desde_y = fw_grid_find_row(patio, "A") * LADO + 8.0
    fw_draw_line(desde_x, desde_y, flecha_col * LADO + 8.0, flecha_fila * LADO + 8.0,
                 fw_rgb(240, 230, 200))


def dibujar_interfaz():
    texto = (f"{NOMBRE_POSTURA[postura()]}, aguante {aguante}, {NOMBRE_ARMA[arma]}, "
             f"{NOMBRE_ARMADURA[armadura]}")
    fw_draw_debug_text(texto, 4, ALTO - 18, fw_rgb(220, 220, 230))
    fw_draw_debug_text(f"golpes {golpes}", ANCHO - 76, 4, fw_rgb(220, 220, 230))
    if aviso_tiempo > 0:
        fw_draw_debug_text(aviso, 4, ALTO - 9, fw_rgb(240, 200, 120))


def main():
    global patio
    if not fw_init("93 - Nadar, trepar, agacharse", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE):
        return 1
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
    patio = fw_grid_from_text(PATIO)
    preparar_reglas()

    while fw_frame():
        # entrada
        teclas()

        # logica
        actualizar()

        # dibujo
        fw_clear(fw_rgb(10, 10, 14))
        dibujar_patio()
        dibujar_explorador()
        dibujar_flecha()

        # interfaz
        dibujar_interfaz()

    fw_stance_free(reglas)
    fw_grid_free(patio)
    fw_shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
