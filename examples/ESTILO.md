# Cómo se escriben los ejemplos

Los ejemplos son para **leerlos**: alguien que nunca vio el motor tiene que
entender qué hace cada línea sin saltar a otro archivo. Se escribe para esa
persona, no para ahorrar líneas. Los modelos son `31_partidas` y
`32_mapas_grandes`.

## Arriba de todo: qué es y cómo se usa

```c
/*
 * Ejemplo 31 - Guardar y cargar la partida
 *
 * Un explorador recorre un mapa generado y va descubriendo la niebla.
 *
 *   Flechas   mover al explorador
 *   F5        guardar la partida
 *
 * (Una o dos frases con la idea principal, si hace falta.)
 *
 * Novedades: fw_grid_to_data, fw_grid_from_data, ...
 */
```

- Título, qué se ve en pantalla y una tabla de controles alineada.
- `Novedades:` lista las funciones que este ejemplo muestra por primera vez.
  No se sacan ni se agregan novedades al reescribir.

## Nombres

- En castellano, completos y sin abreviar: `col_mouse`, `fila_destino`,
  `unidad`, `velocidad`. No `mc`, `mf`, `e`, `o`, `d`, `tmp`, `vx2`.
  Sí `i`/`k` en un `for` corto y `x`/`y` para coordenadas.
- Los números con significado van en constantes con nombre y unidad:
  `#define VELOCIDAD 40   /* casillas por segundo */`. Los colores y
  posiciones de dibujo de una sola vez pueden quedar en el lugar.
- Las funciones dicen qué hacen, con verbo: `preparar_mapa`, `mover`,
  `dibujar_interfaz`, `dar_orden`.

## Forma

- **Una instrucción por línea.** Nada de `if (a) { b; c; }` en una línea ni
  varias asignaciones separadas por `;` o `,`. Excepción: una lista de
  teclas → acción, una por línea y alineadas, como
  `if (fw_was_key_pressed(FW_KEY_F5)) guardar();`
- Una variable por declaración, salvo pares obvios (`x, y`; `col, fila`).
- Sin ternarios anidados ni expresiones largas en una sola línea: si una
  cuenta necesita explicarse, se parte en variables con nombre.
- Líneas de 100 caracteres como mucho.
- El bucle principal se lee como un índice, con bloques cortos marcados
  por un comentario: `/* entrada */`, `/* lógica */`, `/* dibujo */`,
  `/* interfaz */`. Si un bloque crece, se pasa a una función.
- Las globales, cada una en su línea, con un comentario corto de qué guarda.

## Comentarios

- Explican el **por qué** o lo que no se ve en el código ("los colores no se
  guardan: son del dibujo"). No repiten la línea de abajo.
- Cortos, sin acentos dentro del código (algunos compiladores y consolas los
  rompen); en los .md sí.

## Los tres lenguajes

- C, Python y Pascal tienen **la misma estructura**: las mismas funciones,
  en el mismo orden, con los mismos nombres (en Pascal en PascalCase:
  `preparar_mapa` → `PrepararMapa`) y los mismos comentarios.
- Cada uno escrito como se escribe en ese lenguaje:
  - **C**: C11; `#include <stdbool.h>` si usa `bool`; compila sin avisos con
    `-Wall -Wextra`.
  - **Python**: `if` con el cuerpo en la línea siguiente; f-strings; listas y
    tuplas cuando aclaran (un camino como `[(col, fila), ...]`).
  - **Pascal**: `begin`/`end` en bloques de más de una línea; `const` para las
    constantes; sin variables sin usar.
- Mismo comportamiento: mismo título de ventana, mismas teclas, mismos
  textos en pantalla y mismos assets.
