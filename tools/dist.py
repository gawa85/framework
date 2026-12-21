r"""Arma una carpeta lista para copiar a otra PC con un ejemplo (o tu juego).

    python tools/dist.py 05_sprites [--build build-dist] [--out dist]

Genera dist/<ejemplo>/{c,pascal,python}/ con:
  - el programa (.exe en C/Pascal; main.py + fw.py + jugar.bat en Python)
  - fw.dll y TODAS las DLL de las que depende (busqueda recursiva con objdump),
    salvo las del sistema (C:\Windows)
  - assets/ del ejemplo
  - licencias/ de cada biblioteca incluida (SDL, libpng, freetype...: sus
    licencias piden acompanar el aviso) y un LEEME.txt
Requiere objdump (MSYS2 UCRT64). Las licencias se buscan con pacman si esta.

Linux / macOS: el programa (sin .exe), libfw.so / libfw.dylib y las libSDL3*
(los programas las buscan al lado: RPATH $ORIGIN). El resto (libpng, freetype,
X11/Wayland, sonido...) es del sistema. Python lleva jugar.sh.
"""
import argparse, os, re, shutil, stat, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WINDOWS = sys.platform == "win32"
LIB = {"win32": "fw.dll", "darwin": "libfw.dylib"}.get(sys.platform, "libfw.so")
EXE = ".exe" if WINDOWS else ""


def unix_deps(binaries):
    """Linux/macOS: las bibliotecas SDL3 que usan los binarios (el resto es del sistema)."""
    found = {}
    for b in binaries:
        if sys.platform == "darwin":
            out = subprocess.run(["otool", "-L", b], capture_output=True, text=True).stdout
            paths = re.findall(r"^\s+(/\S+)", out, re.M)
        else:
            out = subprocess.run(["ldd", b], capture_output=True, text=True).stdout
            paths = re.findall(r"=>\s*(/\S+)", out)
        for p in paths:
            if os.path.basename(p).startswith("libSDL3"):
                found[os.path.basename(p)] = os.path.realpath(p)
    return found                      # nombre con el que se busca -> archivo real


def dll_imports(path):
    out = subprocess.run(["objdump", "-p", path], capture_output=True, text=True, check=True).stdout
    return re.findall(r"DLL Name:\s*(\S+)", out)


def find_dll(name, dirs):
    for d in dirs:
        p = os.path.join(d, name)
        if os.path.isfile(p):
            return p
    return None


def is_system(path):
    windir = os.environ.get("WINDIR", r"C:\Windows").lower()
    return path is None or os.path.abspath(path).lower().startswith(windir)


def collect_dlls(binaries, search_dirs):
    """Todas las DLL no-sistema que necesitan 'binaries', recursivamente."""
    found, pending = {}, list(binaries)
    while pending:
        for name in dll_imports(pending.pop()):
            key = name.lower()
            if key in found or key.startswith(("api-ms-win-", "ext-ms-")):
                continue
            path = find_dll(name, search_dirs)
            if is_system(path):
                continue
            found[key] = path
            pending.append(path)
    return sorted(found.values(), key=str.lower)


# SDL3_mixer / SDL3_image cargan estos codecs recien al usarlos (objdump no
# los ve): se incluyen segun las extensiones de los archivos en assets/.
CODECS = {
    ".ogg": ["libvorbisfile-3.dll"], ".opus": ["libopusfile-0.dll"], ".mp3": ["libmpg123-0.dll"],
    ".flac": ["libFLAC.dll"], ".wv": ["libwavpack-1.dll"],
    ".mod": ["libxmp.dll"], ".xm": ["libxmp.dll"], ".s3m": ["libxmp.dll"], ".it": ["libxmp.dll"],
    ".mid": ["libfluidsynth-3.dll"], ".midi": ["libfluidsynth-3.dll"],
    ".nsf": ["libgme.dll"], ".spc": ["libgme.dll"], ".vgm": ["libgme.dll"],
    ".jpg": ["libjpeg-8.dll"], ".jpeg": ["libjpeg-8.dll"], ".tif": ["libtiff-6.dll"], ".tiff": ["libtiff-6.dll"],
    ".webp": ["libwebp-7.dll", "libwebpdemux-2.dll"], ".avif": ["libavif-16.dll"], ".jxl": ["libjxl.dll"],
}


def codec_dlls(example_dir, search_dirs):
    names = set()
    for r, _, fs in os.walk(os.path.join(example_dir, "assets")):
        for f in fs:
            names.update(CODECS.get(os.path.splitext(f)[1].lower(), []))
    paths = []
    for n in sorted(names):
        p = find_dll(n, search_dirs)
        if p: paths.append(p)
        else: print(f"  AVISO: no se encontro {n} (codec para los assets)")
    return paths


