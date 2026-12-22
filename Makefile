# Makefile de fw: atajos sobre CMake + bindings + ejemplos en los 3 lenguajes.
#
#   make                 todo: libreria, bindings, ejemplos C / Python / Pascal
#   make c               solo ejemplos en C
#   make python          solo Python (bindings; no hay nada que compilar)
#   make pascal          solo ejemplos en Pascal (requiere fpc)
#   make test            tests del nucleo + chequeo de nombres
#   make run EJ=01       corre el ejemplo 01 en los 3 lenguajes
#   make run-c EJ=01     ...solo en C   (tambien run-py, run-pas)
#   make juego           compila y corre juegos/cripta (JUEGO=otro para otro)
#   make dist EJ=05      carpeta lista para otra PC en dist/05_.../{c,pascal,python}
#   make dist-all        lo mismo para todos los ejemplos
#   make linux           todo lo anterior en Linux (Arch, con Docker)
#   make clean
#
# En Windows funciona desde cualquier terminal (PowerShell, cmd, Git Bash):
# si no se esta dentro de MSYS2 UCRT64, el Makefile se vuelve a llamar solo
# ahi, donde estan gcc, cmake y SDL3. MSYS2 en otra carpeta: MSYS2_ROOT=D:/msys64

# ---- Fuera de MSYS2 UCRT64 en Windows: delegar ---------------------------
FW_DELEGAR :=
ifeq ($(OS),Windows_NT)
ifneq ($(MSYSTEM),UCRT64)
MSYS2_ROOT ?= C:/msys64
ifeq ($(wildcard $(MSYS2_ROOT)/usr/bin/bash.exe),)
$(error No encuentro MSYS2 en $(MSYS2_ROOT). Instalarlo (https://www.msys2.org) o indicar MSYS2_ROOT=...)
endif
FW_DELEGAR := 1
endif
endif

ifeq ($(FW_DELEGAR),1)

.PHONY: fw-delegar $(MAKECMDGOALS)
# Variables de fw que se reenvian explicitamente (desde Git Bash el entorno
# no siempre llega a MSYS2).
FW_VARS := $(foreach v,FW_MAX_FRAMES FW_SCREENSHOT FW_BACKEND FW_LIB FW_DLL_PATH FW_RECORD FW_REPLAY,$(if $($(v)),$(v)=$($(v))))
# env.exe arma el entorno de MSYS2; bash -l carga /ucrt64/bin en el PATH y
# CHERE_INVOKING mantiene la carpeta actual. Se reenvian objetivos y variables (EJ=13...).
fw-delegar:
	@"$(MSYS2_ROOT)/usr/bin/env.exe" MSYSTEM=UCRT64 CHERE_INVOKING=1 MSYS2_PATH_TYPE=inherit $(FW_VARS) "$(MSYS2_ROOT)/usr/bin/bash.exe" -lc "make $(MAKECMDGOALS) $(MAKEOVERRIDES)"
$(filter-out fw-delegar,$(MAKECMDGOALS)): fw-delegar ;

else

BUILD      ?= build
BUILD_TYPE ?= Debug
EJ         ?= 01
# Python: el primero que exista (en MSYS2 el de Windows se ve con MSYS2_PATH_TYPE=inherit)
# (se prueba que ande: el "python3" de WindowsApps solo abre la Microsoft Store)
PYTHON     ?= $(firstword $(foreach p,python3 python py,$(if $(shell $(p) -c "print(42)" 2>/dev/null | grep 42),$(shell command -v $(p)))))
ifeq ($(PYTHON),)
  $(error No se encontro Python. Instalarlo o usar: make PYTHON=/ruta/a/python)
endif
# Free Pascal: el del PATH o el instalador oficial en C:\FPC. -Px86_64 porque fw.dll es de 64 bits
# (en Linux/macOS ademas se le dice donde esta libfw para enlazar, y que la busque al lado del programa).
FPC        ?= $(firstword $(shell command -v fpc 2>/dev/null) $(wildcard /c/FPC/*/bin/i386-win32/fpc.exe))
FPCFLAGS   ?= $(if $(EXE),-Px86_64 )-O2

UNAME := $(shell uname -s 2>/dev/null)
ifneq ($(filter Windows_NT,$(OS))$(findstring MINGW,$(UNAME))$(findstring MSYS,$(UNAME)),)
  EXE   := .exe
  LIBFW := fw.dll
  PAS_LINK :=
else
  EXE   :=
  ifeq ($(UNAME),Darwin)
    LIBFW := libfw.dylib
    PAS_LINK = -Fl$(1) -k-rpath -k@loader_path
  else
    LIBFW := libfw.so
    PAS_LINK = -Fl$(1) '-k-rpath=$$ORIGIN'
  endif
endif

PAS_EXAMPLES := $(sort $(patsubst examples/%/,%,$(dir $(wildcard examples/[0-9]*/main.pas))))
EJ_DIR       = $(firstword $(patsubst examples/%/,%,$(dir $(wildcard examples/$(EJ)_*/main.*))))

.PHONY: all lib bindings docs c python pascal test run run-c run-py run-pas juego dist dist-all clean linux

