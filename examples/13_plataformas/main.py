"""Ejemplo 13 - Plataformas con un mapa de Tiled

El nivel (assets/nivel.tmx) es mucho mas grande que la pantalla: la camara
sigue al heroe y el mapa "corre", sin salirse de los bordes.

  Flechas / WASD / stick    caminar
  Espacio / Arriba / W      saltar (tambien el boton A del mando)
  Abajo + Espacio           bajar de una plataforma
  R                         reiniciar

El mapa se abre y se edita con Tiled (https://www.mapeditor.org).
Capas: "fondo" (decoracion), "suelo" (solido), "plataformas" (se suben
desde abajo); objetos: "inicio", monedas (tipo "moneda") y "meta".

Novedades: fw_tilemap_* (Tiled), fw_body_* (gravedad, choques, plataformas),
fw_camera_set_bounds, fondo con paralaje y fw_tween_* para el cartel final.
"""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO_VISTA = 320      # pixeles del mundo que entran en la pantalla
ALTO_VISTA = 180
ANCHO_HEROE = 10       # el cuerpo que choca, mas chico que el dibujo
ALTO_HEROE = 20
ANCHO_CUADRO = 16      # cada cuadro de heroe.png
ALTO_CUADRO = 24
GRAVEDAD = 900         # pixeles por segundo, cada segundo
CAIDA_MAXIMA = 400     # pixeles por segundo
VELOCIDAD = 110        # pixeles por segundo
SALTO = 330            # pixeles por segundo, hacia arriba

mapa = 0
imagen_heroe = 0              # 4 cuadros de 16x24
imagen_moneda = 0
heroe = 0                     # el cuerpo: gravedad y choques
brillos = 0                   # chispas al juntar una moneda
cartel = 0                    # altura del cartel de la meta
alto_mapa = 0.0               # en pixeles
inicio = 0                    # objeto "inicio" del mapa
meta = 0                      # objeto "meta" del mapa
monedas = []                  # [(x, y), ...]
juntada = []                  # una por moneda
juntadas = 0
gano = False
direccion = 0.0               # -1 izquierda, 1 derecha, 0 quieto
espejo = FW_FLIP_NONE         # el dibujo mira a la derecha


def buscar_monedas():
    global monedas
    monedas = []
    for i in range(fw_tilemap_object_count(mapa)):
        if fw_tilemap_object_type(mapa, i) != "moneda":
            continue
        monedas.append((fw_tilemap_object_x(mapa, i), fw_tilemap_object_y(mapa, i)))


def reiniciar_nivel():
    global juntada, juntadas, gano
    inicio_x = fw_tilemap_object_x(mapa, inicio)
    inicio_y = fw_tilemap_object_y(mapa, inicio)
    fw_body_set_position(heroe, inicio_x, inicio_y)
    fw_body_set_velocity(heroe, 0, 0)
    juntada = [False] * len(monedas)
    juntadas = 0
    gano = False
    fw_camera_set(fw_body_x(heroe), fw_body_y(heroe), 1, 0)


def mover_heroe():
    """fw se encarga de la gravedad y los choques: aca solo se da la velocidad."""
    global direccion, espejo
    direccion = 0 if gano else fw_axis_x()
    fw_body_set_velocity_x(heroe, direccion * VELOCIDAD)
    if direccion < 0:
        espejo = FW_FLIP_H
    if direccion > 0:
        espejo = FW_FLIP_NONE

    saltar = (fw_was_key_pressed(FW_KEY_SPACE) or fw_was_key_pressed(FW_KEY_UP) or
              fw_was_key_pressed(FW_KEY_W) or fw_was_pad_pressed(0, FW_PAD_A))
    if not saltar or not fw_body_on_floor(heroe) or gano:
        return
    if fw_axis_y() > 0.5:
        fw_body_drop_through(heroe)         # abajo + saltar: bajar
    else:
        fw_body_set_velocity_y(heroe, -SALTO)


def juntar_monedas():
    """Las monedas son de 16x16; se toca solo el centro, de 12x12."""
    global juntadas
    x = fw_body_x(heroe)
    y = fw_body_y(heroe)
    for i, (moneda_x, moneda_y) in enumerate(monedas):
        if juntada[i]:
            continue
        centro_x = moneda_x + 2
        centro_y = moneda_y + 2
        if not fw_rects_overlap(x, y, ANCHO_HEROE, ALTO_HEROE, centro_x, centro_y, 12, 12):
            continue
        juntada[i] = True
        juntadas += 1
        fw_emitter_set_position(brillos, moneda_x + 8, moneda_y + 8)
        fw_emitter_burst(brillos, 25)


def revisar_meta():
    global gano
    if gano:
        return
    meta_x = fw_tilemap_object_x(mapa, meta)
    meta_y = fw_tilemap_object_y(mapa, meta)
    meta_ancho = fw_tilemap_object_w(mapa, meta)
    meta_alto = fw_tilemap_object_h(mapa, meta)
    if fw_rects_overlap(fw_body_x(heroe), fw_body_y(heroe), ANCHO_HEROE, ALTO_HEROE,
                        meta_x, meta_y, meta_ancho, meta_alto):
        gano = True
        fw_tween_restart(cartel)


