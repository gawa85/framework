/*
 * fw_grid.h - Mapas de casillas y busqueda de caminos (A*).
 *
 * Un mapa se puede escribir como TEXTO (assets/mapa.txt), una letra por casilla:
 *     ##########
 *     #..@...T.#        cada caracter es una casilla; vos decidis que significa
 *     #..####..#
 *
 *   FwGrid mapa = fw_grid_load("assets/mapa.txt");
 *   if (fw_grid_is(mapa, col, fila, "#T")) ...          // hay pared o arbol?
 *   int c = fw_grid_find_col(mapa, "@"), f = fw_grid_find_row(mapa, "@");
 *
 *   // Camino de (c,f) a (destino) pisando solo '.' y '@', sin diagonales:
 *   int pasos = fw_grid_find_path(mapa, c, f, dc, df, ".@", FW_FALSE);
 *   for (int i = 0; i < pasos; i++)  fw_path_col(i), fw_path_row(i) ...
 *
 * El valor de cada casilla es un entero (el codigo del caracter en los mapas
 * de texto: en Python ord('#'), en Pascal Ord('#')). Fuera del mapa vale 0.
 *
 * HEXAGONOS: el mismo mapa (columnas y filas, tambien desde texto) con
 * casillas hexagonales. Las filas impares van corridas media casilla:
 *
 *   fw_grid_set_shape(mapa, FW_GRID_HEX);
 *   fw_grid_set_cell_size(mapa, 28, 32);              // ancho y alto del hexagono
 *   int c = fw_grid_mouse_col(mapa), f = fw_grid_mouse_row(mapa);
 *   fw_grid_draw_cell(mapa, c, f, FW_YELLOW, FW_FALSE);
 *
 * Caminos, vecinos, distancias y la niebla (fw_fog.h) se adaptan solos.
 */
#ifndef FW_GRID_H
#define FW_GRID_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Crear / cargar / liberar --------------------------------------------------- */
FW_API FwGrid  FW_CALL fw_grid_create(int32_t cols, int32_t rows, int32_t fill);
FW_API FwGrid  FW_CALL fw_grid_load(const char *path);     /* texto: una fila por linea */
FW_API FwGrid  FW_CALL fw_grid_from_text(const char *text);
FW_API FwBool  FW_CALL fw_grid_save(FwGrid grid, const char *path);   /* texto como el de fw_grid_load */
FW_API void    FW_CALL fw_grid_free(FwGrid grid);
FW_API int32_t FW_CALL fw_grid_cols(FwGrid grid);
FW_API int32_t FW_CALL fw_grid_rows(FwGrid grid);

/* Casillas ------------------------------------------------------------------- */
FW_API int32_t FW_CALL fw_grid_get(FwGrid grid, int32_t col, int32_t row);
FW_API void    FW_CALL fw_grid_set(FwGrid grid, int32_t col, int32_t row, int32_t value);
FW_API FwBool  FW_CALL fw_grid_is(FwGrid grid, int32_t col, int32_t row, const char *chars); /* valor es uno de chars */
FW_API FwBool  FW_CALL fw_grid_inside(FwGrid grid, int32_t col, int32_t row);
/* Primera casilla (de arriba a abajo) cuyo valor esta en chars; -1 si no hay. */
FW_API int32_t FW_CALL fw_grid_find_col(FwGrid grid, const char *chars);
FW_API int32_t FW_CALL fw_grid_find_row(FwGrid grid, const char *chars);

/* Caminos (A*) ---------------------------------------------------------------- *
 * walkable: caracteres pisables. diagonal: permite pasos en diagonal (sin
 * cortar esquinas). Devuelve la cantidad de pasos (sin contar el origen,
 * incluyendo el destino); 0 si no hay camino o ya se esta en el destino.
 * El camino queda guardado hasta la proxima busqueda.                         */
FW_API int32_t FW_CALL fw_grid_find_path(FwGrid grid, int32_t from_col, int32_t from_row,
                                         int32_t to_col, int32_t to_row,
                                         const char *walkable, FwBool diagonal);
/* Lo mismo, para mapas GRANDES (de 200x200 para arriba): A* jerarquico.
 * Divide el mapa en bloques y precalcula como cruzarlos; despues cada
 * busqueda cuesta una fraccion (en 1024x1024: 1-2 ms en vez de 12-40 ms;
 * sin camino, 5 ms en vez de 150). El camino es casi el mas barato (en
 * promedio 5-10 % mas largo; de cerca es exacto). Cada bloque se arma la
 * primera vez que se pasa por el: para no tener ese tiron en el juego, llamar
 * fw_grid_prepare_paths al cargar el mapa. Despues de cambiarlo (fw_grid_set,
 * fw_grid_fill_area...) solo se rehacen los bloques tocados. Usar siempre el
 * mismo walkable y diagonal por mapa: si cambian, se arma todo de nuevo.    */
