"""Genera docs/REFERENCIA.md desde include/fw/*.h.

La referencia sale de los mismos headers que los bindings (el comentario de
arriba de cada header, las secciones, cada constante y cada funcion con su
comentario), asi nunca queda desactualizada. Ademas indica en que ejemplo
aparece cada funcion por primera vez.

Uso:  python tools/gen_docs.py            (escribe docs/REFERENCIA.md)
      python tools/gen_docs.py --check    (falla si esta desactualizada; lo usa make test)
"""
import pathlib, re, sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from gen_bindings import HEADERS, ROOT  # noqa: E402  (misma lista de headers)

OUT = ROOT / "docs" / "REFERENCIA.md"
EXAMPLES = sorted(p for p in (ROOT / "examples").iterdir() if p.is_dir() and re.match(r"\d\d_", p.name))

INTRO = """# Referencia de fw

> Generado por `tools/gen_docs.py` desde `include/fw/*.h` (`make docs`). No editar a mano.

Las funciones se llaman **igual en los tres lenguajes**:

| | C | Python | Pascal |
|---|---|---|---|
| Usar | `#include <fw/fw.h>` | `from fw import *` | `uses fw;` |
| Llamada | `fw_draw_rect(x, y, w, h, FW_WHITE);` | `fw_draw_rect(x, y, w, h, FW_WHITE)` | `fw_draw_rect(x, y, w, h, FW_WHITE);` |

Tipos:

| C | Python | Pascal |
|---|---|---|
| `int32_t` / `uint32_t` | `int` | `LongInt` / `LongWord` |
| `float` / `double` | `float` | `Single` / `Double` |
| `FwBool` | `int` (0 o 1; se usa como `bool`) | `FwBool` (`LongBool`, se usa como `Boolean`) |
| `const char *` (UTF-8) | `str` | `String` / `UTF8String` |
| `FwColor` | `int` (`0xRRGGBBAA`) | `FwColor` |
| `FwTexture`, `FwSound`, `FwBody`... (handles) | `int` (0 = ninguno) | el mismo nombre (`FW_NONE` = ninguno) |

Los handles son numeros: 0 (`FW_NONE`) significa "no hay" o "fallo"; el motivo
esta en `fw_last_error()`. Un handle liberado deja de valer (nunca apunta a otra cosa).
"""


def clean_comment(text):
    lines = []
    for line in text.splitlines():
        line = re.sub(r"^\s*/?\*+/?", "", line).rstrip()
        line = re.sub(r"\*/\s*$", "", line).rstrip()
        lines.append(line[1:] if line.startswith(" ") else line)
    while lines and not lines[0].strip():
        lines.pop(0)
    while lines and not lines[-1].strip():
        lines.pop()
    return lines


def render_intro(lines):
    """Prosa como texto; lineas con sangria (ejemplos de codigo) como bloque c."""
    out, code = [], []

    def flush():
        if code:
            while code and not code[-1].strip():
                code.pop()
            out.extend(["", "```c"] + [c[2:] if c.startswith("  ") else c for c in code] + ["```", ""])
            code.clear()

    for line in lines:
        if line.startswith("  ") or (code and not line.strip()):
            code.append(line)
        else:
            flush()
            out.append(line)
    flush()
    return "\n".join(out).strip()


def first_example(name):
    pat = re.compile(r"\b" + re.escape(name) + r"\s*\(")
    for ex in EXAMPLES:
        src = ex / "main.c"
        if src.exists() and pat.search(src.read_text(encoding="utf-8")):
            return ex.name
    return None


def parse_header(h):
    text = (ROOT / "include" / "fw" / h).read_text(encoding="utf-8")
    m = re.match(r"\s*/\*(.*?)\*/", text, re.S)
    intro = clean_comment(m.group(1)) if m else []
    body = text[m.end():] if m else text
    items = []          # ("section", titulo) | ("const", nombre, valor, comentario) | ("func", firma, comentario, nombre)
    lines = body.splitlines()
    i = 0
    while i < len(lines):
        line = lines[i]
        sec = re.match(r"^\s*/\*\s*(?:=+|-+)?\s*([^=\-*][^*]*?)\s*[-=]{3,}.*\*/\s*$", line)
        cm = re.match(r"^#define\s+(FW_[A-Z0-9_]+)\s+(\S+)\s*(?:/\*\s*(.*?)\s*\*/)?", line)
        if sec:
            items.append(("section", sec.group(1).strip()))
        elif cm and not cm.group(1).endswith("_H"):
            items.append(("const", cm.group(1), cm.group(2), cm.group(3) or ""))
        elif line.lstrip().startswith("FW_API"):
            decl = line
            while ";" not in decl and i + 1 < len(lines):
                i += 1
                decl += " " + lines[i].strip()
            sig, _, rest = decl.partition(";")
            sig = " ".join(sig.replace("FW_API", "").replace("FW_CALL", "").split())
            sig = re.sub(r"\s+\*\s*", " *", sig)
            com = re.search(r"/\*\s*(.*?)\s*\*/", rest)
            name = re.search(r"(fw_\w+)\s*\(", sig).group(1)
            items.append(("func", sig, com.group(1) if com else "", name))
        i += 1
    return intro, items


def main():
    parts = [INTRO, "## Modulos", ""]
    parsed = [(h, *parse_header(h)) for h in HEADERS]
    for h, intro, items in parsed:
        title = intro[0] if intro else h
        anchor = re.sub(r"[^a-z0-9 _-]", "", title.lower()).replace(" ", "-")
        nf = sum(1 for it in items if it[0] == "func")
        parts.append(f"- [{h}](#{anchor}) — {nf} funciones")
    total_f = total_c = 0
    for h, intro, items in parsed:
        title = intro[0] if intro else h
        parts += ["", "---", "", f"## {title}", ""]
        if len(intro) > 1:
            parts += [render_intro(intro[1:]), ""]
        open_list = False
        for it in items:
            if it[0] == "section":
                parts += ["", f"**{it[1]}**", ""]
            elif it[0] == "const":
                total_c += 1
                desc = f" — {it[3]}" if it[3] else ""
                parts.append(f"- `{it[1]} = {it[2]}`{desc}")
            else:
                total_f += 1
                _, sig, com, name = it
                ex = first_example(name)
                exs = f" · [ej. {ex[:2]}](../examples/{ex})" if ex else ""
                desc = f" — {com}" if com else ""
                parts.append(f"- `{sig}`{desc}{exs}")
        parts.append("")
    text = "\n".join(parts).rstrip() + "\n"
    if "--check" in sys.argv:
        old = OUT.read_text(encoding="utf-8").replace("\r\n", "\n") if OUT.exists() else ""
        if old != text:
            print("docs/REFERENCIA.md esta desactualizada: correr 'make docs'")
            sys.exit(1)
        print("docs/REFERENCIA.md al dia")
        return
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"docs/REFERENCIA.md: {len(parsed)} modulos, {total_f} funciones, {total_c} constantes")


if __name__ == "__main__":
    main()
