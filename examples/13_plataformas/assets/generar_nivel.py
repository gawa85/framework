"""Genera el tileset y el nivel del ejemplo 13 (solo biblioteca estandar).
Uso: python generar_nivel.py
  tiles.png   tileset de 8x2 tiles de 16x16 (pixel art original)
  tiles.tsx   tileset de Tiled (externo)
  nivel.tmx   el nivel: 100x24 tiles, capas "fondo", "suelo", "plataformas"
              y una capa de objetos con "inicio", monedas y "meta".
El .tmx se puede abrir y editar con Tiled (https://www.mapeditor.org).
"""
import os, random, struct, zlib

AQUI = os.path.dirname(os.path.abspath(__file__))
T = 16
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


def tileset():
    rnd = random.Random(7)
    img = [[VACIO] * (8 * T) for _ in range(2 * T)]
    def tile(n, fn):
        ox, oy = (n % 8) * T, (n // 8) * T
        for y in range(T):
            for x in range(T):
                c = fn(x, y)
                if c: img[oy + y][ox + x] = c + (255,) if len(c) == 3 else c
    tierra = lambda x, y: (134, 92, 58) if rnd.random() > 0.12 else (112, 76, 48)
    tile(0, lambda x, y: ((88, 170, 72) if y < 4 - (x % 3 == 0) else (60, 130, 56) if y < 5 else tierra(x, y)))  # 1 pasto
    tile(1, tierra)                                                                              # 2 tierra
    def ladrillo(x, y):
        fila = y // 8
        borde = y % 8 == 7 or (x + fila * 8) % 16 == 15
        return (70, 60, 72) if borde else (150, 140, 150) if rnd.random() > 0.1 else (130, 120, 130)
    tile(2, ladrillo)                                                                            # 3 ladrillo
    tile(3, lambda x, y: ((176, 120, 64) if y < 2 else (128, 84, 44) if y < 5 else None) if not (y >= 5) else None)  # 4 plataforma
    tile(4, lambda x, y: (52, 120, 60) if (x - 7.5) ** 2 / 64 + (y - 15) ** 2 / 56 < 1 and y > 7 else None)  # 5 arbusto
    def flor(x, y):
        if x == 7 and y > 9: return (60, 140, 60)
        if (x - 7) ** 2 + (y - 8) ** 2 <= 5: return (250, 210, 60) if (x - 7) ** 2 + (y - 8) ** 2 <= 1 else (230, 90, 120)
    tile(5, flor)                                                                                # 6 flor
    def bandera(x, y):
        if x in (3, 4): return (200, 200, 210)
        if 4 < x < 14 and y < 8 and x - 4 < 10 - abs(y - 4) * 2: return (230, 60, 70)
    tile(6, bandera)                                                                             # 7 bandera
    tile(7, lambda x, y: (90, 80, 110) if rnd.random() > 0.15 else (70, 62, 90))                 # 8 piedra oscura
    guardar_png("tiles.png", img)


def nivel():
    rnd = random.Random(3)
    W, H = 100, 24
    fondo = [[0] * W for _ in range(H)]
    suelo = [[0] * W for _ in range(H)]
    plat = [[0] * W for _ in range(H)]
    objetos = []
    altura = 18
    x = 0
    pozos = []
    while x < W:
        largo = rnd.randint(6, 14)
        if x > 10 and x < W - 15 and rnd.random() < 0.35:       # pozo
            pozos.append(x)
            x += rnd.randint(2, 3)
            continue
        altura = max(12, min(20, altura + rnd.choice([-2, -1, 0, 0, 1, 2])))
        for c in range(x, min(W, x + largo)):
            suelo[altura][c] = 1
            for r in range(altura + 1, H):
                suelo[r][c] = 2 if r < H - 2 else 8
            if rnd.random() < 0.25 and fondo[altura - 1][c] == 0:
                fondo[altura - 1][c] = rnd.choice([5, 6])
        # plataformas flotantes con monedas
        if rnd.random() < 0.8 and largo > 7:
            px, py = x + rnd.randint(1, 3), altura - rnd.randint(3, 5)
            for c in range(px, px + 4):
                if c < W: plat[py][c] = 4
            for c in range(px, px + 4, 2):
                objetos.append(("moneda", "moneda", c * T, (py - 2) * T))
        # bloque de ladrillos
        if rnd.random() < 0.4 and largo > 9:
            bx = x + largo - 4
            for c in range(bx, bx + 2):
                for r in range(altura - 2, altura):
                    if c < W: suelo[r][c] = 3
            objetos.append(("moneda", "moneda", bx * T + 8, (altura - 4) * T))
        x += largo
    for r in range(H):                                          # paredes de los costados
        suelo[r][0] = suelo[r][W - 1] = 8
    # inicio y meta
    def piso(c):
        for r in range(H):
            if suelo[r][c]: return r
        return H
    objetos.append(("inicio", "", 3 * T, (piso(3) - 2) * T))
    mx = W - 6
    fondo[piso(mx) - 1][mx] = 7
    objetos.append(("meta", "", mx * T, (piso(mx) - 2) * T, T, 2 * T))

    def csv(capa):
        return ",\n".join(",".join(str(v) for v in fila) for fila in capa)
    objs = []
    for i, o in enumerate(objetos, 1):
        nombre, tipo, ox, oy = o[:4]
        w, h = (o[4], o[5]) if len(o) > 4 else (16, 16)
        cls = f' type="{tipo}"' if tipo else ""
        objs.append(f'  <object id="{i}" name="{nombre}"{cls} x="{ox}" y="{oy}" width="{w}" height="{h}"/>')
    tmx = f'''<?xml version="1.0" encoding="UTF-8"?>
<map version="1.10" tiledversion="1.10.2" orientation="orthogonal" renderorder="right-down" width="{W}" height="{H}" tilewidth="{T}" tileheight="{T}" infinite="0" nextlayerid="5" nextobjectid="{len(objetos) + 1}">
 <tileset firstgid="1" source="tiles.tsx"/>
 <layer id="1" name="fondo" width="{W}" height="{H}">
  <data encoding="csv">
{csv(fondo)}
</data>
 </layer>
 <layer id="2" name="suelo" width="{W}" height="{H}">
  <data encoding="csv">
{csv(suelo)}
</data>
 </layer>
 <layer id="3" name="plataformas" width="{W}" height="{H}">
  <data encoding="csv">
{csv(plat)}
</data>
 </layer>
 <objectgroup id="4" name="objetos">
{chr(10).join(objs)}
 </objectgroup>
</map>
'''
    with open(os.path.join(AQUI, "nivel.tmx"), "w", encoding="utf-8") as f:
        f.write(tmx)
    with open(os.path.join(AQUI, "tiles.tsx"), "w", encoding="utf-8") as f:
        f.write(f'''<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" tiledversion="1.10.2" name="tiles" tilewidth="{T}" tileheight="{T}" tilecount="16" columns="8">
 <image source="tiles.png" width="{8 * T}" height="{2 * T}"/>
</tileset>
''')


if __name__ == "__main__":
    tileset()
    nivel()
    print("nivel generado en", AQUI)
