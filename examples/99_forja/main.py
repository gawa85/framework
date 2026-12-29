"""Ejemplo 99 - Forja

Una espada en el yunque. El hierro se martilla caliente: con el fuelle se
calienta y solo se enfria. Martillado al rojo cereza o naranja, la hoja gana
filo; frio, se agrieta; blanco de caliente, se quema y pierde filo. Al
templarla se fija lo hecho: si quedo muy buena y sin grietas, tiene nombre.

Lo que le pasa a ESA espada se anota en sus propiedades (filo, grietas,
golpes, temple) y en su nombre: son del objeto, no de su tipo, y se
guardarian con el inventario.

  F (mantener)   fuelle: calienta
  Espacio        martillar
  T              templar (termina)
  R              otra espada
  Esc            salir

Novedades: fw_item_set_prop, fw_item_add_prop, fw_item_prop, fw_item_prop_count,
fw_item_prop_name, fw_item_clear_props, fw_item_set_name, fw_item_name.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180
ZOOM = 4
ESPADA = 1              # el numero del objeto
FRIO = 40               # por debajo, el hierro se agrieta
QUEMA = 80              # por encima, se quema
SUBE_FUELLE = 2         # calor por cuadro con el fuelle
ENFRIA_GOLPE = 12

calor = 0               # 0 a 100
templada = 0
aviso = ""


def otra_espada():
    global calor, templada, aviso
    fw_item_clear_props(ESPADA)
    fw_item_set_prop(ESPADA, "filo", 1.0)
    calor = 0
    templada = 0
    aviso = "una hoja nueva, fria"


def martillar():
    global calor, aviso
    fw_item_add_prop(ESPADA, "golpes", 1)
    if calor < FRIO:
        fw_item_add_prop(ESPADA, "grietas", 1)
        aviso = "frio: se agrieta"
    elif calor >= QUEMA:
        fw_item_add_prop(ESPADA, "filo", -0.05)
        aviso = "blanco: se quema"
    else:
        fw_item_add_prop(ESPADA, "filo", 0.05)
        aviso = "justo: gana filo"
    calor -= ENFRIA_GOLPE
    if calor < 0:
        calor = 0


def templar():
    """Templar fija lo hecho; muy buena y sana, se gana un nombre"""
    global templada, aviso
    templada = 1
    fw_item_set_prop(ESPADA, "temple", 1)
    filo = int(fw_item_prop(ESPADA, "filo", 1.0) * 100 + 0.5)    # centesimos
    grietas = int(fw_item_prop(ESPADA, "grietas", 0))
    if filo >= 130 and grietas == 0:
        fw_item_set_name(ESPADA, "Hoja de Vado Gris")
        aviso = "una hoja que se va a recordar"
    else:
        aviso = "templada"


def teclas():
    global calor
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()
    if fw_was_key_pressed(FW_KEY_R): otra_espada()
    if templada:
        return
    if fw_is_key_down(FW_KEY_F):
        calor += SUBE_FUELLE
    elif fw_frame_count() % 3 == 0:
        calor -= 1                                  # se enfria sola, despacio
    if calor > 100: calor = 100
    if calor < 0: calor = 0
    if fw_was_key_pressed(FW_KEY_SPACE): martillar()
    if fw_was_key_pressed(FW_KEY_T): templar()


def color_del_hierro():
    """Del negro al rojo, al naranja, al amarillo y al blanco"""
    if calor < FRIO:
        return fw_rgb(70 + calor * 3, 60, 60)
    if calor < 60:
        return fw_rgb(190 + calor, 50 + (calor - FRIO) * 2, 30)
    if calor < QUEMA:
        return fw_rgb(250, 90 + (calor - 60) * 5, 30)
    return fw_rgb(255, 230, 150 + (calor - QUEMA) * 5)


def dibujar():
    fw_clear(fw_rgb(20, 16, 16))
    fw_fill_rect(90, 120, 140, 16, fw_rgb(50, 50, 56))             # el yunque
    fw_fill_rect(120, 136, 80, 24, fw_rgb(40, 40, 46))
    fw_fill_rect(70, 110, 150, 8, color_del_hierro())               # la hoja
    fw_fill_rect(220, 108, 6, 12, fw_rgb(90, 70, 50))               # la guarda
    fw_fill_rect(226, 111, 24, 6, fw_rgb(60, 40, 30))               # el mango
    # el calor, con las marcas de lo justo
    fw_fill_rect(20, 20, 100, 6, fw_rgb(40, 34, 34))
    fw_fill_rect(20, 20, calor, 6, color_del_hierro())
    fw_fill_rect(20 + FRIO, 18, 1, 10, fw_rgb(200, 200, 200))
    fw_fill_rect(20 + QUEMA, 18, 1, 10, fw_rgb(200, 200, 200))
    fw_draw_debug_text("calor", 20, 8, fw_rgb(200, 180, 150))
    # lo que tiene esta espada
    nombre = fw_item_name(ESPADA)
    fw_draw_debug_text(nombre if nombre else "espada sin nombre", 150, 8, fw_rgb(240, 210, 120))
    for i in range(fw_item_prop_count(ESPADA)):
        propiedad = fw_item_prop_name(ESPADA, i)
        texto = f"{propiedad} {fw_item_prop(ESPADA, propiedad, 0):.2f}"
        fw_draw_debug_text(texto, 150, 22 + i * 10, fw_rgb(190, 190, 200))
    fw_draw_debug_text(aviso, 20, 166, fw_rgb(220, 220, 220))


def main():
    if not fw_init("99 - Forja", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE):
        return 1
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
    otra_espada()

    while fw_frame():
        teclas()
        dibujar()

    fw_shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
