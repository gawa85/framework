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
18. **Acciones, animaciones, ayudas de salto y depuración** — ✅ (ejemplo 15)
19. **Choques entre cuerpos** — sólidos (completos o de un lado), plataformas móviles que llevan a quien las pisa, contactos con etiqueta y capas. ✅ (ejemplo 16)
20. **Interfaz (`fw_ui`)** — modo inmediato (el valor entra y sale, sin callbacks ni punteros: igual en los 3 lenguajes); navega con acciones (`ui_arriba`, `ui_aceptar`...) que se pueden reasignar. ✅ (ejemplo 17)
21. **Sonido avanzado** — grupos de volumen, variación, límite de voces, sonido en el espacio (oyente = cámara) y música que cruza. El backend solo reproduce en 2 pistas de música: fundidos, cruces y grupos los calcula el núcleo (`fw_audio.c`, `fw_music.c`), así son iguales en cualquier backend y se prueban con el audio de mentira del backend `null`. ✅ (ejemplo 18)
22. **Documentación de referencia** — `docs/REFERENCIA.md` se genera desde los headers (`tools/gen_docs.py`, `make docs`) con el ejemplo donde aparece cada función; `make test` falla si quedó desactualizada. ✅
23. **Tiempo fijo, entidades y búsqueda por zona** — `fw_set_fixed_step` + `fw_fixed_update` (la física corre en esos pasos; nuevo gancho `fixed_step` en `FwSubsystem`); `fw_entity` con etiquetas, valores y partes pegadas (cada tipo de parte es una estrategia en `k_parts`); grilla espacial genérica en `fw_spatial.c`. ✅ (ejemplo 19)
24. **Datos JSON y orden por profundidad** — `fw_data` (árbol JSON con caminos `"a.b[2].c"`, lee y escribe usando la API pública de archivos); `fw_sort` es un **decorador** del backend: mientras está activo, un grabador con el mismo contrato `FwRenderApi`/`FwFontApi` anota cada dibujo con su profundidad y al cerrar lo reproduce ordenado sobre el backend real (sustitución de Liskov: ni las funciones de dibujo ni los backends se enteran). ✅ (ejemplo 20)
25. **Hexágonos y niebla de guerra** — la forma de las casillas de `FwGrid` es una **estrategia** (`FwGridShape` en `fw_grid_shape.h`: vecinos, distancia, línea de vista, centro, casilla en un punto y contorno; cuadrada y hexagonal en `fw_grid_shapes.c`). A*, el dibujo de casillas y `fw_fog` solo usan esa interfaz, así que sumar otra forma no los toca (abierto/cerrado). La niebla dibuja lo oculto y lo explorado en una tanda de triángulos cada uno. ✅ (ejemplo 21)
26. **Costos, alcance, minimapa y mapas generados** — costo por tipo de casilla en A* y en el alcance (Dijkstra con límite, `fw_grid_reach`); `fw_grid_draw` y el minimapa agrupan por color (una llamada al backend por color; el minimapa une tramos de una fila); ruido de Perlin con semilla (`fw_noise*`), `fw_grid_generate` (reparte los caracteres por percentil) y `fw_grid_cave` (autómata celular). Todo pasa por `FwGridShape`: funciona igual en cuadradas y hexágonos. ✅ (ejemplo 22)
27. **Estrategia en tiempo real** — `fw_select` (click, recuadro, Shift, grupos 1..9) construido solo sobre la API pública de entidades, entrada y minimapa (inversión de dependencias); `fw_flow` (campo de flujo: Dijkstra desde el destino y próxima casilla por casilla, con costos y cualquier forma de casilla vía `FwGridShape`); cámara con el borde y arrastre (`fw_camera_ctl.c`); zonas para edificios (`fw_grid_area_is` / `fw_grid_fill_area`). ✅ (ejemplo 23)
28. **Luces y sombras** — mapa de luz del tamaño de la pantalla: ambiente + cada luz sumada (degradé, sombras de los bordes traseros de cada obstáculo, máscara de cono) y multiplicado sobre la escena. El contrato `FwRenderApi` suma `texture_from_pixels` y `texture_blend`; los obstáculos de mapas salen de `FwGridShape`. `fw_light_level` usa la misma fórmula en la CPU (sigilo, IA). ✅ (ejemplo 24)
29. **Animaciones en 8 direcciones** — hojas con una fila por dirección; el orden de filas es configurable (8, 4, o 5 con el otro lado espejado). La lógica de direcciones vive aparte en `fw_facing.c` (responsabilidad única: ángulo → dirección con histéresis, dirección → fila/espejo) y el animador solo la usa. ✅ (ejemplo 25)
30. **Números flotantes e inventario** — `fw_popup` hornea cada texto una vez (letra con borde) en una textura y la dibuja con color, transparencia y tamaño. El inventario separa el **modelo** (`fw_inventory.c`: casillas, tamaños, tipos y el objeto en la mano) de la **interfaz** (`fw_inventory_ui.c`: mouse y dibujo por defecto); los objetos son números del juego, así el motor no impone cómo se guardan sus datos. ✅ (ejemplo 26)
31. **Interfaz completa** — ventanas, listas y zonas con scroll, carteles, texto largo, iconos y nine-slice, todo en modo inmediato. Lo nuevo de dibujo entra en el `FwUiSkin` (la lógica sigue sin saber cómo se ve), el corte en renglones es un módulo propio (`fw_text_wrap.c`) y el nine-slice es una primitiva gráfica que la interfaz solo usa. Los clics van a la ventana que quedó arriba en el frame anterior. ✅ (ejemplo 27)
32. **Extras de plataformas** — cada tile tiene una *forma* (tabla en `fw_tile_shape.c`: sólido, plataforma, rampas, escalera, vacío) que se asigna desde Tiled o por código; una forma nueva es una fila. Los colliders preguntan por el *tipo* de forma, no por cada una. Las rampas son una **fuente de choque nueva** (`fw_collide_slopes.c`) con un gancho opcional `after_move`: `fw_physics.c` no cambió su lógica de choque. El tilemap suma propiedades propias y tiles animados (reloj propio que respeta la escala de tiempo); la cámara suma zona muerta y temblor (el temblor no mueve `fw_camera_x/y`). `fw_parse_number` lee números sin depender del idioma del sistema. ✅ (ejemplo 28)
33. **Red** — contrato nuevo del backend, `FwNetApi` (conexiones de flujo no bloqueantes, solo bytes). La implementación real (`src/backend/net/fw_net_sockets.c`, Winsock/POSIX) no depende de SDL y la puede usar cualquier backend. El backend null trae una red en memoria (`fw_net_loopback.c`) con el mismo contrato, así los tests hacen de servidor y cliente en un solo proceso. El núcleo (`fw_net.c`) solo arma mensajes (largo + texto), lleva los pares y encola eventos que el juego lee con `fw_net_poll`, sin hilos ni callbacks. ✅ (ejemplo 29)
34. **Scripting con Lua** — Lua 5.4 (`third_party/lua`, MIT) se compila adentro de fw.dll, así que no hace falta instalar nada. `fw_script_api.c` lo GENERA `tools/gen_bindings.py --lua` a partir de los mismos headers que los bindings de Python y Pascal: cada `fw_*` y cada `FW_*` existe en Lua con el mismo nombre, así que Lua funciona como un cuarto lenguaje sin escribir nada a mano. El programa anfitrión carga, recarga en caliente (`fw_script_watch`), llama funciones y lee y escribe variables. El script le avisa cosas al programa con `fw_emit`, que el programa lee con `fw_script_poll`, igual que en la red, sin callbacks entre lenguajes. Hay un sandbox: sin io, os (salvo clock/time/date), dofile ni DLL. ✅ (ejemplo 30)
35. **Multiplataforma (Linux)** — el núcleo ya no dependía de nada de Windows; lo que faltaba era la compilación y el empaquetado. CMake genera `libfw.so` con RPATH `$ORIGIN`, para que los programas la encuentren a su lado, y enlaza `libm` en los ejemplos. `gen_bindings.py` lee los símbolos con `nm` en Linux y macOS, y los bindings eligen `fw.dll`, `libfw.so` o `libfw.dylib` según el sistema. El binding Pascal apaga las excepciones de punto flotante, como en C; si no, SDL muere con SIGFPE en Linux. `dist.py` empaqueta las `libSDL3*`, deja el resto al sistema y arma `jugar.sh`. El lector de Tiled normaliza CRLF a LF (XML §2.11), así un checkout de Windows lee lo mismo que uno de Linux. `make linux` prueba todo en Arch Linux con Docker (`tools/docker`), con lo que esté en `git add`. macOS quedó preparado (`.dylib`, `@loader_path`) pero sin probar. ✅
36. **Partidas guardadas** — no hay un "guardar todo" mágico: cada módulo sabe escribirse y leerse en un `FwData` (`fw_grid_to_data`, `fw_fog_to_data`, `fw_entity_to_data`, `fw_inv_to_data` y sus `*_from_data`), y el juego arma la partida con las partes que quiere, más sus propios datos (`fw_data_set_*`). Se guarda lo que es *estado*; lo que es *presentación* (colores del mapa, cuerpos, animaciones, emisores) lo vuelve a poner el juego al cargar, según las etiquetas. Las listas largas (casillas, niebla) van comprimidas por tramos (`fw_rle.c`): los mapas de caracteres como `.~4T12` y el resto como `46*120,126*3`, así 1024x1024 con manchas ocupa decenas de KB. `fw_random_state` + `fw_random_seed` dejan el azar igual que al guardar. Los dos backends escriben primero a `archivo.tmp` y después renombran: si el juego se corta a mitad de una escritura, queda la partida anterior entera. ✅ (ejemplo 31)
37. **Mapas grandes** — `fw_grid_find_path_fast` (`fw_grid_hpa.c`) es un A* jerárquico (HPA*). El mapa se divide en bloques (16x16 por defecto, `fw_grid_set_cluster_size`) y se guardan las entradas entre bloques vecinos y cuánto cuesta cruzar cada bloque de entrada a entrada. Una búsqueda recorre ese grafo chico y después afina el camino real, de a tramos que abarcan 3x3 bloques. De cerca (menos de 2 bloques) hace un A* exacto en un recuadro. Cada bloque se arma recién cuando una búsqueda pasa por él, o todos juntos con `fw_grid_prepare_paths`. La grilla lleva un número de versión que suben `fw_grid_set`, `fw_grid_fill_area`, etc.: en la próxima búsqueda se rehacen solo los bloques que cambiaron y sus vecinos (comparando un hash de cada bloque). En 1024x1024 tarda de 1 a 2.5 ms (contra 12 a 33 ms del exacto) y sin camino 5 ms (contra 70 a 150 ms), con caminos en promedio 0-4 % más largos. Para dibujar: la grilla solo recorre las casillas que se ven y en la cuadrada junta las iguales seguidas en un rectángulo; el minimapa toma una casilla por pixel si el mapa es más grande que el minimapa; la niebla solo apaga las casillas que se vieron en el frame anterior. ✅ (ejemplo 32)
38. **Perfilador** — `fw_core.c` mide cada gancho de cada subsistema, el tiempo del juego (entre un `fw_frame` y el siguiente), el `present` y la espera para mantener los FPS. El juego mide sus propias partes con `fw_profile_begin(nombre)` / `fw_profile_end()`, que se pueden anidar (cada una cuenta su tiempo propio). `fw_profile_ms` da el promedio de los últimos ~10 frames y `fw_profile_max_ms` el peor frame del último segundo. El panel de F1 lo muestra: juego / motor / present / espera, los 4 subsistemas que más tardan y las secciones propias. ✅ (ejemplo 32)
39. **Mazmorras de acción y rol** — lo que le faltaba al motor para un juego de mazmorras isométrico con click para caminar y pelear:
    - **Grilla isométrica** (`FW_GRID_ISO`): una forma más de `FwGridShape`, en `fw_grid_shapes.c`. Usa la misma cuenta que `fw_iso`, así el piso, la niebla, el minimapa y el mouse de un `FwGrid` caen justo donde `fw_iso_draw_*`. La vecindad es la de la cuadrada (8 vecinos), por eso A*, HPA*, alcance y niebla funcionan sin cambios. Cada forma trae su número, su tamaño por defecto y su alto de fila: `fw_grid_set_shape`, el guardado y el minimapa buscan la forma en una tabla (`fw__grid_shape_by_id`) en vez de preguntar "¿es hexagonal?".
    - **`fw_iso_draw_box`**: una caja de color (tapa y dos costados sombreados) que entra en la cola isométrica y se ordena con lo demás. Sirve para prototipar paredes, personajes y objetos sin arte.
    - **`fw_grid_dungeon`**: salas que no se tocan, ordenadas en cadena desde la esquina y unidas por pasillos en L, más algunos pasillos extra que arman vueltas. La sala 0 y la última quedan lejos (entrada y salida). Los pasillos van por filas y columnas, que son vecinas en cualquier forma, así queda todo conectado también en hexágonos. `fw_room_*` da cada sala.
    - **`fw_grid_can_see`**: línea de vista con la línea de la forma (la misma de la niebla); las puntas no tapan.
    - **`fw_random_pick("60,30,10")`**: elegir con pesos (botín, encuentros), con el mismo azar reproducible de `fw_random_seed`.
    ✅ (ejemplo 33)
