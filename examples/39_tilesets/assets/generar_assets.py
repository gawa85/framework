"""Genera los tilesets del ejemplo 39 (pixel art original, solo biblioteca estandar).
Uso: python generar_assets.py

Las dos hojas de suelo tienen los mismos numeros de cuadro, asi el ejemplo
usa las mismas reglas para la vista cuadrada y la isometrica:

  suelo.png (tiles de 16x16) y suelo_iso.png (rombos de 32x16), 16 por fila:
     0..3    arena, 4 variantes
    16..62   pasto sobre arena, autotiling "blob" (47 tiles, en el orden de
             fw_autotile_blob_mask: el numero de vecinas de cada uno)
    64..79   agua con orilla, autotiling de bordes (16 tiles: N=1 E=2 S=4 O=8)
    80..95   el mismo agua, segundo paso de la animacion
  objetos.png (16x24) y objetos_iso.png (32x40):
     0..2    arboles, 3 variantes
     3..4    montanas, 2 variantes
"""
import math
import os
import random
import struct
import zlib

AQUI = os.path.dirname(os.path.abspath(__file__))
VACIO = (0, 0, 0, 0)
POR_FILA = 16

ARENA = (214, 190, 128)
ARENA_OSCURA = (190, 164, 104)
PASTO = (92, 152, 70)
PASTO_OSCURO = (74, 128, 58)
PASTO_CLARO = (120, 178, 84)
AGUA = (54, 104, 170)
AGUA_CLARA = (88, 140, 206)
ESPUMA = (214, 232, 240)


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


def ruido(x, y, semilla):
    """Un numero de 0 a 1 fijo para cada pixel."""
    h = (x * 73856093) ^ (y * 19349663) ^ (semilla * 83492791)
    h = (h ^ (h >> 13)) * 1274126177 & 0xFFFFFFFF
    return (h & 0xFFFF) / 65535.0


def blob_mascaras():
    """Los 47 numeros de vecinas del autotiling blob, en orden (como el motor)."""
    lista = []
    for m in range(256):
        queda = m & (1 | 4 | 16 | 64)
        if m & 2 and m & 1 and m & 4:
            queda |= 2
        if m & 8 and m & 4 and m & 16:
            queda |= 8
        if m & 32 and m & 16 and m & 64:
            queda |= 32
        if m & 128 and m & 64 and m & 1:
            queda |= 128
        if queda == m:
            lista.append(m)
    return lista


# ---- Que hay en cada punto de una casilla: u (columna) y v (fila) de 0 a 1 ----------

def cubre_blob(u, v, mascara, borde):
    """Pasto: el centro siempre; cerca de un lado o esquina, solo si hay vecino."""
    oeste, este = u < borde, u > 1 - borde
    norte, sur = v < borde, v > 1 - borde
    if norte and este:
        return bool(mascara & 2)
    if sur and este:
        return bool(mascara & 8)
    if sur and oeste:
        return bool(mascara & 32)
    if norte and oeste:
        return bool(mascara & 128)
    if norte:
        return bool(mascara & 1)
    if este:
        return bool(mascara & 4)
    if sur:
        return bool(mascara & 16)
    if oeste:
        return bool(mascara & 64)
    return True


def distancia_a_orilla(u, v, mascara):
    """Agua: que tan lejos esta el punto del lado donde hay tierra (0..1)."""
    lejos = 1.0
    if not mascara & 1:
        lejos = min(lejos, v)
    if not mascara & 2:
        lejos = min(lejos, 1 - u)
    if not mascara & 4:
        lejos = min(lejos, 1 - v)
    if not mascara & 8:
        lejos = min(lejos, u)
    return lejos


def color_arena(x, y, variante):
    if ruido(x, y, 10 + variante) < 0.12:
        return ARENA_OSCURA
    return ARENA


def color_pasto(x, y):
    n = ruido(x, y, 3)
    if n < 0.15:
        return PASTO_OSCURO
    if n > 0.93:
        return PASTO_CLARO
    return PASTO


def color_agua(x, y, mascara, paso, u, v):
    orilla = distancia_a_orilla(u, v, mascara)
    if orilla < 0.14:
        return color_arena(x, y, 0)
    if orilla < 0.22:
        return ESPUMA
    ola = math.sin((u * 2 + v) * 6.28 + paso * 3.14)
    if ola > 0.85 and ruido(x, y, 7) > 0.4:
        return AGUA_CLARA
    return AGUA


