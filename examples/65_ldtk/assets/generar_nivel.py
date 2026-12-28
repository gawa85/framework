"""Genera nivel.ldtk: un proyecto de LDtk con dos niveles, hecho a partir de
un dibujo de texto. Sirve de ejemplo del formato; un proyecto armado en el
programa LDtk se carga igual.

    py generar_nivel.py

Letras del dibujo: ~ agua (IntGrid 1, no se pasa), : arena (2), . pasto (3),
J jugador, M moneda, C cartel (sobre pasto).
"""
import json
import os

CASILLA = 16
TILESET_UID = 1
SUELO_COLUMNAS = 16          # suelo.png: 256 px de ancho
PASTO_LLENO = 16 + 46        # el pasto con todas las vecinas (ver ejemplo 39)
AGUA_LLENA = 64 + 15
ARENA = [0, 1, 2, 3]

NIVELES = {
    "Isla": ("La isla de LDtk", [
        "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
        "~~~~~~::::::::::~~~~~~~~~~~~~~",
        "~~~~::........M.::::::~~~~~~~~",
        "~~~::...J..........M.::~~~~~~~",
        "~~::......~~~..........::~~~~~",
        "~~:...M..~~~~~...C......:~~~~~",
        "~~:.......~~~...........::~~~~",
        "~~::..............M......:~~~~",
        "~~~::.......::::.........:~~~~",
        "~~~~:::...:::~~::......:::~~~~",
        "~~~~~~:::::~~~~~::M..:::~~~~~~",
        "~~~~~~~~~~~~~~~~~::::::~~~~~~~",
        "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    ]),
    "Playa": ("La playa larga", [
        "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
        "::::::::::::::::::::::::::::::",
        ":J....M.......:::......M.....:",
        ":...........::~~~::.........C:",
        ":....M......:~~~~~:....M.....:",
        ":...........::~~~::..........:",
        "::::::::::::::::::::::::::::::",
        "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    ]),
}

VALORES = {"~": 1, ":": 2, ".": 3}


def tile_de(letra, col, fila):
    if letra == "~":
        return AGUA_LLENA
    if letra == ":":
        return ARENA[(col * 7 + fila * 3) % 4]
    return PASTO_LLENO


def entidad(nombre, col, fila, ancho, alto, campos):
    return {
        "__identifier": nombre, "__grid": [col, fila], "__pivot": [0.5, 1],
        "width": ancho, "height": alto,
        "px": [col * CASILLA + CASILLA // 2, (fila + 1) * CASILLA],
        "iid": "%s-%d-%d" % (nombre.lower(), col, fila),
        "fieldInstances": [{"__identifier": k, "__type": t, "__value": v} for k, t, v in campos],
    }


def nivel(nombre, titulo, dibujo, x_mundo):
    filas, columnas = len(dibujo), len(dibujo[0])
    valores, tiles, entidades = [], [], []
    for fila, linea in enumerate(dibujo):
        for col, letra in enumerate(linea):
            suelo = letra if letra in VALORES else "."
            valores.append(VALORES[suelo])
            t = tile_de(suelo, col, fila)
            tiles.append({"px": [col * CASILLA, fila * CASILLA],
                          "src": [(t % SUELO_COLUMNAS) * CASILLA, (t // SUELO_COLUMNAS) * CASILLA],
                          "f": 0, "t": t, "a": 1})
            if letra == "J":
                entidades.append(entidad("Jugador", col, fila, 16, 24, []))
            if letra == "M":
                entidades.append(entidad("Moneda", col, fila, 16, 16, [("valor", "Int", 10)]))
            if letra == "C":
                texto = "Bienvenido a %s" % titulo
                entidades.append(entidad("Cartel", col, fila, 16, 16, [("texto", "String", texto)]))
    return {
        "identifier": nombre, "uid": len(nombre), "worldX": x_mundo, "worldY": 0,
        "pxWid": columnas * CASILLA, "pxHei": filas * CASILLA, "__bgColor": "#1E2A44",
        "externalRelPath": None,
        "fieldInstances": [{"__identifier": "titulo", "__type": "String", "__value": titulo}],
        "layerInstances": [
            {"__identifier": "Cosas", "__type": "Entities", "__cWid": columnas, "__cHei": filas,
             "__gridSize": CASILLA, "__opacity": 1, "visible": True, "entityInstances": entidades,
             "intGridCsv": [], "autoLayerTiles": [], "gridTiles": []},
            {"__identifier": "Suelo", "__type": "IntGrid", "__cWid": columnas, "__cHei": filas,
             "__gridSize": CASILLA, "__opacity": 1, "visible": True, "__tilesetDefUid": TILESET_UID,
             "__tilesetRelPath": "suelo.png", "intGridCsv": valores, "autoLayerTiles": tiles,
             "gridTiles": [], "entityInstances": []},
        ],
    }


def proyecto():
    niveles, x = [], 0
    for nombre, (titulo, dibujo) in NIVELES.items():
        niveles.append(nivel(nombre, titulo, dibujo, x))
        x += len(dibujo[0]) * CASILLA + 64
    return {
        "jsonVersion": "1.5.3", "externalLevels": False,
        "defs": {"tilesets": [{"uid": TILESET_UID, "identifier": "Suelo", "relPath": "suelo.png",
                               "pxWid": 256, "pxHei": 96, "tileGridSize": CASILLA,
                               "spacing": 0, "padding": 0, "__cWid": SUELO_COLUMNAS, "__cHei": 6}]},
        "levels": niveles,
    }


if __name__ == "__main__":
    salida = os.path.join(os.path.dirname(os.path.abspath(__file__)), "nivel.ldtk")
    with open(salida, "w", encoding="utf-8") as f:
        json.dump(proyecto(), f, indent=1)
    print("escrito", salida)
