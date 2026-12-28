# La cripta de los ahogados

Prueba de concepto de un juego de acción oscuro, hecho solo con el motor
(`fw`): pixel art crudo de 16x16, vista de arriba y click para caminar como
los clásicos del género, con combate exigente estilo "souls" (aguante,
guardia, desvío, rodar, enemigos que avisan, morir cuesta).

> Hubo una Llama que ardía sobre el valle. Aldric, el último rey, bebió del
> agua negra para no morir; la Llama se apagó y desde entonces llueve y los
> muertos caminan. Sos el último de la Orden de la Ceniza.

Menú, historia contada (y epílogo) y dos niveles:

1. **El patio de los ahogados**: a cielo abierto, con lluvia, viento, niebla
   y tormenta. Charcos que reflejan (y hacen ondas al pisarlos), barro que
   frena y deja huellas. Lo cuida el Carcelero de las puertas: cuando
   despierta, la tormenta empeora.
2. **La cripta inundada**: niebla verdosa, salas con agua y Aldric, el Rey
   Ahogado.

Los muertos no te sienten por arte de magia: ven en un cono que las
paredes tapan, oyen tus pasos (más si chapoteás) y el ruido de la pelea, se
dan vuelta con un "?" y el primero que te ve avisa a los de al lado.

Se juega en castellano o en inglés (opción "Idioma" del menú): todos los
textos están en `assets/textos.json`. La partida se guarda sola al descansar en
un altar y al bajar de nivel; "Seguir" vuelve al último altar. Con el juego
abierto se puede retocar el arte o los textos: se ven al guardar el archivo.
Para repartirlo en un solo archivo: `py ../../tools/empaquetar.py assets cripta.pak`
(desde esta carpeta); si `cripta.pak` está al lado, el juego lo usa. Cuando
despierta un jefe hay una pequeña escena de cine con su nombre (click: saltar).

Toda la sangre queda: en el piso, en las paredes y en las columnas; herido,
el portador deja un rastro.

Y suena, sin un solo archivo de audio (todo sale de recetas de
`fw_sound_synth`): lluvia y viento en el patio, zumbido, gotas, gemidos y eco
en la cripta, pasos distintos en piedra, agua y barro, el acero de los
bloqueos y desvíos, el rugido de los jefes y el trueno con cada relámpago.

El objetivo no es el juego sino probar el motor con arte de verdad. De acá
salieron `fw_achievement` (logros y contadores), `fw_options` (menú de opciones: sonido, pantalla, idioma y teclas), `fw_cutscene` (cinemáticas), `fw_pack` (paquete de recursos), `fw_hotreload` (recarga en caliente), `fw_savegame` (partidas), `fw_lang` (idiomas), `fw_senses` (ver y oír), `fw_ambience` y `fw_sound_synth` (sonido
por lugar), `fw_decal` (marcas que quedan), `fw_water` (reflejos), `fw_weather`
(clima que cambia), las acciones con tiempos y mouse (`fw_action_tapped`,
`_held`, `_double`, `_bind_mouse_mod`), `fw_tileset_draw_part` (piso y paredes
por separado, para meter el agua y la sangre en el medio) y antes
`FW_SCALE_PIXEL`, `fw_post` y el orden de paredes con `fw_sort`. Ver los
ejemplos 46 a 60. La versión isométrica dejó `fw_tileset_load`,
`fw_anim_sync` y `fw_iso_set_reveal` (ejemplo 44).

## Compilar y jugar

Desde la raíz del repo, en cualquier terminal (PowerShell, cmd, Git Bash):

```sh
make juego                            # compila (con el cmake de MSYS2) y lo corre desde su carpeta
FW_REPLAY=demo.rec make juego         # mira una partida grabada (sale solo al terminar)
FW_RECORD=mi_partida.rec make juego   # graba la tuya, para repetirla con FW_REPLAY
```

En PowerShell las variables van antes: `$env:FW_REPLAY='demo.rec'; make juego`.
No hace falta tener `cmake` en el PATH: el Makefile se vuelve a llamar dentro de
MSYS2 UCRT64, que es donde están gcc, cmake y SDL3.

## Controles

| Mouse / tecla | Qué hace |
|---|---|
| Click izquierdo | caminar / atacar al enemigo marcado (mantener: sigue al mouse) |
| Doble click | rodar hacia el mouse (nada te toca) |
| Shift + click | tajo ahí mismo; mantenido medio segundo, golpe cargado |
| Click derecho | guardia (mantener) |
| Click de la rueda o Q | desviar justo antes del golpe |
| Botón "atrás" del mouse o 1 | tomar un frasco |
| WASD, Espacio, R | caminar, rodar, golpe fuerte |
| E | descansar en el altar (cura, recarga frascos, revive a los muertos) |
| U | en el altar: subir de nivel con ecos |
| Esc | pausa (en el menú: salir) |

Los enemigos se iluminan antes de pegar: amarillo se bloquea o se desvía,
rojo hay que esquivarlo. Por la espalda el daño es doble. Al morir los ecos
quedan en el piso (una calavera que brilla) y se vuelve al altar; si se muere
otra vez antes de recuperarlos, se pierden. Matar al jefe abre la salida.

## Arte

Pack "16x16 DungeonTileset II" de [0x72](https://0x72.itch.io/dungeontileset-ii),
CC0, y la letra Press Start 2P (OFL): ver [CREDITOS.txt](CREDITOS.txt).
`herramientas/empaquetar_0x72.ps1` arma las hojas del juego con los cuadros
sueltos del pack (las baldosas en un JSON de regiones para `fw_tileset_load`,
cada personaje en una fila de cuadros iguales) y les cambia el tono: el pack
es colorido y acá todo es sucio y oscuro (hierro negro y penacho de sangre
seca para el portador, piel lavada para los ahogados, un demonio verdoso para
el rey):

```powershell
herramientas/empaquetar_0x72.ps1 -cuadros <carpeta frames del pack> -salida assets
```
