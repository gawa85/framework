"""Ejemplo 68 - Mods

Un juego chico (heroe, cofre, titulo, niveles) y una carpeta mods/ con
tres mods: "rojo" y "cueva" son carpetas, "oro" es un paquete. Cada uno
tapa archivos del juego con la misma ruta o suma archivos nuevos (la
cueva agrega un nivel). La lista se puede ordenar: el de mas abajo gana
cuando dos tocan el mismo archivo. Enter aplica y recarga; a la derecha
se ve de donde sale cada cosa. assets/generar_mods.py arma todo.

  Arriba / Abajo   elegir un mod
  Espacio          activarlo / desactivarlo
  Q / E            subirlo / bajarlo en la lista
  Enter            aplicar (montar los mods y recargar el juego)
  S                guardar la eleccion (se lee al arrancar)
  Esc              salir

Novedades: fw_mods_scan, fw_mod_title, fw_mod_info, fw_mod_set_enabled,
fw_mod_move, fw_mods_apply, fw_mods_save_order, fw_mods_load_order,
fw_pack_source, fw_pack_list (y fw_pack_mount_priority,
fw_pack_mount_folder y fw_pack_build_mod por debajo).
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 480
ALTO = 270
MAX_NIVELES = 4
CELDA = 4

heroe = 0
cofre = 0
titulo = ""
fondo = 0
niveles = []                 # (ruta, mapa)
elegido = 0
aviso = ""
ruta_orden = ""


def cargar_juego():
    """Lo que el juego carga: con los mods montados, sale de ellos"""
    global heroe, cofre, titulo, fondo, niveles
    if heroe:
        fw_texture_free(heroe)
    if cofre:
        fw_texture_free(cofre)
    heroe = fw_texture_load("assets/heroe.png")
    cofre = fw_texture_load("assets/cofre.png")
    datos = fw_data_load("assets/juego.json")
    titulo = fw_data_get_text(datos, "titulo", "?")
    r = int(fw_data_get_number(datos, "fondo[0]", 0))
    g = int(fw_data_get_number(datos, "fondo[1]", 0))
    b = int(fw_data_get_number(datos, "fondo[2]", 0))
    fondo = fw_rgb(r, g, b)
    fw_data_free(datos)
    # los niveles: los del juego mas los que sumen los mods
    cantidad = min(fw_pack_list("niveles/"), MAX_NIVELES)
    rutas = [fw_pack_list_name(i) for i in range(cantidad)]
    niveles = [(ruta, fw_file_read_text(ruta)) for ruta in rutas]


def aplicar():
    global aviso
    montados = fw_mods_apply()
    cargar_juego()
    aviso = "aplicado: %d mods montados" % montados


def manejar_lista():
    global elegido, aviso
    cantidad = fw_mod_count()
    if fw_was_key_pressed(FW_KEY_UP) and elegido > 0:
        elegido -= 1
    if fw_was_key_pressed(FW_KEY_DOWN) and elegido < cantidad - 1:
        elegido += 1
    if fw_was_key_pressed(FW_KEY_SPACE):
        fw_mod_set_enabled(elegido, not fw_mod_enabled(elegido))
    if fw_was_key_pressed(FW_KEY_Q):
        elegido = fw_mod_move(elegido, -1)
    if fw_was_key_pressed(FW_KEY_E):
        elegido = fw_mod_move(elegido, 1)
    if fw_was_key_pressed(FW_KEY_ENTER):
        aplicar()
    if fw_was_key_pressed(FW_KEY_S) and fw_mods_save_order(ruta_orden):
        aviso = "eleccion guardada"


def dibujar_lista():
    fw_draw_debug_text("MODS (el de abajo gana)", 10, 10, fw_rgb(240, 220, 160))
    for i in range(fw_mod_count()):
        y = 30 + i * 40
        if i == elegido:
            fw_fill_rect(6, y - 4, 200, 36, fw_rgb(60, 54, 70))
        marca = "x" if fw_mod_enabled(i) else " "
        version = fw_mod_info(i, "version")
        fw_draw_debug_text("[%s] %s  v%s" % (marca, fw_mod_title(i), version), 10, y, FW_WHITE)
        tipo = "paquete" if fw_mod_is_pack(i) else "carpeta"
        fw_draw_debug_text("%s (%s)" % (fw_mod_id(i), tipo), 22, y + 11, fw_rgb(150, 150, 170))
        fw_draw_debug_text(fw_mod_info(i, "descripcion")[:22], 22, y + 21, fw_rgb(120, 120, 140))


def origen(ruta):
    fuente = fw_pack_source(ruta)
    return fuente if fuente else "el juego"


def dibujar_juego():
    fw_fill_rect(220, 6, 254, 222, fondo)
    fw_draw_debug_text(titulo, 230, 14, fw_rgb(250, 240, 210))
    fw_draw_texture_ex(heroe, 0, 0, 0, 0, 236, 34, 48, 48, 0, 0, 0, FW_FLIP_NONE, FW_WHITE)
    fw_draw_texture_ex(cofre, 0, 0, 0, 0, 300, 54, 40, 28, 0, 0, 0, FW_FLIP_NONE, FW_WHITE)
    fw_draw_debug_text("heroe: " + origen("assets/heroe.png"), 230, 92, fw_rgb(200, 200, 210))
    fw_draw_debug_text("cofre: " + origen("assets/cofre.png"), 230, 103, fw_rgb(200, 200, 210))
    fw_draw_debug_text("titulo: " + origen("assets/juego.json"), 230, 114, fw_rgb(200, 200, 210))

    for i, (ruta, mapa) in enumerate(niveles):
        x = 230 + (i % 2) * 124
        y = 134 + (i // 2) * 46
        fw_draw_debug_text(ruta.split("/")[-1], x, y, fw_rgb(220, 210, 180))
        for fila, renglon in enumerate(mapa.split("\n")):
            for columna, letra in enumerate(renglon):
                celda_x = x + columna * CELDA
                celda_y = y + 12 + fila * CELDA
                if letra == "#":
                    fw_fill_rect(celda_x, celda_y, CELDA, CELDA, fw_rgb(140, 130, 120))


if not fw_init("68 - Mods", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX)
ruta_orden = fw_save_path("fw-ejemplos", "68_mods") + "mods.txt"
fw_mods_scan("mods")
fw_mods_load_order(ruta_orden)
aplicar()

while fw_frame():
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()
    manejar_lista()

    fw_clear(fw_rgb(22, 20, 26))
    dibujar_lista()
    dibujar_juego()
    fw_draw_debug_text(aviso, 230, 234, fw_rgb(150, 220, 150))
    fw_draw_debug_text("Espacio activar  Q/E mover  Enter aplicar  S guardar", 10, 254,
                       fw_rgb(150, 140, 130))

fw_shutdown()
