# Ejemplos

Cada carpeta es un paso del framework. El mismo programa está en los 3 lenguajes
(`main.c`, `main.py`, `main.pas`) para comparar. Los ejemplos viejos no se borran.

| # | Ejemplo | Qué muestra |
|---|---|---|
| 01 | [bucle_basico](01_bucle_basico) | `fw_init` / `fw_frame` / `fw_shutdown`, tiempo y FPS (sin ventana) |
| 02 | [ventana_y_figuras](02_ventana_y_figuras) | Ventana SDL3, rectángulos, círculos, líneas, triángulos, píxeles, colores, texto debug |
| 03 | [objeto_en_movimiento](03_objeto_en_movimiento) | Pelota que rebota: movimiento con `fw_delta`, resolución lógica 400x300 escalada |
| 04 | [mover_con_teclado](04_mover_con_teclado) | Teclado (flechas/WASD, Shift, Espacio, Esc), mouse (click) y gamepad con `fw_axis_x/y` |
| 08 | [guardar_record](08_guardar_record) | Mini juego de reflejos con el récord guardado en la carpeta del usuario (`fw_save_path`, leer/escribir texto) |
| 07 | [texto_y_menu](07_texto_y_menu) | Fuentes TTF, texto centrado, menú con teclado y mouse, escribir el nombre (UTF-8), estados |
| 06 | [sonido](06_sonido) | Efectos con tono al azar y paneo, música en loop con fundido, pausa y volumen general |
| 05 | [sprites](05_sprites) | Imágenes PNG, baldosas, animación por cuadros, rotación/escala/tinte, colisiones: mini juego de juntar monedas |

## Cómo correrlos

Desde la raíz del repo, en la terminal **MSYS2 UCRT64** (no Git Bash: mezcla otro entorno y el compilador falla):

```sh
make                # compila todo: libreria + ejemplos C + bindings Python/Pascal
make c              # solo C
make python         # solo Python
make pascal         # solo Pascal (si fpc esta instalado; si no, se omite con un aviso)
make test           # tests del nucleo
make run EJ=01      # corre el ejemplo 01 en los 3 lenguajes, uno tras otro
make run-c EJ=01    # idem, solo C   (tambien run-py y run-pas)
```

Si `make` no encuentra Python: `export MSYS2_PATH_TYPE=inherit` antes de abrir la terminal,
o `make PYTHON=/c/ruta/a/python.exe`.

Los ejemplos se ejecutan **desde su propia carpeta** (así encuentran `assets/`); `make run` lo hace solo.

Sin make:
- **C:** `build/01_bucle_basico.exe`
- **Python:** `python examples/01_bucle_basico/main.py` (encuentra `build/fw.dll` solo)
- **Pascal:** `fpc -Px86_64 -Fubindings/pascal -FUbuild/pas_units -obuild/01_bucle_basico_pas.exe examples/01_bucle_basico/main.pas`
  (`-Px86_64` porque `fw.dll` es de 64 bits; el .exe va a `build/` para tener `fw.dll` y `SDL3.dll` al lado).
  El Makefile encuentra solo el FPC instalado en `C:\FPC\<version>`.

## Pruebas automáticas

Cualquier ejemplo se puede correr sin intervención:

```sh
FW_MAX_FRAMES=120 FW_SCREENSHOT=captura.bmp make run EJ=03   # sale solo a los 120 frames y guarda una captura
FW_BACKEND=null make run EJ=02                               # sin ventana (backend null)
```
