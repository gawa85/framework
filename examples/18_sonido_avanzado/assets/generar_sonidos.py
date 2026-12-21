"""Genera los sonidos del ejemplo 18 (originales, solo biblioteca estandar).
Uso: python generar_sonidos.py
 -> musica_calma.wav, musica_accion.wav (loops), zumbido.wav (loop corto),
    paso.wav, campana.wav, click.wav
"""
import math, os, random, struct, wave

AQUI = os.path.dirname(os.path.abspath(__file__))
HZ = 22050
random.seed(18)


def guardar_wav(nombre, muestras, nivel=0.8):
    pico = max(1e-9, max(abs(m) for m in muestras))
    datos = b"".join(struct.pack("<h", int(m / pico * nivel * 32767)) for m in muestras)
    with wave.open(os.path.join(AQUI, nombre), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(HZ)
        w.writeframes(datos)


def nota(midi):
    return 440.0 * 2 ** ((midi - 69) / 12)


def cuadrada(f, t, ciclo=0.5):
    return 1.0 if (f * t) % 1.0 < ciclo else -1.0


def triangular(f, t):
    return 4 * abs((f * t) % 1.0 - 0.5) - 1


def musica_calma():
    """Arpegio lento en triangular, Am F C G a 80 bpm."""
    paso = 60 / 80 / 2
    acordes = [(57, 60, 64), (53, 57, 60), (48, 52, 55), (55, 59, 62)]
    out = []
    for acorde in acordes:
        for i in range(8):
            f = nota(acorde[i % 3] + 12)
            fb = nota(acorde[0] - 12)
            for j in range(int(HZ * paso)):
                t = j / HZ
                out.append(triangular(f, t) * math.exp(-t * 3) * 0.5 + math.sin(2 * math.pi * fb * (i * paso + t)) * 0.3)
    guardar_wav("musica_calma.wav", out)


def musica_accion():
    """Rapida: bajo en cuadrada, bateria de ruido, 150 bpm."""
    paso = 60 / 150 / 4
    bajos = [45, 45, 57, 45, 48, 48, 60, 48, 43, 43, 55, 43, 47, 47, 59, 47]
    out = []
    for vuelta in range(4):
        for i, b in enumerate(bajos):
            for j in range(int(HZ * paso)):
                t = j / HZ
                s = cuadrada(nota(b), t, 0.3) * math.exp(-t * 6) * 0.4
                if i % 4 == 0:
                    s += math.sin(2 * math.pi * (120 - t * 600) * t) * math.exp(-t * 25) * 0.9   # bombo
                if i % 8 == 4:
                    s += random.uniform(-1, 1) * math.exp(-t * 30) * 0.5                          # tambor
                if i % 2 == 1:
                    s += random.uniform(-1, 1) * math.exp(-t * 80) * 0.15                         # platillo
                out.append(s)
    guardar_wav("musica_accion.wav", out)


def zumbido():
    """1 s de zumbido (diente de sierra con vibrato): ciclos enteros para que el loop no haga clic."""
    out = []
    for i in range(HZ):
        t = i / HZ
        f = 180 + 12 * math.sin(2 * math.pi * 6 * t)
        fase = 180 * t - 12 / (2 * math.pi * 6) * math.cos(2 * math.pi * 6 * t)
        out.append(((fase % 1.0) * 2 - 1) * 0.6 + math.sin(2 * math.pi * 360 * t) * 0.2)
    guardar_wav("zumbido.wav", out, 0.6)


def paso():
    out = [random.uniform(-1, 1) * math.exp(-i / HZ * 60) * (1 - math.exp(-i / HZ * 2000)) for i in range(int(HZ * 0.09))]
    suave = [sum(out[max(0, i - 3):i + 1]) / 4 for i in range(len(out))]    # filtro pasa bajos simple
    guardar_wav("paso.wav", suave)


def campana():
    out = []
    for i in range(int(HZ * 1.2)):
        t = i / HZ
        s = sum(math.sin(2 * math.pi * 660 * k * t) / k for k in (1, 2.76, 5.4)) * math.exp(-t * 4)
        out.append(s)
    guardar_wav("campana.wav", out)


def click():
    out = [cuadrada(1200, i / HZ, 0.5) * math.exp(-i / HZ * 120) for i in range(int(HZ * 0.04))]
    guardar_wav("click.wav", out, 0.5)


if __name__ == "__main__":
    musica_calma(); musica_accion(); zumbido(); paso(); campana(); click()
    print("sonidos generados en", AQUI)
