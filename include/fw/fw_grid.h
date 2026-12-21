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
 */
#ifndef FW_GRID_H
#define FW_GRID_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Crear / cargar / liberar --------------------------------------------------- */
FW_API FwGrid  FW_CALL fw_grid_create(int32_t cols, int32_t rows, int32_t fill);
FW_API FwGrid  FW_CALL fw_grid_load(const char *path);     /* texto: una fila por linea */
FW_API FwGrid  FW_CALL fw_grid_from_text(const char *text);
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
FW_API int32_t FW_CALL fw_path_col(int32_t step);   /* step 0 = primer paso */
FW_API int32_t FW_CALL fw_path_row(int32_t step);

FW_EXTERN_C_END
#endif /* FW_GRID_H */