def msys_prefix():
    od = shutil.which("objdump")
    return os.path.dirname(os.path.dirname(od)) if od else None   # ...\msys64\ucrt64


def copy_licenses_unix(libs, dest):
    """Arch: /usr/share/licenses/<paquete>; Debian/Ubuntu: /usr/share/doc/<paquete>/copyright."""
    copied = set()
    for lib in libs:
        pkg, src = None, None
        if shutil.which("pacman"):
            pkg = subprocess.run(["pacman", "-Qqo", lib], capture_output=True, text=True).stdout.strip()
            src = pkg and os.path.join("/usr/share/licenses", pkg)
        elif shutil.which("dpkg"):
            out = subprocess.run(["dpkg", "-S", lib], capture_output=True, text=True).stdout
            pkg = out.split(":")[0].strip() if out else None
            src = pkg and os.path.join("/usr/share/doc", pkg, "copyright")
        if not pkg or not src or not os.path.exists(src) or pkg in copied:
            continue
        if os.path.isdir(src):
            shutil.copytree(src, os.path.join(dest, pkg), dirs_exist_ok=True)
        else:
            os.makedirs(os.path.join(dest, pkg), exist_ok=True)
            shutil.copy2(src, os.path.join(dest, pkg, "copyright"))
        copied.add(pkg)
    return sorted(copied)


def copy_licenses(dlls, dest):
    """Licencias de los paquetes MSYS2 dueños de cada DLL (si hay pacman)."""
    if not WINDOWS:
        return copy_licenses_unix(dlls, dest)
    prefix = msys_prefix()
    pacman = prefix and os.path.join(os.path.dirname(prefix), "usr", "bin", "pacman.exe")
    if not pacman or not os.path.isfile(pacman):
        return []
    # Las DLL copiadas a build/ (SDL3.dll...) no son de ningun paquete: usar las de MSYS2.
    owned = [os.path.join(prefix, "bin", os.path.basename(d)) for d in dlls]
    owned = [p for p in owned if os.path.isfile(p)]
    res = subprocess.run([pacman, "-Qqo"] + [d.replace("\\", "/") for d in owned], capture_output=True, text=True)
    pkgs = sorted(set(l.strip() for l in res.stdout.splitlines() if l.strip()))
    if not pkgs:
        return []
    # Archivos de cada paquete que esten bajo share/licenses/<nombre>/...
    files = subprocess.run([pacman, "-Ql"] + pkgs, capture_output=True, text=True).stdout
    copied = set()
    for line in files.splitlines():
        m = re.search(r"/share/licenses/([^/]+)/(.+[^/])$", line)
        if not m:
            continue
        lib, rel = m.group(1), m.group(2)
        src = os.path.join(prefix, "share", "licenses", lib, *rel.split("/"))
        if os.path.isfile(src):
            dst = os.path.join(dest, lib, *rel.split("/"))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            shutil.copy2(src, dst)
            copied.add(lib)
    return sorted(copied)


def copy_assets(example_dir, dest):
    a = os.path.join(example_dir, "assets")
    if os.path.isdir(a):
        shutil.copytree(a, os.path.join(dest, "assets"), dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns("*.py"))   # los generadores no hacen falta


LEEME = """{titulo}
{linea}

Contenido:
  {programa}
  *.dll        bibliotecas necesarias (fw, SDL3 y sus dependencias)
  assets/      imagenes, sonidos y fuentes del juego
  licencias/   licencias de las bibliotecas incluidas

{como}

Hecho con fw (framework sobre SDL3).
"""