FW_API int32_t FW_CALL fw_grid_find_path_fast(FwGrid grid, int32_t from_col, int32_t from_row,
                                              int32_t to_col, int32_t to_row,
                                              const char *walkable, FwBool diagonal);
FW_API void    FW_CALL fw_grid_prepare_paths(FwGrid grid, const char *walkable, FwBool diagonal);
FW_API void    FW_CALL fw_grid_set_cluster_size(FwGrid grid, int32_t cells);   /* 4..64, 16 por defecto */

/* Partidas (ver fw_data.h): el mapa entero (casillas, costos, forma, tamano y
 * origen) adentro de data, en 'path'. Las casillas van comprimidas: un mapa de
 * 1024x1024 con manchas ocupa decenas de KB. Los colores no se guardan (son
 * del dibujo: el juego los pone al crear el mapa).
 *   fw_grid_to_data(mapa, partida, "mapa");  ...  mapa = fw_grid_from_data(partida, "mapa"); */
FW_API FwBool FW_CALL fw_grid_to_data(FwGrid grid, FwData data, const char *path);
FW_API FwGrid FW_CALL fw_grid_from_data(FwData data, const char *path);   /* mapa nuevo; 0 si falla */
FW_API int32_t FW_CALL fw_path_col(int32_t step);   /* step 0 = primer paso */
FW_API int32_t FW_CALL fw_path_row(int32_t step);

/* Forma de las casillas ------------------------------------------------------ */
#define FW_GRID_SQUARE 0   /* cuadradas (por defecto)                         */
#define FW_GRID_HEX    1   /* hexagonos con punta arriba, filas impares corridas */
#define FW_GRID_ISO    2   /* rombos isometricos, alineados con fw_iso (32x16) */
/* Isometrica: columnas hacia abajo a la derecha, filas hacia abajo a la
 * izquierda, igual que fw_iso. Con el mismo tamano de casilla y el mismo
 * origen (fw_iso_setup / fw_iso_set_origin), el piso del mapa, la niebla, el
 * minimapa y fw_iso_draw_* caen en el mismo lugar. Caminos y niebla son los
 * de la cuadrada (8 vecinos).                                                */
FW_API void    FW_CALL fw_grid_set_shape(FwGrid grid, int32_t shape);
FW_API int32_t FW_CALL fw_grid_shape(FwGrid grid);

/* Donde esta en el mundo ------------------------------------------------------- *
 * Tamano de casilla por defecto: 32x32 (hexagonos 28x32; uno regular tiene
 * alto = ancho * 1.1547; isometricas 32x16). El origen es la esquina de
 * arriba a la izquierda (en isometricas, el vertice de arriba de la (0,0)).  */
FW_API void    FW_CALL fw_grid_set_cell_size(FwGrid grid, float width, float height);
FW_API void    FW_CALL fw_grid_set_origin(FwGrid grid, float x, float y);
FW_API float   FW_CALL fw_grid_cell_x(FwGrid grid, int32_t col, int32_t row);   /* centro */
FW_API float   FW_CALL fw_grid_cell_y(FwGrid grid, int32_t col, int32_t row);
FW_API int32_t FW_CALL fw_grid_col_at(FwGrid grid, float x, float y);   /* puede caer fuera: fw_grid_inside */
FW_API int32_t FW_CALL fw_grid_row_at(FwGrid grid, float x, float y);
FW_API int32_t FW_CALL fw_grid_mouse_col(FwGrid grid);                   /* casilla bajo el mouse (con camara) */
FW_API int32_t FW_CALL fw_grid_mouse_row(FwGrid grid);
FW_API void    FW_CALL fw_grid_draw_cell(FwGrid grid, int32_t col, int32_t row, FwColor color, FwBool filled);

/* Vecinos y distancias ----------------------------------------------------------- *
 * Direcciones: 4 en cuadradas (derecha, izquierda, abajo, arriba), 6 en
 * hexagonos (0 este, 1 noreste, 2 noroeste, 3 oeste, 4 suroeste, 5 sureste).
 * Distancia en pasos: hexagonos exacta; cuadradas contando diagonales.     */
