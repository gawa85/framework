"""Genera bindings/python/fw.py y bindings/pascal/fw.pas desde include/fw/*.h.

Solo se enlazan las funciones que la DLL realmente exporta (las que ya estan
implementadas), asi los bindings nunca prometen algo que no existe. Las
constantes se generan todas.

Uso:  python tools/gen_bindings.py [ruta/a/fw.dll|libfw.so]   (default: build/<la de este sistema>)
      python tools/gen_bindings.py --lua    (solo src/core/fw_script_api.c; no necesita la DLL)
"""
import keyword, pathlib, re, subprocess, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
HEADERS = ["fw_types.h", "fw_core.h", "fw_window.h", "fw_graphics.h", "fw_texture.h",
           "fw_input.h", "fw_audio.h", "fw_text.h", "fw_time.h", "fw_util.h", "fw_math.h", "fw_iso.h", "fw_grid.h", "fw_scene.h", "fw_particles.h", "fw_tween.h", "fw_tilemap.h", "fw_physics.h", "fw_collision.h", "fw_action.h", "fw_anim.h", "fw_debug.h", "fw_ui.h", "fw_entity.h", "fw_data.h", "fw_sort.h", "fw_fog.h", "fw_minimap.h", "fw_flow.h", "fw_select.h", "fw_light.h", "fw_popup.h", "fw_inventory.h", "fw_combat.h", "fw_stats.h", "fw_dialog.h", "fw_quest.h", "fw_world.h", "fw_tileset.h", "fw_crowd.h", "fw_production.h", "fw_turns.h", "fw_territory.h", "fw_replay.h", "fw_post.h", "fw_decal.h", "fw_weather.h", "fw_water.h", "fw_ambience.h", "fw_brain.h", "fw_senses.h", "fw_lang.h", "fw_savegame.h", "fw_hotreload.h", "fw_pack.h", "fw_cutscene.h", "fw_view.h", "fw_shader.h", "fw_loader.h", "fw_options.h", "fw_achievement.h", "fw_atlas.h", "fw_chunks.h", "fw_lockstep.h", "fw_editor.h", "fw_skeleton.h", "fw_video.h", "fw_mods.h", "fw_snapshot.h", "fw_rigid.h", "fw_effects.h", "fw_link.h", "fw_replica.h", "fw_lobby.h", "fw_fixed.h", "fw_rich.h", "fw_layout.h", "fw_drag.h", "fw_procgen.h", "fw_space.h", "fw_jobs.h", "fw_access.h", "fw_subtitles.h", "fw_score.h", "fw_rollback.h", "fw_prompt.h", "fw_speech.h", "fw_blackbox.h", "fw_console.h", "fw_rewind.h", "fw_wake.h", "fw_stance.h", "fw_matter.h", "fw_shop.h", "fw_net.h", "fw_script.h", "fw_profile.h"]
HANDLE_TYPES = ["FwColor", "FwTexture", "FwFont", "FwSound", "FwMusic", "FwVoice", "FwGrid", "FwEmitter", "FwTween", "FwTilemap", "FwBody", "FwAnimator", "FwEntity", "FwData", "FwFog", "FwFlow", "FwInventory", "FwFighter", "FwStats", "FwDialog", "FwQuests", "FwWorld", "FwTileset", "FwCrowd", "FwAgent", "FwProduction", "FwTurns", "FwTerritory", "FwBrain", "FwSenses", "FwCutscene", "FwShader", "FwChunks", "FwSkeleton", "FwVideo", "FwRigid", "FwJoint", "FwRng", "FwNames", "FwJob", "FwSpace", "FwWake", "FwStance", "FwMatter", "FwShop"]

# tipo C -> (ctypes, Pascal)
TYPES = {
    "void": (None, None),
    "int32_t": ("ctypes.c_int32", "LongInt"),
    "uint32_t": ("ctypes.c_uint32", "LongWord"),
    "int64_t": ("ctypes.c_int64", "Int64"),
    "float": ("ctypes.c_float", "Single"),
    "double": ("ctypes.c_double", "Double"),
    "FwBool": ("ctypes.c_int32", "FwBool"),
    "const char *": ("ctypes.c_char_p", "PAnsiChar"),
    "const void *": ("ctypes.c_void_p", "Pointer"),
}
for t in HANDLE_TYPES:
    TYPES[t] = ("ctypes.c_uint32", t)

PASCAL_RESERVED = {"and", "array", "begin", "case", "const", "div", "do", "downto", "else",
                   "end", "file", "for", "function", "goto", "if", "in", "label", "mod", "nil",
                   "not", "of", "or", "packed", "procedure", "program", "record", "repeat",
                   "set", "then", "to", "type", "until", "var", "while", "with", "string",
                   "out", "object", "unit", "uses", "result", "property"}