40. **Combate de acción** (`fw_combat.c`) — lo que necesita un juego de acción con jefes, tipo ARPG o "souls":
    - **Movimientos por fases**: un movimiento se define una vez (`fw_move_set`: tipo y segundos de preparación, fase activa y recuperación; `fw_move_set_cost`, `_damage`, `_low`, `_unblockable`). El tipo dice qué pasa en la fase activa: ataque, esquive (invulnerable), desvío, salto (los golpes bajos pasan por abajo) o magia. `fw_fighter_start` gasta el recurso y, si el luchador está terminando otro movimiento (últimos 0.3 s), lo guarda y lo empieza solo (buffer de entrada). `fw_fighter_entered(fase)` avisa el frame en que empieza una fase (para lanzar el hechizo o sonar el golpe).
    - **Luchadores** (`FwFighter`): vida y tres recursos con el mismo comportamiento (aguante, maná, equilibrio: máximo, cuánto vuelve por segundo y cuánto espera después de gastar; no vuelven durante un movimiento). Hacia dónde mira, guardia frontal con arco y porcentaje de daño que pasa (`fw_fighter_set_guard`), punto débil por ángulo (`fw_fighter_set_weak_spot`, la espalda) y aturdimiento con multiplicador de crítico (`fw_fighter_set_stagger`).
    - **Un solo lugar resuelve un golpe**: `fw_fighter_hit(atacante, objetivo)` (una vez por movimiento y objetivo) o `fw_fighter_damage` (proyectiles, trampas) devuelven qué pasó: esquivado, desviado (y el atacante queda aturdido), bloqueado (gasta aguante; sin aguante la guardia se rompe), recibido, aturdido (equilibrio en 0) o muerto. El juego solo decide *si llega* (distancia y arco) y cómo mostrarlo; las reglas son del motor y no saben de dibujo ni de entrada.
    - En `fw_math`: `fw_angle_difference` y `fw_rotate_towards` (girar de a poco, por el lado corto).
    ✅ (ejemplo 34)
