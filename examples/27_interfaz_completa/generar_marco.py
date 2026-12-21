"""Genera assets/marco.png: piezas nine-slice para la interfaz del ejemplo 27.

  (0,0)  24x24 marco de panel (madera), borde 8
  (24,0) 16x16 boton (piedra), borde 4
  (40,0) 16x16 boton con el mouse encima (piedra clara con borde dorado), borde 4

  python generar_marco.py
"""
import os, random, struct, zlib

W, H = 56, 24
px = [(0, 0, 0, 0)] * (W * H)
random.seed(7)


def punto(x, y, c):
    px[y * W + x] = c


def var(c, k=10):
    d = random.randint(-k, k)
    return tuple(max(0, min(255, v + d)) for v in c[:3]) + (c[3],)


def caja(x0, y0, w, h, borde, fondo, claro, oscuro, linea, ruido=8):
    for y in range(h):
        for x in range(w):
            dentro = min(x, y, w - 1 - x, h - 1 - y)
            if dentro == 0:
                c = linea
            elif dentro < borde - 1:
                c = var(claro if (x < w / 2 and y < h / 2) or dentro == 1 else oscuro, ruido)
                if dentro == 1 and (x == 1 or y == 1):
                    c = var(claro, 4)
                elif dentro == 1:
                    c = var(oscuro, 4)
            elif dentro == borde - 1:
                c = linea
            else:
                c = var(fondo, ruido // 2)
            punto(x0 + x, y0 + y, c)


# panel de madera: vetas horizontales en el marco
caja(0, 0, 24, 24, 8, (38, 30, 34, 235), (150, 100, 55, 255), (110, 70, 38, 255), (30, 20, 14, 255))
for y in range(2, 6):
    for x in range(2, 22):
        if random.random() < 0.25:
            r, g, b, a = px[y * W + x]
            punto(x, y, (r - 25, g - 18, b - 10, a))
# clavos en las esquinas
for cx, cy in ((3, 3), (20, 3), (3, 20), (20, 20)):
    punto(cx, cy, (210, 200, 170, 255))
caja(24, 0, 16, 16, 4, (78, 80, 96, 255), (130, 132, 150, 255), (52, 54, 66, 255), (20, 20, 26, 255), 6)
caja(40, 0, 16, 16, 4, (104, 100, 112, 255), (240, 205, 110, 255), (170, 130, 60, 255), (40, 30, 10, 255), 6)

if __name__ == "__main__":
    aca = os.path.join(os.path.dirname(os.path.abspath(__file__)), "assets")
    os.makedirs(aca, exist_ok=True)
    crudo = b"".join(b"\0" + bytes(v for p in px[y * W:(y + 1) * W] for v in p) for y in range(H))
    trozo = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    with open(os.path.join(aca, "marco.png"), "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + trozo(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 6, 0, 0, 0))
                + trozo(b"IDAT", zlib.compress(crudo, 9)) + trozo(b"IEND", b""))
    print("listo: assets/marco.png")
