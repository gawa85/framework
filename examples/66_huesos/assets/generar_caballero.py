"""Genera el caballero del ejemplo 66 en formato DragonBones 5.5:

    caballero_tex.png   las piezas (torso, casco, brazos, piernas, armas)
    caballero_tex.json  el atlas: donde esta cada pieza en el png
    caballero_ske.json  huesos, piezas y animaciones (quieto, caminar, atacar)
    segmento.png        un pedazo de tentaculo (el ejemplo lo arma en codigo)

    py generar_caballero.py

Lo mismo que exporta DragonBones Pro; un personaje hecho alla se carga igual.
"""
import json
import os
import struct
import zlib

AQUI = os.path.dirname(os.path.abspath(__file__))
CUADROS_POR_SEGUNDO = 24

ACERO = (150, 156, 166)
ACERO_CLARO = (196, 202, 210)
ACERO_OSCURO = (88, 92, 104)
CUERO = (92, 64, 44)
CUERO_OSCURO = (60, 40, 28)
CAPA = (110, 24, 28)
CAPA_OSCURA = (70, 14, 18)
MADERA = (120, 82, 48)
ORO = (200, 160, 60)
NEGRO = (16, 14, 18)
CARNE = (120, 150, 90)
CARNE_OSCURA = (70, 100, 60)


def guardar_png(ruta, ancho, alto, pixeles):
    crudo = b"".join(b"\x00" + bytes(pixeles[y * ancho * 4:(y + 1) * ancho * 4]) for y in range(alto))

    def pedazo(tipo, datos):
        crc = zlib.crc32(tipo + datos) & 0xFFFFFFFF
        return struct.pack(">I", len(datos)) + tipo + datos + struct.pack(">I", crc)

    cabecera = struct.pack(">IIBBBBB", ancho, alto, 8, 6, 0, 0, 0)
    with open(ruta, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + pedazo(b"IHDR", cabecera)
                + pedazo(b"IDAT", zlib.compress(crudo, 9)) + pedazo(b"IEND", b""))


class Lienzo:
    def __init__(self, ancho, alto):
        self.ancho = ancho
        self.alto = alto
        self.pixeles = [0] * (ancho * alto * 4)

    def punto(self, x, y, color):
        if 0 <= x < self.ancho and 0 <= y < self.alto:
            i = (y * self.ancho + x) * 4
            self.pixeles[i:i + 4] = [color[0], color[1], color[2], 255]

    def caja(self, x, y, ancho, alto, color, borde=NEGRO):
        for j in range(alto):
            for i in range(ancho):
                orilla = i == 0 or j == 0 or i == ancho - 1 or j == alto - 1
                self.punto(x + i, y + j, borde if orilla else color)

    def linea_v(self, x, y, alto, color):
        for j in range(alto):
            self.punto(x, y + j, color)


# Cada pieza: (nombre, ancho, alto, funcion que la dibuja en (x, y))
def torso(l, x, y):
    l.caja(x, y, 14, 18, ACERO)
    l.caja(x + 2, y + 2, 10, 7, ACERO_CLARO)
    l.linea_v(x + 7, y + 9, 8, ACERO_OSCURO)
    l.caja(x, y + 13, 14, 3, CUERO)
    l.punto(x + 7, y + 14, ORO)


def casco(l, x, y):
    l.caja(x, y, 12, 13, ACERO)
    l.caja(x + 1, y + 1, 10, 4, ACERO_CLARO, ACERO)
    for i in range(6, 11):
        l.punto(x + i, y + 6, NEGRO)
    l.punto(x + 8, y + 8, NEGRO)
    l.punto(x + 9, y + 8, NEGRO)
    l.caja(x + 4, y - 0, 3, 2, CAPA, CAPA_OSCURA)


def brazo(l, x, y):
    l.caja(x, y, 6, 11, ACERO_OSCURO)
    l.linea_v(x + 2, y + 2, 7, ACERO)


def antebrazo(l, x, y):
    l.caja(x, y, 6, 10, CUERO)
    l.caja(x, y + 6, 6, 4, ACERO, NEGRO)


def muslo(l, x, y):
    l.caja(x, y, 7, 11, CUERO_OSCURO)
    l.linea_v(x + 3, y + 2, 7, CUERO)


def canilla(l, x, y):
    l.caja(x, y, 7, 11, ACERO_OSCURO)
    l.caja(x, y + 7, 9, 4, CUERO_OSCURO)


def espada(l, x, y):
    for j in range(20):
        l.punto(x + 2, y + j, ACERO_CLARO)
        l.punto(x + 1, y + j, ACERO)
        l.punto(x + 3, y + j, ACERO_OSCURO)
    l.punto(x + 2, y, NEGRO)
    l.caja(x, y + 20, 5, 2, ORO)
    l.linea_v(x + 2, y + 22, 5, CUERO)