41. **Estadísticas y habilidades** (`fw_stats.c`, más `fw_combat` y `fw_time`) — equipo, mejoras y habilidades con recarga:
    - **Estadísticas con modificadores** (`FwStats`): cada estadística tiene una base y los modificadores vienen de una *fuente* con nombre (la espada, la poción). `valor = (base + sumas) * (1 + porcentajes)`. Sacarse un objeto es `fw_stats_remove(fuente)`, sin recalcular nada a mano. Las fuentes con segundos son mejoras o maldiciones que se van solas (corren con `fw_delta`). Se listan para mostrar iconos y se guardan en una partida con `fw_stats_to_data` / `_from_data`. El módulo no sabe qué es "fuerza": el juego decide qué estadística alimenta qué.
    - **En el combate**: tiempo de recarga por movimiento (`fw_move_set_cooldown`, `fw_fighter_cooldown`), retroceso del golpe (`fw_move_set_knockback`: el objetivo se aleja del atacante en 0.15 s; el juego lo aplica leyendo `fw_fighter_push_x/y` cada frame, así respeta sus propias paredes), y dos números que vienen de las estadísticas: multiplicador de ataque y armadura (`fw_fighter_set_attack_multiplier`, `fw_fighter_set_armor`).
    - **Tiempo de impacto** (hit-stop): `fw_time_freeze(segundos)` deja `fw_delta` en 0 un instante; el reloj real sigue, la interfaz y las animaciones de pantalla no se traban.
    ✅ (ejemplo 35)
42. **Diálogos y misiones** (`fw_dialog.c`, `fw_dialog_ui.c`, `fw_quest.c`) — charlas con vecinos y un diario, con el contenido en datos:
    - **Conversaciones como grafo** (`FwDialog`): nodos con quién habla, texto y opciones, o un "sigue" (con condiciones: el primero que se cumple). Un nodo sin texto solo elige camino, así un personaje saluda distinto según lo que ya pasó. Se cargan de un `.json` (`fw_dialog_load`) o se arman con funciones; `fw_dialog_check_all` avisa destinos que no existen y condiciones mal escritas antes de jugar.
    - **Un lenguaje chico y seguro** para condiciones (`oro >= 10 && !enojada`, `quests.gema.state == 'ready'`) y acciones (`oro -= 10; espada = true; emit abrir_tienda`). Las acciones mal escritas no se hacen a medias. `{oro}` en un texto muestra la variable. Lo que la charla no sabe hacer (abrir una tienda, mover a alguien) lo pide con `emit` y el juego lo lee con `fw_dialog_next_event`. El juego puede usar el mismo lenguaje (`fw_dialog_test`, `fw_dialog_run`).
    - **Las variables son un `FwData`** (`fw_dialog_set_variables`): se comparten entre charlas y con las misiones, y se guardan con la partida sin código extra.
    - **Misiones** (`FwQuests`): título, descripción y objetivo con contador; el estado vive en ese mismo `FwData` (`quests.<id>.state`), así un diálogo las empieza o entrega con una acción. Al empezar cada frame se nota lo que cambió (lo haya hecho el juego o una charla): el contador lleno pasa a "para entregar" y `fw_quests_next_change` avisa, para mostrar carteles sin preguntar por cada misión.
    - **Lógica separada de la caja**: `fw_dialog.c` no dibuja ni lee teclas. La caja por defecto (`fw_dialog_update` / `fw_dialog_draw`: texto que se va escribiendo, opciones con flechas, números o mouse) está en otro archivo y usa la misma API pública, así un juego la puede reemplazar entera.
    ✅ (ejemplo 36)
43. **Zonas con memoria** (`fw_world.c`, más `fw_data_copy`) — juegos con varios mapas (pueblo, casas, mazmorras por piso):
    - **Zonas por datos**: cada zona es un mapa de texto con puntos de llegada con nombre y pasajes (casilla → zona y punto). Se escriben en un `.json` (`fw_world_load` revisa que los pasajes lleven a zonas y puntos que existan).
    - **Recordar sin código del juego**: al salir de una zona, su mapa (con lo que se cambió: cofres abiertos, rejas levantadas), sus entidades con la etiqueta de zona (`fw_world_set_entity_tag`) y sus marcas (`fw_world_mark`) pasan a un `FwData`; al volver aparecen como se dejaron. `fw_world_first_visit` dice cuándo crear lo que la zona trae.
    - **Cambio con fundido**: `fw_world_take_link` al pisar un pasaje; la zona cambia a mitad del fundido negro y `fw_world_entered` avisa el primer frame (para poner colores, cuerpos y al jugador en el punto de llegada). El fundido es el mismo de las escenas (`fw__draw_fade`).
    - **Partidas**: todo está en un solo `FwData` (que pueden compartir diálogos y misiones). Guardar es `fw_world_store` + `fw_data_save`; cargar es `fw_data_copy` de lo leído al mismo `FwData` + `fw_world_restore`, así ningún módulo queda apuntando a datos viejos.
    ✅ (ejemplo 37)
44. **Arte de Aseprite** (`fw_anim.c`, más `fw_iso_draw_anim` y un detalle de `fw_data`) — que el arte salga de una herramienta común y el código no sepa nada de cuadros ni de píxeles de la hoja:
    - **Carga directa**: `fw_anim_load_aseprite("heroe.json")` lee lo que exporta Aseprite (formato hash o array) y abre la imagen que nombra. `fw_anim_create_from_data` hace lo mismo desde un `FwData` ya cargado (otro empaquetador con el mismo formato también sirve).
    - **Etiquetas = animaciones**, con la duración de cada cuadro y su sentido (adelante, al revés, ida y vuelta, y `repeat` para las que no se repiten). Las etiquetas con sufijo de dirección (`caminar_S`, `caminar_SO`...) forman una sola animación con direcciones: `fw_anim_face` elige y el lado que falta se espeja, igual que en las hojas en grilla.
    - **Cuadros recortados y empaquetados** se dibujan en su lugar, sin saltar, también espejados. El slice con pivote es el origen (los pies): `fw_anim_draw` y `fw_iso_draw_anim` lo ponen donde se les dice.
    - **Slices por cuadro** (`fw_anim_slice_*`): rectángulos con nombre relativos al origen y espejados con el personaje, como la zona de golpe de una espada solo en el cuadro que lastima. Con `fw_anim_frame_changed` el golpe cuenta una sola vez.
    - **Compartir**: la imagen y los cuadros son inmutables y se comparten con un contador entre copias (`fw_anim_copy`); cada copia tiene su propio tiempo. La API vieja de grilla (`fw_anim_add`, `fw_anim_add_directional`) no cambió.
    - En `fw_data`, `[i]` sobre un objeto da la clave número i: así se recorren objetos con claves que tienen puntos (`"heroe 0.aseprite"`).
    ✅ (ejemplo 38)
45. **Tilesets y autotiling** (`fw_tileset.c`) — que los mapas generados o editados se dibujen con arte, no con colores:
    - **El mapa y su aspecto, separados**: `FwGrid` dice qué hay en cada casilla y `FwTileset` cómo se ve (como `fw_ui` y su skin). Un mapa se puede dibujar con varios tilesets (suelo y objetos encima, cuadrado o isométrico) y un tileset sirve para muchos mapas. El tileset no guarda casillas: lee el mapa al dibujar, así pintar o cargar una partida se ve enseguida.
    - **Reglas por valor de casilla**: tile fijo, variantes (una por casilla, siempre la misma, para que el pasto no sea un patrón repetido), tile animado (agua) y lo que va abajo de otro (`fw_tileset_set_under`).
    - **Autotiling**: `FW_AUTOTILE_EDGES` (16 tiles, los 4 lados) y `FW_AUTOTILE_BLOB` (47 tiles, con esquinas: costas, paredes). "joins" dice qué valores cuentan como iguales (el bosque se une con el pasto) y el borde del mapa no corta. `fw_autotile_index` y `fw_autotile_blob_mask` sirven para dibujar a mano o armar la hoja.
    - **La forma del mapa ubica cada tile**: el mismo código sirve en cuadrado e isométrico. En isométrico los tiles entran en la cola ordenada de `fw_iso`: el piso primero y los altos (`fw_tileset_set_raised`: árboles, paredes) ordenados con los sprites. En cuadrado se dibujan primero todos los pisos y después los altos, fila por fila. Solo se dibuja lo que se ve.
    ✅ (ejemplo 39)
