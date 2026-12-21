"""Ejemplo 27 - Interfaz completa: ventanas, listas con scroll, carteles,
texto largo, iconos y marcos nine-slice.
 - Ventanas que se arrastran por el titulo y se cierran con la X (la
   barra de abajo las vuelve a abrir).
 - Misiones: lista con scroll (rueda, barra o flechas) y la descripcion
   en varios renglones.
 - Tienda: botones con icono y carteles con el precio.
 - Registro: zona con scroll que se va al final con cada novedad.
 - Opciones: con o sin marco de madera (assets/marco.png, generar_marco.py).
 - El cofre del mundo tambien tiene cartel (fw_tooltip, fuera de la interfaz).
Novedades: fw_ui_window_begin, fw_ui_list, fw_ui_scroll_begin/end,
fw_ui_scroll_to_bottom, fw_ui_paragraph, fw_ui_image, fw_ui_button_image,
fw_ui_tooltip, fw_tooltip, fw_ui_set_image, fw_draw_nine_slice,
fw_draw_text_wrapped.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

MISIONES = ("El pozo maldito|Lobos en el camino|La carta perdida|Hierro para la herreria|"
            "El ladron de gallinas|Ruinas del norte|Hongos raros|El puente roto|Escolta al mercader|La torre del mago|"
            "Cazar al jabali|El faro apagado")
TEXTO = [
    "Del pozo de la aldea salen ruidos de noche. El alcalde paga bien a quien baje a ver que pasa.",
    "Una manada de lobos ataca a los viajeros. Limpia el camino del bosque antes del mercado.",
    "El cartero perdio una carta importante cerca del rio. Nadie sabe para quien era.",
    "La herrera necesita 10 barras de hierro. Las minas del este quedaron abandonadas hace anos.",
    "Alguien se lleva las gallinas de la granja. Las huellas son demasiado chicas para un zorro.",
    "Un explorador vio luces en las ruinas del norte.\nLleva antorchas: dicen que la oscuridad alli no es normal.",
    "El alquimista paga por hongos azules que solo crecen en cuevas humedas.",
    "El puente sobre el barranco se cayo. Sin madera nueva, la aldea queda aislada.",
    "Un mercader necesita escolta hasta la ciudad. Paga la mitad al salir y la mitad al llegar.",
    "La torre del mago esta cerrada hace un mes. Su aprendiz pide ayuda para entrar.",
    "Un jabali enorme destroza los cultivos. Los cazadores del pueblo no se animan.",
    "El faro de la costa se apago y los barcos no encuentran el puerto.",
]
TIENDA = [("Espada", 0, 1, 3, 40), ("Hacha", 16, 2, 3, 65), ("Escudo", 48, 2, 2, 50), ("Pocion", 80, 1, 1, 15)]

registro = []
registro_nuevo = False


def anotar(texto):
    global registro_nuevo
    registro.append(texto)
    del registro[:-40]
    registro_nuevo = True


if not fw_init("27 - Interfaz completa", 1280, 720, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(640, 360, FW_SCALE_LETTERBOX)
marco, iconos = fw_texture_load("assets/marco.png"), fw_texture_load("assets/objetos.png")
if not marco or not iconos:
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

ver_misiones = ver_tienda = ver_registro = ver_opciones = True
con_marco, marco_puesto = True, False
mision, oro, aceptadas, volumen = 0, 120, 0, 0.7
anotar("Bienvenido a la aldea.")

while fw_frame():
    if con_marco != marco_puesto:                      # aspecto: marco de madera o plano
        marco_puesto = con_marco
        tex = marco if con_marco else FW_NONE
        fw_ui_set_image(FW_UI_IMAGE_PANEL, tex, 0, 0, 24, 24, 8)
        fw_ui_set_image(FW_UI_IMAGE_WIDGET, tex, 24, 0, 16, 16, 4)
        fw_ui_set_image(FW_UI_IMAGE_HOVER, tex, 40, 0, 16, 16, 4)

    # El "mundo": pasto y un cofre con cartel propio
    fw_clear(fw_rgb(64, 92, 60))
    for i in range(40):
        fw_fill_circle((i * 97) % 640, (i * 53) % 330, 3, fw_rgb(74, 104, 66))
    fw_fill_rect(300, 160, 40, 26, fw_rgb(120, 80, 40))
    fw_fill_rect(300, 168, 40, 4, fw_rgb(220, 180, 70))
    if not fw_ui_is_hovered() and fw_point_in_rect(fw_mouse_x(), fw_mouse_y(), 300, 160, 40, 26):
        fw_tooltip("Cofre cerrado\nNecesitas una llave.")

    # Misiones
    if ver_misiones and not fw_ui_window_begin("Misiones", 10, 10, 220):
        ver_misiones = False
    elif ver_misiones:
        mision = fw_ui_list(mision, MISIONES, 6)
        fw_ui_separator()
        if mision >= 0:
            fw_ui_paragraph(TEXTO[mision])
        if fw_ui_button("Aceptar"):
            aceptadas += 1
            anotar(f"Mision aceptada ({aceptadas}).")
        fw_ui_tooltip("Se anota en el registro")
        fw_ui_end()

    # Tienda: botones con icono
    if ver_tienda and not fw_ui_window_begin("Tienda", 410, 10, 220):
        ver_tienda = False
    elif ver_tienda:
        fw_ui_label(f"Oro: {oro}")
        fw_ui_columns(2)
        for i, (nombre, x, cols, filas, precio) in enumerate(TIENDA):
            if fw_ui_button_image(iconos, x, 0, cols * 16, filas * 16, nombre):
                if oro >= precio:
                    oro -= precio
                    anotar(f"Compraste: {nombre}.")
                else:
                    anotar(f"No alcanza el oro para {nombre}.")
            fw_ui_tooltip(f"{nombre}\nPrecio: {precio} de oro")
            if i == 1:
                fw_ui_columns(2)
        fw_ui_end()

    # Registro: se va al final con cada novedad
    if ver_registro and not fw_ui_window_begin("Registro", 410, 180, 220):
        ver_registro = False
    elif ver_registro:
        fw_ui_scroll_begin(90)
        for linea in registro:
            fw_ui_label(linea)
        if registro_nuevo:
            fw_ui_scroll_to_bottom()
            registro_nuevo = False
        fw_ui_scroll_end()
        fw_ui_end()

    # Opciones
    if ver_opciones and not fw_ui_window_begin("Opciones", 10, 240, 220):
        ver_opciones = False
    elif ver_opciones:
        con_marco = fw_ui_checkbox("Marco de madera", con_marco)
        fw_ui_tooltip("Paneles y botones con imagenes nine-slice")
        volumen = fw_ui_slider("Volumen", volumen, 0, 1)
        fw_ui_end()

    # Barra de abajo: volver a abrir lo que se cerro
    fw_ui_begin("", 240, 326, 160)
    fw_ui_columns(4)
    if fw_ui_button("M"): ver_misiones = True
    fw_ui_tooltip("Misiones")
    if fw_ui_button("T"): ver_tienda = True
    fw_ui_tooltip("Tienda")
    if fw_ui_button("R"): ver_registro = True
    fw_ui_tooltip("Registro")
    if fw_ui_button("O"): ver_opciones = True
    fw_ui_tooltip("Opciones")
    fw_ui_end()

    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
