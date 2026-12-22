# La cripta

Prueba de concepto de un juego de acción en una mazmorra, hecho solo con el
motor (`fw`): cámara isométrica y click para caminar como los clásicos del
género, con combate exigente estilo "souls" (aguante, guardia, desvío,
rodar, enemigos que avisan, morir cuesta). Un nivel: cuatro salas y un jefe.

El objetivo no es el juego sino probar el motor con arte de verdad: de acá
salieron `fw_tileset_load`, las baldosas con recorte propio, `fw_anim_sync`
(personajes por capas), el tinte y la escala de animaciones y las paredes
que se aclaran (`fw_iso_set_reveal`). Ver el ejemplo 44.

## Compilar y jugar

```sh
cmake -S . -B build && cmake --build build     # genera build/cripta(.exe)
cd juegos/cripta && ../../build/cripta          # se corre desde su carpeta (lee assets/)
```

En Windows, `fw.dll` tiene que estar en el PATH o al lado del .exe.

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
quedan en el piso (mancha turquesa) y se vuelve al altar; si se muere otra
vez antes de recuperarlos, se pierden. Matar al Guardián abre la escalera.

## Arte

De [Flare](https://flarerpg.org), CC-BY-SA 3.0: ver [CREDITOS.txt](CREDITOS.txt).
`herramientas/convertir_flare.ps1` convierte las animaciones (`.txt` de
Flare) a hojas con JSON de Aseprite, y el tileset a un JSON de regiones:

```powershell
convertir_flare.ps1 -modo personaje -txt zombie.txt -png zombie.png -salida assets/zombi
convertir_flare.ps1 -modo baldosas -txt tileset_dungeon.txt -png tileset_dungeon.png -salida assets/mazmorra -ids "16-47,64-117"
```

Flare nombra las direcciones en ejes del mapa; el conversor las pasa a
direcciones de pantalla (0 = oeste ... 7 = suroeste en Flare).
