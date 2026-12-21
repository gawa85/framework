# Lua 5.4.7 (incluido en fw)

Copia sin cambios de `src/` de lua-5.4.7.tar.gz (www.lua.org, sha256
9fbf5e28ef86c69858f6d3d34eccc32e911c1a28b4120ff3e84aaa70cfbf1e30), sin
`lua.c` ni `luac.c`. Se compila adentro de fw.dll (CMake: biblioteca
`fw_lua`), así el scripting no necesita ninguna DLL más. Licencia MIT: ver LICENSE.