46. **Unidades que se esquivan** (`fw_crowd.c`) — muchas unidades moviéndose juntas sin encimarse, como en un juego de estrategia en tiempo real:
    - **Agentes en una multitud**: cada unidad es un círculo con velocidad (`fw_agent_create`) que va a un punto (`fw_agent_move_to`, con el camino A* del mapa y atajos cuando ve el punto siguiente) o sigue un campo de flujo (`fw_agent_follow`). Las paredes salen del mapa y su costo la frena.
    - **Esquivar mirando hacia adelante**: con las vecinas (grilla espacial) calcula en cuánto tiempo chocarían y se corre de costado antes; si vienen justo de frente, cada una a su derecha. La velocidad gira de a poco, así no tiemblan. Las encimadas se separan y la que camina empuja a la quieta; las ancladas (`fw_agent_set_anchored`) no se mueven.
    - **Llegar en grupo**: no entran todas en el mismo punto. Una llega también tocando a otra que ya llegó al mismo destino, pero solo dentro del círculo que ocupa el grupo amontonado (crece con la raíz de la cantidad), así no se frena una cola entera. Trabada cerca del destino, se queda; trabada lejos (tráfico en un puente, una esquina), espera y vuelve a buscar el camino desde donde quedó.
    - **Sin atar al resto**: el módulo no sabe de entidades ni de dibujo. `fw_agent_set_entity` solo le pasa la posición a una entidad (para elegir con `fw_select`). 1000 agentes cuestan unos 3 ms por actualización.
    ✅ (ejemplo 40)
47. **Edificios y producción** (`fw_production.c`, más `fw_grid` y `fw_crowd`) — lo que hace falta para una base de estrategia o una ciudad:
    - **Recursos en la partida**: `fw_production_set_resource/add_resource` los guardan en un `FwData` (`resources.oro`), así se graban con la partida y los diálogos los leen. Los costos se escriben como texto (`"oro:50,acero:10"`): `fw_production_can_afford` y `fw_production_pay` (todo o nada).
    - **Catálogo y requisitos**: `fw_production_define` (tiempo y costo) y `fw_production_require` (edificios o tecnologías). Lo desbloqueado se cuenta (`fw_production_unlock/lock`): con dos fábricas, perder una no deshabilita nada. `fw_production_missing` dice por qué no se puede ("requiere fabrica", "falta oro: 97") para mostrarlo tal cual.
    - **Colas**: una por número que elige el juego (el edificio). Se cobra al encolar y se devuelve al cancelar; con límite y velocidad por cola (poca energía = 0.5). Lo terminado se lee con `fw_production_poll` y `fw_production_poll_queue`; con un paso de tiempo grande pueden salir varios. Las colas y lo desbloqueado van a la partida (`fw_production_to_data/from_data`).
    - **Colocar**: `fw_grid_draw_footprint` pinta la vista previa (verde lo que entra, rojo lo que no) y dice si entra entero. Al poner el edificio en el mapa la multitud se entera sola (versión de la grilla): las unidades que quedaron debajo salen a la casilla libre más cercana y las que caminaban buscan otro camino.
    - **Salir por la puerta**: `fw_crowd_find_spot` busca el lugar libre más cercano (pisable y sin tocar a nadie) para una unidad nueva; `fw_crowd_count_in_rect` sirve para no construir encima de tropas.
    ✅ (ejemplo 41)
48. **Turnos y puntos de movimiento** (`fw_turns.c`, más `fw_grid`) — lo común de los juegos por turnos (Civilization, tácticos, de mesa):
    - **Jugadores y rondas**: `fw_turns_add_player`, `fw_turns_end_turn` pasa al siguiente activo y sube la ronda al dar la vuelta. Los eliminados (`fw_turns_set_player_active`) se saltean, también si los eliminan en su propio turno. `fw_turns_started` es true el frame que sigue a un cambio de turno (como `fw_scene_entered`), para el cartel o la IA.
    - **Piezas con puntos**: son números que el juego asocia con lo suyo (entidades, agentes). Recuperan sus puntos al empezar el turno de su dueño; `fw_turns_spend` no gasta si no alcanza. Se pueden capturar (`fw_turns_set_unit_owner`).
    - **Quién espera órdenes**: `fw_turns_next_unit` da la siguiente en la fila; esperar la manda al final y dormir (fortificar, centinela) la saca hasta despertarla. `fw_turns_all_done` sirve para terminar el turno solo.
    - **Caminos con puntos**: `fw_path_step_cost` (costo acumulado hasta cada paso, con el terreno y las diagonales, también en caminos de HPA*) y `fw_path_steps_within(puntos)` dicen hasta dónde llega una pieza este turno.
    - **Partidas**: `fw_turns_to_data/from_data`, con el orden de la fila.
    ✅ (ejemplo 42)
49. **Ciudades y territorio** (`fw_territory.c`) — de quién es cada casilla y qué rinde, como en Civilization o los juegos de colonias:
    - **Fuentes que reclaman**: cada ciudad (`fw_territory_add_source`) tiene dueño y radio. Una casilla es de la fuente más cercana que la alcanza, con la distancia "redonda" de la forma del mapa (cuadrado, hexágono o isométrico); si empatan, se la queda la más vieja. `fw_territory_set_claimable` dice qué terreno se puede reclamar. Se recalcula solo cuando cambia una fuente o el mapa (versión de la grilla), no cada frame.
    - **Fronteras**: `fw_territory_draw` rellena con el color del dueño (con su transparencia, una llamada por dueño) y traza la frontera opaca en los lados que dan a otro dueño o a nadie. Los lados salen de la forma del mapa (`corners` + `cell_at` del otro lado), así que el mismo código sirve para las tres formas. Dos ciudades del mismo dueño no se separan con línea.
    - **Rendimientos**: `fw_territory_set_yield(".", "comida:2")` por terreno, con el mismo formato de texto que los costos de `fw_production`. El centro siempre se trabaja; las demás casillas las elige el juego (`fw_territory_set_worked`) o `fw_territory_work_best` con pesos. Si una casilla trabajada deja de ser de esa ciudad (otra frontera, se inundó), se deja de trabajar sola.
    - **Captura y partidas**: `fw_territory_set_source_owner` (la ciudad cambia de manos con su territorio) y `fw_territory_to_data/from_data`.
    ✅ (ejemplo 43)
50. **Arte de verdad en isométrico** (`fw_tileset`, `fw_anim`, `fw_iso`) — lo que pidió usar arte bajado (Flare, CC-BY-SA) en un juego tipo Diablo:
    - **Baldosas con recorte propio**: `fw_tileset_set_region` da a un cuadro su rectángulo en la hoja y el punto que va en el centro de la casilla, así conviven pisos de 96x48 y paredes de 96x200 en la misma hoja empaquetada. `fw_tileset_load` lee esa hoja desde un JSON (`image`, `tile_w/h`, `tiles[{id,x,y,w,h,ox,oy}]`) y es dueño de la imagen. `fw_tileset_set_variant_list` / `fw_tileset_set_autotile_list` toman los cuadros de una lista ("16,17,36") cuando no están seguidos en la hoja.
    - **Personajes por capas**: `fw_anim_sync(capa, lider)` copia animación, momento, velocidad y dirección; el héroe se arma con botas, pecho, cabeza, escudo y espada que se cambian por separado. Las capas en el mismo lugar se dibujan en el orden pedido (desempate por secuencia en la cola isométrica), así el juego decide si la espada va detrás según la dirección.
    - **Tinte y escala** de un animador (`fw_anim_set_tint`, `fw_anim_set_scale`): destello al recibir un golpe, aviso de ataque, un jefe más grande con el mismo arte. Valen para `fw_anim_draw` y `fw_iso_draw_anim`.
    - **Paredes que se aclaran** (`fw_iso_set_reveal`): al vaciar la cola, los bloques y tiles altos que están delante de un punto y lo tapan se dibujan con otra opacidad. Es una regla de dibujo, no del mapa: el juego solo dice dónde está el héroe.
    - Herramienta: `juegos/cripta/herramientas/convertir_flare.ps1` pasa animaciones y baldosas de Flare a los formatos que lee fw (Aseprite JSON y el JSON de regiones).
    ✅ (ejemplo 44 y `juegos/cripta`)
