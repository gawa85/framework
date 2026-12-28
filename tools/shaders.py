"""Compila los shaders HLSL (.hlsl) de una carpeta para fw_shader_load.

    py tools/shaders.py examples/57_shaders/assets
    py tools/shaders.py src/core/shaders --c     (ademas, nombre_dxil.h para incluirlo en C)

Por cada nombre.hlsl deja al lado:
  nombre.dxil  (Direct3D 12)  con dxc, el del Windows SDK o el que este en el PATH
  nombre.spv   (Vulkan)       con dxc -spirv o glslc, si alguno lo sabe hacer
fw_shader_load("assets/nombre") elige el que sirve para la GPU de la maquina.
"""
import glob
import os
import shutil
import subprocess
import sys


def buscar_dxc():
    en_path = shutil.which("dxc")
    if en_path:
        return en_path
    sdk = r"C:\Program Files (x86)\Windows Kits\10\bin"
    candidatos = sorted(glob.glob(os.path.join(sdk, "*", "x64", "dxc.exe")))
    return candidatos[-1] if candidatos else None


def compilar(dxc, origen, destino, extra):
    orden = [dxc, "-T", "ps_6_0", "-E", "main", "-Fo", destino, origen] + extra
    hecho = subprocess.run(orden, capture_output=True, text=True)
    if hecho.returncode != 0:
        if os.path.exists(destino):
            os.remove(destino)
        return hecho.stdout + hecho.stderr
    return None


def escribir_c(binario, destino, nombre):
    """El shader compilado como un arreglo de C (para llevarlo dentro de la DLL)"""
    with open(binario, "rb") as f:
        datos = f.read()
    renglones = []
    for i in range(0, len(datos), 16):
        renglones.append("    " + ", ".join("0x%02x" % b for b in datos[i:i + 16]) + ",")
    with open(destino, "w", encoding="ascii", newline="\n") as f:
        f.write("/* Generado por tools/shaders.py --c desde %s.hlsl: no editar a mano */\n" % nombre)
        f.write("static const unsigned char %s[%d] = {\n" % (nombre + "_dxil", len(datos)))
        f.write("\n".join(renglones) + "\n};\n")


def main():
    argumentos = [a for a in sys.argv[1:] if a != "--c"]
    en_c = "--c" in sys.argv[1:]
    carpeta = argumentos[0] if argumentos else "."
    dxc = buscar_dxc()
    if not dxc:
        print("no encontre dxc (viene con el Windows SDK o con el Vulkan SDK)")
        return 1
    errores = 0
    for origen in sorted(glob.glob(os.path.join(carpeta, "*.hlsl"))):
        base = origen[:-len(".hlsl")]
        error = compilar(dxc, origen, base + ".dxil", [])
        if error:
            print("ERROR", origen, error)
            errores += 1
            continue
        if en_c:
            escribir_c(base + ".dxil", base + "_dxil.h", os.path.basename(base))
        nota = compilar(dxc, origen, base + ".spv", ["-spirv", "-fspv-target-env=vulkan1.0"])
        extra = " .spv" if not nota else " (sin .spv: este dxc no sabe SPIR-V)"
        print("ok", os.path.basename(base) + ".dxil" + extra)
    return 1 if errores else 0


if __name__ == "__main__":
    sys.exit(main())
