"""Genera las hojas de sprites del ejemplo 38 como las exporta Aseprite.
(Pixel art original, solo biblioteca estandar.)
Uso: python generar_assets.py

  caballero.png + caballero.json : formato "hash" (Aseprite: Exportar hoja de
      sprites, Hash). Cuadros recortados y empaquetados, etiquetas
      quieto_S, caminar_SO, atacar_N... (5 direcciones: el lado derecho se
      espeja) y dos slices: "pies" (con pivote) y "golpe" (la punta de la
      espada, solo en el cuadro que lastima).
  antorcha.png + antorcha.json   : formato "array", una etiqueta "arder" de ida
      y vuelta (pingpong).
"""
import json
import math
import os
import struct
import zlib

AQUI = os.path.dirname(os.path.abspath(__file__))
VACIO = (0, 0, 0, 0)

ANCHO = 32          # cada cuadro del caballero antes de recortar
ALTO = 40
PIES_X = 16         # donde apoya (el pivote del slice "pies")
PIES_Y = 37

# direccion -> hacia donde mira en pantalla (x, y)
DIRECCIONES = [("S", 0, 1), ("SO", -1, 1), ("O", -1, 0), ("NO", -1, -1), ("N", 0, -1)]


def guardar_png(nombre, img):
    alto, ancho = len(img), len(img[0])
    crudo = b"".join(b"\x00" + bytes(c for p in fila for c in p) for fila in img)

    def chunk(tipo, datos):
        crc = struct.pack(">I", zlib.crc32(tipo + datos) & 0xFFFFFFFF)
        return struct.pack(">I", len(datos)) + tipo + datos + crc
    cabecera = struct.pack(">IIBBBBB", ancho, alto, 8, 6, 0, 0, 0)
    png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", cabecera)
           + chunk(b"IDAT", zlib.compress(crudo, 9)) + chunk(b"IEND", b""))
    with open(os.path.join(AQUI, nombre), "wb") as f:
        f.write(png)


def lienzo(ancho, alto):
    return [[VACIO] * ancho for _ in range(alto)]


def punto(img, x, y, color):
    x = int(round(x))
    y = int(round(y))
    if 0 <= y < len(img) and 0 <= x < len(img[0]):
        img[y][x] = color + (255,) if len(color) == 3 else color


def rectangulo(img, x, y, ancho, alto, color):
    for fila in range(int(y), int(y + alto)):
        for col in range(int(x), int(x + ancho)):
            punto(img, col, fila, color)


def circulo(img, cx, cy, radio, color):
    for fila in range(int(cy - radio) - 1, int(cy + radio) + 2):
        for col in range(int(cx - radio) - 1, int(cx + radio) + 2):
            if (col + 0.5 - cx) ** 2 + (fila + 0.5 - cy) ** 2 <= radio * radio:
                punto(img, col, fila, color)


def linea(img, x0, y0, x1, y1, color, grosor=1):
    pasos = int(max(abs(x1 - x0), abs(y1 - y0)) * 2) + 1
    for i in range(pasos + 1):
        t = i / pasos
        x = x0 + (x1 - x0) * t
        y = y0 + (y1 - y0) * t
        rectangulo(img, x - grosor / 2 + 0.5, y - grosor / 2 + 0.5, grosor, grosor, color)


def contorno(img, color):
    """Borde oscuro alrededor de todo lo pintado: se lee mejor sobre el piso."""
    alto, ancho = len(img), len(img[0])
    borde = []
    for y in range(alto):
        for x in range(ancho):
            if img[y][x][3]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                vx, vy = x + dx, y + dy
                if 0 <= vx < ancho and 0 <= vy < alto and img[vy][vx][3] and img[vy][vx] != SOMBRA:
                    borde.append((x, y))
                    break
    for x, y in borde:
        img[y][x] = color + (255,)


SOMBRA = (0, 0, 0, 90)
ARMADURA = (150, 160, 178)
ARMADURA_CLARA = (196, 204, 220)
TABARDO = (170, 40, 46)
PIEL = (226, 180, 140)
ESPADA = (230, 232, 240)
EMPUNADURA = (120, 80, 40)
ESCUDO = (60, 90, 160)


