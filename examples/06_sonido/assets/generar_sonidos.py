"""Genera los sonidos del ejemplo 06 (originales, solo biblioteca estandar).
Uso: python generar_sonidos.py  ->  moneda.wav (efecto) y musica.wav (loop de ~7 s)
"""
import math, os, struct, wave

AQUI = os.path.dirname(os.path.abspath(__file__))
HZ = 22050


def guardar_wav(nombre, muestras):
    pico = max(1e-9, max(abs(m) for m in muestras))
    datos = b"".join(struct.pack("<h", int(m / pico * 0.8 * 32767)) for m in muestras)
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


def moneda():
    """Dos notas rapidas hacia arriba (si -> mi), con caida de volumen."""
    out = []
    for i in range(int(HZ * 0.22)):
        t = i / HZ
        f = nota(83) if t < 0.06 else nota(88)
        out.append(cuadrada(f, t, 0.25) * math.exp(-t * 14))
    guardar_wav("moneda.wav", out)


def musica():
    """Loop alegre: arpegio en cuadrada + bajo triangular, 4 compases a 132 bpm."""
    paso = 60 / 132 / 4                                  # semicorchea
    acordes = [(60, 64, 67, 72), (57, 60, 64, 69), (53, 57, 60, 65), (55, 59, 62, 67)]  # C Am F G
    patron = [0, 1, 2, 3, 2, 1, 0, 2, 3, 2, 1, 2, 0, 3, 1, 2]
    out = []
    for compas, acorde in enumerate(acordes):
        for i, idx in enumerate(patron):
            f_mel = nota(acorde[idx] + 12)
            f_baj = nota(acorde[0] - 24)
            for j in range(int(HZ * paso)):
                t = j / HZ
                env = math.exp(-t * 9)
                mel = cuadrada(f_mel, t, 0.25) * env * 0.35
                baj = triangular(f_baj, (i * paso) + t) * 0.5 if i % 4 != 3 else 0.0
                out.append(mel + baj)
    guardar_wav("musica.wav", out)


if __name__ == "__main__":
    moneda(); musica()
    print("sonidos generados en", AQUI)