FW_API int32_t FW_CALL fw_grid_directions(FwGrid grid);
FW_API int32_t FW_CALL fw_grid_neighbor_col(FwGrid grid, int32_t col, int32_t row, int32_t dir);
FW_API int32_t FW_CALL fw_grid_neighbor_row(FwGrid grid, int32_t col, int32_t row, int32_t dir);
FW_API int32_t FW_CALL fw_grid_distance(FwGrid grid, int32_t col1, int32_t row1, int32_t col2, int32_t row2);
/* Linea de vista: verdadero si ninguna casilla entre las dos (sin contar las
 * puntas) es de blockers. Para que un monstruo vea al jugador:
 *   if (fw_grid_can_see(mapa, mc, mf, jc, jf, "#")) perseguir();          */
FW_API FwBool  FW_CALL fw_grid_can_see(FwGrid grid, int32_t col1, int32_t row1,
                                       int32_t col2, int32_t row2, const char *blockers);

/* Costos de terreno y alcance --------------------------------------------------- *
 * Entrar a una casilla cuesta su costo (1 si no se dijo otra cosa; las
 * diagonales 1.4 veces). fw_grid_find_path elige el camino MAS BARATO y
 * fw_path_cost dice cuanto cuesta.
 *
 *   fw_grid_set_cost(mapa, "T^", 2);                          // bosque y colina: 2
 *   int n = fw_grid_reach(mapa, c, f, 4, ".T^", FW_FALSE);   // a donde llego con 4 puntos
 *   for (i < n) pintar(fw_reach_col(i), fw_reach_row(i));
 *   if (fw_reach_contains(dc, df)) mover...                  // del ultimo alcance       */
FW_API void    FW_CALL fw_grid_set_cost(FwGrid grid, const char *chars, int32_t cost);   /* 1..1000 */
FW_API int32_t FW_CALL fw_grid_cost(FwGrid grid, int32_t col, int32_t row);
FW_API float   FW_CALL fw_path_cost(void);                                               /* del ultimo camino */
/* Juegos por turnos: lo que cuesta llegar hasta el paso "step" (acumulado) y
 * cuantos pasos se pueden hacer con "points" puntos de movimiento */
FW_API float   FW_CALL fw_path_step_cost(int32_t step);
FW_API int32_t FW_CALL fw_path_steps_within(float points);
FW_API int32_t FW_CALL fw_grid_reach(FwGrid grid, int32_t col, int32_t row, float max_cost,
                                     const char *walkable, FwBool diagonal);             /* sin el origen */
FW_API int32_t FW_CALL fw_reach_col(int32_t index);
FW_API int32_t FW_CALL fw_reach_row(int32_t index);
FW_API float   FW_CALL fw_reach_cost(int32_t col, int32_t row);      /* -1 si no llega */
FW_API FwBool  FW_CALL fw_reach_contains(int32_t col, int32_t row);

/* Zonas (edificios) --------------------------------------------------------------- *
 * Un edificio de 3x2 con su esquina en (c,f): se puede poner si todas sus
 * casillas son de chars (y no hay unidades: fw_entity_query_rect).        */
FW_API FwBool FW_CALL fw_grid_area_is(FwGrid grid, int32_t col, int32_t row, int32_t cols, int32_t rows, const char *chars);
FW_API void   FW_CALL fw_grid_fill_area(FwGrid grid, int32_t col, int32_t row, int32_t cols, int32_t rows, int32_t value);
/* Vista previa de un edificio de cols x rows: verde (ok) las casillas que son
 * de chars, roja (bad) las que no. Devuelve si entra entero (como area_is). */
FW_API FwBool FW_CALL fw_grid_draw_footprint(FwGrid grid, int32_t col, int32_t row, int32_t cols, int32_t rows,
                                             const char *chars, FwColor ok, FwColor bad);

/* Colores (para fw_grid_draw y el minimapa) -------------------------------------- */
FW_API void  FW_CALL fw_grid_set_color(FwGrid grid, const char *chars, FwColor color);
FW_API void  FW_CALL fw_grid_draw(FwGrid grid);                /* las casillas que se ven, rellenas */
FW_API float FW_CALL fw_grid_world_width(FwGrid grid);        /* tamano del mapa en el mundo */
FW_API float FW_CALL fw_grid_world_height(FwGrid grid);