def caballero(dx, dy, paso, ataque, respiro):
    """Un cuadro: paso 0..3 al caminar (-1 quieto), ataque 0..2 (-1 sin atacar)."""
    img = lienzo(ANCHO, ALTO)
    largo = math.hypot(dx, dy)
    ux, uy = dx / largo, dy / largo
    # sombra en el piso
    for fila in range(PIES_Y - 2, PIES_Y + 2):
        for col in range(PIES_X - 8, PIES_X + 9):
            if ((col + 0.5 - PIES_X) / 8) ** 2 + ((fila + 0.5 - PIES_Y) / 2) ** 2 <= 1:
                img[fila][col] = SOMBRA
    # piernas: se abren y cierran al caminar
    abre = 0
    if paso >= 0:
        abre = [2, 0, -2, 0][paso]
    lateral_x, lateral_y = -uy, ux                       # perpendicular a donde mira
    for lado, avance in ((-1, abre), (1, -abre)):
        px = PIES_X + lateral_x * 3 * lado + ux * avance
        py = PIES_Y - 1 + avance * uy * 0.5
        linea(img, px, py - 8, px, py, ARMADURA, 3)
    # cuerpo y cabeza
    cuerpo_y = PIES_Y - 21 - respiro
    if paso in (1, 3):
        cuerpo_y -= 1
    # la espada: atras si mira al norte, adelante si mira al sur
    mano_x = PIES_X + lateral_x * 7
    mano_y = cuerpo_y + 9
    giro = [-2.2, 0.0, 0.6][ataque] if ataque >= 0 else -0.9
    largo_espada = [8, 14, 11][ataque] if ataque >= 0 else 9
    angulo = math.atan2(uy, ux) + giro
    punta_x = mano_x + math.cos(angulo) * largo_espada
    punta_y = mano_y + math.sin(angulo) * largo_espada - (6 if ataque < 0 else 0)

    def espada():
        linea(img, mano_x, mano_y, punta_x, punta_y, ESPADA, 2)
        rectangulo(img, mano_x - 1, mano_y - 1, 3, 3, EMPUNADURA)

    if dy < 0:
        espada()
    rectangulo(img, PIES_X - 6, cuerpo_y, 12, 13, ARMADURA)
    rectangulo(img, PIES_X - 6, cuerpo_y, 12, 2, ARMADURA_CLARA)
    if dy >= 0:
        rectangulo(img, PIES_X - 3, cuerpo_y + 2, 6, 11, TABARDO)
    circulo(img, PIES_X + ux * 0.5, cuerpo_y - 4, 5, ARMADURA_CLARA)
    if dy > 0 or dx != 0:                                # la visera, si se le ve la cara
        visera_x = PIES_X + ux * 2
        rectangulo(img, visera_x - 2 + min(0, dx), cuerpo_y - 5, 4, 2, (40, 40, 52))
    rectangulo(img, PIES_X - 1, cuerpo_y - 11, 2, 3, TABARDO)   # el penacho
    escudo_x = PIES_X - lateral_x * 7
    if dy <= 0 or dx != 0:
        circulo(img, escudo_x, cuerpo_y + 7, 3.5, ESCUDO)
    if dy >= 0:
        espada()
    contorno(img, (28, 24, 36))
    return img, (punta_x, punta_y)


def recortar(img):
    """La parte usada del cuadro: (x, y, ancho, alto), como el 'trim' de Aseprite."""
    filas = [y for y, fila in enumerate(img) if any(p[3] for p in fila)]
    cols = [x for x in range(len(img[0])) if any(fila[x][3] for fila in img)]
    if not filas:
        return 0, 0, 1, 1
    return cols[0], filas[0], cols[-1] - cols[0] + 1, filas[-1] - filas[0] + 1


def empaquetar(cuadros, ancho_hoja):
    """Pone los recortes en estantes, de izquierda a derecha. Devuelve hoja y lugares."""
    lugares = []
    x = y = alto_estante = 0
    for img, (rx, ry, rw, rh) in cuadros:
        if x + rw > ancho_hoja:
            x = 0
            y += alto_estante + 1
            alto_estante = 0
        lugares.append((x, y))
        x += rw + 1
        alto_estante = max(alto_estante, rh)
    hoja = lienzo(ancho_hoja, y + alto_estante)
    for (img, (rx, ry, rw, rh)), (hx, hy) in zip(cuadros, lugares):
        for fila in range(rh):
            for col in range(rw):
                hoja[hy + fila][hx + col] = img[ry + fila][rx + col]
    return hoja, lugares


def datos_cuadro(lugar, recorte, ancho, alto, duracion):
    hx, hy = lugar
    rx, ry, rw, rh = recorte
    return {"frame": {"x": hx, "y": hy, "w": rw, "h": rh}, "rotated": False,
            "trimmed": True, "spriteSourceSize": {"x": rx, "y": ry, "w": rw, "h": rh},
            "sourceSize": {"w": ancho, "h": alto}, "duration": duracion}


