"""Ejemplo 94 - Materia: oxido, fuego, rayo y veneno

Nadie programo "acero + rayo" ni "cuero + fuego": cada material tiene
propiedades (conduce, arde, se oxida, brilla) y cada cosa tiene estados
(mojada, oxidada, ardiendo, envenenada). Las leyes naturales del motor
hacen el resto. Bajo la lluvia, la espada de hierro se oxida rapido, la de
acero lento y la templada casi nada; oxidada brilla menos y refleja menos
la luz del brasero (aceitada no se oxida). El heroe camina por hongos que
confunden (las flechas se invierten), un charco de veneno y un brasero:
con cuero se prende fuego, con placas de acero no arde pero quema de
caliente. Un rayo electrocuta mucho mas con placas, y mojado peor.
Todo tiene remedio: el agua apaga, tirarse al piso apaga y descarga
(la tierra se lleva la electricidad), el antidoto cura, y casi todo
se va solo con el tiempo.
El tiempo corre rapido: cada cuadro pasan 0.125 segundos.

  Izq Der    caminar (confundido, al reves; aturdido, no puede)
  L          lluvia si / no
  R          cae un rayo
  B          un balde de agua encima (apaga el fuego, lava)
  T          tirarse al piso (apaga el fuego, descarga el rayo)
  P          tomar un antidoto
  O          aceitar las espadas
  A          cambiar la armadura (cuero o placas de acero)
  Esc        salir

Novedades: fw_matter_create, fw_matter_free, fw_matter_add_nature,
fw_matter_load, fw_matter_clear, fw_matter_set_property, fw_matter_property,
fw_matter_add_rule, fw_matter_add_block, fw_matter_add_change,
fw_matter_set_fade, fw_matter_thing, fw_matter_remove, fw_matter_material,
fw_matter_expose, fw_matter_hit, fw_matter_update, fw_matter_state,
fw_matter_set_state, fw_matter_rose, fw_matter_fell, fw_matter_value.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "bindings", "python"))
from fw import *

ANCHO = 320
ALTO = 180
ZOOM = 4
PASO = 0.125            # segundos que pasan en cada cuadro
PISO = 130              # donde pisa el heroe
SE_VE_AVISO = 90        # cuadros que se ve lo que paso
HONGOS_DESDE = 136      # las zonas del piso, en x
HONGOS_HASTA = 164
VENENO_DESDE = 188
VENENO_HASTA = 216
BRASERO_DESDE = 268
BRASERO_HASTA = 296

METAL = ["iron", "steel", "tempered_steel"]
NOMBRE_METAL = ["hierro", "acero", "templado"]
MATERIAL_ARMADURA = ["leather", "steel"]
NOMBRE_ARMADURA = ["cuero", "placas"]

leyes = 0               # las leyes naturales
espadas = [0, 0, 0]     # las cosas: una por metal
armadura = 0
heroe = 0
tipo_armadura = 0       # indice en MATERIAL_ARMADURA
x = 120                 # donde esta el heroe
llueve = 0
cuadro = 0
aviso_tiempo = 0
aviso = ""


def avisar(texto):
    global aviso, aviso_tiempo
    aviso = texto
    aviso_tiempo = SE_VE_AVISO


def cerca(desde, hasta):
    return desde <= x <= hasta


def cuanto(cosa, estado):
    """Un estado en entero, de 0 a 100"""
    return int(fw_matter_state(leyes, cosa, estado) * 100.0)


def preparar():
    global leyes, armadura, heroe
    leyes = fw_matter_create()
    fw_matter_add_nature(leyes)
    for i in range(3):
        espadas[i] = fw_matter_thing(leyes, METAL[i])
    armadura = fw_matter_thing(leyes, MATERIAL_ARMADURA[tipo_armadura])
    heroe = fw_matter_thing(leyes, "flesh")


def cambiar_armadura():
    """Se saca una y se pone la otra: la nueva llega seca y limpia"""
    global armadura, tipo_armadura
    fw_matter_remove(leyes, armadura)
    tipo_armadura = 1 - tipo_armadura
    armadura = fw_matter_thing(leyes, MATERIAL_ARMADURA[tipo_armadura])


def rayo():
    """El rayo cae en la armadura, y a la persona le llega lo que conduce"""
    fw_matter_hit(leyes, armadura, "lightning", 1)
    fw_matter_hit(leyes, heroe, "lightning", fw_matter_value(leyes, armadura, "conduct"))


def balde():
    fw_matter_hit(leyes, armadura, "water", 1)
    fw_matter_hit(leyes, heroe, "water", 1)


def tirarse_al_piso():
    """Rodar por el piso: la tierra apaga el fuego y se lleva la electricidad"""
    fw_matter_hit(leyes, armadura, "ground", 1)
    fw_matter_hit(leyes, heroe, "ground", 1)


def caminar():
    global x
    if cuanto(heroe, "stunned") >= 30:
        return
    hacia = 0
    if fw_is_key_down(FW_KEY_LEFT):  hacia = -1
    if fw_is_key_down(FW_KEY_RIGHT): hacia = 1
    if cuanto(heroe, "confused") >= 50:
        hacia = -hacia
    x += hacia
    if x < 110: x = 110
    if x > 304: x = 304


def teclas():
    global llueve
    if fw_was_key_pressed(FW_KEY_ESCAPE): fw_quit()
    if fw_was_key_pressed(FW_KEY_L):      llueve = 1 - llueve
    if fw_was_key_pressed(FW_KEY_R):      rayo()
    if fw_was_key_pressed(FW_KEY_B):      balde()
    if fw_was_key_pressed(FW_KEY_T):      tirarse_al_piso()
    if fw_was_key_pressed(FW_KEY_P):      fw_matter_hit(leyes, heroe, "antidote", 1)
    if fw_was_key_pressed(FW_KEY_A):      cambiar_armadura()
    if fw_was_key_pressed(FW_KEY_O):
        for i in range(3):
            fw_matter_set_state(leyes, espadas[i], "oiled", 1)
    caminar()


def exponer():
    """Lo que tiene cerca cada cosa: lluvia, hongos, veneno, fuego"""
    if llueve:
        for i in range(3):
            fw_matter_expose(leyes, espadas[i], "rain", 1)
        fw_matter_expose(leyes, armadura, "rain", 1)
        fw_matter_expose(leyes, heroe, "rain", 1)
    if cerca(HONGOS_DESDE, HONGOS_HASTA):
        fw_matter_expose(leyes, heroe, "spores", 1)
    if cerca(VENENO_DESDE, VENENO_HASTA):
        fw_matter_expose(leyes, heroe, "poison", 1)
    if cerca(BRASERO_DESDE, BRASERO_HASTA):
        fw_matter_expose(leyes, armadura, "fire", 1)
        fw_matter_expose(leyes, heroe, "fire", 0.3)


def contar():
    """Lo que acaba de pasar, en palabras"""
    if fw_matter_rose(leyes, armadura, "burning", 0.5):
        avisar(f"La armadura de {NOMBRE_ARMADURA[tipo_armadura]} se prende fuego")
    if fw_matter_fell(leyes, armadura, "burning", 0.5):
        avisar("Se apaga el fuego")
    if fw_matter_rose(leyes, armadura, "hot", 0.5):
        avisar(f"La armadura de {NOMBRE_ARMADURA[tipo_armadura]} quema de caliente")
    if fw_matter_rose(leyes, heroe, "stunned", 0.3):
        avisar("El rayo te aturde")
    if fw_matter_rose(leyes, heroe, "confused", 0.5):
        avisar("Confundido: las flechas van al reves")
    if fw_matter_rose(leyes, heroe, "poisoned", 0.5):
        avisar("Envenenado")
    if fw_matter_fell(leyes, heroe, "poisoned", 0.5):
        avisar("El veneno se va")
    if fw_matter_fell(leyes, heroe, "shocked", 0.1):
        avisar("Descargado")
    for i in range(3):
        if fw_matter_rose(leyes, espadas[i], "rust", 0.3):
            avisar(f"La espada de {NOMBRE_METAL[i]} se oxida")


def actualizar():
    global cuadro, aviso_tiempo
    cuadro += 1
    exponer()
    fw_matter_update(leyes, PASO)
    contar()
    if aviso_tiempo > 0:
        aviso_tiempo -= 1


def dibujar_lluvia():
    if not llueve:
        return
    for i in range(40):
        gota_x = (i * 37 + cuadro * 3) % ANCHO
        gota_y = (i * 53 + cuadro * 7) % 150
        fw_draw_line(gota_x, gota_y, gota_x - 2, gota_y + 6, fw_rgb(90, 100, 130))


def dibujar_espadas():
    """El brillo pinta la hoja; el oxido la tine de rojizo; con el brasero, refleja"""
    for i in range(3):
        brillo = int(fw_matter_value(leyes, espadas[i], "shine") * 100.0)
        oxido = cuanto(espadas[i], "rust")
        hoja_x = 24 + i * 26
        fw_fill_rect(hoja_x - 6, 112, 16, 4, fw_rgb(90, 70, 50))
        fw_fill_rect(hoja_x, 116, 4, 14, fw_rgb(70, 50, 36))
        fw_fill_rect(hoja_x, 50, 4, 62,
                     fw_rgb(60 + brillo + oxido // 2, 60 + brillo - oxido // 4,
                            70 + brillo - oxido // 2))
        fw_fill_rect(hoja_x + 1, 54, 1, brillo // 2, fw_rgb(255, 220, 160))   # el reflejo
        texto = f"{NOMBRE_METAL[i]:<8} oxido {oxido}"
        fw_draw_debug_text(texto, 4, 136 + i * 10, fw_rgb(200, 170, 140))


def dibujar_piso():
    fw_fill_rect(106, PISO + 14, 210, 4, fw_rgb(50, 46, 44))
    fw_fill_rect(HONGOS_DESDE, PISO + 10, HONGOS_HASTA - HONGOS_DESDE, 4, fw_rgb(150, 90, 160))
    fw_fill_rect(VENENO_DESDE, PISO + 12, VENENO_HASTA - VENENO_DESDE, 2, fw_rgb(80, 160, 60))
    llama = 6 + cuadro % 4
    fw_fill_rect(BRASERO_DESDE + 8, PISO + 6, 12, 8, fw_rgb(80, 70, 60))
    fw_fill_rect(BRASERO_DESDE + 10, PISO + 6 - llama, 8, llama, fw_rgb(240, 140, 40))


def dibujar_heroe():
    """El color dice como esta: ardiendo, electrizado, envenenado"""
    piel = fw_rgb(220, 190, 150)
    if cuanto(heroe, "poisoned") >= 50: piel = fw_rgb(150, 190, 120)
    color_armadura = fw_rgb(110, 80, 50) if tipo_armadura == 0 else fw_rgb(150, 150, 160)
    if cuanto(armadura, "hot") >= 50:     color_armadura = fw_rgb(200, 90, 60)
    if cuanto(armadura, "burning") >= 50: color_armadura = fw_rgb(250, 150, 40)
    if cuanto(heroe, "shocked") >= 30:    color_armadura = fw_rgb(250, 250, 150)
    fw_fill_rect(x - 3, PISO - 22, 6, 6, piel)
    fw_fill_rect(x - 5, PISO - 16, 10, 16, color_armadura)
    fw_fill_rect(x - 4, PISO, 3, 14, color_armadura)
    fw_fill_rect(x + 1, PISO, 3, 14, color_armadura)
    if cuanto(heroe, "confused") >= 50:
        fw_draw_debug_text("?", x - 3, PISO - 32, fw_rgb(240, 220, 120))


def dibujar_interfaz():
    texto = (f"{NOMBRE_ARMADURA[tipo_armadura]}  mojada {cuanto(armadura, 'wet')}  "
             f"calor {cuanto(armadura, 'hot')}  fuego {cuanto(armadura, 'burning')}")
    fw_draw_debug_text(texto, 4, 4, fw_rgb(220, 220, 230))
    texto = f"heroe  rayo {cuanto(heroe, 'shocked')}  aturdido {cuanto(heroe, 'stunned')}"
    fw_draw_debug_text(texto, 4, 14, fw_rgb(220, 220, 230))
    texto = f"veneno {cuanto(heroe, 'poisoned')}  confundido {cuanto(heroe, 'confused')}"
    fw_draw_debug_text(texto, 4, 24, fw_rgb(220, 220, 230))
    if llueve:
        fw_draw_debug_text("lluvia", ANCHO - 52, 14, fw_rgb(140, 160, 220))
    if aviso_tiempo > 0:
        fw_draw_debug_text(aviso, 4, ALTO - 12, fw_rgb(240, 200, 120))


def main():
    if not fw_init("94 - Materia", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE):
        return 1
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL)
    preparar()

    while fw_frame():
        # entrada
        teclas()

        # logica
        actualizar()

        # dibujo
        fw_clear(fw_rgb(16, 14, 20))
        dibujar_piso()
        dibujar_espadas()
        dibujar_heroe()
        dibujar_lluvia()

        # interfaz
        dibujar_interfaz()

    fw_matter_free(leyes)
    fw_shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
