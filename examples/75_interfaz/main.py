"""Ejemplo 75 - Interfaz: texto con formato, arrastrar y soltar y layout

La mochila del caballero. Los objetos se arrastran a la barra rapida de
abajo; los de la barra se cambian de lugar arrastrandolos y se sacan
soltandolos afuera. Un click elige un objeto y el panel de la derecha
escribe su descripcion de a poco, con colores, negrita, iconos y letras
que ondulan o tiemblan; el cartel del mouse tambien tiene formato.
Todo se acomoda con recortes y anclas: Tab cambia el tamano de la
pantalla y la interfaz se reacomoda sola.

  Mouse: arrastrar, click elige      Tab  otro tamano      Esc  salir

Novedades: fw_rich_set_icon, fw_rich_draw, fw_rich_draw_partial,
fw_rich_length, fw_layout_screen, fw_layout_cut_top, fw_layout_cut_bottom,
fw_layout_cut_right, fw_layout_rest, fw_layout_inset, fw_layout_grid,
fw_layout_anchor, fw_layout_use, fw_layout_push, fw_layout_pop,
fw_layout_x/y/w/h, fw_drag_source, fw_drag_over, fw_drag_drop,
fw_drag_missed, fw_drag_active, fw_drag_kind, fw_drag_value, fw_drag_x/y,
y fw_tooltip con formato.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

OBJETOS = 6
CASILLAS = 6
VACIA = -1
DE_MOCHILA = 1              # tipos de lo que se arrastra
DE_BARRA = 2
LETRAS_POR_CUADRO = 2

ANCHOS = [480, 400, 560]
ALTOS = [270, 300, 240]

# icono (para [i=...]), recorte en objetos.png, cartel del mouse y descripcion
OBJETOS_MOCHILA = [
    ("espada", 0, 0, 16, 48, "[c=oro]Espada larga[/c]  danio [c=rojo]8-12[/c]",
     "[c=oro][b]Espada larga[/b][/c] [i=espada]\nDanio [c=rojo]8-12[/c], rapida.\n"
     "La uso el capitan de la guardia. [wave]Todavia tiene filo.[/wave]"),
    ("hacha", 16, 0, 32, 48, "[c=oro]Hacha de leniador[/c]  danio [c=rojo]14-20[/c]",
     "[c=oro][b]Hacha de leniador[/b][/c] [i=hacha]\nDanio [c=rojo]14-20[/c], "
     "[c=gris]lenta[/c].\nPesa como un cerdo y corta como dos."),
    ("escudo", 48, 0, 32, 32, "[c=azul]Escudo redondo[/c]  defensa [c=azul]+6[/c]",
     "[c=azul][b]Escudo redondo[/b][/c] [i=escudo]\nDefensa [c=azul]+6[/c].\n"
     "[shake]Tiene una abolladura enorme.[/shake]"),
    ("pocion", 80, 0, 16, 16, "[c=rojo]Pocion roja[/c]  cura [c=verde]40[/c]",
     "[c=rojo][b]Pocion roja[/b][/c] [i=pocion]\nCura [c=verde]40[/c] de vida.\n"
     "[c=gris]Se bebe de un trago. Sabe a hierro.[/c]"),
    ("anillo", 96, 0, 16, 16, "[c=violeta]Anillo de las ahogadas[/c]",
     "[c=violeta][b]Anillo de las ahogadas[/b][/c] [i=anillo]\nRespirar bajo el agua "
     "[c=amarillo]30 s[/c].\n[wave]Esta frio, aunque haga calor.[/wave]"),
    ("casco", 112, 0, 32, 32, "[c=gris]Yelmo cerrado[/c]  defensa [c=azul]+3[/c]",
     "[c=gris][b]Yelmo cerrado[/b][/c] [i=casco]\nDefensa [c=azul]+3[/c], "
     "vision [c=rojo]-20%[/c].\nSe escucha el propio aliento."),
]

objetos = 0
barra = [VACIA] * CASILLAS
elegido = 0
letras = 0                  # maquina de escribir del panel
tamano = 0


def dibujar_objeto(objeto, x, y, w, h):
    icono, hoja_x, hoja_y, hoja_w, hoja_h, cartel, descripcion = OBJETOS_MOCHILA[objeto]
    escala = (h - 6) / hoja_h
    ancho = hoja_w * escala
    alto = hoja_h * escala
    izquierda = x + (w - ancho) / 2
    arriba = y + (h - alto) / 2
    fw_draw_texture_ex(objetos, hoja_x, hoja_y, hoja_w, hoja_h, izquierda, arriba,
                       ancho, alto, 0, 0, 0, FW_FLIP_NONE, FW_WHITE)


def elegir(objeto):
    global elegido, letras
    elegido = objeto
    letras = 0


def caja(x, y, w, h, resaltada):
    fondo = fw_rgb(70, 60, 40) if resaltada else fw_rgb(34, 30, 36)
    fw_fill_rect(x + 2, y + 2, w - 4, h - 4, fondo)
    fw_draw_rect(x + 2, y + 2, w - 4, h - 4, fw_rgb(90, 80, 70))


def barra_de_arriba():
    fw_layout_cut_top(18)
    fw_fill_rect(fw_layout_x(), fw_layout_y(), fw_layout_w(), fw_layout_h(), fw_rgb(20, 16, 20))
    fw_rich_draw(0, "[c=oro]Mochila[/c] del [b]caballero[/b]  -  arrastrar a la barra",
                 fw_layout_x() + 6, fw_layout_y() + 5, 0, FW_ALIGN_LEFT, FW_WHITE)


def panel_de_detalle():
    global letras
    fw_layout_cut_right(170)
    fw_layout_push()
    fw_layout_use()
    fw_fill_rect(fw_layout_x(), fw_layout_y(), fw_layout_w(), fw_layout_h(), fw_rgb(24, 20, 26))
    fw_layout_inset(8)
    fw_layout_rest()
    texto = OBJETOS_MOCHILA[elegido][6]
    fw_rich_draw_partial(0, texto, fw_layout_x(), fw_layout_y(), fw_layout_w(), FW_ALIGN_LEFT,
                         fw_rgb(210, 200, 190), letras)
    if letras < fw_rich_length(texto):
        letras += LETRAS_POR_CUADRO
    fw_layout_pop()


def soltar_en(i):
    """Algo se solto sobre la casilla i: de la mochila se copia; de la barra, se cambian"""
    if fw_drag_kind() == DE_MOCHILA:
        barra[i] = fw_drag_value()
        return
    otra = fw_drag_value()
    barra[i], barra[otra] = barra[otra], barra[i]


def barra_rapida():
    fw_layout_cut_bottom(44)
    fw_fill_rect(fw_layout_x(), fw_layout_y(), fw_layout_w(), fw_layout_h(), fw_rgb(18, 14, 18))
    fw_layout_push()
    fw_layout_use()
    fw_layout_anchor(FW_ANCHOR_CENTER, CASILLAS * 40, 40, 0)
    fw_layout_use()
    for i in range(CASILLAS):
        fw_layout_grid(CASILLAS, 1, i)
        x = fw_layout_x()
        y = fw_layout_y()
        w = fw_layout_w()
        h = fw_layout_h()
        caja(x, y, w, h, fw_drag_over(x, y, w, h))
        arrastrada = fw_drag_active() and fw_drag_kind() == DE_BARRA and fw_drag_value() == i
        if barra[i] != VACIA and not arrastrada:
            dibujar_objeto(barra[i], x, y, w, h)
        if barra[i] != VACIA and fw_drag_source(x, y, w, h, DE_BARRA, i):
            elegir(barra[i])
        if fw_drag_drop(x, y, w, h):
            soltar_en(i)
    fw_layout_pop()


def mochila():
    fw_layout_rest()
    fw_layout_inset(6)
    for i in range(OBJETOS):
        fw_layout_grid(3, 2, i)
        x = fw_layout_x()
        y = fw_layout_y()
        w = fw_layout_w()
        h = fw_layout_h()
        caja(x, y, w, h, i == elegido)
        dibujar_objeto(i, x, y, w, h)
        if fw_drag_source(x, y, w, h, DE_MOCHILA, i):
            elegir(i)
        if fw_layout_hovered() and not fw_drag_active():
            fw_tooltip(OBJETOS_MOCHILA[i][5])


def lo_que_se_arrastra():
    """Lo que se lleva va arriba de todo; si se suelta en ningun lado, sale de la barra"""
    if fw_drag_active() and fw_drag_kind() == DE_MOCHILA:
        dibujar_objeto(fw_drag_value(), fw_drag_x(), fw_drag_y(), 40, 40)
    if fw_drag_active() and fw_drag_kind() == DE_BARRA:
        dibujar_objeto(barra[fw_drag_value()], fw_drag_x(), fw_drag_y(), 40, 40)
    if fw_drag_missed() and fw_drag_kind() == DE_BARRA:
        barra[fw_drag_value()] = VACIA


if not fw_init("75 - Interfaz", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHOS[0], ALTOS[0], FW_SCALE_PIXEL)
objetos = fw_texture_load("assets/objetos.png")
for objeto in OBJETOS_MOCHILA:
    fw_rich_set_icon(objeto[0], objetos, objeto[1], objeto[2], objeto[3], objeto[4])

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    if fw_was_key_pressed(FW_KEY_TAB):
        tamano = (tamano + 1) % 3
        fw_set_logical_size(ANCHOS[tamano], ALTOS[tamano], FW_SCALE_PIXEL)
    fw_clear(fw_rgb(12, 10, 14))
    fw_layout_screen()
    barra_de_arriba()
    barra_rapida()
    panel_de_detalle()
    mochila()
    lo_que_se_arrastra()

fw_shutdown()
