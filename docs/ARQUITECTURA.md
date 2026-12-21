# fw — Arquitectura

Objetivo: escribir un juego en **C, Python o Pascal** sin tocar SDL ni hacer el seteo inicial.
Una sola librería nativa (`fw.dll` / `libfw.so`) con API C plana; Python (ctypes) y Pascal
(`external`) la consumen directamente, sin wrappers con lógica propia.

## Capas

```
  Juego (C / Python / Pascal)
        │   solo conoce include/fw/*.h  (o su traducción 1:1 en bindings/)
        ▼
  API pública   fw_core · fw_window · fw_graphics · fw_texture · fw_input
                fw_audio · fw_text · fw_time · fw_util
        ▼
  Núcleo (src/core)  bucle, tiempo, estado de input, cámara/escala,
                     tabla de handles, errores — NO incluye SDL
        ▼
  Contratos (src/backend/fw_backend.h)
        FwPlatformApi · FwRenderApi · FwAudioApi · FwFontApi
        ▼
  Implementaciones   sdl3 (real)   ·   null (tests sin ventana)
```

## SOLID aplicado

| Principio | Cómo se cumple |
|---|---|
| **S** Responsabilidad única | Un header por tema. `fw_core` solo ciclo de vida; dibujar está en `fw_graphics`; imágenes en `fw_texture`; etc. En el backend, plataforma/render/audio/fuentes son interfaces separadas. |
| **O** Abierto/Cerrado | Agregar un backend o un módulo nuevo no modifica los existentes: se agrega un archivo que implementa `FwRenderApi`, o un header `fw_xxx.h` nuevo. |
| **L** Sustitución de Liskov | Cualquier backend que cumpla los contratos es intercambiable: el backend `null` reemplaza a SDL3 en tests (`FW_INIT_HEADLESS`) y el juego no se entera. Audio y fuentes pueden faltar (puntero NULL) y el núcleo degrada con un error, no con un crash. |
| **I** Segregación de interfaces | El juego incluye solo lo que usa (`fw_input.h` sin `fw_audio.h`). Un backend sin audio no implementa `FwAudioApi`. |
| **D** Inversión de dependencias | El núcleo depende de `fw_backend.h` (abstracciones), nunca de `SDL.h`. SDL3 se inyecta en `fw_init` mediante `fw_backend_sdl3_create()`. |

## Reglas de ABI (por qué la API se ve así)

Definidas en `include/fw/fw_types.h`:

1. Solo tipos de tamaño fijo y `const char*` UTF-8 → mapeo trivial en ctypes y Pascal.
2. Recursos = **handles `uint32`** (índice + generación), no punteros: un handle viejo da error, no crash.
3. Colores = `uint32` `0xRRGGBBAA` → `FW_RED`, `0xFF8800FF` o `fw_rgb(255,136,0)`.
4. Sin estado oculto de "color actual": cada llamada de dibujo recibe su color.
5. Sin callbacks: modelo de **polling** dentro de `while fw_frame()`. Callbacks entre lenguajes son la principal fuente de bugs.
6. Nombres únicos ignorando mayúsculas (Pascal). Lo verifica `python tools/check_abi.py`.

## El mismo juego en los 3 lenguajes

**C**
```c
#include <fw/fw.h>
int main(void) {
    if (!fw_init("Demo", 800, 600, FW_INIT_DEFAULT)) return 1;
    float x = 400, y = 300;
    while (fw_frame()) {
        x += fw_axis_x() * 200 * fw_delta();
        y += fw_axis_y() * 200 * fw_delta();
        fw_fill_circle(x, y, 20, FW_YELLOW);
        fw_draw_debug_text("Flechas para mover", 10, 10, FW_WHITE);
    }
    fw_shutdown();
    return 0;
}
```

**Python**
```python
from fw import *
fw_init("Demo", 800, 600)
x, y = 400.0, 300.0
while fw_frame():
    x += fw_axis_x() * 200 * fw_delta()
    y += fw_axis_y() * 200 * fw_delta()
    fw_fill_circle(x, y, 20, FW_YELLOW)
    fw_draw_debug_text("Flechas para mover", 10, 10, FW_WHITE)
fw_shutdown()
```

**Pascal (Free Pascal)**
```pascal
program Demo;
uses fw;
var x, y: Single;
begin
  if not fw_init('Demo', 800, 600, FW_INIT_DEFAULT) then Halt(1);
  x := 400; y := 300;
  while fw_frame() do
  begin
    x := x + fw_axis_x() * 200 * fw_delta();
    y := y + fw_axis_y() * 200 * fw_delta();
    fw_fill_circle(x, y, 20, FW_YELLOW);
    fw_draw_debug_text('Flechas para mover', 10, 10, FW_WHITE);
  end;
  fw_shutdown();
end.
```