def lib_name():
    return {"win32": "fw.dll", "darwin": "libfw.dylib"}.get(sys.platform, "libfw.so")


def exported(dll):
    if str(dll).endswith(".dll"):
        out = subprocess.run(["objdump", "-p", str(dll)], capture_output=True, text=True, check=True).stdout
    else:   # .so / .dylib (en macOS los simbolos C llevan _ adelante)
        args = ["nm", "-gU", str(dll)] if sys.platform == "darwin" else ["nm", "-D", "--defined-only", str(dll)]
        out = subprocess.run(args, capture_output=True, text=True, check=True).stdout
        out = re.sub(r"\b_(fw_)", r"\1", out)
    return set(re.findall(r"\b(fw_[a-z0-9_]+)\s*$", out, re.M))


def norm_type(t):
    t = " ".join(t.split())
    return re.sub(r"\s*\*", " *", t)


def parse():
    consts, funcs = [], []   # consts: (name, value, header) ; funcs: (name, ret, [(type,name)], header)
    for h in HEADERS:
        text = (ROOT / "include" / "fw" / h).read_text(encoding="utf-8")
        for name, val in re.findall(r"^#define\s+(FW_[A-Z0-9_]+)\s+(-?(?:0x[0-9A-Fa-f]+|\d+))u?\b", text, re.M):
            consts.append((name, val, h))
        for ret, name, params in re.findall(r"FW_API\s+([\w\s\*]+?)\s*FW_CALL\s+(fw_\w+)\s*\(([^)]*)\)\s*;", text):
            plist = []
            params = " ".join(params.split())
            if params != "void":
                for p in params.split(","):
                    m = re.match(r"(.*?)(\w+)$", p.strip())
                    plist.append((norm_type(m.group(1)), m.group(2)))
            funcs.append((name, norm_type(ret), plist, h))
    return consts, funcs


def gen_python(consts, funcs):
    L = ['"""fw - binding Python (ctypes). GENERADO por tools/gen_bindings.py: no editar."""',
         "import ctypes, os, sys", "",
         "def _load():",
         "    here = os.path.dirname(os.path.abspath(__file__))",
         "    name = {'win32': 'fw.dll', 'darwin': 'libfw.dylib'}.get(sys.platform, 'libfw.so')",
         "    candidates = [os.environ.get('FW_LIB', ''), os.path.join(here, name), os.path.join(os.getcwd(), name),",
         "                  os.path.join(here, '..', '..', 'build', name)]",
         "    # Juego distribuido: fw.dll y sus DLL estan al lado de este archivo y alcanza.",
         "    # Desarrollo: las dependencias (SDL3_image -> libpng...) estan en MSYS2;",
         "    # desde Python 3.8 no se buscan en el PATH, hay que agregarlas.",
         "    if sys.platform == 'win32' and not os.path.isfile(os.path.join(here, name)):",
         r"        for d in [os.environ.get('FW_DLL_PATH', ''), r'C:\msys64\ucrt64\bin']:",
         "            if d and os.path.isdir(d):",
         "                os.add_dll_directory(d)",
         "    for c in candidates:",
         "        if c and os.path.isfile(c):",
         "            return ctypes.CDLL(os.path.abspath(c))",
         "    raise OSError('No se encontro %s. Compilar con cmake o definir FW_LIB.' % name)", "",
         "_lib = _load()", "",
         "def _s(v):  # str -> bytes UTF-8 para const char*",
         "    return v.encode('utf-8') if isinstance(v, str) else v", "",
         "# ---- Constantes ----"]
    last = None
    for name, val, h in consts:
        if h != last:
            L.append(f"# {h}"); last = h
        L.append(f"{name} = {val}")
    L.append("")
    L.append("# ---- Funciones ----")
    last = None
    for name, ret, params, h in funcs:
        if h != last:
            L.append(f"# {h}"); last = h
        pyname = lambda n: n + "_" if keyword.iskeyword(n) else n   # from -> from_
        args = ", ".join(pyname(n) for _, n in params)
        call = ", ".join(f"_s({pyname(n)})" if t == "const char *" else pyname(n) for t, n in params)
        L.append(f"_lib.{name}.argtypes = [{', '.join(TYPES[t][0] for t, _ in params)}]")
        L.append(f"_lib.{name}.restype = {TYPES[ret][0]}")
        body = f"_lib.{name}({call})"
        if ret == "const char *":
            body = f"({body} or b'').decode('utf-8')"
        L.append(f"def {name}({args}): return {body}")
    L.append("")
    return "\n".join(L)