def package(lang, ej, example_dir, dest, binaries, dlls):
    if os.path.isdir(dest):
        shutil.rmtree(dest)
    os.makedirs(dest)
    for d in dlls:
        # en Linux se copian con el nombre que se busca (libSDL3.so.0), no el real (libSDL3.so.0.4.2)
        name = dlls[d] if isinstance(dlls, dict) else os.path.basename(d)
        shutil.copy2(d, os.path.join(dest, name))
    copy_assets(example_dir, dest)
    lic = copy_licenses(dlls, os.path.join(dest, "licencias"))
    # Lua va compilado adentro de fw.dll: su licencia (MIT) pide acompanar el aviso
    lua = os.path.join(ROOT, "third_party", "lua", "LICENSE")
    if os.path.isfile(lua):
        os.makedirs(os.path.join(dest, "licencias", "lua"), exist_ok=True)
        shutil.copy2(lua, os.path.join(dest, "licencias", "lua", "LICENSE"))
        lic.append("lua")
    return lic


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("ejemplo", help="carpeta dentro de examples/, ej. 05_sprites")
    ap.add_argument("--build", default=os.path.join(ROOT, "build-dist"))
    ap.add_argument("--out", default=os.path.join(ROOT, "dist"))
    args = ap.parse_args()

    ej = args.ejemplo
    example_dir = os.path.join(ROOT, "examples", ej)
    build = os.path.abspath(args.build)
    fw_dll = os.path.join(build, LIB)
    if not os.path.isdir(example_dir):
        sys.exit(f"No existe examples/{ej}")
    if not os.path.isfile(fw_dll):
        sys.exit(f"No existe {fw_dll}: compilar primero (make dist lo hace)")

    search = [build] + [p for p in os.environ.get("PATH", "").split(os.pathsep) if p]
    base = os.path.join(os.path.abspath(args.out), ej)
    titulo = f"{ej} - hecho con fw"
    hechos = []
    codecs = codec_dlls(example_dir, search) if WINDOWS else []

    def deps(binaries):
        if WINDOWS:
            return sorted(set(collect_dlls(binaries + codecs, search) + codecs), key=str.lower)
        libs = {os.path.realpath(p): n for n, p in unix_deps(binaries).items()}
        libs[fw_dll] = LIB
        return libs

    # --- C y Pascal: el programa + bibliotecas ---
    for lang, exe_name in (("c", f"{ej}{EXE}"), ("pascal", f"{ej}_pas{EXE}")):
        exe = os.path.join(build, exe_name)
        if not os.path.isfile(exe):
            print(f"  ({lang}: no esta {exe_name}, se omite)")
            continue
        dlls = deps([exe, fw_dll])
        dest = os.path.join(base, lang)
        lic = package(lang, ej, example_dir, dest, [exe], dlls)
        shutil.copy2(exe, os.path.join(dest, f"{ej}{EXE}"))
        como = (f"Para jugar: doble click en {ej}.exe (no necesita instalar nada)." if WINDOWS else
                f"Para jugar: ./{ej}  (usa las bibliotecas de esta carpeta; el resto es del sistema).")
        with open(os.path.join(dest, "LEEME.txt"), "w", encoding="utf-8") as f:
            f.write(LEEME.format(titulo=titulo, linea="=" * len(titulo), programa=f"{ej}{EXE}   el juego", como=como))
        hechos.append((lang, dest, len(dlls), len(lic)))

    # --- Python: main.py + fw.py + bibliotecas ---
    dlls = deps([fw_dll])
    if WINDOWS:
        dlls = [fw_dll] + dlls
    dest = os.path.join(base, "python")
    lic = package("python", ej, example_dir, dest, [], dlls)
    shutil.copy2(os.path.join(example_dir, "main.py"), dest)
    shutil.copy2(os.path.join(ROOT, "bindings", "python", "fw.py"), dest)
    if WINDOWS:
        lanzador = "jugar.bat"
        with open(os.path.join(dest, lanzador), "w", encoding="utf-8", newline="\r\n") as f:
            f.write('@echo off\ncd /d "%~dp0"\npython main.py || pause\n')
        como = "Para jugar: doble click en jugar.bat (requiere Python 3.8+ de 64 bits instalado)."
    else:
        lanzador = "jugar.sh"
        with open(os.path.join(dest, lanzador), "w", encoding="utf-8", newline="\n") as f:
            f.write('#!/bin/sh\ncd "$(dirname "$0")" && exec python3 main.py\n')
        os.chmod(os.path.join(dest, lanzador), 0o755)
        como = "Para jugar: ./jugar.sh (requiere Python 3.8+)."
    with open(os.path.join(dest, "LEEME.txt"), "w", encoding="utf-8") as f:
        f.write(LEEME.format(titulo=titulo, linea="=" * len(titulo),
                             programa=f"main.py      el juego\n  fw.py        binding de fw para Python\n  {lanzador}    lanzador",
                             como=como))
    hechos.append(("python", dest, len(dlls), len(lic)))

    for lang, dest, n, l in hechos:
        size = sum(os.path.getsize(os.path.join(r, f)) for r, _, fs in os.walk(dest) for f in fs)
        print(f"  {lang:7s} {dest}  ({n} {'DLL' if WINDOWS else 'bibliotecas'}, {l} licencias, {size / 1e6:.1f} MB)")


if __name__ == "__main__":
    main()
