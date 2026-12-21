"""Genera los PNG isometricos del ejemplo 09 (pixel art original, solo biblioteca estandar).
Uso: python generar_assets.py
  pasto.png, tierra.png : piso, rombo de 32x16
  bloque.png            : cubo de piedra 32x32 (rombo arriba + dos caras)
  arbol.png             : 24x40, se apoya por los pies
  heroe.png             : 4 cuadros de 16x24 caminando
"""
import math, os, random, struct, zlib

AQUI = os.path.dirname(os.path.abspath(__file__))
VACIO = (0, 0, 0, 0)


def guardar_png(nombre, img):
    alto, ancho = len(img), len(img[0])
    crudo = b"".join(b"\x00" + bytes(c for p in fila for c in p) for fila in img)
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", ancho, alto, 8, 6, 0, 0, 0))
           + chunk(b"IDAT", zlib.compress(crudo, 9)) + chunk(b"IEND", b""))
    with open(os.path.join(AQUI, nombre), "wb") as f:
        f.write(png)


def lienzo(w, h):
    return [[VACIO] * w for _ in range(h)]


def en_rombo(x, y, cx, cy, rx=16, ry=8):
    return abs(x + 0.5 - cx) / rx + abs(y + 0.5 - cy) / ry <= 1.0


def borde_rombo(x, y, cx, cy, rx=16, ry=8):
    return 0.88 < abs(x + 0.5 - cx) / rx + abs(y + 0.5 - cy) / ry <= 1.0


def piso(nombre, base, oscuro, claro, semilla):
    rnd = random.Random(semilla)
    img = lienzo(32, 16)
    for y in range(16):
        for x in range(32):
            if en_rombo(x, y, 16, 8):
                v = rnd.random()
                c = oscuro if v < 0.18 else claro if v > 0.9 else base
                img[y][x] = c + (255,)
    guardar_png(nombre, img)


def bloque():
    rnd = random.Random(3)
    img = lienzo(32, 32)
    for y in range(32):
        for x in range(32):
            arriba = en_rombo(x, y, 16, 8)
            abajo = en_rombo(x, y, 16, 24)
            if not (arriba or abajo or 8 <= y <= 24):
                continue
            if arriba:
                c = (178, 178, 190) if not borde_rombo(x, y, 16, 8) else (210, 210, 222)
            elif x < 16:
                c = (128, 126, 140)
            else:
                c = (92, 90, 106)
            if rnd.random() < 0.12:                      # textura de piedra
                c = tuple(max(0, v - 18) for v in c)
            img[y][x] = c + (255,)
    guardar_png("bloque.png", img)


def arbol():
    img = lienzo(24, 40)
    for y in range(22, 40):                              # tronco
        for x in range(10, 14):
            img[y][x] = ((110, 72, 40) if x < 12 else (86, 54, 30)) + (255,)
    for y in range(24):                                  # copa
        for x in range(24):
            d = math.hypot(x + 0.5 - 12, y + 0.5 - 12)
            if d <= 11:
                luz = (x - 12) * -0.5 + (y - 12) * -0.5   # luz desde arriba-izquierda
                c = (60, 150, 70) if luz > 2 else (44, 120, 56) if luz > -3 else (32, 92, 44)
                img[y][x] = c + (255,)
    guardar_png("arbol.png", img)


def heroe():
    img = lienzo(64, 24)
    piel, pelo, remera, pantalon = (240, 196, 150), (90, 56, 30), (70, 110, 220), (50, 50, 70)
    for f in range(4):
        ox = f * 16
        paso = [0, 2, 0, -2][f]                          # balanceo de piernas/brazos
        for y in range(24):
            for x in range(16):
                px, py = x + 0.5, y + 0.5
                c = None
                if math.hypot(px - 8, py - 5) <= 3.6:
                    c = pelo if py < 4 else piel
                elif 9 <= y <= 16 and 5 <= x <= 10:
                    c = remera
                elif 10 <= y <= 15 and (x == 4 + (paso > 0)) or (10 <= y <= 15 and x == 11 - (paso < 0)):
                    c = piel                              # brazos
                elif 17 <= y <= 23:
                    izq = 5 + (paso if y > 19 else 0) // 2
                    der = 9 - (paso if y > 19 else 0) // 2
                    if izq <= x <= izq + 1 or der <= x <= der + 1:
                        c = pantalon if y < 22 else (30, 30, 30)
                if c:
                    img[y][ox + x] = c + (255,)
    guardar_png("heroe.png", img)


if __name__ == "__main__":
    piso("pasto.png", (84, 160, 76), (70, 140, 64), (104, 180, 92), 1)
    piso("tierra.png", (170, 134, 90), (150, 116, 76), (190, 154, 108), 2)
    bloque(); arbol(); heroe()
    print("assets generados en", AQUI)
