"""Verifica la regla 5 de fw_types.h: ningun par de identificadores publicos
puede ser igual ignorando mayusculas (Pascal no las distingue).
Las macros con parametros (FW_RGBA(...)) se ignoran: no se exportan a bindings.
Uso: python tools/check_abi.py
"""
import pathlib, re, sys

root = pathlib.Path(__file__).resolve().parent.parent / "include" / "fw"
names = {}
for h in sorted(root.glob("*.h")):
    text = h.read_text(encoding="utf-8")
    found = re.findall(r"^#define\s+([A-Za-z_]\w*)(?!\()\s+\S", text, re.M)
    found += re.findall(r"FW_CALL\s+(fw_\w+)\s*\(", text)
    found += re.findall(r"typedef\s+\w+\s+(Fw\w+)\s*;", text)
    for n in found:
        if n.endswith("_H") or n.startswith("FW_EXTERN") or n in ("FW_API", "FW_CALL"):
            continue
        names.setdefault(n.lower(), set()).add(f"{n} ({h.name})")

bad = {k: v for k, v in names.items() if len(v) > 1}
for k, v in bad.items():
    print("COLISION:", ", ".join(sorted(v)))
print(f"{len(names)} identificadores, {len(bad)} colisiones")
sys.exit(1 if bad else 0)
