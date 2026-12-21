"""Genera assets/tiles.png (7 tiles de 16x16) para nivel.tmx. Solo biblioteca estandar.
 0 bloque | 1 rampa / | 2 rampa \\ | 3 escalera | 4 y 5 agua (animada) | 6 plataforma
"""
import os, struct, zlib

T, N = 16, 7
W = T * N
px = [(0, 0, 0, 0)] * (W * T)


def pon(i, x, y, c):
    px[y * W + i * T + x] = c


TIERRA, PASTO = (110, 80, 50, 255), (90, 170, 70, 255)
for y in range(T):
    for x in range(T):
        pon(0, x, y, PASTO if y < 3 else TIERRA)
        if y >= 15 - x: pon(1, x, y, PASTO if y < 18 - x else TIERRA)      # piso sube a la derecha
        if y >= x: pon(2, x, y, PASTO if y < x + 3 else TIERRA)            # piso baja a la derecha
        if x in (2, 3, 12, 13) or y % 5 == 2: pon(3, x, y, (170, 120, 60, 255) if 2 <= x <= 13 else (0, 0, 0, 0))
        for k, fase in ((4, 0), (5, 4)):
            ola = 3 + (1 if (x + fase) % 8 < 4 else 0)
            if y >= ola: pon(k, x, y, (60, 120, 220, 200) if y > ola else (180, 220, 255, 230))
        if y < 4: pon(6, x, y, (150, 110, 70, 255) if y else (200, 160, 100, 255))

if __name__ == "__main__":
    aca = os.path.join(os.path.dirname(os.path.abspath(__file__)), "assets")
    os.makedirs(aca, exist_ok=True)
    crudo = b"".join(b"\0" + bytes(v for p in px[y * W:(y + 1) * W] for v in p) for y in range(T))
    trozo = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    with open(os.path.join(aca, "tiles.png"), "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + trozo(b"IHDR", struct.pack(">IIBBBBB", W, T, 8, 6, 0, 0, 0))
                + trozo(b"IDAT", zlib.compress(crudo, 9)) + trozo(b"IEND", b""))
    print("listo: assets/tiles.png")