def dibujar_fondo():
    """Dos filas de colinas que se mueven mas lento que el mapa: parecen lejos.
    Se dibujan en coordenadas de pantalla y despues se vuelve a la camara."""
    cam_x = fw_camera_x()
    cam_y = fw_camera_y()
    fw_camera_reset()
    for capa in range(2):
        lentitud = 0.2 if capa == 0 else 0.45         # lejos = mas lento
        color = fw_rgb(150, 190, 220) if capa == 0 else fw_rgb(110, 170, 120)
        base = 150 + capa * 20 - (cam_y - alto_mapa / 2) * lentitud * 0.3
        corrimiento = math.fmod(cam_x * lentitud, 120.0)
        for i in range(-1, 5):
            fw_fill_circle(i * 120 - corrimiento + capa * 50, base, 70 - capa * 20, color)
    fw_camera_set(cam_x, cam_y, 1, 0)


def elegir_cuadro():
    if not fw_body_on_floor(heroe):
        return 1                            # en el aire
    if direccion == 0:
        return 0                            # quieto
    return int(fw_time() * 10) % 4          # caminando: 10 cuadros por segundo


def dibujar_mundo():
    fw_tilemap_draw(mapa)                   # solo dibuja lo visible
    for i, (moneda_x, moneda_y) in enumerate(monedas):
        if juntada[i]:
            continue
        flotar = math.sin(fw_time() * 4 + i) * 2
        fw_draw_texture(imagen_moneda, moneda_x, moneda_y + flotar)
    # el dibujo es mas grande que el cuerpo: se corre para que quede centrado
    x = fw_body_x(heroe) - 3
    y = fw_body_y(heroe) - 4
    fw_draw_frame(imagen_heroe, ANCHO_CUADRO, ALTO_CUADRO, elegir_cuadro(), x, y, espejo)
    fw_emitter_draw(brillos)


def dibujar_interfaz():
    fw_camera_reset()
    fw_fill_rect(0, 0, ANCHO_VISTA, 14, fw_rgba(0, 0, 0, 120))
    fw_draw_debug_text(f"Monedas: {juntadas}/{len(monedas)}", 4, 3, FW_WHITE)
    if not gano:
        return
    cartel_y = fw_tween_value(cartel)
    fw_fill_rect(60, cartel_y, 200, 34, fw_rgba(0, 0, 0, 170))
    fw_draw_debug_text("LLEGASTE A LA META!", 84, cartel_y + 8, FW_YELLOW)
    fw_draw_debug_text("R: jugar de nuevo", 92, cartel_y + 20, FW_WHITE)


if not fw_init("13 - Plataformas", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(120, 180, 230))

mapa = fw_tilemap_load("assets/nivel.tmx")
imagen_heroe = fw_texture_load("assets/heroe.png")
imagen_moneda = fw_texture_load("assets/moneda.png")
if not mapa or not imagen_heroe or not imagen_moneda:
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)
alto_mapa = fw_tilemap_height(mapa)
inicio = fw_tilemap_object_find(mapa, "inicio")
meta = fw_tilemap_object_find(mapa, "meta")
buscar_monedas()

# el heroe choca con la capa "suelo" y se sube a "plataformas" desde abajo
heroe = fw_body_create(0, 0, ANCHO_HEROE, ALTO_HEROE)
fw_body_set_gravity(heroe, GRAVEDAD, CAIDA_MAXIMA)
suelo = fw_tilemap_layer_find(mapa, "suelo")
plataformas = fw_tilemap_layer_find(mapa, "plataformas")
fw_body_set_tilemap(heroe, mapa, suelo, plataformas)

brillos = fw_emitter_create(FW_PARTICLES_SPARKLE)
cartel = fw_tween_create(-40, 70, 0.9, FW_EASE_OUT_BOUNCE, FW_TWEEN_ONCE)

# la camara no muestra nada fuera del mapa
fw_camera_set_bounds(0, 0, fw_tilemap_width(mapa), alto_mapa)
hay_que_reiniciar = True

while fw_frame():
    # entrada
    if hay_que_reiniciar or fw_was_key_pressed(FW_KEY_R):
        hay_que_reiniciar = False
        reiniciar_nivel()
    mover_heroe()

    # logica
    if fw_body_y(heroe) > alto_mapa:
        hay_que_reiniciar = True            # se cayo en un pozo
    juntar_monedas()
    revisar_meta()
    fw_camera_follow(fw_body_x(heroe) + ANCHO_HEROE / 2, fw_body_y(heroe) + ALTO_HEROE / 2, 8)

    # dibujo
    dibujar_fondo()
    dibujar_mundo()

    # interfaz
    dibujar_interfaz()
    if fw_was_key_pressed(FW_KEY_ESCAPE):
        fw_quit()

fw_shutdown()
