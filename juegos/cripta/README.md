# La cripta de los ahogados

Prueba de concepto de un juego de acción oscuro, hecho solo con el motor
(`fw`): pixel art del LPC en baldosas de 32 px, vista de arriba y click para caminar como
con WASD y el mouse para apuntar, con combate exigente estilo "souls" (aguante,
guardia, desvío, rodar, enemigos que avisan, morir cuesta).

> Hubo una Llama que ardía sobre el valle. Aldric, el último rey, bebió del
> agua negra para no morir; la Llama se apagó y desde entonces llueve y los
> muertos caminan. Sos el último de la Orden de la Ceniza.

Menú, historia contada (y epílogo) y tres niveles:

1. **El patio de los ahogados**: a cielo abierto, con lluvia, viento, niebla
   y tormenta. Charcos que reflejan (y hacen ondas al pisarlos), barro que
   frena y deja huellas. Lo cuida el Carcelero de las puertas: cuando
   despierta, la tormenta empeora.
2. **Las catacumbas**: grandes (96x72 casillas, 46 salas), generadas siempre
   igual con `fw_grid_dungeon` y una semilla fija, con tres salas hechas a mano
   adentro (la entrada con su altar, una capilla y el osario). Un centenar de
   muertos de seis clases; solo piensan los de cerca (`fw_wake`). Hay un
   cazador de la Orden que piensa siempre y te encuentra por el olor. Lo
   cuida el Guardián del Osario.
3. **La cripta inundada**: niebla verdosa, salas con agua y Aldric, el Rey
   Ahogado.

**Equipo**: el portador se viste por piezas (cabeza, torso, piernas,
espalda y arma) pegadas al cuerpo con `fw_anim_attach`: lo que lleva puesto
es lo que se ve. Hay diez piezas tiradas por los niveles. Cada una se gasta
con los golpes (la armadura al recibirlos, el arma al pegar y al parar), unas
aguantan más que otras; gastadas se ven más oscuras y rotas no sirven. En el
altar se repara todo por ecos. La pantalla de equipo (I) es un
inventario: se arrastran las piezas entre la mochila y lo puesto.

**Leyes naturales** (`fw_matter`): el portador, cada pieza y las cajas,
puertas, rejas y charcos del mapa son de un material y tienen estados. La
lluvia moja; el hierro mojado o con sangre se oxida (protege y corta menos, y
se ve rojizo); con armadura pesada el agua y el barro frenan más, y la tela
mojada pesa. En la tormenta el rayo busca el metal (con cuero casi nunca te
elige) y si cae en un charco electriza a quien esté parado en él. Los
braseros secan y calientan. El médico de la peste envenena (menos fuerza);
los golpes con poca armadura hacen sangrar. Remedios: rodar por el piso apaga
el fuego y descarga, el agua apaga, el frasco venda y algo cura el veneno, y
el altar deja todo limpio (y por ecos, sin óxido y afilado). Las cajas, la
puerta de roble y la reja se rompen a golpes según el arma y la fuerza: la
maza quiebra la reja, la espada se mella contra ella y el puño sangra.

**Ocho direcciones**: LPC dibuja solo de frente, de espaldas y de costado. Las
diagonales (caminar, quieto, golpe, estocada y magia, de todos los personajes y
cada pieza de equipo) salen de `herramientas/diagonales_lpc.ps1`: caminar y
quieto giran la vista de frente o de espaldas hacia el costado; en los golpes, el
arco del arma de costado se dobla hacia abajo o hacia arriba, asi el tajo sale en
diagonal. La misma cuenta en cada capa: el equipo sigue alineado. La caida, que
LPC dibuja de frente, se espeja segun hacia donde miraba.

**Vado Gris, el pueblo**: desde cualquier altar, **T** lleva al pueblo; su escalera
baja otra vez al nivel más hondo al que se llegó (al altar). En el pueblo no se
pelea: se habla con **E**.

- **Osric, el herrero**: vende armas y armaduras y compra lo que le lleves (paga el
  40%, menos si está gastado; lo vendido se puede recomprar al mismo precio).
  También deja todo como nuevo, como el altar. Es `fw_shop` del motor.
- **La hermana Ilse**, en la iglesia (con su altar): las ofrendas de ecos dan
  **fe**. La fe abarata al herrero (5% por punto, hasta 30%) y permite pedir una
  bendición que cura y limpia el veneno, la sangre y el fuego.
- **El viejo Tobías** da misiones (`fw_quest`): silenciar al Carcelero y juntar
  leña rompiendo cajas. Con el mapa abierto (Tab) se ven arriba a la derecha.
- **El médico de la peste**, raro: vende frascos de más (hasta tres).
- **Tu casa**, con un **baúl** para guardar lo que no se lleva.

Las charlas están en `assets/dialogos.json` (castellano e inglés), con condiciones
y variables (`{ecos}`, `fe`, el estado de las misiones). La moneda son los ecos: se
pierden al morir, como siempre. Los jefes muertos quedan muertos aunque se vuelva.

**La forja de Osric**: el herrero no presta el yunque hasta verte capaz (hay que
silenciar al Carcelero). Después se lleva el metal del arma (hierro o acero; el acero
negro de los jefes sirve para cualquiera) y 50 ecos, y es un minijuego: **F** calienta,
**Espacio** martilla, **Enter** templa. Frío se agrieta, blanco se quema, al rojo justo
gana filo. Mejoran lo forjado: el martillo de la Orden (lo lleva el caballero) y el del
Osario agrandan el rojo justo; el fuelle arreglado (ecos y acero) calienta más y deja
llegar más lejos; una gema (sale entre las cajas rotas) engarzada suma filo; la brasa
del Carcelero da un arma única. Lo forjado queda en el arma (filo, grietas, nombre).
**C** abre la ficha: el portador y el arma, con todos sus números.