51. **Entrada simulada y partidas grabadas** (`fw_replay.c`) — probar un juego sin manos, reproducir un error, demostraciones:
    - **Un solo punto de paso**: `fw_frame` entrega los eventos reales por `fw__replay_live` y después los simulados y los de una repetición por `fw__replay_inject`. Ahí se graban, se descartan o se agregan; `fw_input`, `fw_action` y el juego no saben de dónde vino cada evento (Liskov: un evento simulado es un evento).
    - **Simular** (`fw_input_simulate_key/_key_tap/_click/_mouse_move/_wheel/_text/_pad_button/_pad_axis`): entra en el próximo frame; los "tap" y "click" sueltan un frame después. Un joystick simulado se conecta solo.
    - **Grabar y repetir** (`fw_record_start/stop`, `fw_replay_start/stop`): el archivo (texto) guarda por frame el delta y los eventos de entrada, más el estado del azar y cada semilla de `fw_random_randomize`. Repitiendo, el reloj usa los deltas grabados y `fw_time` cuenta el tiempo del juego, así sale la misma partida aunque la PC sea más rápida o más lenta. La entrada real no llega al juego; `fw_replay_live_key` deja ver la tecla real para cortar.
    - **Sin tocar el juego**: `FW_RECORD=archivo` graba desde `fw_init` y guarda al cerrar; `FW_REPLAY=archivo` repite y sale solo al final (con `FW_SCREENSHOT`, captura). `juegos/cripta/demo.rec` es una partida armada a mano.
    - Lo que queda fuera: el render (GPU) puede variar en ±1 de color entre corridas; la lógica es la misma.
    ✅ (ejemplo 45)
52. **Pixel art de verdad y retoque final** — el "look" de un juego de pixel art oscuro, sin shaders:
    - **`FW_SCALE_PIXEL`** (`fw_set_logical_size`): el backend dibuja todo en un lienzo del tamaño lógico y al presentar lo agranda entero, sin suavizar. Sin esto, SDL3 dibuja a la resolución de la ventana y un sprite girado o en medio píxel sale "fino" sobre el arte grueso. Para el resto del motor no cambia nada: la "pantalla" (`set_target(NULL)`) pasa a ser el lienzo; el mouse se convierte con la ventana; las capturas salen del tamaño lógico; el texto se rasteriza a 1:1.
    - **`fw_post`** (`fw_post.c`): viñeta en escalones con tramado Bayer 4x4 (parece una paleta corta), grano de película, tinte que multiplica la escena y destellos que se apagan en tiempo de juego (`fw_post_flash`). Se aplica con `fw_post_draw()` antes de la interfaz o solo al final del frame. El grano usa su propio azar: no cambia `fw_random` ni las partidas grabadas.
    - **Tileset en vista de arriba con `fw_sort`**: las piezas altas (`set_raised`) se ordenan con los personajes por el borde de abajo de su casilla y los pisos quedan debajo de todo (se pasa por detrás de una columna). En las listas de cuadros, `-1` = no dibujar (el relleno de una pared gruesa en un autotile de 47).
    ✅ (ejemplo 46 y `juegos/cripta`, que pasó a pixel art 16x16 con el pack CC0 de 0x72)
53. **Marcas que quedan y acciones con el mouse** — la suciedad de un juego oscuro y controles de acción con mouse:
    - **`fw_decal`** (`fw_decal.c`): una capa del tamaño de la zona (textura de destino) donde se *pinta* cada marca una sola vez: manchas de píxeles con borde irregular y gotas (`fw_decal_splat`) o un cuadro de una hoja girado y teñido (`fw_decal_stamp`, un cuerpo). Mostrarla es un solo dibujo con cámara (`fw_decal_draw`), por eso mil marcas cuestan lo mismo que una; dentro de `fw_sort` queda como piso. Para una pared o un objeto, `fw_decal_make` da una mancha suelta como textura. Azar propio (no cambia `fw_random` ni las partidas grabadas).
    - **`fw_action` con tiempos y mouse**: dos estrategias nuevas de asignación (rueda: `fw_action_bind_wheel`; click con tecla: `fw_action_bind_mouse_mod`) y botones del costado (`FW_MOUSE_X1/X2`), sin tocar el resto (abierto/cerrado). Cada acción lleva cuánto lleva apretada: `fw_action_tapped` (se soltó antes de X), `fw_action_held` (avisa una vez al llegar a X, golpe cargado), `fw_action_held_time` y `fw_action_double` (doble click o doble toque). Sirven igual con tecla, mouse o joystick.
    ✅ (ejemplo 47)
54. **Clima y agua** — atmósfera que cambia, sin shaders:
    - **`fw_weather`** (`fw_weather.c`): lluvia (segmentos y salpicaduras que se corren con la cámara, inclinados por el viento), niebla (ruido de valores que se repite sin costura, tramado en 4 niveles, en dos capas que se mueven distinto) y relámpagos (curva de luz con doble destello; `fw_weather_lightning_level` para aclarar el ambiente, `_started` para el trueno). `fw_weather_set_transition` hace que los cambios lleguen de a poco. Se dibuja antes de `fw_post`.
    - **`fw_water`** (`fw_water.c`): el agua son casillas de un `FwGrid`. Lo dibujado entre `fw_water_begin` y `_end` va a una capa del tamaño de la pantalla; al cerrar se borra lo que no es agua (rectángulos sin mezcla), se dibuja fila por fila corrida por una onda anclada al mundo y teñida, y encima van ondas (`fw_water_ripple`) y brillos. `fw_water_reflect` espeja un cuadro hacia abajo desde los pies.
    - **`fw_tileset_draw_part`**: el tileset en dos partes (`FW_TILESET_FLOOR` y `FW_TILESET_RAISED`) para meter entre el piso y lo alto el agua, las marcas y los reflejos; lo alto va con `fw_sort` como siempre.
    ✅ (ejemplo 48 y `juegos/cripta`, que suma menú, historia con `fw_dialog`, un patio con tormenta y una cripta inundada)
55. **El sonido de cada lugar** — ambiente, sala y sonidos sin archivos:
    - **`fw_ambience`** (`fw_ambience.c`): zonas (rectángulos o casillas de un `FwGrid`) con loops de fondo, sonidos sueltos al azar en un punto de la zona cerca del oyente, eco y sonido apagado. Gana la última zona que contiene al oyente; cada zona acerca su nivel a 1 o a 0 en `fw_ambience_set_fade` segundos, así todo se funde al pasar de una a otra.
    - **La sala** (`fw_audio_set_reverb`, `fw_audio_set_muffle`): el backend aplica un filtro a la mezcla de los efectos (no a la música) en el hilo de audio; el filtro es del núcleo (`fw_audio_fx.c`: 4 peines + 2 pasatodo por canal y un pasabajos de 2 polos) y el backend solo lo engancha (`set_sfx_filter`, opcional: Liskov). Los valores se acercan de a poco dentro del filtro para que no haya clics, y se engancha recién cuando hace falta.
    - **`fw_sound_synth`** (`fw_synth.c`): un sonido desde una receta de texto (onda, tono que barre, envolvente, filtros, ondulación, chasquidos, capas con `|`, `loop` que se funde sin corte). Deterministico; el backend recibe el PCM con `sound_from_pcm`. Sirve igual desde los tres lenguajes porque es un solo string.
    - El audio y el ambiente usan un **azar propio**: antes la variación de tono usaba `fw_random` solo cuando había parlantes, y una partida grabada podía repetirse distinta con o sin audio.
    ✅ (ejemplo 49 y `juegos/cripta`, que suena entera: pasos según el piso, golpes, bloqueos, desvíos, rugido del jefe, truenos, lluvia afuera y eco en la cripta)
