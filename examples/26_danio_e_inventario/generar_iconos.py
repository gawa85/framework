"""Genera assets/objetos.png: los iconos del ejemplo 26 (solo biblioteca estandar).

Cada objeto ocupa su tamano en casillas de 16 px, uno al lado del otro:
  espada 1x3 | hacha 2x3 | escudo 2x2 | pocion 1x1 | anillo 1x1 | casco 2x2
(columna x = 0, 16, 48, 80, 96, 112). Los personajes son los del ejemplo 25.

  python generar_iconos.py
"""
import math, os, struct, zlib

CASILLA = 16
OBJETOS = [("espada", 1, 3), ("hacha", 2, 3), ("escudo", 2, 2), ("pocion", 1, 1), ("anillo", 1, 1), ("casco", 2, 2)]
ANCHO, ALTO = sum(c for _, c, _ in OBJETOS) * CASILLA, 3 * CASILLA
px = [(0, 0, 0, 0)] * (ANCHO * ALTO)


def punto(x, y, c):
    x, y = int(x), int(y)
    if 0 <= x < ANCHO and 0 <= y < ALTO:
        px[y * ANCHO + x] = c


def rect(x, y, w, h, c):
    for j in range(int(h)):
        for i in range(int(w)):
            punto(x + i, y + j, c)


def elipse(cx, cy, rx, ry, c, hueca=0):
    for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
        for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
            d = ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2
            if d <= 1 and (not hueca or d >= hueca):
                punto(x, y, c)


def linea(x0, y0, x1, y1, c, grosor=2):
    n = int(max(abs(x1 - x0), abs(y1 - y0)) * 3) + 1
    for k in range(n + 1):
        t = k / n
        rect(x0 + (x1 - x0) * t - grosor / 2 + 0.5, y0 + (y1 - y0) * t - grosor / 2 + 0.5, grosor, grosor, c)


def contorno(x0, w, c):
    lleno = [p[3] > 0 for p in px]
    for y in range(ALTO):
        for x in range(x0, x0 + w):
            if not lleno[y * ANCHO + x] and any(
                    0 <= x + dx < ANCHO and 0 <= y + dy < ALTO and lleno[(y + dy) * ANCHO + x + dx] and x0 <= x + dx < x0 + w
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                px[y * ANCHO + x] = c


ACERO, ACERO2, MADERA, ORO = (205, 210, 225, 255), (150, 158, 175, 255), (130, 85, 45, 255), (240, 200, 70, 255)
x = 0
# espada (en diagonal no: vertical, punta arriba)
linea(8, 3, 8, 32, ACERO, 3); linea(7, 4, 7, 31, (240, 244, 250, 255), 1)
rect(3, 32, 10, 3, ORO); rect(7, 35, 3, 8, MADERA); elipse(8.5, 44, 2.2, 2.2, ORO)
contorno(0, 16, (25, 20, 30, 255))
# hacha
x = 16
linea(x + 18, 6, x + 14, 44, MADERA, 3)
elipse(x + 12, 13, 10, 9, ACERO); elipse(x + 24, 13, 6, 9, (0, 0, 0, 0)); elipse(x + 8, 13, 5, 6, ACERO2)
contorno(16, 32, (25, 20, 30, 255))
# escudo
x = 48
elipse(x + 16, 15, 13, 14, (120, 40, 40, 255)); elipse(x + 16, 15, 13, 14, ORO, 0.75)
linea(x + 16, 4, x + 16, 27, ORO, 2); linea(x + 5, 15, x + 27, 15, ORO, 2); elipse(x + 16, 15, 3, 3, ACERO)
contorno(48, 32, (25, 20, 30, 255))
# pocion
x = 80
elipse(x + 8, 10, 5.5, 5, (220, 40, 60, 255)); rect(x + 6, 2, 4, 4, (180, 200, 220, 255)); rect(x + 6, 1, 4, 2, MADERA)
elipse(x + 6.5, 8.5, 1.3, 1.3, (255, 200, 210, 255))
contorno(80, 16, (25, 20, 30, 255))
# anillo
x = 96
elipse(x + 8, 9, 5.5, 5, ORO, 0.4); elipse(x + 8, 4, 2.5, 2.2, (80, 200, 240, 255))
contorno(96, 16, (25, 20, 30, 255))
# casco
x = 112
elipse(x + 16, 15, 12, 11, ACERO2); rect(x + 4, 15, 25, 10, ACERO2); rect(x + 8, 14, 16, 3, (40, 40, 50, 255))
rect(x + 15, 14, 3, 10, ACERO); linea(x + 16, 3, x + 16, 8, (200, 50, 50, 255), 3)
contorno(112, 32, (25, 20, 30, 255))

if __name__ == "__main__":
    aca = os.path.join(os.path.dirname(os.path.abspath(__file__)), "assets")
    os.makedirs(aca, exist_ok=True)
    crudo = b"".join(b"\0" + bytes(v for p in px[y * ANCHO:(y + 1) * ANCHO] for v in p) for y in range(ALTO))
    trozo = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    with open(os.path.join(aca, "objetos.png"), "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + trozo(b"IHDR", struct.pack(">IIBBBBB", ANCHO, ALTO, 8, 6, 0, 0, 0))
                + trozo(b"IDAT", zlib.compress(crudo, 9)) + trozo(b"IEND", b""))
    print("listo: assets/objetos.png")
