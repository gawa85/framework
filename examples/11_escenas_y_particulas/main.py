"""Ejemplo 11 - Escenas y particulas
Un mini juego completo: MENU -> JUEGO -> (PAUSA) -> FIN -> MENU.
Esquiva los meteoros y junta monedas. P o Escape pausa.
Novedades: fw_scene_go / fw_scene_current / fw_scene_entered (pantallas
con fundido), fw_scene_push / fw_scene_pop / fw_scene_below (pausa encima
del juego congelado), fw_emitter_* (nieve, fuego, explosiones, brillos,
humo) y fw_set_time_scale(0) para congelar todo.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

MENU, JUEGO, PAUSA, FIN = range(4)     # las escenas son numeros; MENU = 0 es la inicial
METEOROS = 7

if not fw_init("11 - Escenas y particulas", 960, 540, FW_INIT_RESIZABLE):
    sys.exit(1)
fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX)
fw_set_clear_color(fw_rgb(16, 18, 36))

slime = fw_texture_load("assets/slime.png")
moneda = fw_texture_load("assets/moneda.png")
titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 26)
letra = fw_font_load("assets/DejaVuSans.ttf", 11)
if not (slime and moneda and titulo and letra):
    print("Faltan archivos:", fw_last_error())
    fw_shutdown()
    sys.exit(1)

# Particulas: un preset y, si hace falta, ajustes
nieve = fw_emitter_create(FW_PARTICLES_SNOW)
fw_emitter_set_position(nieve, 160, -5)
fuego_izq = fw_emitter_create(FW_PARTICLES_FIRE)
fw_emitter_set_position(fuego_izq, 40, 120)
fuego_der = fw_emitter_create(FW_PARTICLES_FIRE)
fw_emitter_set_position(fuego_der, 280, 120)
boom = fw_emitter_create(FW_PARTICLES_EXPLOSION)
brillos = fw_emitter_create(FW_PARTICLES_SPARKLE)
humo = fw_emitter_create(FW_PARTICLES_SMOKE)
fw_emitter_set_rate(humo, 0)                   # sin emision propia: lo manejamos a mano
fw_emitter_set_life(humo, 0.4, 0.8)
fuegos_art = fw_emitter_create(FW_PARTICLES_EXPLOSION)
fw_emitter_set_gravity(fuegos_art, 0, 40)
fw_emitter_set_life(fuegos_art, 0.8, 1.4)


class Juego:
    def __init__(self):
        self.record = 0
        self.puntos = 0

    def nuevo_meteoro(self, m):
        m["radio"] = fw_random_float(5, 11)
        m["x"] = fw_random_float(10, 310)
        m["y"] = -m["radio"] - fw_random_float(0, 160)
        m["vel"] = fw_random_float(40, 90)

    def nueva_moneda(self):
        self.mon_x, self.mon_y = fw_random_float(16, 296), fw_random_float(40, 150)

    def empezar(self):
        self.x, self.y, self.vidas, self.puntos = 152.0, 150.0, 3, 0
        self.invencible, self.flip = 0.0, FW_FLIP_NONE
        self.meteoros = [{} for _ in range(METEOROS)]
        for m in self.meteoros:
            self.nuevo_meteoro(m)
        self.nueva_moneda()
        for e in (boom, brillos, humo):
            fw_emitter_clear(e)

    def actualizar(self):
        dt = fw_delta()
        ax, ay = fw_axis_x(), fw_axis_y()
        self.x = fw_clamp(self.x + ax * 120 * dt, 0, 304)
        self.y = fw_clamp(self.y + ay * 120 * dt, 20, 164)
        if ax < 0: self.flip = FW_FLIP_H
        if ax > 0: self.flip = FW_FLIP_NONE
        if ax or ay:                                   # estela de brillos al moverse
            fw_emitter_set_position(brillos, self.x + 8, self.y + 14)
            fw_emitter_burst(brillos, 1)
        if self.invencible > 0:
            self.invencible -= dt

        for m in self.meteoros:
            m["y"] += m["vel"] * dt
            if fw_random_int(0, 2) == 0:               # un mismo emisor deja humo detras de todos
                fw_emitter_set_position(humo, m["x"], m["y"] - m["radio"])
                fw_emitter_burst(humo, 1)
            if m["y"] - m["radio"] > 180:
                self.nuevo_meteoro(m)
                self.puntos += 1
            if self.invencible <= 0 and fw_circles_overlap(self.x + 8, self.y + 10, 6, m["x"], m["y"], m["radio"]):
                fw_emitter_set_position(boom, m["x"], m["y"])
                fw_emitter_burst(boom, 60)
                self.nuevo_meteoro(m)
                self.vidas -= 1
                self.invencible = 1.0
                if self.vidas == 0:
                    fw_scene_go(FIN)
        if fw_circles_overlap(self.x + 8, self.y + 10, 8, self.mon_x + 8, self.mon_y + 8, 7):
            fw_emitter_set_position(brillos, self.mon_x + 8, self.mon_y + 8)
            fw_emitter_burst(brillos, 30)
            self.puntos += 5
            self.nueva_moneda()

    def dibujar(self):
        fw_draw_texture(moneda, self.mon_x, self.mon_y)
        fw_emitter_draw(humo)
        for m in self.meteoros:
            r = m["radio"]
            fw_fill_circle(m["x"], m["y"], r, fw_rgb(120, 80, 60))
            fw_fill_circle(m["x"] - r * 0.3, m["y"] - r * 0.3, r * 0.4, fw_rgb(150, 105, 80))
        if self.invencible <= 0 or int(fw_time() * 12) % 2 == 0:   # parpadea si es invencible
            fw_draw_frame(slime, 16, 16, int(fw_time() * 8) % 4, self.x, self.y, self.flip)
        fw_emitter_draw(brillos)
        fw_emitter_draw(boom)
        fw_draw_text(letra, "Puntos: %d" % self.puntos, 6, 4, FW_WHITE)
        for i in range(self.vidas):
            fw_fill_circle(306 - i * 12, 11, 4, FW_RED)


juego = Juego()
proximo_fuego = 0.0

while fw_frame():
    escena = fw_scene_current()

    if escena == MENU:
        fw_emitter_draw(nieve)
        fw_fill_rect(36, 120, 8, 30, fw_rgb(90, 60, 40))       # antorchas
        fw_fill_rect(276, 120, 8, 30, fw_rgb(90, 60, 40))
        fw_emitter_draw(fuego_izq)
        fw_emitter_draw(fuego_der)
        fw_draw_text_aligned(titulo, "METEOROS", 160, 40, FW_ALIGN_CENTER, FW_YELLOW)
        if int(fw_scene_time() * 2) % 2 == 0:
            fw_draw_text_aligned(letra, "Enter para jugar", 160, 100, FW_ALIGN_CENTER, FW_WHITE)
        if juego.record > 0:
            fw_draw_text_aligned(letra, "Record: %d" % juego.record, 160, 150, FW_ALIGN_CENTER, FW_GRAY)
        if fw_was_key_pressed(FW_KEY_ENTER): fw_scene_go(JUEGO)
        if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()

    elif escena == JUEGO:
        if fw_scene_entered():                          # solo al llegar desde el menu/fin
            juego.empezar()
        juego.actualizar()
        juego.dibujar()
        if fw_was_key_pressed(FW_KEY_P) or fw_was_key_pressed(FW_KEY_ESCAPE):
            fw_set_time_scale(0)                        # congela movimiento y particulas
            fw_scene_push(PAUSA)

    elif escena == PAUSA:
        juego.dibujar()                                 # el juego de abajo, quieto
        fw_fill_rect(0, 0, 320, 180, fw_rgba(0, 0, 0, 150))
        fw_draw_text_aligned(titulo, "PAUSA", 160, 60, FW_ALIGN_CENTER, FW_WHITE)
        fw_draw_text_aligned(letra, "P: seguir   Q: salir al menu", 160, 105, FW_ALIGN_CENTER, FW_GRAY)
        if fw_was_key_pressed(FW_KEY_P) or fw_was_key_pressed(FW_KEY_ESCAPE):
            fw_set_time_scale(1)
            fw_scene_pop()
        elif fw_was_key_pressed(FW_KEY_Q):
            fw_set_time_scale(1)
            fw_scene_go(MENU)

    elif escena == FIN:
        if fw_scene_entered():
            juego.record = max(juego.record, juego.puntos)
        proximo_fuego -= fw_delta()
        if proximo_fuego <= 0:                          # fuegos artificiales de colores
            proximo_fuego = 0.4
            c = fw_hsv(fw_random_float(0, 360), 0.7, 1, 1)
            fw_emitter_set_colors(fuegos_art, c, c & 0xFFFFFF00)
            fw_emitter_set_position(fuegos_art, fw_random_float(40, 280), fw_random_float(30, 90))
            fw_emitter_burst(fuegos_art, 50)
        fw_emitter_draw(fuegos_art)
        fw_draw_text_aligned(titulo, "FIN", 160, 50, FW_ALIGN_CENTER, FW_RED)
        fw_draw_text_aligned(letra, "Puntos: %d   Record: %d" % (juego.puntos, juego.record),
                             160, 100, FW_ALIGN_CENTER, FW_WHITE)
        fw_draw_text_aligned(letra, "Enter: volver al menu", 160, 130, FW_ALIGN_CENTER, FW_GRAY)
        if fw_was_key_pressed(FW_KEY_ENTER): fw_scene_go(MENU)

fw_shutdown()