56. **Inteligencia: cerebros y sentidos** — la IA de un juego sin callbacks, igual desde los tres lenguajes:
    - **`fw_brain`** (`fw_brain.c`): una máquina de estados con nombre. Las transiciones son texto (`"alerta > 0.3 || oye"`, `"*"` = desde cualquiera) que se revisan en orden, una por update; el juego le cuenta lo que pasa con variables (un `FwData`) y pregunta `fw_brain_is` / `_entered` / `_time`. Variables propias: `time` y `random` (de `fw_random`, así las partidas grabadas se repiten).
    - **`fw_expr.c`**: el evaluador de condiciones y acciones salió de `fw_dialog.c` a un módulo interno que comparten los diálogos y los cerebros (una sola responsabilidad, sin duplicar el analizador).
    - **`fw_senses`** (`fw_senses.c`): un cono de vista que las paredes de un `FwGrid` tapan (`fw_grid_can_see`), un radio "pegado" que nota aunque no mire, ruidos del mundo (`fw_senses_noise`, viven dos frames para que no importe el orden de los updates), memoria del último lugar visto u oído y una alerta que sube de a poco (más rápido cuanto más cerca) y baja sola, como en los juegos de sigilo.
    ✅ (ejemplo 50 y `juegos/cripta`: los muertos te ven en un cono, oyen tus pasos —más en el agua— y la pelea, se dan vuelta con un "?" y el que te ve avisa a los de al lado)
57. **Idiomas** (`fw_lang.c`): los textos salen del código a un `.json` con un objeto por idioma (las claves se anidan: `"menu.jugar"`). `fw_tr` busca en el idioma elegido, después en el de respaldo, y si no está devuelve la clave (se ve en pantalla qué falta y `fw_lang_missing` lo cuenta). Plurales por idioma (`zero` / `one` / `other`, `{n}`) y huecos `{nombre}` que salen de un `FwData` (el mismo formateador que los diálogos). Todo es UTF-8 de punta a punta; `fw_utf8_length` cuenta letras, no bytes. El idioma del sistema lo da el backend (`locale`, opcional: SDL usa `SDL_GetPreferredLocales`).
    ✅ (ejemplo 51 y `juegos/cripta`, que se juega en castellano —ahora con tildes y eñes— o en inglés, y se cambia desde el menú)
58. **Partidas en ranuras** (`fw_savegame.c`): sobre `fw_data` y `fw_save_path`. Cada ranura es un `.json` con lo del juego más una ficha que arma el motor (nombre, fecha, tiempo jugado, versión del formato y un orden que dice cuál es la más nueva aunque el reloj de la PC mienta). Las fichas se leen sin cargar la partida y quedan en memoria para dibujar un menú cada frame. La escritura es atómica (`.tmp` + renombrar, del backend). El reloj de juego lo lleva el motor (sin pausas ni cámara lenta) y sigue desde la partida leída. Durante una repetición (`fw_replay`) las ranuras viven en memoria y empiezan vacías: la grabación sale igual haya lo que haya en el disco, y no lo pisa. El backend suma dos funciones opcionales: `remove_file` y `wall_clock` (el null da una fecha fija para los tests).
    ✅ (ejemplo 52 y `juegos/cripta`: guarda al descansar en el altar y al bajar de nivel, y "Seguir" vuelve al último altar con el nivel, los ecos, los jefes muertos y la mancha; el idioma elegido queda en `opciones.json`)
59. **Recarga en caliente** (`fw_hotreload.c`): una lista de archivos con su firma (fecha y tamaño). Los módulos que cargan de un archivo se anotan solos (`fw__hotreload_track`: hoy las texturas) y saben recargarse en el mismo handle (`fw__texture_reload`: el juego no toca su código); lo que carga el juego (mapas, json) se vigila con `fw_watch_file` / `fw_watch_changed`. Con la recarga prendida mira cada medio segundo y espera a que el archivo se quede quieto una vuelta para no leerlo a medio escribir; si no se puede leer, queda lo de antes y se reintenta. `fw_hotreload_check` mira ya.
    ✅ (ejemplo 53 y `juegos/cripta`: con el juego abierto se retoca el arte o `textos.json` y se ve al guardar; en una repetición no, para que salga igual)
60. **Paquetes de recursos** (`fw_pack.c`): un `.pak` con la carpeta de assets entera (índice + datos; al montar se lee solo el índice y cada archivo se lee cuando se pide con `read_range` del backend). `fw__file_load` es ahora la puerta única por la que el motor lee archivos —texturas, datos, mapas, tilemaps, textos, scripts Lua—: primero los paquetes montados (el último gana: parches), después el disco. Lo que el backend abre por ruta (audio, fuentes) tiene una variante desde memoria (`load_memory`, opcional) que se queda con el buffer: SDL lo envuelve en un `SDL_IOStream` que lo libera al cerrarse, así la música en streaming y las fuentes pueden leer mientras viven. `fw_pack_build` arma el paquete en orden fijo (mismo contenido = mismo archivo); `tools/empaquetar.py` lo hace desde la consola. Las partidas guardadas y las grabaciones siguen yendo al disco.
    ✅ (ejemplo 54 y `juegos/cripta`: con `cripta.pak` al lado, la partida grabada corre entera sin la carpeta `assets/`)
61. **Cinemáticas** (`fw_cutscene.c`): un guion en texto, un paso por línea (`camera`, `wait`, `text`, `shake`, `flash`, `fade_out`/`fade_in`, `bars`, `event`, `wait_signal`, `wait_input`); con `&` un paso arranca junto con el anterior. Se lee una vez (los errores dicen la línea) y el motor la avanza solo en tiempo real (`fw_delta_unscaled`: sigue aunque el juego esté en pausa, y en una repetición usa el reloj grabado). Los efectos que duran (cámara con suavizado, subtítulo, fundido, franjas) son estado con comienzo y duración. El juego no pasa callbacks: recibe eventos (`fw_cutscene_event`) y avisa con señales (`fw_cutscene_signal`); `fw_cutscene_camera` le dice si la cámara es de la escena. `fw_cutscene_skip` la lleva al final entregando los eventos que faltaban. Los textos con `@` salen de `fw_lang`.
    ✅ (ejemplo 55 y `juegos/cripta`: al despertar un jefe, franjas de cine, la cámara lo busca y aparece su nombre; el juego queda quieto y se saltea con un click)
62. **Vistas** (`fw_view.c`): rectángulos de pantalla con su propia cámara, para pantalla dividida, mapas o retrovisores. La cámara sigue viviendo en `fw_graphics.c`, que ahora centra en la vista activa en vez de en la pantalla (también los límites y `fw_screen_to_world`); `fw_view.c` guarda una copia de la cámara por vista y la intercambia en `fw_view_begin`/`fw_view_end` (con recorte), así `fw_camera_follow`/`set`/`bounds` de siempre mueven la cámara de esa vista sin API nueva. Una vista nueva arranca con la cámara principal; `fw_view_at` dice qué vista hay bajo el mouse. Los efectos de pantalla entera (luces, clima, post) quedan afuera de las vistas.
    ✅ (ejemplo 56: dos jugadores con su mitad y un mapa con zoom chico; un click pone una bandera en el mundo de la vista que corresponde)
63. **Shaders** (`fw_shader.c`): con `FW_INIT_SHADERS` el backend SDL3 arranca el renderer GPU (`SDL_GPU_RENDERER`, en Windows Direct3D 12; `FW_GPU_DRIVER` elige otro) y cada shader es un `SDL_GPURenderState`. El contrato del backend suma cuatro funciones opcionales (formatos, crear, liberar, usar con 64 bytes de parámetros): sin ellas, o sin GPU, `fw_shader_load` devuelve `FW_NONE` y todo lo demás no hace nada, así el juego se ve igual pero sin el efecto. El núcleo elige el archivo por lo que acepta la GPU (`.dxil`, `.spv`, `.msl`, también desde el paquete), guarda 12 parámetros y llena `p[3]` (tiempo, tamaño, pantalla entera o no). Se usa sobre lo que se dibuja (`fw_shader_begin`/`end`) o sobre toda la escena (`fw_shader_screen_begin`/`end`, que dibuja en una textura y la pasa por el shader). Los shaders se escriben en HLSL y `tools/shaders.py` los compila con `dxc`; la entrada del renderer de SDL es `TEXCOORD0` (color) y `TEXCOORD1` (uv). El backend nulo finge una GPU para probar la lógica sin ventana.
    ✅ (ejemplo 57: el lago ondula, el caballero se pone rojo al recibir un golpe y la escena entera pasa por un televisor viejo; las capturas de C, Python y Pascal son iguales)