def pintar_casilla(hoja, cuadro, ancho, alto, iso, color_en):
    """Pinta un cuadro de la hoja: color_en(x, y, u, v) da el color de cada punto."""
    ox = (cuadro % POR_FILA) * ancho
    oy = (cuadro // POR_FILA) * alto
    for y in range(alto):
        for x in range(ancho):
            if iso:
                dx = (x + 0.5 - ancho / 2) / ancho
                dy = (y + 0.5) / alto
                u = dy + dx
                v = dy - dx
                if not (0 <= u < 1 and 0 <= v < 1):
                    continue
            else:
                u = (x + 0.5) / ancho
                v = (y + 0.5) / alto
            hoja[oy + y][ox + x] = color_en(ox + x, oy + y, u, v) + (255,)


def hoja_suelo(nombre, ancho, alto, iso):
    hoja = lienzo(ancho * POR_FILA, alto * 6)
    for variante in range(4):
        pintar_casilla(hoja, variante, ancho, alto, iso,
                       lambda x, y, u, v, var=variante: color_arena(x, y, var))
    for indice, mascara in enumerate(blob_mascaras()):
        def color(x, y, u, v, m=mascara):
            borde = 0.22 + (ruido(x, y, 5) - 0.5) * 0.08
            if cubre_blob(u, v, m, borde):
                return color_pasto(x, y)
            return color_arena(x, y, 1)
        pintar_casilla(hoja, 16 + indice, ancho, alto, iso, color)
    for paso in range(2):
        for mascara in range(16):
            def color(x, y, u, v, m=mascara, p=paso):
                return color_agua(x, y, m, p, u, v)
            pintar_casilla(hoja, 64 + paso * 16 + mascara, ancho, alto, iso, color)
    guardar_png(nombre, hoja)


# ---- Objetos altos: arboles y montanas -------------------------------------------------

def punto(img, x, y, color):
    if 0 <= y < len(img) and 0 <= x < len(img[0]):
        img[y][x] = color + (255,)


def arbol(img, ox, ancho, alto, variante):
    rnd = random.Random(variante)
    cx = ox + ancho // 2
    pie = alto - 2
    radio = ancho * (0.30 + 0.05 * variante)
    copa_y = pie - radio - ancho * 0.25
    for y in range(int(copa_y), pie + 1):                       # tronco
        for x in range(cx - max(1, ancho // 16), cx + max(1, ancho // 16) + 1):
            punto(img, x, y, (104, 70, 42))
    verdes = [(46, 104, 52), (38, 92, 60), (58, 116, 48)]
    for y in range(alto):
        for x in range(ox, ox + ancho):
            d = math.hypot(x + 0.5 - cx, (y + 0.5 - copa_y) * 1.1)
            if d <= radio + rnd.random() * 0.8:
                color = verdes[variante]
                if (x - cx) + (y - copa_y) < -radio * 0.4:
                    # la luz viene de arriba a la izquierda
                    color = tuple(min(255, c + 30) for c in color)
                elif (x - cx) + (y - copa_y) > radio * 0.6:
                    color = tuple(c - 14 for c in color)
                punto(img, x, y, color)
    contorno(img, ox, ancho, (24, 40, 26))


def montana(img, ox, ancho, alto, variante):
    cx = ox + ancho // 2 + (variante * 2 - 1)
    pie = alto - 2
    cima = int(alto * (0.15 + 0.1 * variante))
    media = ancho * 0.48
    for y in range(cima, pie + 1):
        t = (y - cima) / max(1, pie - cima)
        mitad = media * t
        for x in range(ox, ox + ancho):
            if abs(x + 0.5 - cx) <= mitad:
                color = (128, 122, 118) if x < cx else (98, 92, 92)
                if t < 0.3:
                    color = (236, 240, 244) if x < cx else (200, 206, 214)
                punto(img, x, y, color)
    contorno(img, ox, ancho, (44, 40, 44))


def contorno(img, ox, ancho, color):
    borde = []
    for y in range(len(img)):
        for x in range(ox, ox + ancho):
            if img[y][x][3]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                vx, vy = x + dx, y + dy
                if ox <= vx < ox + ancho and 0 <= vy < len(img) and img[vy][vx][3]:
                    borde.append((x, y))
                    break
    for x, y in borde:
        img[y][x] = color + (255,)


def hoja_objetos(nombre, ancho, alto):
    img = lienzo(ancho * 5, alto)
    for variante in range(3):
        arbol(img, variante * ancho, ancho, alto, variante)
    for variante in range(2):
        montana(img, (3 + variante) * ancho, ancho, alto, variante)
    guardar_png(nombre, img)


hoja_suelo("suelo.png", 16, 16, False)
hoja_suelo("suelo_iso.png", 32, 16, True)
hoja_objetos("objetos.png", 16, 24)
hoja_objetos("objetos_iso.png", 32, 40)
print("listo: suelo.png, suelo_iso.png, objetos.png, objetos_iso.png")
