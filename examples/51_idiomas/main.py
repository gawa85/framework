"""Ejemplo 51 - El juego en varios idiomas

Un menu en castellano, ingles y portugues. Los textos estan en
assets/textos.json, uno por idioma, con tildes, enes y comillas (UTF-8).
Arranca en el idioma del sistema si esta; si a un idioma le falta una
frase, se usa la del idioma de respaldo. Los plurales ("una moneda",
"3 monedas", "ninguna") y los huecos ({nombre}) los arma fw_lang.

  L          cambiar de idioma
  <- ->      menos / mas monedas
  Esc        salir

Letra: DejaVu Sans (licencia libre, ver el ejemplo 07).

Novedades: fw_lang_load, fw_lang_load_data, fw_lang_set, fw_lang_current,
fw_lang_set_fallback, fw_lang_count, fw_lang_code, fw_lang_name,
fw_lang_system, fw_lang_clear, fw_tr, fw_tr_count, fw_tr_vars, fw_tr_has,
fw_lang_missing, fw_utf8_length.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_PANTALLA = 640
ALTO_PANTALLA = 360
MARGEN = 40

monedas = 3
idioma = 0               # indice del idioma elegido


def cargar_textos():
    fw_lang_clear()
    fw_lang_load("assets/textos.json")
    fw_lang_set_fallback("es")
    # una frase suelta tambien se puede sumar desde el codigo
    extra = fw_data_parse('{ "en": { "extra": "Added from code" },'
                          '  "es": { "extra": "Agregada desde el codigo" } }')
    fw_lang_load_data(extra)
    fw_data_free(extra)


def elegir_idioma_del_sistema():
    """El del sistema si esta cargado; si no, el primero."""
    global idioma
    idioma = 0
    for i in range(fw_lang_count()):
        if fw_lang_code(i) == fw_lang_system():
            idioma = i
    fw_lang_set(fw_lang_code(idioma))


def cambiar_idioma():
    global idioma
    idioma = (idioma + 1) % fw_lang_count()
    fw_lang_set(fw_lang_code(idioma))


def dibujar_menu():
    opciones = ["menu.jugar", "menu.opciones", "menu.salir"]
    for i in range(3):
        fw_draw_text(letra, fw_tr(opciones[i]), MARGEN + 20, 90 + i * 30, FW_WHITE)


def dibujar_frases():
    dorado = fw_rgb(240, 200, 90)
    fw_draw_text(letra, fw_tr_count("monedas", monedas), MARGEN, 180, dorado)
    fw_data_set_number(datos, "oro", monedas * 10)
    fw_draw_text(letra, fw_tr_vars("saludo", datos), MARGEN, 208, FW_WHITE)

    # la clave esta solo en castellano: en los otros sale la de respaldo
    gris = fw_rgb(160, 160, 170)
    if fw_tr_has("solo_aca"):
        fw_draw_text(letra, fw_tr("solo_aca"), MARGEN, 236, gris)
    fw_draw_text(letra, fw_tr("extra"), MARGEN, 260, gris)

    nombre = fw_data_get_text(datos, "nombre", "")
    fw_data_set_text(datos, "texto", nombre)
    fw_data_set_number(datos, "letras", fw_utf8_length(nombre))
    fw_draw_text(letra, fw_tr_vars("letras", datos), MARGEN, 284, gris)


def dibujar_idiomas():
    """Abajo: los idiomas cargados, el elegido resaltado."""
    x = MARGEN
    for i in range(fw_lang_count()):
        color = fw_rgb(120, 200, 255) if i == idioma else fw_rgb(90, 90, 100)
        fw_draw_text(letra, fw_lang_name(i), x, ALTO_PANTALLA - 28, color)
        x += fw_text_width(letra, fw_lang_name(i)) + 24
    texto = "%s  (faltan: %d)" % (fw_lang_current(), fw_lang_missing())
    fw_draw_text(letra, texto, ANCHO_PANTALLA - 170, ALTO_PANTALLA - 28, fw_rgb(90, 90, 100))


if not fw_init("51 - Idiomas", ANCHO_PANTALLA, ALTO_PANTALLA, 0):
    sys.exit(1)
letra = fw_font_load("assets/DejaVuSans.ttf", 18)
letra_grande = fw_font_load("assets/DejaVuSans.ttf", 30)
datos = fw_data_create()         # lo que se mete en los huecos {nombre} y {oro}
fw_data_set_text(datos, "nombre", "Íñigo")
cargar_textos()
elegir_idioma_del_sistema()

while fw_frame():
    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_L):
        cambiar_idioma()
    if fw_was_key_pressed(FW_KEY_RIGHT):
        monedas += 1
    if fw_was_key_pressed(FW_KEY_LEFT) and monedas > 0:
        monedas -= 1

    # dibujo
    fw_clear(fw_rgb(24, 26, 34))
    fw_draw_text(letra_grande, fw_tr("titulo"), MARGEN, 30, fw_rgb(255, 230, 160))
    dibujar_menu()
    dibujar_frases()
    fw_draw_text(letra, fw_tr("ayuda"), ANCHO_PANTALLA - 330, 96, fw_rgb(130, 130, 140))
    dibujar_idiomas()

fw_data_free(datos)
fw_shutdown()
