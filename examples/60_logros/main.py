"""Ejemplo 60 - Logros y contadores

Hay que cazar slimes con el mouse. El motor lleva la cuenta de todo
entre partidas (slimes, monedas, el mejor combo, la ronda mas rapida) y
da logros: algunos se ganan a mano, otros solos cuando un contador llega
a la meta, y uno esta oculto. Al ganar uno aparece un aviso en la
esquina. Todo se guarda en logros.json.

  click   cazar un slime o juntar una moneda
  L       ver la lista de logros
  B       borrar logros y contadores
  Esc     salir

Novedades: fw_counter_add, fw_counter_set, fw_counter_max,
fw_counter_min, fw_counter_get, fw_counter_has, fw_achievement_add,
fw_achievement_bind_counter, fw_achievement_unlock,
fw_achievement_unlocked, fw_achievement_progress, fw_achievement_count,
fw_achievement_unlocked_count, fw_achievement_id, fw_achievement_name,
fw_achievement_description, fw_achievement_just_unlocked,
fw_achievement_reset, fw_achievement_load, fw_achievement_save,
fw_achievement_draw_toasts, fw_achievement_menu.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 640
ALTO = 360
SLIMES = 6
POR_RONDA = 10
TIEMPO_COMBO = 1.5
LADO = 48.0


class Cosa:
    def __init__(self):
        self.x = 0.0
        self.y = 0.0


slimes = [Cosa() for _ in range(SLIMES)]
la_moneda = Cosa()
hay_moneda = False
combo = 0
ultimo_cazado = -10.0
cazados_en_ronda = 0
inicio_ronda = 0.0
viendo_lista = False


def preparar_logros():
    fw_achievement_add("primera", "Primera presa", "Caza un slime", 1, False)
    fw_achievement_add("cazador", "Cazador", "Caza 30 slimes", 30, False)
    fw_achievement_bind_counter("cazador", "slimes")
    fw_achievement_add("rico", "Bolsillo lleno", "Junta 5 monedas", 5, False)
    fw_achievement_bind_counter("rico", "monedas")
    fw_achievement_add("combo", "Sin respiro", "Caza 5 seguidos sin pausa", 1, False)
    fw_achievement_add("veloz", "Manos rapidas", "Una ronda de 10 en menos de 8 segundos",
                       1, False)
    fw_achievement_add("luna", "Lunatico", "Hiciste click en la luna", 1, True)


def ubicar(cosa):
    cosa.x = fw_random_float(40, ANCHO - 40 - LADO)
    cosa.y = fw_random_float(90, ALTO - 40 - LADO)


def tocado(cosa, mx, my):
    return cosa.x <= mx < cosa.x + LADO and cosa.y <= my < cosa.y + LADO


def cazar(slime):
    global combo, ultimo_cazado, cazados_en_ronda, inicio_ronda, hay_moneda
    fw_counter_add("slimes", 1)
    fw_achievement_unlock("primera")
    combo = combo + 1 if fw_time() - ultimo_cazado < TIEMPO_COMBO else 1
    ultimo_cazado = fw_time()
    fw_counter_max("mejor_combo", combo)
    if combo >= 5:
        fw_achievement_unlock("combo")
    cazados_en_ronda += 1
    if cazados_en_ronda == POR_RONDA:
        segundos = fw_time() - inicio_ronda
        fw_counter_min("ronda_mas_rapida", segundos)
        if segundos < 8:
            fw_achievement_unlock("veloz")
        cazados_en_ronda = 0
        inicio_ronda = fw_time()
    ubicar(slime)
    if not hay_moneda and fw_random_int(0, 3) == 0:
        ubicar(la_moneda)
        hay_moneda = True


def hacer_click(mx, my):
    global hay_moneda
    if fw_distance(mx, my, 560, 50) < 22:
        fw_achievement_unlock("luna")
    if hay_moneda and tocado(la_moneda, mx, my):
        fw_counter_add("monedas", 1)
        hay_moneda = False
        return
    for slime in slimes:
        if tocado(slime, mx, my):
            cazar(slime)
            return


def dibujar():
    fw_clear(fw_rgb(24, 30, 40))
    fw_fill_circle(560, 50, 20, fw_rgb(230, 230, 190))            # la luna
    fw_fill_rect(0, ALTO - 40, ANCHO, 40, fw_rgb(30, 50, 30))
    cuadro = int(fw_time() * 6) % 4
    for slime in slimes:
        fw_draw_texture_ex(hoja_slime, cuadro * 16, 0, 16, 16, slime.x, slime.y,
                           LADO, LADO, 0, 0, 0, FW_FLIP_NONE, FW_WHITE)
    if hay_moneda:
        fw_draw_texture_ex(moneda, 0, 0, 16, 16, la_moneda.x, la_moneda.y, LADO, LADO,
                           0, 0, 0, FW_FLIP_NONE, FW_WHITE)
    linea = "slimes: %.0f   monedas: %.0f   mejor combo: %.0f" % (
        fw_counter_get("slimes"), fw_counter_get("monedas"), fw_counter_get("mejor_combo"))
    fw_draw_text(letra, linea, 12, 10, FW_WHITE)
    if fw_counter_has("ronda_mas_rapida"):
        segundos = fw_counter_get("ronda_mas_rapida")
        fw_draw_text(letra, "ronda mas rapida: %.1f s" % segundos, 12, 50, fw_rgb(200, 200, 160))
    linea = "logros: %d de %d" % (fw_achievement_unlocked_count(), fw_achievement_count())
    fw_draw_text(letra, linea, 12, 30, fw_rgb(200, 200, 160))
    fw_draw_text(letra, "click: cazar   L: logros   B: borrar todo", 12, ALTO - 28,
                 fw_rgb(200, 220, 180))


if not fw_init("60 - Logros", ANCHO, ALTO, 0):
    sys.exit(1)
letra = fw_font_load("assets/DejaVuSans.ttf", 14)
fw_ui_set_font(letra)
hoja_slime = fw_texture_load("assets/slime.png")
moneda = fw_texture_load("assets/moneda.png")
fw_texture_set_filter(hoja_slime, FW_FILTER_NEAREST)
fw_texture_set_filter(moneda, FW_FILTER_NEAREST)
campana = fw_sound_load("assets/campana.wav")
fw_savegame_set_folder(fw_save_path("fw-ejemplos", "60_logros"))
preparar_logros()
fw_achievement_load()
for slime in slimes:
    ubicar(slime)

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE) and not viendo_lista:
        fw_quit()
    dibujar()
    if viendo_lista:
        if fw_achievement_menu("Logros"):
            viendo_lista = False
    else:
        if fw_was_mouse_pressed(FW_MOUSE_LEFT):
            hacer_click(fw_mouse_x(), fw_mouse_y())
        if fw_was_key_pressed(FW_KEY_L):
            viendo_lista = True
        if fw_was_key_pressed(FW_KEY_B):
            fw_achievement_reset()
    # un sonido por cada logro nuevo
    while fw_achievement_just_unlocked():
        fw_sound_play(campana)
    fw_achievement_draw_toasts(letra)

fw_shutdown()