**El cielo del pueblo** cambia solo cada minuto, más o menos: despejado, nublado,
viento, lluvia o nieve (la nieve enfría). Las nubes y la lluvia oscurecen el día.

**Balancear**: todos los números están en `assets/reglas.json` (materiales,
reglas y la sección `"juego"`: daños por segundo, cuánto busca el rayo el
metal, cuánto envenena la peste, cuánto frena el peso). Con el juego abierto
se recarga al guardarlo.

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

Moverse y pelear van separados: se camina con el teclado y todo golpe sale
hacia el mouse. **Todo se puede cambiar** en Opciones > Teclas (teclas, botones
del mouse o del joystick); queda guardado en `opciones.json`.

| Mouse / tecla | Qué hace |
|---|---|
| WASD | caminar (mira hacia donde va) |
| Click izquierdo | tajo hacia el mouse; mantenido medio segundo, golpe cargado |
| R | golpe fuerte hacia el mouse |
| Click derecho | guardia (mantener; mira al mouse) |
| Click de la rueda o Q | desviar justo antes del golpe |
| Espacio | rodar hacia donde camina (quieto: hacia el mouse); nada te toca |
| Botón "atrás" del mouse o 1 | tomar un frasco |
| E | descansar en el altar (cura, recarga frascos, revive a los muertos) |
| U | en el altar: subir de nivel con ecos |
| T | en el altar: volver al pueblo (Vado Gris) |
| E | en el pueblo: hablar, abrir el baúl |
| F | en el altar: reparar el equipo con ecos |
| I | equipo: vestir al portador (el juego queda quieto) |
| Tab | el mapa de lo explorado, traslúcido encima del juego (como en Diablo) |
| Z | vista lejana (por defecto, se ve el doble) o cercana |
| Esc | pausa (en el menú: salir) |

Los enemigos se iluminan antes de pegar: amarillo se bloquea o se desvía,
rojo hay que esquivarlo. Por la espalda el daño es doble. Al morir los ecos
quedan en el piso (una calavera que brilla) y se vuelve al altar; si se muere
otra vez antes de recuperarlos, se pierden. Matar al jefe abre la salida.

## Arte

Personajes y baldosas del [Liberated Pixel Cup](https://lpc.opengameart.org/)
(LPC): proporciones de adulto, animaciones en 4 direcciones (caminar, golpe,
estocada, caer) y armaduras de verdad. Las licencias son CC-BY-SA 3.0 / GPL 3.0
/ OGA-BY / CC-BY según la pieza: piden nombrar a los autores (está todo en
[assets/lpc/CREDITOS.txt](assets/lpc/CREDITOS.txt)) y que el arte cambiado se
comparta igual; no alcanzan al código. Los iconos del frasco y la calavera son
de [0x72](https://0x72.itch.io/dungeontileset-ii) (CC0) y la letra es Press
Start 2P (OFL): ver [CREDITOS.txt](CREDITOS.txt).

`herramientas/armar_lpc.ps1` arma todo y le apaga los colores (el LPC es alegre;
acá todo es sucio y oscuro):

- **Personajes por capas**, como el generador de LPC: cuerpo, cabeza,
  armadura, casco, capa y arma, cada una a su profundidad. El portador va con
  armadura de placas, capa rota y espadón; el Carcelero, con yelmo cerrado y
  hacha de guerra; Aldric, ahogado, con corona y capa. Cada personaje queda en
  una hoja con el formato de Aseprite (`fw_anim_load_aseprite`): los ataques con
  armas largas usan cuadros más grandes, pero todos caen en un cuadro de
  192x192 con los pies en el mismo lugar.
- **Baldosas de 32 px** con los mismos números de pieza que usa el juego
  (piso, paredes según de qué lado da el piso, columna, pila del altar,
  frentes con ventana o estandarte).

Los golpes no corren con el tiempo de la hoja: cada fase del combate
(preparación, impacto, vuelta) recorre su tercio de la animación
(`fw_anim_set_progress`), así un golpe pesado y uno liviano usan los mismos
cuadros. Hace falta bajar el generador y tres hojas de OpenGameArt (las
direcciones están arriba del script):

```powershell
herramientas/armar_lpc.ps1 -lpc <generador> -atlas <terrain_atlas.png> -castillo <lpc_castle_2.png> -mazmorra <dungeonex.png>
```

Después `herramientas/detallar_lpc.ps1` redibuja las figuras al doble de pixeles en
`assets/lpc2`, más serias: las agranda sin borronear (Scale2x), les achica la cabeza
y les alarga el cuerpo (de muñeco a persona), las entinta (contorno, líneas internas,
luz de un lado) y empaqueta los cuadros recortados. El juego dibuja con el doble de
pixeles (`fw_set_pixel_detail`) y las figuras a la mitad: miden lo mismo, con el
doble de detalle. La resolución se puede bajar en Opciones > Pantalla.

```powershell
herramientas/detallar_lpc.ps1 -Origen assets/lpc/equipo -Destino assets/lpc2/equipo -Base cuerpo.json
herramientas/detallar_lpc.ps1 -Origen assets/lpc -Destino assets/lpc2 -Base rey.json -Hojas rey.json   # y cada enemigo
```
