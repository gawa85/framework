# La cripta

Prueba de concepto de un juego de acción en una mazmorra, hecho solo con el
motor (`fw`): pixel art crudo de 16x16, vista de arriba y click para caminar
como los clásicos del género, con combate exigente estilo "souls" (aguante,
guardia, desvío, rodar, enemigos que avisan, morir cuesta). Un nivel: cuatro
salas y un jefe, en penumbra: braseros, sombras de las paredes, viñeta y grano.

El objetivo no es el juego sino probar el motor con arte de verdad. De acá
salieron `FW_SCALE_PIXEL` (lienzo chico agrandado entero: los giros y la luz
quedan en píxeles gruesos), `fw_post` (viñeta tramada, grano, tinte y
destellos) y el orden de paredes y columnas con `fw_sort` en vista de arriba.
Ver el ejemplo 46. La versión anterior, isométrica, dejó `fw_tileset_load`,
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

| Tecla | Qué hace |
|---|---|
| Click izquierdo | caminar / atacar al enemigo marcado (mantener: sigue al mouse) |
| Shift + click | atacar ahí mismo, hacia el mouse |
| WASD | caminar |
| Click derecho | guardia (mantener) |
| Q | desviar justo antes del golpe |
| Espacio | rodar hacia el mouse (nada te toca) |
| R | golpe fuerte |
| 1 | tomar un frasco |
| E | descansar en el altar (cura, recarga frascos, revive a los muertos) |
| U | en el altar: subir de nivel con ecos |

Los enemigos se iluminan antes de pegar: amarillo se bloquea o se desvía,
rojo hay que esquivarlo. Por la espalda el daño es doble. Al morir los ecos
quedan en el piso (una calavera que brilla) y se vuelve al altar; si se muere
otra vez antes de recuperarlos, se pierden. Matar al Guardián abre la escalera.

## Arte

Pack "16x16 DungeonTileset II" de [0x72](https://0x72.itch.io/dungeontileset-ii),
CC0, y la letra Press Start 2P (OFL): ver [CREDITOS.txt](CREDITOS.txt).
`herramientas/empaquetar_0x72.ps1` arma las hojas del juego con los cuadros
sueltos del pack (las baldosas en un JSON de regiones para `fw_tileset_load`,
cada personaje en una fila de cuadros iguales):

```powershell
herramientas/empaquetar_0x72.ps1 -cuadros <carpeta frames del pack>
```