/* Generar mapas ------------------------------------------------------------------- *
 * fw_grid_generate: terreno con ruido. Cada caracter de chars ocupa la misma
 * parte del mapa, de lo mas bajo a lo mas alto; repetilos para darles peso:
 *   fw_grid_generate(mapa, semilla, 0.12, "~~~..TT^");   // 3/8 agua, 2/8 pasto...
 * scale: mas chico = manchas mas grandes.
 * fw_grid_cave: cuevas (automata celular). fill: parte de pared al empezar
 * (0.45 va bien); steps: pasadas de suavizado (4-5). El borde queda pared. */
FW_API void FW_CALL fw_grid_generate(FwGrid grid, uint32_t seed, float scale, const char *chars);
/* fw_grid_noise: como generate pero sin igualar partes: cada casilla mira el
 * ruido en su lugar del mundo (con el origen de la grilla). Dos grillas
 * vecinas con la misma semilla empalman sin costura (mundos por pedazos). */
FW_API void FW_CALL fw_grid_noise(FwGrid grid, uint32_t seed, float scale, const char *chars);
FW_API void FW_CALL fw_grid_cave(FwGrid grid, uint32_t seed, float fill, const char *wall, const char *floor_, int32_t steps);

/* fw_grid_dungeon: mazmorra de salas unidas por pasillos. Hasta 'rooms' salas (256)
 * (de min_size a max_size casillas de lado) separadas por pared; devuelve
 * cuantas entraron. Las salas quedan en cadena: la 0 cerca de la esquina de
 * arriba y la ultima lejos (entrada y salida). El borde del mapa queda pared.
 *   int n = fw_grid_dungeon(mapa, semilla, 10, 4, 9, "#", ".");
 *   int col = fw_room_center_col(0), fila = fw_room_center_row(0);  // entrada
 * fw_room_*: las salas del ultimo fw_grid_dungeon (-1 / 0 fuera de rango). */
FW_API int32_t FW_CALL fw_grid_dungeon(FwGrid grid, uint32_t seed, int32_t rooms, int32_t min_size,
                                       int32_t max_size, const char *wall, const char *floor_);
FW_API int32_t FW_CALL fw_room_count(void);
FW_API int32_t FW_CALL fw_room_col(int32_t index);          /* esquina de arriba a la izquierda */
FW_API int32_t FW_CALL fw_room_row(int32_t index);
FW_API int32_t FW_CALL fw_room_cols(int32_t index);         /* tamano en casillas */
FW_API int32_t FW_CALL fw_room_rows(int32_t index);
FW_API int32_t FW_CALL fw_room_center_col(int32_t index);
FW_API int32_t FW_CALL fw_room_center_row(int32_t index);

/* Salas hechas a mano dentro de una mazmorra generada --------------------------- *
 * fw_dungeon_reserve: pide una sala de tamano fijo para el proximo
 * fw_grid_dungeon (cuenta dentro de 'rooms'). Devuelve su numero de reserva
 * (0, 1, ...). Se ubica antes que las de al azar; si no entra, no esta.
 * Despues se busca con fw_room_find_reserved y se le estampa el dibujo:
 *   FwGrid trono = fw_grid_load("salas/trono.txt");          // 12x9
 *   fw_dungeon_reserve(fw_grid_cols(trono), fw_grid_rows(trono));
 *   fw_grid_dungeon(mapa, semilla, 30, 5, 14, "#", ".");
 *   int sala = fw_room_find_reserved(0);                       // -1: no entro
 *   fw_grid_stamp(mapa, trono, fw_room_col(sala), fw_room_row(sala), " ");
 * fw_room_reserved: numero de reserva de una sala (-1 = de las de al azar).
 * fw_dungeon_set_corridor_width: ancho de los pasillos (1 a 4, 1 por defecto;
 *   queda para las proximas mazmorras).
 * fw_grid_stamp: copia una grilla chica (piece) en la grande, con su esquina
 *   de arriba a la izquierda en col, row. Las casillas de piece que son uno
 *   de los caracteres de skip no se copian (" ": lo que no esta dibujado
 *   queda como estaba). Lo que cae fuera del mapa se ignora. */
FW_API int32_t FW_CALL fw_dungeon_reserve(int32_t cols, int32_t rows);
FW_API void    FW_CALL fw_dungeon_set_corridor_width(int32_t cells);
FW_API int32_t FW_CALL fw_room_reserved(int32_t index);
FW_API int32_t FW_CALL fw_room_find_reserved(int32_t number);
FW_API FwBool  FW_CALL fw_grid_stamp(FwGrid grid, FwGrid piece, int32_t col, int32_t row, const char *skip);

FW_EXTERN_C_END
#endif /* FW_GRID_H */