# Lo que el script no puede llamar: el bucle es del programa anfitrion y
# fw_script_* desde adentro de Lua se pisaria a si mismo.
LUA_SKIP = {"fw_init", "fw_init_ex", "fw_frame", "fw_shutdown"}


def gen_lua(consts, funcs):
    """src/core/fw_script_api.c: todas las fw_* y FW_* como globales de Lua."""
    get = {
        "int32_t": "(int32_t)luaL_checkinteger(L, {i})",
        "uint32_t": "(uint32_t)luaL_checkinteger(L, {i})",
        "int64_t": "(int64_t)luaL_checkinteger(L, {i})",
        "float": "(float)luaL_checknumber(L, {i})",
        "double": "luaL_checknumber(L, {i})",
        "FwBool": "arg_bool(L, {i})",
        "const char *": "luaL_optstring(L, {i}, NULL)",
    }
    push = {
        "int32_t": "lua_pushinteger(L, r)", "uint32_t": "lua_pushinteger(L, r)", "int64_t": "lua_pushinteger(L, r)",
        "float": "lua_pushnumber(L, r)", "double": "lua_pushnumber(L, r)", "FwBool": "lua_pushboolean(L, r != 0)",
        "const char *": "lua_pushstring(L, r ? r : \"\")",
    }
    for t in HANDLE_TYPES:
        get[t] = "(" + t + ")luaL_checkinteger(L, {i})"
        push[t] = "lua_pushinteger(L, r)"
    L = ["/* fw_script_api.c - GENERADO por tools/gen_bindings.py: no editar.",
         " * Cada fw_* de la API publica como funcion global de Lua, y cada FW_* como constante. */",
         '#include "fw/fw.h"', '#include "lua.h"', '#include "lauxlib.h"', "",
         "void fw__script_open_api(lua_State *L);", "",
         "static FwBool arg_bool(lua_State *L, int i)   /* acepta true/false o numeros */",
         "{", "    return lua_isnumber(L, i) ? lua_tonumber(L, i) != 0 : lua_toboolean(L, i);", "}", ""]
    reg = []
    for name, ret, params, h in funcs:
        if name in LUA_SKIP or name.startswith("fw_script_") or any(t not in get for t, _ in params) or ret not in push and ret != "void":
            continue
        args = ", ".join(get[t].format(i=i + 1) for i, (t, _) in enumerate(params))
        L.append(f"static int l_{name}(lua_State *L)")
        if ret == "void":
            L.append(f"{{ {'(void)L; ' if not params else ''}{name}({args}); return 0; }}")
        else:
            L.append(f"{{ {ret}{'' if ret.endswith('*') else ' '}r = {name}({args}); {push[ret]}; return 1; }}")
        reg.append(name)
    L += ["", "static const luaL_Reg k_funcs[] = {"]
    L += [f"    {{ \"{n}\", l_{n} }}," for n in reg]
    L += ["    { NULL, NULL },", "};", "", "static const struct { const char *name; lua_Integer value; } k_consts[] = {"]
    L += [f"    {{ \"{n}\", {v}{'u' if v.lower().startswith('0x') else ''} }}," for n, v, h in consts]
    L += ["};", "", "void fw__script_open_api(lua_State *L)", "{",
          "    lua_pushglobaltable(L);", "    luaL_setfuncs(L, k_funcs, 0);",
          "    for (size_t i = 0; i < sizeof k_consts / sizeof k_consts[0]; i++) {",
          "        lua_pushinteger(L, k_consts[i].value);", "        lua_setfield(L, -2, k_consts[i].name);", "    }",
          "    lua_pop(L, 1);", "}", ""]
    return "\n".join(L), len(reg)


def pas_value(v):
    return "$" + v[2:].upper() if v.lower().startswith("0x") else v