64. **Pantalla de carga** (`fw_loader.c`): el juego anota lo que necesita (imágenes, sonidos, música, datos, textos, letras y pasos propios) y el motor lo carga en `begin_frame` hasta gastar un presupuesto de milisegundos, con las funciones de carga de siempre; la ventana sigue respondiendo y la barra avanza. Un paso propio detiene la lista hasta que el juego llama a `fw_loader_step_done` (sirve para generar un mapa de a partes). Mientras se graba o repite carga uno por frame: la pantalla dura lo mismo y la repetición no se corre. `fw_loader_set_min_time` evita el parpadeo y `fw_loader_draw` es una pantalla lista. Todavía no usa hilos: un archivo enorme solo sigue trabando ese frame.
    ✅ (ejemplo 58: imágenes, sonidos, música, una letra y un mapa generado de a filas, con barra; un archivo que falta queda anotado)
65. **Opciones y cambiar teclas** (`fw_options.c`, y `fw_action.c` suma escuchar/nombres/texto): `fw_action_listen` espera la próxima tecla, botón del mouse o del joystick y la pone en lugar de las de esa familia (Esc cancela; la tecla recién asignada no cuenta como apretada); `fw_action_get_bindings`/`set_bindings` las pasan a texto ("k44 p0") y `fw_key_name` & cía. dan nombres para mostrar. `fw_options` guarda volumen general, música, efectos, voces, pantalla completa, idioma, las teclas y lo que quiera el juego en `opciones.json` (carpeta de `fw_savegame`), lo aplica con la API pública de cada módulo y trae un menú hecho con `fw_ui` (pestañas Sonido / Pantalla / Controles), traducible con claves `opciones.*`. En una repetición no lee ni escribe.
    ✅ (ejemplo 59 y `juegos/cripta`: "Idioma" pasó a ser "Opciones", con los colores de la cripta; el `opciones.json` viejo sigue sirviendo)
66. **Logros y contadores** (`fw_achievement.c`): contadores que se suman entre partidas (`fw_counter_add`, récords con `fw_counter_max`/`min`) y logros que se ganan a mano o solos cuando un contador llega a la meta; ocultos ("???" hasta ganarlos), nombres traducibles con "@clave", avisos animados en la esquina (`fw_achievement_draw_toasts`) y una lista hecha con `fw_ui`. Se guardan en `logros.json`, aparte de las partidas; en una repetición no se lee ni se escribe. El contrato de plataforma suma dos funciones opcionales (`achievement_unlock`, `stat_store`) para que un backend de Steam o de consola se entere sin tocar el núcleo; el backend nulo las anota para los tests.
    ✅ (ejemplo 60 y `juegos/cripta`: seis logros, uno oculto, con su lista en el menú principal)
67. **Atlas de texturas** (`fw_atlas.c`): `fw_atlas_begin` / `fw_atlas_add` / `fw_atlas_end` acomodan muchas imágenes chicas en páginas grandes (estantes, de la más alta a la más baja, con 2 px de margen) copiándolas con la placa de video. Cada handle sigue siendo el mismo: `fw_texture.c` lo convierte en un pedazo de la página (página + corrimiento), así que `fw_draw_texture*`, `fw_draw_frame` y los sprites no cambian. Dibujar todo desde la misma textura deja que el renderer junte los dibujos en tandas. Una imagen que no entra queda suelta; un pedazo no sirve de destino ni se recarga solo.
    ✅ (ejemplo 61: 5000 sprites de 8 imágenes mezcladas, el doble de cuadros por segundo con atlas)
68. **Mundos por pedazos** (`fw_chunks.c`): el mundo se corta en pedazos cuadrados y solo están en memoria los que rodean al jugador. `fw_chunks_update` suelta los que quedaron lejos (radio de soltar mayor que el de cargar, para no cargar y soltar en el borde) y carga los que faltan, de a pocos por llamada y primero los más cercanos. Cada pedazo es un `FwGrid` común ya ubicado en el mundo, con los colores y costos de una grilla modelo. No hay funciones de vuelta: el juego lee una cola de avisos (`fw_chunks_poll`: generar, listo, soltado), igual desde C, Python o Pascal. Un pedazo sale de lo guardado, de un archivo o lo genera el juego; los que cambiaron (la versión de la grilla lo dice) se guardan en un `FwData` al soltarlos, y los generados sin tocar no ocupan nada. `fw_grid_noise` genera terreno mirando el ruido en el lugar del mundo, así que dos pedazos vecinos empalman sin costura, y la grilla ahora puede preguntar qué hay afuera de ella: el autotiling de un pedazo ve las casillas del vecino.
    ✅ (ejemplo 62: caminar sin fin, talar árboles que siguen talados al volver)
69. **Lockstep** (`fw_lockstep.c`): para estrategia en red no viaja el estado, solo las órdenes. La simulación avanza en pasos fijos; al terminar el paso T cada jugador manda su turno T+demora (las órdenes que juntó y un resumen del estado del paso T) y un paso se simula recién cuando están los turnos de todos (si falta alguien, `fw_lockstep_waiting`). Las órdenes de un paso salen en orden de jugador, iguales en todas las máquinas; si los resúmenes no coinciden, `fw_lockstep_desync_tick` dice desde qué paso. Va sobre `fw_net` (estrella: el servidor reparte los turnos) con mensajes marcados que `fw_net.c` le pasa directo al lockstep, así el juego no los ve en `fw_net_poll`; si alguien se va, se sigue sin él. Sin red arranca una partida de un jugador con la misma API.
    ✅ (ejemplo 63: dos ejércitos con órdenes de click, solo contra un bot o en red entre dos ventanas)
70. **Editor de niveles** (`fw_editor.c`): abre un `FwGrid` para pintarlo mientras el juego corre. El juego sigue dibujando su mapa y el editor pone encima la paleta (con la imagen de cada valor, `fw_tileset_draw_value`), la grilla y el cursor; mientras está abierto maneja el mouse, las teclas y la cámara. Lápiz con líneas sin huecos (Bresenham), rectángulo, balde (relleno por vecinas) y gotero. Cada trazo es una acción con las casillas que cambió (antes y después) para deshacer y rehacer. Pinta con `fw_grid_set`, así el autotiling, los caminos y la versión de la grilla se enteran solos, y guarda con `fw_grid_save` el mismo texto que lee `fw_grid_load`: el nivel editado es el archivo del juego.
    ✅ (ejemplo 64: caminar por una isla y con F2 editarla encima)
71. **Niveles de LDtk** (`fw_tilemap_ldtk.c`): `fw_tilemap_load_ldtk(ruta, nivel)` lee el proyecto de LDtk (JSON, con `FwData`) y arma el mismo mapa interno que el lector de Tiled (`fw_tilemap_map.h`), así que dibujo, capas, objetos y propiedades son los mismos `fw_tilemap_*`. Las capas vienen de arriba hacia abajo y se recorren al revés; los auto-tiles que se apilan en una casilla van a capas `_2`, `_3`; la transparencia de la capa se respeta. Una capa IntGrid queda como capa de valores (no se dibuja; `fw_tilemap_layer_to_grid` da '1', '2'... para colisiones y caminos) y sus auto-tiles en `<nombre>_tiles`. Las entidades son objetos (la esquina sale del pivote) y sus campos (texto, número, sí/no, listas, puntos) son propiedades, igual que los del nivel. También lee niveles guardados aparte (`externalRelPath`).
    ✅ (ejemplo 65: dos niveles de un proyecto LDtk; colisiones de la IntGrid, monedas y cartel de las entidades)