## Estructura del repo

```
include/fw/          API pública (contrato con el juego)
src/core/            núcleo independiente de SDL
src/backend/         fw_backend.h + sdl3/ + null/
bindings/python/     fw.py (ctypes, 1:1 con los headers)
bindings/pascal/     fw.pas (unit, 1:1 con los headers)
examples/{c,python,pascal}/
tools/check_abi.py   verificación de nombres para Pascal
tools/gen_bindings.py genera bindings/ desde los headers (solo funciones ya implementadas)
Makefile             make / make c / make python / make pascal / make run EJ=NN
```

## Roadmap (de lo grande a lo chico)

1. **Arquitectura e interfaces** — headers públicos y contratos de backend. ✅
2. **Núcleo + backend null** — `fw_init/fw_frame/fw_shutdown`, tiempo, errores, tabla de handles. Testeable sin ventana. ✅ (ejemplo 01)
3. **Backend SDL3: ventana + render** — primitivas, resolución lógica, cámara. ✅ (ejemplos 02 y 03)
4. **Bindings Python y Pascal** — generados automáticamente; Python (ctypes) y Free Pascal 3.2.4 (64 bits) verificados. ✅
5. **Input** — teclado, mouse, ejes virtuales, gamepads, texto. ✅ (ejemplo 04)
6. **Texturas** — carga (SDL3_image), sprites, sprite sheets, render targets. ✅ (ejemplo 05)
7. **Audio** — efectos y música (SDL3_mixer); en silencio si no hay dispositivo. ✅ (ejemplo 06)
8. **Texto** — fuente debug y TTF (SDL3_ttf), con caché de textos. ✅ (ejemplo 07)
9. **Utilidades** — azar, colisiones, rutas, leer/escribir texto. ✅ (ejemplo 08)
10. **Build y distribución** — `make dist`: exe/py + DLL detectadas + assets + licencias. ✅
11. **Isométrico y ayudas de movimiento** — `fw_iso_*` (casilla↔mundo, orden automático de dibujo atrás→adelante, casilla bajo el mouse), `fw_math` (`fw_move_towards_x/y`, `fw_distance`, `fw_angle_to`, `fw_camera_follow`). ✅ (ejemplo 09)
12. **Mapas y caminos** — `fw_grid` (mapas de casillas como handle, cargables desde texto: un carácter por casilla) y A* (`fw_grid_find_path`, 4 u 8 direcciones sin cortar esquinas; resultado en `fw_path_col/row`). ✅ (ejemplo 10)
13. **Escenas** — `fw_scene_*`: escenas numeradas (sin callbacks, sirve igual en C/Python/Pascal), `entered` el primer frame, fundido dibujado por fw en `end_frame` (último subsistema, encima de todo, usa `fw_delta_unscaled` para no congelarse en pausa), pila para pausas (`push`/`pop`/`below`). ✅ (ejemplo 11)
14. **Partículas** — `fw_emitter_*`: emisores como handles con presets (explosión, humo, fuego, brillos, nieve), actualizados por fw en `begin_frame` (respetan `fw_set_time_scale`), dibujados cuando el juego quiere; ráfagas y emisión continua. ✅ (ejemplo 11)
15. **Tweens** — `fw_tween_*` (handles avanzados por fw, ONCE/LOOP/PINGPONG, demora) y `fw_ease` (11 curvas). ✅ (ejemplo 12)
16. **Mapas de Tiled y scroll** — `fw_tilemap_*`: lector TMX/TSX propio (CSV, tilesets embebidos o externos, volteos, objetos), dibujo recortado a la vista (`fw__view_rect`), `fw_camera_set_bounds`. Isométricos: la 1ª capa es piso y el resto entra en la cola ordenada de `fw_iso` (que también recorta lo que no se ve). ✅ (ejemplos 13 y 14)
17. **Física de plataformas** — `fw_body_*`: cajas con gravedad que chocan contra una capa sólida y una de plataformas one-way, en pasos de media celda (no atraviesan paredes). ✅ (ejemplo 13)

### Orden isométrico automático
Las llamadas `fw_iso_draw_*` no dibujan: se encolan. La cola se ordena (piso primero en orden de llamada; después bloques y sprites por `col+fila`) y se dibuja apenas se llama a otra función de dibujo, se cambia la cámara o termina el frame (`FwSubsystem.end_frame`). Así el HUD queda siempre encima y el juego no ordena nada.