def gen_pascal(consts, funcs):
    """Las funciones con texto se exponen con UTF8String (se pasan strings de
    Pascal directo, con acentos); por dentro llaman a la version PAnsiChar."""
    L = ["{ fw - binding Free Pascal. GENERADO por tools/gen_bindings.py: no editar.",
         "  Los textos son UTF8String: en programas con acentos usar (*$codepage utf8*) entre llaves. }",
         "unit fw;", "", "{$mode objfpc}{$H+}", "", "interface", "", "const",
         "{$IFDEF WINDOWS} FWLIB = 'fw.dll'; {$ELSE} {$IFDEF DARWIN} FWLIB = 'libfw.dylib'; {$ELSE} FWLIB = 'libfw.so'; {$ENDIF} {$ENDIF}", "",
         "type", "  FwBool = LongBool;   { 0 = falso, distinto de 0 = verdadero }"]
    for t in HANDLE_TYPES:
        L.append(f"  {t} = LongWord;")
    L += ["", "const", "  { FW_TRUE/FW_FALSE como LongBool para poder usarlos en if/while }"]
    last = None
    for name, val, h in consts:
        if h != last:
            L.append(f"  {{ {h} }}"); last = h
        if name in ("FW_TRUE", "FW_FALSE"):
            L.append(f"  {name} = {'True' if name == 'FW_TRUE' else 'False'};")
        else:
            L.append(f"  {name} = {pas_value(val)};")
    L.append("")
    pn = lambda n: n + "_" if n.lower() in PASCAL_RESERVED else n
    has_text = lambda ret, params: ret == "const char *" or any(t == "const char *" for t, _ in params)

    def header(name, ret, params, utf8):
        def ptype(t):
            return "UTF8String" if utf8 and t == "const char *" else TYPES[t][1]
        ps = "; ".join(("const " if utf8 and t == "const char *" else "") + f"{pn(n)}: {ptype(t)}" for t, n in params)
        sig = f"({ps})" if ps else "()"
        if ret == "void":
            return f"procedure {name}{sig}"
        return f"function {name}{sig}: {ptype(ret)}"

    impl = []
    last = None
    for name, ret, params, h in funcs:
        if h != last:
            L.append(f"{{ {h} }}"); last = h
        if not has_text(ret, params):
            L.append(header(name, ret, params, False) + "; cdecl; external FWLIB;")
            continue
        L.append(header(name, ret, params, True) + ";")
        impl.append(header("_" + name, ret, params, False) + f"; cdecl; external FWLIB name '{name}';")
        args = ", ".join(f"PAnsiChar({pn(n)})" if t == "const char *" else pn(n) for t, n in params)
        call = f"_{name}({args})"
        if ret == "void":
            body = f"{call};"
        elif ret == "const char *":
            body = f"Result := _fw_str({call});"
        else:
            body = f"Result := {call};"
        impl += [header(name, ret, params, True) + ";", f"begin {body} end;", ""]

    L += ["", "implementation", "", "uses Math;", "",
          "{ Copia un const char* UTF-8 de C a un UTF8String sin conversiones de pagina de codigos. }",
          "function _fw_str(p: PAnsiChar): UTF8String;",
          "var n: SizeInt;",
          "begin",
          "  Result := '';",
          "  if p = nil then Exit;",
          "  n := 0;",
          "  while p[n] <> #0 do Inc(n);",
          "  SetLength(Result, n);",
          "  if n > 0 then Move(p^, Result[1], n);",
          "end;",
          ""] + impl + [
          "initialization",
          "  { Las bibliotecas en C (SDL, drivers de video y sonido) esperan las excepciones",
          "    de punto flotante apagadas, como en C. Sin esto, en Linux el programa muere con SIGFPE. }",
          "  SetExceptionMask([exInvalidOp, exDenormalized, exZeroDivide, exOverflow, exUnderflow, exPrecision]);",
          "end.", ""]
    return "\n".join(L)


def write_lua(consts, funcs):
    """Solo depende de los headers: se corre ANTES de compilar (make all / make lib)."""
    text, n = gen_lua(consts, funcs)
    out = ROOT / "src" / "core" / "fw_script_api.c"
    if not out.exists() or out.read_text(encoding="utf-8") != text:
        out.write_text(text, encoding="utf-8", newline="\n")
    return n


def main():
    consts, funcs = parse()
    if sys.argv[1:] == ["--lua"]:
        print(f"fw_script_api.c: {write_lua(consts, funcs)} funciones para Lua")
        return
    dll = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "build" / lib_name()
    have = exported(dll)
    pending = [n for n, *_ in funcs if n not in have]
    funcs = [f for f in funcs if f[0] in have]
    (ROOT / "bindings" / "python").mkdir(parents=True, exist_ok=True)
    (ROOT / "bindings" / "pascal").mkdir(parents=True, exist_ok=True)
    (ROOT / "bindings" / "python" / "fw.py").write_text(gen_python(consts, funcs), encoding="utf-8", newline="\n")
    (ROOT / "bindings" / "pascal" / "fw.pas").write_text(gen_pascal(consts, funcs), encoding="utf-8", newline="\n")
    print(f"{len(consts)} constantes, {len(funcs)} funciones enlazadas, {len(pending)} aun sin implementar")


if __name__ == "__main__":
    main()
