"""Arma un paquete de recursos (fw_pack_build) con una carpeta entera.

  py tools/empaquetar.py <carpeta> <paquete.pak>

Las rutas adentro empiezan con el nombre de la carpeta tal como se escribio,
asi que conviene correrlo parado donde corre el juego:

  cd juegos/cripta
  py ../../tools/empaquetar.py assets cripta.pak

El juego despues hace fw_pack_mount("cripta.pak") y carga "assets/..." como
siempre. Usa el motor sin ventana (backend null).
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "bindings", "python"))
from fw import *


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    carpeta, paquete = sys.argv[1], sys.argv[2]
    if not fw_init("empaquetar", 64, 64, FW_INIT_HEADLESS):
        print("No se pudo iniciar el motor:", fw_last_error())
        return 1
    archivos = fw_pack_build(carpeta, paquete)
    error = fw_last_error()
    fw_shutdown()
    if archivos < 0:
        print("No se pudo armar el paquete:", error)
        return 1
    print("%s: %d archivos de %s" % (paquete, archivos, carpeta))
    return 0


if __name__ == "__main__":
    sys.exit(main())
