"""Ejemplo 27 - Interfaz completa

Ventanas, listas con scroll, carteles, texto largo, iconos y marcos
nine-slice, sobre un "mundo" con pasto y un cofre.

  Arrastrar el titulo   mover una ventana
  X de la ventana       cerrarla (la barra de abajo la vuelve a abrir)
  Rueda / flechas       recorrer la lista de misiones

- Misiones: lista con scroll (rueda, barra o flechas) y la descripcion
  en varios renglones.
- Tienda: botones con icono y carteles con el precio.
- Registro: zona con scroll que se va al final con cada novedad.
- Opciones: con o sin marco de madera (assets/marco.png, generar_marco.py).
- El cofre del mundo tambien tiene cartel (fw_tooltip, fuera de la interfaz).

Novedades: fw_ui_window_begin, fw_ui_list, fw_ui_scroll_begin/end,
fw_ui_scroll_to_bottom, fw_ui_paragraph, fw_ui_image, fw_ui_button_image,
fw_ui_tooltip, fw_tooltip, fw_ui_set_image, fw_draw_nine_slice,
fw_draw_text_wrapped, fw_text_wrap_height.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

MAX_LINEAS = 40     # del registro: despues se olvidan las mas viejas
CASILLA = 16        # pixeles de una casilla en assets/objetos.png
ORO_INICIAL = 120

# La lista de misiones va en un solo texto, separadas por '|'
MISIONES = ("El pozo maldito|Lobos en el camino|La carta perdida|Hierro para la herreria|"
            "El ladron de gallinas|Ruinas del norte|Hongos raros|El puente roto|"
            "Escolta al mercader|La torre del mago|Cazar al jabali|El faro apagado")
DESCRIPCIONES = [
    "Del pozo de la aldea salen ruidos de noche. El alcalde paga bien a quien baje a ver que pasa.",
    "Una manada de lobos ataca a los viajeros. Limpia el camino del bosque antes del mercado.",
    "El cartero perdio una carta importante cerca del rio. Nadie sabe para quien era.",
    "La herrera necesita 10 barras de hierro. Las minas del este quedaron abandonadas hace anos.",
    "Alguien se lleva las gallinas de la granja. Las huellas son demasiado chicas para un zorro.",
    "Un explorador vio luces en las ruinas del norte.\n"
    "Lleva antorchas: dicen que la oscuridad alli no es normal.",
    "El alquimista paga por hongos azules que solo crecen en cuevas humedas.",
    "El puente sobre el barranco se cayo. Sin madera nueva, la aldea queda aislada.",
    "Un mercader necesita escolta hasta la ciudad. Paga la mitad al salir y la mitad al llegar.",
    "La torre del mago esta cerrada hace un mes. Su aprendiz pide ayuda para entrar.",
    "Un jabali enorme destroza los cultivos. Los cazadores del pueblo no se animan.",
    "El faro de la costa se apago y los barcos no encuentran el puerto.",
]

# nombre, donde empieza su icono en objetos.png, columnas y filas del icono, precio
TIENDA = [
    ("Espada",  0, 1, 3, 40),
    ("Hacha",  16, 2, 3, 65),
    ("Escudo", 48, 2, 2, 50),
    ("Pocion", 80, 1, 1, 15),
]

COFRE_X, COFRE_Y = 300, 160
COFRE_ANCHO, COFRE_ALTO = 40, 26
CARTEL_ANCHO = 150        # cartel de madera arriba del cofre, en pixeles
CARTEL_BORDE = 10         # de la madera al texto: mas que el marco de 8
CARTEL = "Cofre de la aldea. Dicen que la llave esta en el fondo del pozo."

marco = 0                 # madera para paneles y botones
iconos = 0                # los objetos de la tienda
registro = []             # lo que fue pasando
registro_nuevo = False    # para bajar el scroll hasta el final
ver_misiones = True       # ventanas abiertas
ver_tienda = True
ver_registro = True
ver_opciones = True
con_marco = True          # lo que dice la casilla de Opciones
marco_puesto = False      # lo que tiene puesto la interfaz
mision = 0                # la elegida en la lista (-1 ninguna)
oro = ORO_INICIAL
aceptadas = 0
ultima_compra = -1        # producto de la tienda (-1 ninguno)
volumen = 0.7


def anotar(texto):
    global registro_nuevo
    if len(registro) == MAX_LINEAS:      # lleno: se olvida la mas vieja
        registro.pop(0)
    registro.append(texto)
    registro_nuevo = True


def aplicar_aspecto():
    """Marco de madera o plano: se cambia solo cuando cambia la casilla."""
    global marco_puesto
    if con_marco == marco_puesto:
        return
    marco_puesto = con_marco
    imagen = marco if con_marco else FW_NONE          # FW_NONE: el aspecto plano
    fw_ui_set_image(FW_UI_IMAGE_PANEL, imagen, 0, 0, 24, 24, 8)
    fw_ui_set_image(FW_UI_IMAGE_WIDGET, imagen, 24, 0, 16, 16, 4)
    fw_ui_set_image(FW_UI_IMAGE_HOVER, imagen, 40, 0, 16, 16, 4)


def dibujar_cartel():
    """Cartel de madera arriba del cofre: fw_draw_nine_slice estira la madera sin
    deformar las esquinas y fw_draw_text_wrapped corta el texto en renglones."""
    ancho_texto = CARTEL_ANCHO - 2 * CARTEL_BORDE
    alto = fw_text_wrap_height(FW_NONE, CARTEL, ancho_texto) + 2 * CARTEL_BORDE
    x = COFRE_X + COFRE_ANCHO / 2 - CARTEL_ANCHO / 2
    y = COFRE_Y - alto - 6
    fw_draw_nine_slice(marco, 0, 0, 24, 24, 8, x, y, CARTEL_ANCHO, alto, FW_WHITE)
    fw_draw_text_wrapped(FW_NONE, CARTEL, x + CARTEL_BORDE, y + CARTEL_BORDE, ancho_texto,
                         FW_ALIGN_CENTER, FW_WHITE)


def dibujar_mundo():
    """El "mundo": pasto y un cofre con cartel propio."""
    fw_clear(fw_rgb(64, 92, 60))
    for i in range(40):                       # matas de pasto, siempre en el mismo lugar
        x = (i * 97) % 640
        y = (i * 53) % 330
        fw_fill_circle(x, y, 3, fw_rgb(74, 104, 66))
    fw_fill_rect(COFRE_X, COFRE_Y, COFRE_ANCHO, COFRE_ALTO, fw_rgb(120, 80, 40))
    fw_fill_rect(COFRE_X, COFRE_Y + 8, COFRE_ANCHO, 4, fw_rgb(220, 180, 70))
    dibujar_cartel()

    # el cartel solo si el mouse no esta sobre una ventana
    sobre_cofre = fw_point_in_rect(fw_mouse_x(), fw_mouse_y(),
                                   COFRE_X, COFRE_Y, COFRE_ANCHO, COFRE_ALTO)
    if not fw_ui_is_hovered() and sobre_cofre:
        fw_tooltip("Cofre cerrado\nNecesitas una llave.")


def ventana_misiones():
    """fw_ui_window_begin devuelve falso cuando se cierra con la X."""
    global ver_misiones, mision, aceptadas
    if not ver_misiones:
        return
    if not fw_ui_window_begin("Misiones", 10, 10, 220):
        ver_misiones = False
        return
    mision = fw_ui_list(mision, MISIONES, 6)
    fw_ui_separator()
    if mision >= 0:
        fw_ui_paragraph(DESCRIPCIONES[mision])
    if fw_ui_button("Aceptar"):
        aceptadas += 1
        anotar(f"Mision aceptada ({aceptadas}).")
    fw_ui_tooltip("Se anota en el registro")
    fw_ui_end()


def comprar(nombre, precio):
    """Verdadero si alcanzo el oro."""
    global oro
    alcanza = oro >= precio
    if alcanza:
        oro -= precio
        anotar(f"Compraste: {nombre}.")
    else:
        anotar(f"No alcanza el oro para {nombre}.")
    return alcanza


def ventana_tienda():
    global ver_tienda, ultima_compra
    if not ver_tienda:
        return
    if not fw_ui_window_begin("Tienda", 410, 10, 220):
        ver_tienda = False
        return
    fw_ui_label(f"Oro: {oro}")

    fw_ui_columns(2)                          # los botones van de a dos por fila
    for i, (nombre, hoja_x, columnas, filas, precio) in enumerate(TIENDA):
        ancho = columnas * CASILLA
        alto = filas * CASILLA
        apretado = fw_ui_button_image(iconos, hoja_x, 0, ancho, alto, nombre)
        if apretado and comprar(nombre, precio):
            ultima_compra = i
        fw_ui_tooltip(f"{nombre}\nPrecio: {precio} de oro")
        if i == 1:
            fw_ui_columns(2)                  # la segunda fila

    # fw_ui_image: una imagen suelta, sin boton (alto 24, el ancho proporcional)
    if ultima_compra >= 0:
        nombre, hoja_x, columnas, filas, precio = TIENDA[ultima_compra]
        fw_ui_columns(2)
        fw_ui_label("Ultima compra:")
        fw_ui_image(iconos, hoja_x, 0, columnas * CASILLA, filas * CASILLA, 0, 24)
    fw_ui_end()


def ventana_registro():
    """Se va al final con cada novedad."""
    global ver_registro, registro_nuevo
    if not ver_registro:
        return
    if not fw_ui_window_begin("Registro", 410, 180, 220):
        ver_registro = False
        return
    fw_ui_scroll_begin(90)
    for linea in registro:
        fw_ui_label(linea)
    if registro_nuevo:
        fw_ui_scroll_to_bottom()
        registro_nuevo = False
    fw_ui_scroll_end()
    fw_ui_end()


def ventana_opciones():
    global ver_opciones, con_marco, volumen
    if not ver_opciones:
        return
    if not fw_ui_window_begin("Opciones", 10, 240, 220):
        ver_opciones = False
        return
    con_marco = fw_ui_checkbox("Marco de madera", con_marco)
    fw_ui_tooltip("Paneles y botones con imagenes nine-slice")
    volumen = fw_ui_slider("Volumen", volumen, 0, 1)
    fw_ui_end()


def barra_de_abajo():
    """Barra de abajo: vuelve a abrir lo que se cerro."""
    global ver_misiones, ver_tienda, ver_registro, ver_opciones
    fw_ui_begin("", 240, 326, 160)
    fw_ui_columns(4)
    if fw_ui_button("M"):
        ver_misiones = True
    fw_ui_tooltip("Misiones")
    if fw_ui_button("T"):
        ver_tienda = True
    fw_ui_tooltip("Tienda")
    if fw_ui_button("R"):
        ver_registro = True
    fw_ui_tooltip("Registro")
    if fw_ui_button("O"):
        ver_opciones = True
    fw_ui_tooltip("Opciones")
    fw_ui_end()


if not fw_init("27 - Interfaz completa", 1280, 720, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(640, 360, FW_SCALE_LETTERBOX)
marco = fw_texture_load("assets/marco.png")
iconos = fw_texture_load("assets/objetos.png")
if not marco or not iconos:
    print("Faltan imagenes:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
anotar("Bienvenido a la aldea.")

while fw_frame():
    # entrada
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

    # dibujo
    aplicar_aspecto()
    dibujar_mundo()

    # interfaz: cada ventana se dibuja y atiende sus clicks
    ventana_misiones()
    ventana_tienda()
    ventana_registro()
    ventana_opciones()
    barra_de_abajo()

fw_shutdown()
