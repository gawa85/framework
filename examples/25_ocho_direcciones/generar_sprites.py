"""Genera las hojas de sprites del ejemplo 25 (solo biblioteca estandar).

  heroe.png     : 8 filas (S, SO, O, NO, N, NE, E, SE) x 7 columnas
  esqueleto.png : 5 filas (S, SO, O, NO, N): el lado derecho se espeja en el juego
Columnas: 0..3 caminar, 4..6 atacar. Cuadros de 24x32, pies en (12, 29).

  python generar_sprites.py
"""
import math, os, struct, zlib

W, H, COLS = 24, 32, 7
ANGULOS = {"S": 90, "SO": 135, "O": 180, "NO": 225, "N": 270, "NE": 315, "E": 0, "SE": 45}


class Lienzo:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.px = [(0, 0, 0, 0)] * (w * h)

    def punto(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            r, g, b, a = self.px[y * self.w + x]
            k = c[3] / 255
            na = a + (255 - a) * k
            mix = lambda s, d: round(s * k + d * (1 - k)) if na else 0
            self.px[y * self.w + x] = (mix(c[0], r), mix(c[1], g), mix(c[2], b), round(na))

    def elipse(self, cx, cy, rx, ry, c):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2 <= 1:
                    self.punto(x, y, c)

    def linea(self, x0, y0, x1, y1, c, grosor=1.6):
        pasos = int(max(abs(x1 - x0), abs(y1 - y0)) * 4) + 1
        hechos = set()
        for i in range(pasos + 1):
            t = i / pasos
            x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
            r = grosor / 2
            for py in range(int(y - r) - 1, int(y + r) + 2):
                for px in range(int(x - r) - 1, int(x + r) + 2):
                    if (px + 0.5 - x) ** 2 + (py + 0.5 - y) ** 2 <= r * r and (px, py) not in hechos:
                        hechos.add((px, py))
                        self.punto(px, py, c)

    def contorno(self, c):
        """Borde oscuro de 1 pixel alrededor de lo dibujado (se lee mejor)."""
        lleno = [p[3] > 120 for p in self.px]
        for y in range(self.h):
            for x in range(self.w):
                if lleno[y * self.w + x]:
                    continue
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < self.w and 0 <= ny < self.h and lleno[ny * self.w + nx]:
                        self.px[y * self.w + x] = c
                        break


def personaje(angulo, col, esqueleto):
    lz = Lienzo(W, H)
    fx, fy = math.cos(math.radians(angulo)), math.sin(math.radians(angulo))
    px, py = -fy, fx                                   # perpendicular (mano derecha)
    cuerpo = (225, 220, 200, 255) if esqueleto else (60, 90, 200, 255)
    piel = (235, 230, 210, 255) if esqueleto else (240, 200, 160, 255)
    atacando = col >= 4
    paso = 0 if atacando else [0, 1, 0, -1][col] * 2.5

    # piernas (se cruzan al caminar, en la direccion en que mira)
    for lado in (-1, 1):
        bx, by = 12 + px * 2.2 * lado, 24
        ox, oy = fx * paso * lado, fy * paso * lado * 0.5
        lz.linea(bx, by, bx + ox, by + 4 + oy, (220, 215, 195, 255) if esqueleto else (70, 50, 40, 255), 2.4)

    # arma: al atacar barre de un lado al otro
    if atacando:
        giro = [-70, 0, 70][col - 4]
        a = math.radians(angulo + giro)
        mano = (12 + px * 4, 18 + py * 2)
        punta = (mano[0] + math.cos(a) * 11, mano[1] + math.sin(a) * 7)
    else:
        mano = (12 + px * 5, 19 + py * 2)
        punta = (mano[0] + fx * 3, mano[1] + 7)
    arma = lambda: lz.linea(mano[0], mano[1], punta[0], punta[1], (200, 205, 220, 255), 1.8)
    escudo = lambda: lz.elipse(12 - px * 5.5, 18 - py * 2, 3.2, 4, (130, 80, 40, 255)) if esqueleto else None
    detras = fy < -0.2                                  # mirando al fondo: el arma queda detras
    if detras:
        arma()
    else:
        escudo()

    lz.elipse(12, 18.5, 5.5, 5.5, cuerpo)              # cuerpo
    if esqueleto:
        for k in (-2, 0, 2):
            lz.linea(9, 18 + k, 15, 18 + k, (150, 140, 120, 255), 1)
    hx, hy = 12 + fx * 1.2, 10.5 + fy * 0.6
    lz.elipse(hx, hy, 4.8, 4.6, piel)                   # cabeza
    if fy > -0.35:                                      # se le ve la cara
        for lado in (-1, 1):
            ex, ey = hx + fx * 2.2 + px * 1.8 * lado, hy + 0.5 + fy * 0.6
            if esqueleto:
                lz.elipse(ex, ey, 1.2, 1.3, (30, 20, 20, 255))
            else:
                lz.punto(round(ex - 0.5), round(ey - 0.5), (30, 30, 50, 255))
    elif not esqueleto:
        lz.elipse(hx, hy - 0.5, 4.4, 3.8, (90, 60, 30, 255))   # pelo (de espaldas)
    if not esqueleto:
        lz.elipse(hx - fx * 0.6, hy - 3.5, 4.4, 1.8, (90, 60, 30, 255))
    if detras:
        escudo()
    else:
        arma()
    lz.contorno((20, 16, 24, 255))
    return lz


def hoja(filas, esqueleto, ruta):
    ancho, alto = W * COLS, H * len(filas)
    px = [(0, 0, 0, 0)] * (ancho * alto)
    for f, nombre in enumerate(filas):
        for c in range(COLS):
            lz = personaje(ANGULOS[nombre], c, esqueleto)
            for y in range(H):
                for x in range(W):
                    px[(f * H + y) * ancho + c * W + x] = lz.px[y * W + x]
    crudo = b"".join(b"\0" + bytes(v for p in px[y * ancho:(y + 1) * ancho] for v in p) for y in range(alto))
    trozo = lambda tipo, datos: struct.pack(">I", len(datos)) + tipo + datos + struct.pack(">I", zlib.crc32(tipo + datos))
    with open(ruta, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + trozo(b"IHDR", struct.pack(">IIBBBBB", ancho, alto, 8, 6, 0, 0, 0))
                + trozo(b"IDAT", zlib.compress(crudo, 9)) + trozo(b"IEND", b""))


if __name__ == "__main__":
    aca = os.path.join(os.path.dirname(os.path.abspath(__file__)), "assets")
    os.makedirs(aca, exist_ok=True)
    hoja(["S", "SO", "O", "NO", "N", "NE", "E", "SE"], False, os.path.join(aca, "heroe.png"))
    hoja(["S", "SO", "O", "NO", "N"], True, os.path.join(aca, "esqueleto.png"))
    print("listo: assets/heroe.png y assets/esqueleto.png")
