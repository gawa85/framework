# Reglas naturales

Ideas para que objetos, personajes y escenario se afecten entre sí como en la
naturaleza: el agua oxida, el fuego seca, el metal conduce, el peso hunde.

## La idea: propiedades, no casos sueltos

Si cada combinación se programa a mano ("armadura de acero + rayo =
electrocutado", "cuero + fuego = quemadura"), con 10 materiales y 10
condiciones salen 100 reglas, y siempre falta alguna. En vez de eso:

1. Cada **material** tiene unas pocas **propiedades físicas** (números entre 0 y 1).
2. Cada **condición** del ambiente (agua, fuego, rayo...) mira esas propiedades.
3. Las combinaciones **salen solas**. Nadie escribió "acero + rayo"; sale de
   "el rayo daña según la conductividad" y "el acero conduce 0.9".

Un material nuevo (por ejemplo plata) se define con sus números y ya se lleva
bien con todo lo que existe. Lo mismo pasa con una condición nueva.

## Propiedades de los materiales

| Propiedad | Qué significa |
|---|---|
| densidad | peso por volumen; contra la del agua dice si flota o se hunde |
| dureza | aguanta golpes y filo; rompe lo más blando |
| conducción | electricidad y calor (lo frío/caliente que se pone) |
| inflamable | cuánto prende y cuánto dura ardiendo |
| absorbe | cuánta agua/sangre/aceite chupa (y cuánto tarda en secarse) |
| oxida | cuánto lo come el agua y el aire (depende de la calidad) |
| brillo | cuánta luz devuelve cuando está limpio |
| ruido | cuánto suena al moverse |
| aislante | cuánto protege del frío y del calor |
| fragilidad en frío | cuánto se quiebra con frío |

Algunos valores (0 = nada, 1 = mucho), para empezar a balancear:

| Material | dens. | dureza | conduce | inflam. | absorbe | oxida | brillo | ruido | aislante |
|---|---|---|---|---|---|---|---|---|---|
| hierro | 0.8 | 0.6 | 0.8 | 0 | 0 | 0.8 | 0.5 | 0.7 | 0.1 |
| acero | 0.8 | 0.8 | 0.8 | 0 | 0 | 0.4 | 0.7 | 0.7 | 0.1 |
| acero templado | 0.8 | 0.9 | 0.8 | 0 | 0 | 0.15 | 0.8 | 0.7 | 0.1 |
| bronce | 0.9 | 0.5 | 0.9 | 0 | 0 | 0.2 (verdín) | 0.6 | 0.6 | 0.1 |
| plata | 1.0 | 0.4 | 1.0 | 0 | 0 | 0.3 (se ennegrece) | 0.9 | 0.5 | 0.1 |
| cuero | 0.3 | 0.3 | 0.1 | 0.4 | 0.6 | 0 (se pudre) | 0.1 | 0.2 | 0.5 |
| tela / lana | 0.1 | 0.05 | 0.05 | 0.8 | 0.9 | 0 | 0 | 0 | 0.7 |
| madera | 0.2 | 0.4 | 0.05 | 0.7 | 0.5 | 0 (se pudre) | 0.1 | 0.3 | 0.4 |
| hueso | 0.5 | 0.5 | 0.05 | 0.1 | 0.2 | 0 | 0.2 | 0.4 | 0.2 |
| piedra | 0.9 | 0.9 | 0.2 | 0 | 0.1 | 0 | 0.1 | 0.5 | 0.3 |
| vidrio / cristal | 0.9 | 0.7 | 0 | 0 | 0 | 0 | 1.0 | 0.2 | 0.1 |

## Estado de cada objeto (cambia con el tiempo)

- mojado
- ensangrentado
- embarrado
- aceitado
- oxidado
- caliente
- helado
- ardiendo
- desgaste / filo

El estado sube o baja según la exposición, y lo que cambia es **cuánto** se
nota cada propiedad: un arma oxidada brilla menos y corta menos; la tela
mojada no prende fuego pero pesa el doble.

## Condiciones del ambiente (por casilla o por zona)

- agua (dulce, salada, cieno)
- lluvia (intensidad)
- humedad
- calor y fuego
- frío y hielo
- rayo y electricidad
- barro
- sangre en el piso
- oscuridad / luz
- viento
- altura
- pendiente
- aire viciado / humo

## La matriz: condición × propiedad

Cada celda es **una** regla. Todas las combinaciones salen de esta tabla.

### Agua (nadar, lluvia, charcos)
- densidad + carga → flotar con comodidad, con esfuerzo o hundirse (ya hecho: `fw_stance`); el agua salada sostiene más.
- absorbe → se moja: pesa más, se seca lento; cuero y tela mojados pesan casi el doble.
- oxida → óxido según la calidad del metal y el tiempo mojado; aceitarlo lo frena.
- inflamable → mojado no prende; la antorcha se apaga al nadar o con lluvia fuerte.
- conducción → mojado **conduce mejor**: rayo + agua + acero = lo peor.
- cuerda del arco (tela/tripa) mojada: el arco tira más corto.
- pólvora o pergaminos mojados: no sirven.
- frío + mojado → el aguante baja más rápido (hipotermia).

### Fuego y calor
- inflamable → prende: enredaderas, puentes de madera, telas, cuero; quemar la enredadera abre un paso o quita por dónde trepar.
- aislante → el cuero y la tela **queman peor** pegados al cuerpo (siguen ardiendo); el metal no arde pero...
- conducción → ...el metal se calienta: placas cerca del fuego queman de a poco, y al agarrar un arma caliente se suelta.
- absorbe → mojado no prende; aceitado prende más.
- humo → menos visibilidad, tos (aguante), los enemigos te pierden.
- calor seca: saca lo mojado y lo embarrado; el barro seco se vuelve piso firme.
- metal caliente + agua o lluvia → vapor (niebla local).
- el fuego ilumina: delata y espanta a ciertas bestias.

### Frío y hielo
- el agua se congela: un lago helado es un camino nuevo, pero la densidad y la carga deciden si el hielo aguanta (con placas se rompe y caés al agua).
- fragilidad en frío → el hierro común se quiebra más fácil; el acero templado no.
- conducción → el metal helado roba calor: armadura de placas en la nieve gasta aguante; con lana debajo, no.
- aislante → la tela y el cuero protegen; mojados, no.
- piso helado → resbala: menos frenada, rodar más largo, golpes que tiran al piso.
- la magia de fuego rinde más; la de hielo, menos.

### Rayo y electricidad
- conducción → daño según el metal que llevás: con armadura de acero **te electrocutás**, con cuero casi nada.
- mojado multiplica la conducción; parado en el agua, el rayo pega a todos los que están en esa agua.
- la tormenta atrae los rayos a lo más alto y metálico: una lanza levantada es un pararrayos.
- madera, hueso y piedra aíslan: un bastón de madera es más seguro que uno de hierro.
- un arma de metal cargada electrifica el agua o un piso de metal.

### Sangre
- oxida → la sangre acelera el óxido del filo.
- absorbe → la tela y el cuero ensangrentados pesan y huelen: las bestias te rastrean.
- piso con sangre → resbala un poco y deja rastro.
- lavarse en agua lo saca; con fuego se seca, pero queda la mancha (el olor dura menos).

### Barro
- frena según la carga (ya hecho: facilidad 0.6); con placas te encajás.
- ensucia → menos brillo (más sigilo), más peso hasta que se seca.
- deja pisadas: te pueden seguir, y vos podés seguir a otros.
- tapa el fuego chico.

### Luz y oscuridad
- brillo → el metal limpio **refleja** las antorchas y los braseros: te ven de más lejos en la oscuridad; oxidado o embarrado, menos.
- la luz que da un objeto (antorcha, cristal, arma bendita) espanta o atrae según el enemigo.
- en la oscuridad sin luz no se ve el piso: pozos, agua honda o un precipicio pueden ser una sorpresa.
- el vidrio y el cristal concentran la luz: con sol, un lente prende fuego.

### Ruido
- ruido → las placas y las cotas suenan al caminar, el cuero no; agachado suena menos; nadar salpica.
- el ruido viaja más en piedra y cuevas (eco) y menos con lluvia (la lluvia tapa los pasos).
- romper algo duro hace ruido; los enemigos cercanos vienen.

### Viento
- desvía flechas y proyectiles livianos; las pesadas (ballesta) se desvían menos.
- apaga antorchas, aviva el fuego y lo empuja hacia un lado.
- lleva tu olor en su dirección: de espaldas al viento las bestias te huelen.
- la tela larga (capa) frena con viento en contra.

### Altura y pendiente
- trepar depende de la pendiente: ladera fácil, enredadera media, pared lisa imposible con carga (ya hecho: facilidad).
- caer de alto lastima según la carga; caer en agua honda no.
- bajar una pendiente es más rápido, subirla más lento; con hielo, se resbala hacia abajo.
- desde arriba se ve más lejos y las flechas llegan más lejos.

### Golpes y dureza (objetos que se rompen)
- un objeto se rompe si la **dureza** y el **peso** del arma, más la **fuerza** de quien pega, superan su dureza: la madera podrida cede con cualquier cosa; una puerta de roble, con un hacha o mucha fuerza; la piedra, solo con una maza pesada o magia.
- la piedra contra el filo lo mella; el hierro contra el acero se mella primero.
- frío + golpe quiebra; mojado + golpe no astilla la madera.
- vidrio y hueso: frágiles, pero el vidrio roto corta.

### Aire viciado y humo
- en cuevas cerradas el fuego dura poco y el humo se queda.
- el aguante se recupera más lento.
- las antorchas se ponen azules o se apagan antes de un gas que explota.

## Remedios (todo estado tiene salida)

Cada estado malo tiene al menos tres salidas: se va solo con el tiempo, algo
del ambiente lo quita, o un objeto lo cura. Así el jugador siempre tiene una
decisión: esperar, buscar el remedio en el escenario, o gastar un objeto.

| Estado | Se va solo | El ambiente lo quita | Un objeto o acción |
|---|---|---|---|
| ardiendo | si el material no alcanza a sostenerlo (el cuero se apaga, la tela no) | agua, lluvia, barro, arena, nieve | tirarse al piso y rodar, una manta |
| electrizado | rápido | tocar tierra: piso, piedra, agua (la madera NO descarga: aísla, protege de recibirlo) | tirarse al piso |
| aturdido | rápido | — | descansar, agua fría en la cara |
| envenenado | muy lento | — | antídoto, bendición, hierbas |
| confundido | lento | aire fresco (salir del humo o de los hongos) | descanso, bendición, antídoto |
| sangrando | lento | el frío lo frena | vendas, cauterizar con fuego (duele: quema) |
| mojado | según el material (metal rápido, tela lento) | fuego, calor, sol, viento | cambiarse de ropa |
| helado | — | fuego, calor | abrigo seco, comida caliente |
| caliente | sí | agua, nieve, viento | sacarse la armadura |
| oxidado | nunca | — | lija, piedra de afilar, herrero; aceite para que no vuelva |
| embarrado / ensangrentado | se seca y cae de a poco | agua, lluvia | limpiar |

Con costo, para que no sea gratis:
- el agua apaga el fuego pero moja (pesa, oxida, conduce el rayo);
- rodar por el piso apaga y descarga pero embarra y deja el flanco abierto;
- cauterizar corta la sangre pero quema;
- el antídoto es escaso.

## Intensidad: nada es todo o nada

Todo lo natural tiene intensidad, y el efecto es proporcional:

| Elemento | Poco | Mucho |
|---|---|---|
| lluvia | llovizna: moja de a poco, no apaga un incendio | tormenta: empapa, apaga el fuego, tapa los pasos |
| viento | brisa: el fuego avanza un poco más a favor, igual llega en contra | vendaval: el fuego vuela a favor y en contra no avanza; desvía flechas |
| fuego | brasa o antorcha: calienta, prende lo seco | incendio: prende lo húmedo, seca todo alrededor |
| rayo | lejos de donde cae, en el agua: cosquilla | donde cae, con placas mojadas: aturde |
| frío | fresco: cansa un poco a quien está mojado | helada: congela el agua quieta, quiebra el hierro |
| veneno | una nube que se dispersa | un charco o un dardo directo |
| sangre, barro | salpicado | cubierto |

Además el fuego contagia según cuánto arde: una casilla que se está apagando
casi no prende a la de al lado. Y la electricidad pierde fuerza por cada
casilla de agua que recorre.

## Cómo se combinan (ejemplos que salen solos)

- **Tormenta + lago + placas**: te hundís, si no te hundís te mojás, y mojado con acero el rayo te electrocuta. Con cuero nadás y el rayo casi no te hace nada, pero la flecha sí.
- **Cueva oscura + espada pulida + antorcha**: te ven de lejos por el reflejo; con la espada oxidada o embarrada pasás más desapercibido, pero corta menos.
- **Enredadera + fuego + lluvia**: con lluvia no prende; seca, se quema y abre un camino, pero ya no se puede trepar.
- **Lago helado + placas**: el hielo cede; con cuero, cruzás.
- **Tela mojada + fuego**: protege del fuego, pero pesa y da frío.
- **Sangre + filo de hierro + días sin limpiar**: el filo se oxida y corta menos; aceitarlo en el altar lo salva.

## Balance: que no sea aburrido

Que todo sea realista no alcanza: tiene que ser divertido. Reglas para que lo sea:

1. **Todo tiene un pro y un contra.** Las placas protegen, pero hunden, suenan, conducen el rayo y cansan. El cuero aguanta menos, pero es silencioso y se nada con él. Así no hay una sola opción mejor: depende del lugar.
2. **Avisar antes de castigar.** Un charco muy oscuro avisa que es hondo, la armadura cruje antes de quebrarse, el cielo truena antes del rayo. Morir por una regla que no se veía venir no es divertido.
3. **Penalizar con esfuerzo, no con prohibición.** Como hicimos con la carga: casi todo se puede, pero cuesta más. La prohibición total solo para lo absurdo (nadar con placas).
4. **Efectos que se ven y se oyen.** Si el óxido baja el brillo, que se vea en el arma y en la luz que refleja; si estás mojado, gotas y un ícono.
5. **Pocas reglas activas a la vez.** En cada zona importan 2 o 3 condiciones (la cripta húmeda: agua, óxido, oscuridad; la montaña: frío, altura, viento). No las 12 juntas.
6. **Siempre hay forma de arreglarlo.** Secarse en un fuego, aceitar el arma, lavarse la sangre, cambiarse la armadura en un lugar seguro.
7. **Los números en un archivo, no en el código.** Todas las propiedades y las fuerzas de cada condición en un json: se ajustan sin compilar, y el menú de depuración puede mostrarlos y cambiarlos en vivo.
8. **Medir.** Registrar cuánto tarda cada sala, cuántas veces morís y de qué, qué armadura usa la gente. Si todos usan cuero, las placas pesan demasiado; si nadie se moja, el agua castiga demasiado.

## Cómo entra en el motor

- **`fw_matter`** (nuevo):
  - materiales con sus propiedades, cargados de un json;
  - estado por objeto (mojado, oxidado, caliente...), que sube y baja por exposición cada segundo;
  - consultas: `fw_matter_conducts`, `fw_matter_burns`, `fw_matter_floats`, `fw_matter_shine`...
- **Condiciones por casilla:** una capa más del mapa (como `fw_stance_set_terrain`) que dice qué condición hay en cada letra (agua, fuego, hielo...), más el clima global que ya existe (lluvia).
- **`fw_stance`** ya usa la carga; después puede usar la densidad.
- **El juego** decide qué hacer con cada resultado (daño, aviso, sonido). El motor solo da los números.
- **Balance:** un `reglas.json` por juego con todos los números, recargable en caliente, y una vista de depuración.

## Orden propuesto

1. `fw_matter`: materiales, propiedades y estado mojado/oxidado/caliente, con su ejemplo (óxido según el metal, brillo y luz).
2. Condiciones por casilla y por clima, con fuego que se propaga y agua que apaga.
3. Electricidad y conducción; frío y hielo.
4. Romper objetos (dureza + peso + fuerza) junto con los atributos del personaje.
5. Todo junto en la cripta, zona por zona, con `reglas.json` y registro de partidas para balancear.
