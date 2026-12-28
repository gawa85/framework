"""Genera el juego base y tres mods para el ejemplo 68.

    py generar_mods.py      (desde examples/68_mods/assets)

    ../assets/heroe.png, cofre.png, juego.json    el juego
    ../niveles/1_entrada.txt, 2_pasillo.txt
    ../mods/rojo/       (carpeta) heroe rojo y otro titulo
    ../mods/cueva/      (carpeta) suma un nivel y cambia el titulo
    ../mods/oro.pak     (paquete) cofres de oro; formato FWPACK01, el mismo
                        que arma fw_pack_build_mod
"""
import json
import os
import struct
import zlib

AQUI = os.path.dirname(os.path.abspath(__file__))
EJEMPLO = os.path.dirname(AQUI)


def png(ancho, alto, pixeles):
    crudo = b"".join(b"\x00" + bytes(pixeles[y * ancho * 4:(y + 1) * ancho * 4]) for y in range(alto))

    def pedazo(tipo, datos):
        crc = zlib.crc32(tipo + datos) & 0xFFFFFFFF
        return struct.pack(">I", len(datos)) + tipo + datos + struct.pack(">I", crc)

    cabecera = struct.pack(">IIBBBBB", ancho, alto, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + pedazo(b"IHDR", cabecera)
            + pedazo(b"IDAT", zlib.compress(crudo, 9)) + pedazo(b"IEND", b""))


def dibujo(renglones, colores):
    """Un dibujo de letras: cada letra es un color ('.' = transparente)"""
    alto, ancho = len(renglones), len(renglones[0])
    pixeles = []
    for renglon in renglones:
        for letra in renglon:
            pixeles += [0, 0, 0, 0] if letra == "." else list(colores[letra]) + [255]
    return png(ancho, alto, pixeles)


HEROE = [
    "....kkkk....",
    "...kppppk...",
    "...kpcpck...",
    "...kppppk...",
    "....kkkk....",
    "..kmmmmmmk..",
    ".kmmmmmmmmk.",
    ".kmkmmmmkmk.",
    ".kpkmmmmkpk.",
    "...kmmmmk...",
    "...kmkkmk...",
    "...kk..kk...",
]
COFRE = [
    "kkkkkkkkkk",
    "kmmmmmmmmk",
    "kmmmmmmmmk",
    "kkkkookkkk",
    "kmmmoommmk",
    "kmmmmmmmmk",
    "kkkkkkkkkk",
]


def heroe(capa):
    return dibujo(HEROE, {"k": (20, 16, 20), "p": (230, 190, 150), "c": (20, 16, 20), "m": capa})


def cofre(madera, cierre):
    return dibujo(COFRE, {"k": (24, 16, 12), "m": madera, "o": cierre})


def guardar(ruta, datos):
    ruta = os.path.join(EJEMPLO, ruta)
    os.makedirs(os.path.dirname(ruta), exist_ok=True)
    modo = "wb" if isinstance(datos, bytes) else "w"
    with open(ruta, modo) as f:
        f.write(datos)


def texto_json(datos):
    return json.dumps(datos, ensure_ascii=False, indent=1) + "\n"


def paquete(archivos):
    """FWPACK01: cabecera, indice (u16 largo, ruta, u64 desde, u64 tamano) y datos"""
    rutas = sorted(archivos)
    indice = sum(2 + len(r.encode()) + 16 for r in rutas)
    salida = bytearray(b"FWPACK01" + struct.pack("<II", len(rutas), indice))
    desde = 16 + indice
    for ruta in rutas:
        nombre = ruta.encode()
        salida += struct.pack("<H", len(nombre)) + nombre + struct.pack("<QQ", desde, len(archivos[ruta]))
        desde += len(archivos[ruta])
    for ruta in rutas:
        salida += archivos[ruta]
    return bytes(salida)


NIVEL_1 = "##########\n#........#\n#..##....#\n#.....#..#\n##########\n"
NIVEL_2 = "##########\n#........#\n########.#\n#........#\n##########\n"
NIVEL_3 = "##########\n#..#..#..#\n#........#\n#.#.##.#.#\n##########\n"

if __name__ == "__main__":
    guardar("assets/heroe.png", heroe((60, 90, 170)))
    guardar("assets/cofre.png", cofre((120, 80, 40), (160, 160, 170)))
    guardar("assets/juego.json", texto_json({"titulo": "La cripta", "fondo": [30, 34, 48]}))
    guardar("niveles/1_entrada.txt", NIVEL_1)
    guardar("niveles/2_pasillo.txt", NIVEL_2)

    guardar("mods/rojo/mod.json", texto_json({
        "nombre": "Heroe rojo", "version": "1.0", "autor": "ejemplo",
        "descripcion": "Cambia la capa del heroe y el titulo"}))
    guardar("mods/rojo/assets/heroe.png", heroe((170, 40, 40)))
    guardar("mods/rojo/assets/juego.json", texto_json({"titulo": "La cripta roja", "fondo": [56, 24, 26]}))

    guardar("mods/cueva/mod.json", texto_json({
        "nombre": "La cueva", "version": "2.1", "autor": "ejemplo",
        "descripcion": "Suma un nivel nuevo", "prioridad": 1}))
    guardar("mods/cueva/niveles/3_cueva.txt", NIVEL_3)
    guardar("mods/cueva/assets/juego.json", texto_json({"titulo": "La cripta y la cueva",
                                                       "fondo": [24, 40, 32]}))

    oro_info = texto_json({"nombre": "Cofres de oro", "version": "0.3", "autor": "ejemplo",
                           "descripcion": "Un paquete: cofres dorados"})
    guardar("mods/oro.pak", paquete({
        "mod.json": oro_info.encode(),
        "assets/cofre.png": cofre((200, 160, 40), (250, 240, 200)),
    }))
    print("listo")
