"""Pruebas visuales: juega ejemplos con partidas grabadas y compara la
pantalla con las referencias guardadas (fw_snapshot, variable FW_COMPARE).

    py tools/pruebas_visuales.py                  todos los casos, en C, Python y Pascal
    py tools/pruebas_visuales.py --solo 66_huesos
    py tools/pruebas_visuales.py --lenguajes c    solo C (lo mas rapido)
    py tools/pruebas_visuales.py --actualizar     rehace las referencias (con C)
    py tools/pruebas_visuales.py --tolerancia 4   cuanto puede variar cada canal

Los casos estan en tests/visual/casos.json ("carpeta" y "lenguajes" son
opcionales: por ejemplo un juego de juegos/ que solo esta en C; "programa" sirve para probar
el mismo programa con otra partida bajo otro nombre). Si algo cambia, la imagen de
diferencias (gris lo igual, magenta lo distinto) queda en build/visual/.
Las referencias son de C: Python y Pascal se comparan con las mismas, asi
que tambien prueba que los tres lenguajes den exactamente lo mismo.
Antes: compilar todo (make all).
"""
import argparse
import json
import os
import subprocess
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VISUAL = os.path.join(RAIZ, "tests", "visual")
BUILD = os.path.join(RAIZ, "build")
SALIDA = os.path.join(BUILD, "visual")
EXE = ".exe" if os.name == "nt" else ""


def comando(ejemplo, lenguaje):
    if lenguaje == "c":
        return [os.path.join(BUILD, os.path.basename(ejemplo) + EXE)]
    if lenguaje == "pas":
        return [os.path.join(BUILD, ejemplo + "_pas" + EXE)]
    return [sys.executable, "main.py"]


def jugar(caso, lenguaje, partida, cuadro, variables):
    ejemplo = caso["ejemplo"]
    entorno = dict(os.environ)
    entorno.update({"FW_REPLAY": partida, "FW_MAX_FRAMES": str(cuadro)})
    entorno.update(variables)
    carpeta = os.path.join(RAIZ, caso.get("carpeta", os.path.join("examples", ejemplo)))
    try:
        programa = caso.get("programa", ejemplo)
        hecho = subprocess.run(comando(programa, lenguaje), cwd=carpeta, env=entorno, timeout=300,
                               capture_output=True, text=True, errors="replace")
    except (OSError, subprocess.TimeoutExpired) as error:
        return "ERROR " + str(error)
    for linea in hecho.stdout.splitlines():
        if linea.startswith("FW_COMPARE"):
            return linea.split(": ", 1)[1]
    return "ERROR sin resultado (salio con %d)" % hecho.returncode


def main():
    opciones = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    opciones.add_argument("--solo", help="un ejemplo (por ejemplo 66_huesos)")
    opciones.add_argument("--lenguajes", default="c,py,pas")
    opciones.add_argument("--actualizar", action="store_true", help="rehacer las referencias")
    opciones.add_argument("--tolerancia", type=int, default=0)
    args = opciones.parse_args()

    with open(os.path.join(VISUAL, "casos.json"), encoding="utf-8") as f:
        casos = json.load(f)["casos"]
    if args.solo:
        casos = [c for c in casos if c["ejemplo"] == args.solo]
    os.makedirs(SALIDA, exist_ok=True)
    fallas, total = 0, 0
    for caso in casos:
        ejemplo = caso["ejemplo"]
        partida = os.path.join(VISUAL, caso["partida"])
        for cuadro in caso["cuadros"]:
            referencia = os.path.join(VISUAL, "referencias", "%s_%d.png" % (ejemplo, cuadro))
            if args.actualizar:
                jugar(caso, "c", partida, cuadro, {"FW_SCREENSHOT": referencia})
                print("referencia", os.path.relpath(referencia, RAIZ))
                continue
            for lenguaje in args.lenguajes.split(","):
                if lenguaje not in caso.get("lenguajes", ["c", "py", "pas"]):
                    continue
                diferencias = os.path.join(SALIDA, "%s_%d_%s.diff.png" % (ejemplo, cuadro, lenguaje))
                resultado = jugar(caso, lenguaje, partida, cuadro, {
                    "FW_COMPARE": referencia, "FW_COMPARE_DIFF": diferencias,
                    "FW_COMPARE_TOLERANCE": str(args.tolerancia)})
                total += 1
                bien = resultado == "IGUAL"
                fallas += 0 if bien else 1
                print("%-6s %-14s cuadro %-4d %-4s %s" % ("ok" if bien else "FALLA", ejemplo, cuadro,
                                                         lenguaje, resultado))
    if not args.actualizar:
        print("%d pruebas, %d fallaron" % (total, fallas))
    return 1 if fallas else 0


if __name__ == "__main__":
    sys.exit(main())