def hacha(l, x, y):
    l.linea_v(x + 5, y + 2, 25, MADERA)
    l.linea_v(x + 6, y + 2, 25, CUERO_OSCURO)
    l.caja(x, y, 11, 9, ACERO)
    l.caja(x + 1, y + 1, 4, 7, ACERO_CLARO, ACERO)


def escudo(l, x, y):
    l.caja(x, y, 11, 15, CAPA)
    l.caja(x + 2, y + 2, 7, 11, CAPA_OSCURA, ORO)
    l.punto(x + 5, y + 7, ORO)


def capa(l, x, y):
    l.caja(x, y, 12, 22, CAPA, CAPA_OSCURA)
    for j in range(4, 20, 4):
        l.linea_v(x + 3 + (j // 4) % 3 * 2, y + j, 3, CAPA_OSCURA)


PIEZAS = [
    ("torso", 14, 18, torso), ("casco", 12, 13, casco), ("brazo", 6, 11, brazo),
    ("antebrazo", 6, 10, antebrazo), ("muslo", 7, 11, muslo), ("canilla", 9, 11, canilla),
    ("espada", 5, 27, espada), ("hacha", 11, 27, hacha), ("escudo", 11, 15, escudo),
    ("capa", 12, 22, capa),
]


def armar_atlas():
    ancho, alto = 128, 32
    lienzo = Lienzo(ancho, alto)
    partes, x = [], 1
    for nombre, w, h, dibujar in PIEZAS:
        dibujar(lienzo, x, 1)
        partes.append({"name": nombre, "x": x, "y": 1, "width": w, "height": h})
        x += w + 2
    guardar_png(os.path.join(AQUI, "caballero_tex.png"), ancho, alto, lienzo.pixeles)
    return {"name": "caballero", "imagePath": "caballero_tex.png", "width": ancho, "height": alto,
            "SubTexture": partes}


def hueso(nombre, padre, x, y, giro, largo):
    datos = {"name": nombre, "length": largo, "transform": {"x": x, "y": y, "skX": giro, "skY": giro}}
    if padre:
        datos["parent"] = padre
    return datos


# Huesos: y crece hacia abajo; el giro va como las agujas del reloj.
# Brazos y piernas cuelgan (90 grados); el torso apunta arriba (-90).
HUESOS = [
    hueso("raiz", "", 0, 0, 0, 0),
    hueso("cadera", "raiz", 0, -21, 0, 0),
    hueso("torso", "cadera", 0, 0, -90, 15),
    hueso("cabeza", "torso", 15, 0, 90, 10),
    hueso("capa", "torso", 13, 2, 180, 20),
    hueso("brazo_atras", "torso", 13, 1, 180, 9),
    hueso("antebrazo_atras", "brazo_atras", 9, 0, -20, 8),
    hueso("pierna_atras", "cadera", 0, -2, 90, 10),
    hueso("canilla_atras", "pierna_atras", 10, 0, 0, 10),
    hueso("pierna_frente", "cadera", 0, 2, 90, 10),
    hueso("canilla_frente", "pierna_frente", 10, 0, 0, 10),
    hueso("brazo_frente", "torso", 13, -1, 180, 9),
    hueso("antebrazo_frente", "brazo_frente", 9, 0, -30, 8),
    hueso("arma", "antebrazo_frente", 8, 0, -90, 22),
]


def pieza(nombre, hueso_padre, imagenes, x, y, giro):
    return (nombre, hueso_padre, imagenes, x, y, giro)


# En orden de dibujo (lo de atras primero). El giro de la imagen deshace
# el del hueso para que quede derecha.
PIEZAS_EN_HUESOS = [
    pieza("capa", "capa", ["capa"], 10, -3, -90),
    pieza("muslo_atras", "pierna_atras", ["muslo"], 5, 0, -90),
    pieza("canilla_atras", "canilla_atras", ["canilla"], 5, 1, -90),
    pieza("brazo_atras", "brazo_atras", ["brazo"], 4, 0, -90),
    pieza("antebrazo_atras", "antebrazo_atras", ["antebrazo"], 4, 0, -90),
    pieza("escudo", "antebrazo_atras", ["escudo"], 8, -2, -70),
    pieza("muslo_frente", "pierna_frente", ["muslo"], 5, 0, -90),
    pieza("canilla_frente", "canilla_frente", ["canilla"], 5, 1, -90),
    pieza("torso", "torso", ["torso"], 8, 0, 90),
    pieza("cabeza", "cabeza", ["casco"], -1, -6, 0),
    pieza("brazo_frente", "brazo_frente", ["brazo"], 4, 0, -90),
    pieza("antebrazo_frente", "antebrazo_frente", ["antebrazo"], 4, 0, -90),
    pieza("arma", "arma", ["espada", "hacha"], 9, 0, 90),
]


def cuadros(llaves, total, campo):
    """[(cuadro, valor)...] -> la lista de DragonBones (cada uno con su duracion)"""
    salida = []
    for i, (cuadro, valor) in enumerate(llaves):
        siguiente = llaves[i + 1][0] if i + 1 < len(llaves) else total
        cosa = {"duration": siguiente - cuadro, "tweenEasing": 0}
        if campo == "rotate":
            cosa["rotate"] = valor
        else:
            cosa["x"], cosa["y"] = valor
        salida.append(cosa)
    return salida


def giros(total, por_hueso):
    return [{"name": h, "rotateFrame": cuadros(llaves, total, "rotate")} for h, llaves in por_hueso.items()]


def animaciones():
    quieto = {
        "name": "quieto", "duration": 48, "playTimes": 0,
        "bone": giros(48, {
            "brazo_frente": [(0, 0), (24, 4), (48, 0)],
            "brazo_atras": [(0, 0), (24, -3), (48, 0)],
            "capa": [(0, 0), (24, 5), (48, 0)],
        }) + [{"name": "cadera", "translateFrame": cuadros([(0, (0, 0)), (24, (0, 1)), (48, (0, 0))], 48, "xy")}],
    }
    caminar = {
        "name": "caminar", "duration": 24, "playTimes": 0,
        "frame": [{"duration": 0, "events": [{"name": "paso"}]}, {"duration": 12},
                  {"duration": 12, "events": [{"name": "paso"}]}],
        "bone": giros(24, {
            "pierna_frente": [(0, -30), (12, 30), (24, -30)],
            "canilla_frente": [(0, 10), (6, 40), (12, 0), (24, 10)],
            "pierna_atras": [(0, 30), (12, -30), (24, 30)],
            "canilla_atras": [(0, 0), (12, 10), (18, 40), (24, 0)],
            "brazo_frente": [(0, 20), (12, -20), (24, 20)],
            "brazo_atras": [(0, -20), (12, 20), (24, -20)],
            "capa": [(0, 15), (12, 25), (24, 15)],
            "torso": [(0, 4), (12, 4), (24, 4)],
        }) + [{"name": "cadera", "translateFrame": cuadros(
            [(0, (0, 0)), (6, (0, -2)), (12, (0, 0)), (18, (0, -2)), (24, (0, 0))], 24, "xy")}],
    }
    atacar = {
        "name": "atacar", "duration": 18, "playTimes": 1,
        "frame": [{"duration": 9}, {"duration": 9, "events": [{"name": "golpe"}]}],
        "bone": giros(18, {
            "brazo_frente": [(0, 0), (6, -200), (9, -70), (12, -40), (18, 0)],
            "antebrazo_frente": [(0, 0), (6, -40), (9, 20), (18, 0)],
            "torso": [(0, 0), (6, -10), (9, 15), (18, 0)],
            "capa": [(0, 0), (9, 30), (18, 0)],
            "pierna_frente": [(0, 0), (9, -25), (18, 0)],
            "pierna_atras": [(0, 0), (9, 20), (18, 0)],
        }),
    }
    return [quieto, caminar, atacar]


def armar_esqueleto():
    ranuras, imagenes = [], []
    for nombre, hueso_padre, nombres, x, y, giro in PIEZAS_EN_HUESOS:
        ranuras.append({"name": nombre, "parent": hueso_padre})
        imagenes.append({"name": nombre, "display": [
            {"name": n, "type": "image", "transform": {"x": x, "y": y, "skX": giro, "skY": giro}}
            for n in nombres]})
    return {
        "frameRate": CUADROS_POR_SEGUNDO, "name": "caballero", "version": "5.5",
        "compatibleVersion": "5.5",
        "armature": [{
            "type": "Armature", "frameRate": CUADROS_POR_SEGUNDO, "name": "caballero",
            "bone": HUESOS, "slot": ranuras, "skin": [{"name": "", "slot": imagenes}],
            "animation": animaciones(), "defaultActions": [{"gotoAndPlay": "quieto"}],
        }],
    }


def armar_segmento():
    lienzo = Lienzo(16, 10)
    lienzo.caja(0, 0, 16, 10, CARNE)
    for i in range(2, 14, 4):
        lienzo.punto(i, 3, CARNE_OSCURA)
        lienzo.punto(i + 1, 6, CARNE_OSCURA)
    guardar_png(os.path.join(AQUI, "segmento.png"), 16, 10, lienzo.pixeles)


if __name__ == "__main__":
    with open(os.path.join(AQUI, "caballero_tex.json"), "w", encoding="utf-8") as f:
        json.dump(armar_atlas(), f, indent=1)
    with open(os.path.join(AQUI, "caballero_ske.json"), "w", encoding="utf-8") as f:
        json.dump(armar_esqueleto(), f, indent=1)
    armar_segmento()
    print("listo")