def generar_caballero():
    cuadros = []
    duraciones = []
    etiquetas = []
    golpes = []
    for nombre, dx, dy in DIRECCIONES:
        primero = len(cuadros)
        for respiro in (0, 1):
            cuadros.append(caballero(dx, dy, -1, -1, respiro)[0])
            duraciones.append(450)
        etiquetas.append({"name": "quieto_" + nombre, "from": primero, "to": primero + 1,
                          "direction": "forward", "color": "#000000ff"})
        primero = len(cuadros)
        for paso in range(4):
            cuadros.append(caballero(dx, dy, paso, -1, 0)[0])
            duraciones.append(120)
        etiquetas.append({"name": "caminar_" + nombre, "from": primero, "to": primero + 3,
                          "direction": "forward", "color": "#000000ff"})
        primero = len(cuadros)
        for ataque, duracion in ((0, 90), (1, 70), (2, 160)):
            img, punta = caballero(dx, dy, -1, ataque, 0)
            cuadros.append(img)
            duraciones.append(duracion)
            if ataque == 1:
                golpes.append((len(cuadros) - 1, punta))
        etiquetas.append({"name": "atacar_" + nombre, "from": primero, "to": primero + 2,
                          "direction": "forward", "color": "#000000ff", "repeat": "1"})
    recortes = [recortar(img) for img in cuadros]
    hoja, lugares = empaquetar(list(zip(cuadros, recortes)), 256)
    guardar_png("caballero.png", hoja)

    marcos = {}
    for i in range(len(cuadros)):
        marcos[f"caballero {i}.aseprite"] = datos_cuadro(lugares[i], recortes[i], ANCHO, ALTO,
                                                          duraciones[i])
    # "golpe": un rectangulo en la punta en el cuadro que lastima; vacio en el siguiente
    claves_golpe = []
    for cuadro, (punta_x, punta_y) in golpes:
        limites = {"x": int(punta_x) - 4, "y": int(punta_y) - 4, "w": 8, "h": 8}
        claves_golpe.append({"frame": cuadro, "bounds": limites})
        claves_golpe.append({"frame": cuadro + 1, "bounds": {"x": 0, "y": 0, "w": 0, "h": 0}})
    pies = {"frame": 0, "bounds": {"x": PIES_X - 4, "y": PIES_Y - 3, "w": 8, "h": 4},
            "pivot": {"x": 4, "y": 3}}
    datos = {"frames": marcos,
             "meta": {"app": "https://www.aseprite.org/", "version": "1.3",
                      "image": "caballero.png", "format": "RGBA8888",
                      "size": {"w": len(hoja[0]), "h": len(hoja)}, "scale": "1",
                      "frameTags": etiquetas, "layers": [],
                      "slices": [{"name": "pies", "color": "#0000ffff", "keys": [pies]},
                                 {"name": "golpe", "color": "#ff0000ff", "keys": claves_golpe}]}}
    with open(os.path.join(AQUI, "caballero.json"), "w") as f:
        json.dump(datos, f, indent=1)


def antorcha(cuadro):
    img = lienzo(16, 32)
    rectangulo(img, 7, 14, 3, 17, (110, 74, 40))               # el palo
    rectangulo(img, 6, 12, 5, 3, (70, 60, 56))
    alto_llama = [7, 9, 8, 10][cuadro]
    corrimiento = [0, 1, -1, 0][cuadro]
    for i in range(alto_llama):
        ancho = max(1, 5 - abs(i - 2) // 2 - i // 3)
        x = 8 - ancho // 2 + (corrimiento if i > 3 else 0)
        color = (240, 120, 30)
        if i >= alto_llama - 2:
            color = (250, 200, 80)                             # la punta, mas clara
        rectangulo(img, x, 11 - i, ancho, 1, color)
    rectangulo(img, 8, 9, 1, 2, (255, 240, 170))
    contorno(img, (40, 26, 20))
    return img


def generar_antorcha():
    cuadros = [antorcha(i) for i in range(4)]
    recortes = [recortar(img) for img in cuadros]
    hoja, lugares = empaquetar(list(zip(cuadros, recortes)), 128)
    guardar_png("antorcha.png", hoja)
    duraciones = [90, 110, 90, 120]
    marcos = []
    for i in range(4):
        marco = datos_cuadro(lugares[i], recortes[i], 16, 32, duraciones[i])
        marco["filename"] = f"antorcha {i}.aseprite"
        marcos.append(marco)
    datos = {"frames": marcos,
             "meta": {"app": "https://www.aseprite.org/", "version": "1.3",
                      "image": "antorcha.png", "format": "RGBA8888",
                      "size": {"w": len(hoja[0]), "h": len(hoja)}, "scale": "1",
                      "frameTags": [{"name": "arder", "from": 0, "to": 3,
                                     "direction": "pingpong", "color": "#000000ff"}],
                      "slices": [{"name": "pies", "color": "#0000ffff",
                                  "keys": [{"frame": 0, "bounds": {"x": 6, "y": 28, "w": 4, "h": 3},
                                            "pivot": {"x": 2, "y": 3}}]}]}}
    with open(os.path.join(AQUI, "antorcha.json"), "w") as f:
        json.dump(datos, f, indent=1)


generar_caballero()
generar_antorcha()
print("listo: caballero.png/json y antorcha.png/json")