72. **Animación por huesos** (`fw_skeleton.c`): un `FwSkeleton` es un árbol de huesos (pose de reposo local: x, y, giro, escala), piezas (regiones de textura pegadas a un hueso, en orden de dibujo, con imágenes alternativas) y animaciones (pistas de llaves por hueso: mover suma, girar suma, estirar multiplica; pistas de imagen por pieza; avisos con nombre). Cada cuadro: pose = reposo + animación, mezclada con la pose anterior durante `set_mix` segundos, más el desvío del juego (`bone_offset`, para apuntar o mirar); después la matriz del mundo de cada hueso (los padres antes que los hijos) y cada pieza se dibuja con `fw_draw_texture_ex` con el centro, giro, escala y espejo que salen de esa matriz. `bone_x/y` dan dónde quedó un hueso (la punta del arma) y `poll_event` los avisos (pasos, golpes). Se arma en código o se lee de DragonBones 5.x (`_ske.json` + atlas `_tex.json`, con imágenes recortadas, `tweenEasing`/`curve` y `displayFrame`).
    ✅ (ejemplo 66: caballero de DragonBones que camina y ataca contra un tentáculo armado en código)
73. **Videos** (`fw_video.c`, con `pl_mpeg` de `third_party`, MIT): `FwVideo` lee MPEG-1 (.mpg con video y audio MP2), el formato clásico de cinemáticas; cualquier video se pasa con ffmpeg. El archivo queda en memoria (sirve desde un paquete). `fw_video_update(dt)` avanza el reloj del video y decodifica los cuadros que tocan (el cuadro n se ve desde n/fps); el último se pasa a RGBA y a la textura con el nuevo `fw_texture_update` (backend: `texture_update`). Así, con el mismo dt, una repetición da los mismos cuadros. El audio se decodifica entero al cargar y se hace sonido (estéreo, nuevo `sound_from_pcm_channels` del backend) desde el segundo en que está el video cada vez que arranca: pausar, saltar o dar la vuelta no lo desfasan. `draw` estira, `draw_fit` lo pone entero con bandas.
    ✅ (ejemplo 67: intro salteable a pantalla completa y después el video en una tele con pausa, saltos y repetición)
74. **Mods y prioridad de paquetes** (`fw_pack.c`, `fw_mods.c`): las fuentes montadas (paquetes y ahora también carpetas sueltas, `fw_pack_mount_folder`) tienen prioridad: `fw__file_load` busca de la más alta a la más baja (si empatan, la última montada) y después el disco, así que todo módulo que lee archivos ve los mods sin cambios. `fw_pack_source` dice de dónde sale un archivo y `fw_pack_list(prefijo)` junta disco, paquetes y carpetas (un mod suma niveles). `fw_pack_build_mod` empaqueta un mod con las rutas del juego. `fw_mods` busca en una carpeta los mods (carpetas o .pak, con `mod.json`), los ordena, deja activarlos y moverlos, los monta con prioridad 1000 + su lugar (el de abajo gana) y guarda la elección del jugador. La plataforma suma `dir_exists` (opcional).
    ✅ (ejemplo 68: tres mods —dos carpetas y un paquete— que tapan el héroe, el cofre y el título y suman un nivel)
75. **Pruebas visuales** (`fw_snapshot.c`, `tools/pruebas_visuales.py`): `fw_snapshot_save` guarda lo dibujado como PNG y `fw_snapshot_compare(referencia, tolerancia, diferencias)` lo compara pixel a pixel (cuántos difieren, dónde y cuánto, más una imagen gris/magenta). El backend suma `read_pixels`, `image_decode` e `image_save` (opcionales; el nulo usa un formato crudo y su "pantalla" es el color del último clear, así se prueba sin GPU). Sin tocar el juego: `FW_COMPARE=ref.png` compara al llegar a `FW_MAX_FRAMES` e imprime IGUAL/DISTINTO, y `FW_SCREENSHOT=x.png` captura en PNG. `tools/pruebas_visuales.py` juega cada ejemplo de `tests/visual/casos.json` con su partida grabada y compara esos cuadros con `tests/visual/referencias` en C, Python y Pascal (`--actualizar` las rehace).
    ✅ (ejemplo 69: guardar una referencia, mover la caja o cambiar apenas el cielo y comparar con distintas tolerancias)

### Orden isométrico automático
Las llamadas `fw_iso_draw_*` no dibujan: se encolan. La cola se ordena (piso primero en orden de llamada; después bloques y sprites por `col+fila`) y se dibuja apenas se llama a otra función de dibujo, se cambia la cámara o termina el frame (`FwSubsystem.end_frame`). Así el HUD queda siempre encima y el juego no ordena nada.

## SOLID en los módulos de alto nivel

| Principio | Dónde se ve |
|---|---|
| **S** — responsabilidad única | En la interfaz, `fw_ui.c` decide qué pasa (foco, clics, valores, acomodo) y un `FwUiSkin` (`fw_ui_skin.c`) la dibuja: cambiar el aspecto no toca la lógica. `fw_anim` solo calcula *qué cuadro toca*; dibujarlo es de quien lo use (2D, isométrico, partículas...). Las ayudas de salto (coyote, buffer, corte) viven en `fw_physics` porque son reglas de **movimiento**; `fw_action` solo traduce entradas a acciones. |
| **O** — abierto/cerrado | La física no sabe contra qué choca: cada fuente de choque implementa `FwCollider` (`src/core/fw_body.h`) en su propio archivo (`fw_collide_tiles.c`, `fw_collide_bodies.c`) y se suma con una fila en `k_colliders`; una fuente nueva (pendientes, agua...) no toca `fw_physics.c`. `FwSubsystem` es una tabla de ganchos opcionales (`begin_frame`, `after_events`, `end_frame`, `debug_draw`, `debug_text`...). Un módulo nuevo se suma con una línea en `k_subsystems` sin tocar el núcleo. El panel de depuración recorre la tabla: un subsistema nuevo aparece solo. En `fw_action`, cada tipo de asignación (tecla, mouse, botón, stick) es una estrategia en `k_sample`: sumar "táctil" es una función y una fila. |
| **L** — sustitución | El backend `null` puede traer un audio "de mentira" que anota todo (`fw_backend_null_set_audio`): los tests de música y grupos corren sin parlantes. Cualquier backend que cumpla `FwPlatformApi`/`FwRenderApi`/... sirve: `sdl3` y `null` (tests) son intercambiables; todos los tests corren con `null`. |
| **I** — interfaces chicas | El backend no es una sola interfaz gigante: plataforma, render, audio y fuentes están separadas y un backend puede no traer audio (modo silencioso). Los ganchos de `FwSubsystem` son opcionales: cada módulo implementa solo los que necesita. |
| **D** — inversión de dependencias | El núcleo depende de los contratos de `fw_backend.h`, nunca de SDL. Los módulos de alto nivel (`fw_action`, `fw_anim`, `fw_particles`, `fw_tilemap`, `fw_iso`...) usan la **API pública** de los de bajo nivel (`fw_is_key_down`, `fw_draw_texture_ex`...), no sus estructuras internas. |

### Física: orden dentro de un paso
1. Se mueven primero los cuerpos sólidos (plataformas, cajas) y se guarda cuánto se movió cada uno.
2. Después el resto: primero viaja con lo que pisa, sale si algo sólido se le metió encima, y recién ahí aplica salto, gravedad y velocidad, frenando contra cada `FwCollider`.
3. Al final se calculan los contactos (con quién se toca cada uno), una sola vez para todos.

### Tiempo fijo
Con `fw_set_fixed_step(n)` la simulación (gancho `fixed_step` de cada subsistema: física y entidades) avanza en pasos de 1/n s. Si el juego llama a `fw_fixed_update()`, cada paso se cierra (física) después de su lógica; si no la llama, el motor avanza solo al principio del frame. Como máximo 8 pasos por frame: si la PC se traba, se pierde tiempo en vez de colgarse.

### Ciclo de un frame (`fw_frame`)
1. `end_frame` del frame anterior (en orden de la tabla: cola isométrica, fundido de escena, panel de depuración) y presentar.
2. `begin_frame`: tiempo, input, partículas, tweens, cuerpos, animadores, escenas...
3. Eventos del sistema → `on_event` de cada subsistema.
4. `after_events`: acciones (con el input ya actualizado) y tecla del panel.
5. Se limpia la pantalla y vuelve el control al juego.
