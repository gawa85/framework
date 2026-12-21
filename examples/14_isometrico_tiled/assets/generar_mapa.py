"""Genera el tileset y el mapa isometrico del ejemplo 14 (solo biblioteca estandar).
Uso: python generar_mapa.py
  iso_tiles.png  4x2 tiles de 32x32 (el rombo del piso ocupa la mitad de abajo)
  mapa.tmx       mapa ISOMETRICO de Tiled, 40x40 casillas de 32x16:
                 capa "suelo" (pasto, camino, agua, flores) y capa "objetos"
                 (arboles, piedras, ruinas), mas el objeto "inicio".
Se puede abrir y editar con Tiled (https://www.mapeditor.org).
"""
import math, os, random, struct, zlib

AQUI = os.path.dirname(os.path.abspath(__file__))
VACIO = (0, 0, 0, 0)
PASTO, CAMINO, AGUA, FLORES, BLOQUE, ARBOL, PIEDRA, PINO = range(1, 9)


def guardar_png(nombre, img):
    alto, ancho = len(img), len(img[0])
    crudo = b"".join(b"\x00" + bytes(c for p in fila for c in p) for fila in img)
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", ancho, alto, 8, 6, 0, 0, 0))
           + chunk(b"IDAT", zlib.compress(crudo, 9)) + chunk(b"IEND", b""))
    with open(os.path.join(AQUI, nombre), "wb") as f:
        f.write(png)


def rombo(x, y, cx, cy, rx=16, ry=8):
    return abs(x + 0.5 - cx) / rx + abs(y + 0.5 - cy) / ry <= 1.0


def tileset():
    rnd = random.Random(5)
    img = [[VACIO] * 128 for _ in range(64)]
    def tile(n, fn):
        ox, oy = (n % 4) * 32, (n // 4) * 32
        for y in range(32):
            for x in range(32):
                c = fn(x, y)
                if c: img[oy + y][ox + x] = c + (255,)
    def piso(base, oscuro, claro):
        def f(x, y):
            if not rombo(x, y, 16, 24): return None
            v = rnd.random()
            return oscuro if v < 0.18 else claro if v > 0.9 else base
        return f
    tile(0, piso((84, 160, 76), (70, 140, 64), (104, 180, 92)))            # 1 pasto
    tile(1, piso((170, 134, 90), (150, 116, 76), (190, 154, 108)))         # 2 camino
    def agua(x, y):
        if not rombo(x, y, 16, 24): return None
        return (90, 160, 230) if (x + y * 2) % 9 == 0 else (52, 110, 200)
    tile(2, agua)                                                          # 3 agua
    def flores(x, y):
        if not rombo(x, y, 16, 24): return None
        if rnd.random() < 0.06: return rnd.choice([(240, 90, 120), (250, 220, 80), (250, 250, 250)])
        return (84, 160, 76)
    tile(3, flores)                                                        # 4 flores
    def bloque(x, y):
        arriba, abajo = rombo(x, y, 16, 8), rombo(x, y, 16, 24)
        if not (arriba or abajo or 8 <= y <= 24): return None
        c = (178, 178, 190) if arriba else (128, 126, 140) if x < 16 else (92, 90, 106)
        return tuple(max(0, v - 18) for v in c) if rnd.random() < 0.12 else c
    tile(4, bloque)                                                        # 5 bloque
    def arbol(x, y):
        if 13 <= x <= 18 and 16 <= y <= 27: return (110, 72, 40) if x < 16 else (86, 54, 30)
        d = math.hypot(x + 0.5 - 16, y + 0.5 - 11)
        if d <= 10:
            luz = -(x - 16) * 0.5 - (y - 11) * 0.5
            return (60, 150, 70) if luz > 2 else (44, 120, 56) if luz > -3 else (32, 92, 44)
    tile(5, arbol)                                                         # 6 arbol
    def piedra(x, y):
        d = ((x + 0.5 - 16) / 9) ** 2 + ((y + 0.5 - 22) / 6) ** 2
        if d <= 1: return (150, 150, 160) if y < 21 else (110, 110, 122)
    tile(6, piedra)                                                        # 7 piedra
    def pino(x, y):
        if 14 <= x <= 17 and 22 <= y <= 27: return (100, 66, 36)
        ancho = (y - 1) * 0.45
        if 2 <= y <= 23 and abs(x + 0.5 - 16) <= ancho:
            return (40, 110, 70) if x < 16 else (30, 88, 56)
    tile(7, pino)                                                          # 8 pino
    guardar_png("iso_tiles.png", img)


def mapa():
    rnd = random.Random(11)
    N = 40
    suelo = [[PASTO] * N for _ in range(N)]
    objetos = [[0] * N for _ in range(N)]
    # lagos
    for _ in range(4):
        cx, cy, r = rnd.randint(4, 35), rnd.randint(4, 35), rnd.uniform(2.5, 5)
        for f in range(N):
            for c in range(N):
                if math.hypot(c - cx, (f - cy) * 1.2) < r + rnd.uniform(-0.6, 0.6):
                    suelo[f][c] = AGUA
    # camino en cruz (con puentes sobre el agua)
    for i in range(N):
        suelo[20][i] = CAMINO
        suelo[i][20] = CAMINO
    # flores, arboles, piedras
    for f in range(N):
        for c in range(N):
            if suelo[f][c] != PASTO or abs(f - 20) < 2 and abs(c - 20) < 2: continue
            v = rnd.random()
            if v < 0.08: objetos[f][c] = rnd.choice([ARBOL, ARBOL, PINO])
            elif v < 0.10: objetos[f][c] = PIEDRA
            elif v < 0.16: suelo[f][c] = FLORES
    # ruinas: un cuadrado de bloques con una entrada
    for i in range(6):
        for (c, f) in ((8 + i, 8), (8 + i, 13), (8, 8 + i), (13, 8 + i)):
            if (c, f) != (13, 10):
                objetos[f][c] = BLOQUE
                suelo[f][c] = PASTO
    def csv(capa):
        return ",\n".join(",".join(str(v) for v in fila) for fila in capa)
    tmx = f'''<?xml version="1.0" encoding="UTF-8"?>
<map version="1.10" tiledversion="1.10.2" orientation="isometric" renderorder="right-down" width="{N}" height="{N}" tilewidth="32" tileheight="16" infinite="0" nextlayerid="4" nextobjectid="2">
 <tileset firstgid="1" name="iso" tilewidth="32" tileheight="32" tilecount="8" columns="4">
  <image source="iso_tiles.png" width="128" height="64"/>
 </tileset>
 <layer id="1" name="suelo" width="{N}" height="{N}">
  <data encoding="csv">
{csv(suelo)}
</data>
 </layer>
 <layer id="2" name="objetos" width="{N}" height="{N}">
  <data encoding="csv">
{csv(objetos)}
</data>
 </layer>
 <objectgroup id="3" name="marcas">
  <object id="1" name="inicio" x="{20.5 * 16}" y="{20.5 * 16}"/>
 </objectgroup>
</map>
'''
    with open(os.path.join(AQUI, "mapa.tmx"), "w", encoding="utf-8") as f:
        f.write(tmx)


if __name__ == "__main__":
    tileset()
    mapa()
    print("mapa generado en", AQUI)
