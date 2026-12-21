"""Genera los PNG del ejemplo 05 (pixel art original, solo biblioteca estandar).
Uso: python generar_assets.py   -> slime.png (4 cuadros de 16x16), moneda.png, piso.png
"""
import os, random, struct, zlib

AQUI = os.path.dirname(os.path.abspath(__file__))


def guardar_png(nombre, ancho, alto, pixeles):
    """pixeles: lista de filas, cada fila lista de (r, g, b, a)."""
    crudo = b"".join(b"\x00" + bytes(c for p in fila for c in p) for fila in pixeles)
    def chunk(tipo, datos):
        return struct.pack(">I", len(datos)) + tipo + datos + struct.pack(">I", zlib.crc32(tipo + datos) & 0xFFFFFFFF)
    png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", ancho, alto, 8, 6, 0, 0, 0))
           + chunk(b"IDAT", zlib.compress(crudo, 9)) + chunk(b"IEND", b""))
    with open(os.path.join(AQUI, nombre), "wb") as f:
        f.write(png)


VACIO = (0, 0, 0, 0)
NEGRO = (20, 16, 32, 255)
BLANCO = (255, 255, 255, 255)


def lienzo(w, h):
    return [[VACIO] * w for _ in range(h)]


def slime():
    """Gota verde que rebota: 4 cuadros con distinto ancho/alto (aplastar y estirar)."""
    formas = [(7.0, 5.0), (6.5, 5.5), (6.0, 6.5), (6.5, 5.5)]   # (radio x, radio y)
    img = lienzo(64, 16)
    for cuadro, (rx, ry) in enumerate(formas):
        cx, base = cuadro * 16 + 7.5, 15
        cy = base - ry
        for y in range(16):
            for x in range(cuadro * 16, cuadro * 16 + 16):
                d = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2
                if y > base:
                    continue
                if d <= 0.72:
                    img[y][x] = (92, 214, 120, 255) if y < cy else (58, 170, 92, 255)
                elif d <= 1.0:
                    img[y][x] = (30, 90, 60, 255)
        ojo_y = int(cy)
        for dx in (-2, 2):
            img[ojo_y][int(cx + dx)] = NEGRO
        img[int(cy - ry * 0.55)][int(cx - rx * 0.45)] = BLANCO     # brillo
    guardar_png("slime.png", 64, 16, img)


def moneda():
    img = lienzo(16, 16)
    for y in range(16):
        for x in range(16):
            d = ((x - 7.5) ** 2 + (y - 7.5) ** 2) ** 0.5
            if d <= 5.5:
                img[y][x] = (250, 206, 60, 255)
            elif d <= 7.0:
                img[y][x] = (184, 120, 24, 255)
    for y in range(5, 11):
        img[y][7] = img[y][8] = (255, 240, 150, 255)               # marca central
    guardar_png("moneda.png", 16, 16, img)


def piso():
    rnd = random.Random(7)
    img = lienzo(16, 16)
    for y in range(16):
        for x in range(16):
            v = rnd.random()
            img[y][x] = (44, 78, 52, 255) if v < 0.15 else (52, 92, 60, 255) if v < 0.85 else (64, 110, 70, 255)
    guardar_png("piso.png", 16, 16, img)


if __name__ == "__main__":
    slime(); moneda(); piso()
    print("assets generados en", AQUI)
