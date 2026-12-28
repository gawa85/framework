"""Genera intro.mpg: una intro de 3 segundos (cielo, luna, castillo y el
titulo) en MPEG-1, el formato que lee fw_video.

    py generar_video.py

Trae su propio codificador (solo cuadros completos, sin audio): un port de
jo_mpeg de Jon Olick (dominio publico) mas el empaquetado MPEG-PS. Para un
video de verdad conviene ffmpeg (ver third_party/pl_mpeg/README.md).
"""
import math
import os
import random
import struct

AQUI = os.path.dirname(os.path.abspath(__file__))
ANCHO = 256
ALTO = 144
CUADROS_POR_SEGUNDO = 24
SEGUNDOS = 3

# ---------------------------------------------------------------- dibujo

LETRAS = {
    "F": ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
    "W": ["10001", "10001", "10001", "10101", "10101", "11011", "10001"],
}


def mezclar(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def dibujar_cuadro(n, estrellas):
    t = n / (CUADROS_POR_SEGUNDO * SEGUNDOS)
    pixeles = bytearray(ANCHO * ALTO * 4)

    def poner(x, y, color):
        if 0 <= x < ANCHO and 0 <= y < ALTO:
            i = (y * ANCHO + x) * 4
            pixeles[i:i + 3] = bytes(color)

    for y in range(ALTO):                                   # cielo: de violeta a negro
        color = mezclar((10, 8, 30), (60, 30, 70), y / ALTO)
        fila = bytes(color + (255,)) * ANCHO
        pixeles[y * ANCHO * 4:(y + 1) * ANCHO * 4] = fila
    for (x, y, fase) in estrellas:
        brillo = 140 + int(100 * math.sin(fase + n * 0.4))
        poner(x, y, (brillo, brillo, brillo))
    luna_x = 40 + t * 150                                   # la luna cruza
    luna_y = 40 - math.sin(t * math.pi) * 18
    for y in range(-14, 15):
        for x in range(-14, 15):
            if x * x + y * y <= 14 * 14:
                poner(int(luna_x) + x, int(luna_y) + y, (230, 225, 200))
    for x in range(ANCHO):                                  # castillo: silueta
        alto = 30 + (8 if (x // 10) % 2 == 0 else 0)
        if 90 <= x < 130:
            alto = 70 + (6 if (x // 6) % 2 == 0 else 0)
        for y in range(ALTO - alto, ALTO):
            poner(x, y, (8, 6, 12))
    for y in range(ALTO - 60, ALTO - 50):                   # ventana encendida
        for x in range(107, 113):
            poner(x, y, (240, 180, 60))
    aparecer = min(1.0, max(0.0, (t - 0.4) / 0.4))          # el titulo aparece
    color = mezclar((10, 8, 30), (200, 40, 40), aparecer)
    for i, letra in enumerate("FW"):
        for fila, renglon in enumerate(LETRAS[letra]):
            for col, punto in enumerate(renglon):
                if punto == "1":
                    for dy in range(4):
                        for dx in range(4):
                            poner(92 + i * 40 + col * 4 + dx, 20 + fila * 4 + dy, color)
    return pixeles


# ------------------------------------------- codificador (port de jo_mpeg)

HTDC_Y = [(4, 3), (0, 2), (1, 2), (5, 3), (6, 3), (14, 4), (30, 5), (62, 6), (126, 7)]
HTDC_C = [(0, 2), (1, 2), (2, 2), (6, 3), (14, 4), (30, 5), (62, 6), (126, 7), (254, 8)]
HTAC = [
    [(6, 3), (8, 5), (10, 6), (12, 8), (76, 9), (66, 9), (20, 11), (58, 13), (48, 13), (38, 13),
     (32, 13), (52, 14), (50, 14), (48, 14), (46, 14), (62, 15), (62, 15), (58, 15), (56, 15),
     (54, 15), (52, 15), (50, 15), (48, 15), (46, 15), (44, 15), (42, 15), (40, 15), (38, 15),
     (36, 15), (34, 15), (32, 15), (48, 16), (46, 16), (44, 16), (42, 16), (40, 16), (38, 16),
     (36, 16), (34, 16), (32, 16)],
    [(6, 4), (12, 7), (74, 9), (24, 11), (54, 13), (44, 14), (42, 14), (62, 16), (60, 16), (58, 16),
     (56, 16), (54, 16), (52, 16), (50, 16), (38, 17), (36, 17), (34, 17), (32, 17)],
    [(10, 5), (8, 8), (22, 11), (40, 13), (40, 14)],
    [(14, 6), (72, 9), (56, 13), (38, 14)],
    [(12, 6), (30, 11), (36, 13)], [(14, 7), (18, 11), (36, 14)], [(10, 7), (60, 13), (40, 17)],
    [(8, 7), (42, 13)], [(14, 8), (34, 13)], [(10, 8), (34, 14)], [(78, 9), (32, 14)],
    [(70, 9), (52, 17)], [(68, 9), (50, 17)], [(64, 9), (48, 17)], [(28, 11), (46, 17)],
    [(26, 11), (44, 17)], [(16, 11), (42, 17)],
    [(62, 13)], [(52, 13)], [(50, 13)], [(46, 13)], [(44, 13)], [(62, 14)], [(60, 14)], [(58, 14)],
    [(56, 14)], [(54, 14)], [(62, 17)], [(60, 17)], [(58, 17)], [(56, 17)], [(54, 17)],
]
CUANTIZAR = [
    0.015625, 0.005632, 0.005035, 0.004832, 0.004808, 0.005892, 0.007964, 0.013325,
    0.005632, 0.004061, 0.003135, 0.003193, 0.003338, 0.003955, 0.004898, 0.008828,
    0.005035, 0.003135, 0.002816, 0.003013, 0.003299, 0.003581, 0.005199, 0.009125,
    0.004832, 0.003484, 0.003129, 0.003348, 0.003666, 0.003979, 0.005309, 0.009632,
    0.005682, 0.003466, 0.003543, 0.003666, 0.003906, 0.004546, 0.005774, 0.009439,
    0.006119, 0.004248, 0.004199, 0.004228, 0.004546, 0.005062, 0.006124, 0.009942,
    0.008883, 0.006167, 0.006096, 0.005777, 0.006078, 0.006391, 0.007621, 0.012133,
    0.016780, 0.011263, 0.009907, 0.010139, 0.009849, 0.010297, 0.012133, 0.019785,
]
ZIGZAG = [0, 1, 5, 6, 14, 15, 27, 28, 2, 4, 7, 13, 16, 26, 29, 42, 3, 8, 12, 17, 25, 30, 41, 43,
          9, 11, 18, 24, 31, 40, 44, 53, 10, 19, 23, 32, 39, 45, 52, 54, 20, 22, 33, 38, 46, 51, 55,
          60, 21, 34, 37, 47, 50, 56, 59, 61, 35, 36, 48, 49, 57, 58, 62, 63]


class Bits:
    def __init__(self):
        self.salida = bytearray()
        self.acumulado = 0
        self.cuenta = 0

    def escribir(self, valor, cantidad):
        self.cuenta += cantidad
        self.acumulado |= valor << (24 - self.cuenta)
        while self.cuenta >= 8:
            self.salida.append((self.acumulado >> 16) & 255)
            self.acumulado = (self.acumulado << 8) & 0xFFFFFF
            self.cuenta -= 8


def dct8(d, i, paso):
    """DCT de 8 valores (AAN), en el lugar: d[i], d[i + paso]... d[i + 7 * paso]"""
    d0, d1, d2, d3, d4, d5, d6, d7 = (d[i + k * paso] for k in range(8))
    t0, t7, t1, t6 = d0 + d7, d0 - d7, d1 + d6, d1 - d6
    t2, t5, t3, t4 = d2 + d5, d2 - d5, d3 + d4, d3 - d4
    t10, t13, t11, t12 = t0 + t3, t0 - t3, t1 + t2, t1 - t2
    d[i] = t10 + t11
    d[i + 4 * paso] = t10 - t11
    z1 = (t12 + t13) * 0.707106781
    d[i + 2 * paso] = t13 + z1
    d[i + 6 * paso] = t13 - z1
    t10, t11, t12 = t4 + t5, t5 + t6, t6 + t7
    z5 = (t10 - t12) * 0.382683433
    z2 = t10 * 0.541196100 + z5
    z4 = t12 * 1.306562965 + z5
    z3 = t11 * 0.707106781
    z11, z13 = t7 + z3, t7 - z3
    d[i + 5 * paso] = z13 + z2
    d[i + 3 * paso] = z13 - z2
    d[i + paso] = z11 + z4
    d[i + 7 * paso] = z11 - z4


def bloque(bits, a, tabla_dc, dc_anterior):
    for fila in range(0, 64, 8):
        dct8(a, fila, 1)
    for col in range(8):
        dct8(a, col, 8)
    q = [0] * 64
    for i in range(64):
        v = a[i] * CUANTIZAR[i]
        q[ZIGZAG[i]] = int(math.ceil(v - 0.5) if v < 0 else math.floor(v + 0.5))
    dc = q[0] - dc_anterior
    absoluto = abs(dc)
    tamano = absoluto.bit_length()
    bits.escribir(*tabla_dc[tamano])
    if dc < 0:
        absoluto ^= (1 << tamano) - 1
    bits.escribir(absoluto, tamano)
    fin = 63
    while fin > 0 and q[fin] == 0:
        fin -= 1
    i = 1
    while i <= fin:
        corrida = 0
        while q[i] == 0 and i < fin:
            corrida += 1
            i += 1
        ac = q[i]
        i += 1
        codigo, largo = 0, 0
        if corrida < 32 and 1 <= abs(ac) <= len(HTAC[corrida]):
            codigo, largo = HTAC[corrida][abs(ac) - 1]
            if ac < 0:
                codigo += 1
        if not largo:                                       # escape
            bits.escribir(1, 6)
            bits.escribir(corrida, 6)
            if ac < -127:
                bits.escribir(128, 8)
            elif ac > 127:
                bits.escribir(0, 8)
            codigo, largo = ac & 255, 8
        bits.escribir(codigo, largo)
    bits.escribir(2, 2)                                     # fin de bloque
    return q[0]


def cuadro_mpeg(rgba, ancho, alto, fps, numero):
    salida = bytearray(b"\x00\x00\x01\xB3")
    salida += bytes([(ancho >> 4) & 0xFF, ((ancho & 0xF) << 4) | ((alto >> 8) & 0xF), alto & 0xFF])
    salida.append(0x12 if fps <= 24 else 0x13 if fps <= 25 else 0x15 if fps <= 30 else 0x18)
    salida += b"\xFF\xFF\xE0\xA0"
    salida += b"\x00\x00\x01\xB8\x80\x08\x00\x40"            # GOP
    referencia = numero & 1023                              # cabecera del cuadro (tipo I)
    salida += b"\x00\x00\x01\x00" + bytes([referencia >> 2, ((referencia & 3) << 6) | 0x0C, 0, 0])
    salida += b"\x00\x00\x01\x01"                            # slice
    bits = Bits()
    bits.escribir(0x10, 6)
    dc_y = dc_cb = dc_cr = 128
    for fila_bloque in range((alto + 15) // 16):
        for col_bloque in range((ancho + 15) // 16):
            bits.escribir(3, 2)
            y_, cb_, cr_ = [0.0] * 256, [0.0] * 256, [0.0] * 256
            for i in range(256):
                y = min(fila_bloque * 16 + i // 16, alto - 1)
                x = min(col_bloque * 16 + (i & 15), ancho - 1)
                p = (y * ancho + x) * 4
                r, g, b = rgba[p], rgba[p + 1], rgba[p + 2]
                y_[i] = (0.299 * r + 0.587 * g + 0.114 * b) * (219 / 255) + 16
                cb_[i] = (-0.169 * r - 0.331 * g + 0.500 * b) * (224 / 255) + 128
                cr_[i] = (0.500 * r - 0.419 * g - 0.081 * b) * (224 / 255) + 128
            cb, cr = [0.0] * 64, [0.0] * 64
            for i in range(64):
                j = (i & 7) * 2 + (i & 56) * 4
                cb[i] = (cb_[j] + cb_[j + 1] + cb_[j + 16] + cb_[j + 17]) * 0.25
                cr[i] = (cr_[j] + cr_[j + 1] + cr_[j + 16] + cr_[j + 17]) * 0.25
            for k1 in range(2):
                for k2 in range(2):
                    a = [0.0] * 64
                    for i in range(0, 64, 8):
                        j = (i & 7) + (i & 56) * 2 + k1 * 128 + k2 * 8
                        a[i:i + 8] = y_[j:j + 8]
                    dc_y = bloque(bits, a, HTDC_Y, dc_y)
            dc_cb = bloque(bits, cb, HTDC_C, dc_cb)
            dc_cr = bloque(bits, cr, HTDC_C, dc_cr)
    bits.escribir(0, 7)
    return salida + bits.salida


# ------------------------------------------------- empaquetado MPEG-PS

def marca_de_tiempo(prefijo, t):
    return bytes([prefijo | ((t >> 29) & 0x0E) | 1, (t >> 22) & 0xFF, ((t >> 14) & 0xFE) | 1,
                  (t >> 7) & 0xFF, ((t << 1) & 0xFE) | 1])


def paquete(datos, pts, scr):
    velocidad = 5000                                        # en unidades de 50 bytes/s
    pack = b"\x00\x00\x01\xBA" + marca_de_tiempo(0x20, scr)
    pack += bytes([0x80 | ((velocidad >> 15) & 0x7F), (velocidad >> 7) & 0xFF,
                   ((velocidad << 1) & 0xFE) | 1])
    cabecera = marca_de_tiempo(0x20, pts) if pts is not None else b"\x0F"
    largo = len(cabecera) + len(datos)
    return pack + b"\x00\x00\x01\xE0" + struct.pack(">H", largo) + cabecera + datos


def cabecera_de_sistema():
    velocidad = 5000
    cuerpo = bytes([0x80 | ((velocidad >> 15) & 0x7F), (velocidad >> 7) & 0xFF,
                    ((velocidad << 1) & 0xFE) | 1, 0x00, 0xE1, 0xFF, 0xE0, 0xE0 | 0x20 | 0, 46])
    return b"\x00\x00\x01\xBB" + struct.pack(">H", len(cuerpo)) + cuerpo


def escribir_mpg(cuadros, ruta):
    salida = bytearray()
    for n, datos in enumerate(cuadros):
        pts = 9000 + n * 90000 // CUADROS_POR_SEGUNDO
        for inicio in range(0, len(datos), 2000):
            pedazo = datos[inicio:inicio + 2000]
            primero = inicio == 0
            salida += paquete(pedazo, pts if primero else None, max(0, pts - 9000))
            if n == 0 and primero:
                salida[12:12] = cabecera_de_sistema()        # despues del primer pack (12 bytes)
    salida += b"\x00\x00\x01\xB9"                            # fin del programa
    with open(ruta, "wb") as f:
        f.write(salida)


if __name__ == "__main__":
    azar = random.Random(7)
    estrellas = [(azar.randrange(ANCHO), azar.randrange(ALTO - 50), azar.random() * 6)
                 for _ in range(60)]
    cuadros = []
    for n in range(CUADROS_POR_SEGUNDO * SEGUNDOS):
        cuadros.append(cuadro_mpeg(dibujar_cuadro(n, estrellas), ANCHO, ALTO, CUADROS_POR_SEGUNDO, n))
    escribir_mpg(cuadros, os.path.join(AQUI, "intro.mpg"))
    print("intro.mpg:", sum(len(c) for c in cuadros), "bytes de video,", len(cuadros), "cuadros")