all: c python pascal

# ---- Libreria -----------------------------------------------------------
$(BUILD)/build.ninja:
	cmake -S . -B $(BUILD) -G Ninja -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

lib: $(BUILD)/build.ninja
	$(PYTHON) tools/gen_bindings.py --lua
	cmake --build $(BUILD) --target fw

bindings: lib
	$(PYTHON) tools/gen_bindings.py $(BUILD)/$(LIBFW)
	$(PYTHON) tools/gen_docs.py

# Referencia de todas las funciones (docs/REFERENCIA.md), sale de los headers
docs:
	$(PYTHON) tools/gen_docs.py

# ---- Lenguajes ----------------------------------------------------------
c: $(BUILD)/build.ninja
	cmake --build $(BUILD)

python: bindings
	@echo "Python listo: $(PYTHON) examples/<NN_nombre>/main.py"

pascal: bindings
	@if [ -z "$(FPC)" ]; then \
	  echo "AVISO: no se encontro fpc, se omiten los ejemplos Pascal"; exit 0; fi; \
	mkdir -p $(BUILD)/pas_units; \
	for ej in $(PAS_EXAMPLES); do \
	  echo "fpc $$ej"; \
	  rm -f $(BUILD)/pas_units/*; \
	  out=$$("$(FPC)" $(FPCFLAGS) $(call PAS_LINK,$(BUILD)) -Mobjfpc -Fubindings/pascal -FU$(BUILD)/pas_units -o$(BUILD)/$$ej'_pas$(EXE)' examples/$$ej/main.pas 2>&1) \
	    || { echo "$$out" | grep -E "Error|Fatal|\.pas\(" ; exit 1; }; \
	done

# ---- Tests --------------------------------------------------------------
test: $(BUILD)/build.ninja
	cmake --build $(BUILD)
	ctest --test-dir $(BUILD) --output-on-failure
	$(PYTHON) tools/check_abi.py
	$(PYTHON) tools/gen_docs.py --check

# ---- Correr un ejemplo (EJ=01) -----------------------------------------
run: run-c run-py run-pas

# Cada ejemplo corre DESDE SU CARPETA: asi encuentra sus archivos en assets/.
ABS_BUILD = $(abspath $(BUILD))

run-c: c
	@echo "== C: $(EJ_DIR) =="
	cd examples/$(EJ_DIR) && "$(ABS_BUILD)/$(EJ_DIR)$(EXE)"

run-py: python
	@echo "== Python: $(EJ_DIR) =="
	cd examples/$(EJ_DIR) && $(PYTHON) main.py

run-pas: pascal
	@echo "== Pascal: $(EJ_DIR) =="
	@if [ -f $(BUILD)/$(EJ_DIR)_pas$(EXE) ]; then cd examples/$(EJ_DIR) && "$(ABS_BUILD)/$(EJ_DIR)_pas$(EXE)"; \
	else echo "(sin fpc: omitido)"; fi

# ---- Juegos de prueba (juegos/<nombre>, en C) ---------------------------
JUEGO ?= cripta

juego: c
	@echo "== Juego: $(JUEGO) =="
	cd juegos/$(JUEGO) && "$(ABS_BUILD)/$(JUEGO)$(EXE)"

# ---- Distribucion -------------------------------------------------------
# Compila en Release en una carpeta aparte y empaqueta con tools/dist.py.
DIST_BUILD ?= build-dist

$(DIST_BUILD)/build.ninja:
	cmake -S . -B $(DIST_BUILD) -G Ninja -DCMAKE_BUILD_TYPE=Release -DFW_BUILD_TESTS=OFF

dist-build: $(DIST_BUILD)/build.ninja bindings
	cmake --build $(DIST_BUILD)
	@if [ -n "$(FPC)" ]; then mkdir -p $(DIST_BUILD)/pas_units; \
	  for ej in $(PAS_EXAMPLES); do rm -f $(DIST_BUILD)/pas_units/*; \
	    "$(FPC)" $(FPCFLAGS) $(call PAS_LINK,$(DIST_BUILD)) -Xs -Mobjfpc -Fubindings/pascal -FU$(DIST_BUILD)/pas_units \
	      -o$(DIST_BUILD)/$$ej'_pas$(EXE)' examples/$$ej/main.pas >/dev/null || exit 1; done; fi

dist: dist-build
	$(PYTHON) tools/dist.py $(EJ_DIR) --build $(DIST_BUILD)

dist-all: dist-build
	@for ej in $(PAS_EXAMPLES); do $(PYTHON) tools/dist.py $$ej --build $(DIST_BUILD) || exit 1; done

clean:
	rm -rf $(BUILD) $(DIST_BUILD) dist

# ---- Linux con Docker -----------------------------------------------------
# Compila, testea y corre todos los ejemplos en Arch Linux (lo que este en git add).
linux:
	docker build -q -t fw-linux -f tools/docker/linux.Dockerfile tools/docker
	MSYS_NO_PATHCONV=1 docker run --rm -v "$(CURDIR):/src:ro" fw-linux sh /src/tools/docker/probar_linux.sh

endif  # FW_DELEGAR
