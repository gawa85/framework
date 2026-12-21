/* fw_grid_shape.h - (interno) Forma de las casillas de un FwGrid.
 *
 * SOLID (estrategia / abierto-cerrado): todo lo que depende de la forma
 * (vecinos, distancia, linea de vista, posicion en pantalla y contorno)
 * esta detras de FwGridShape. A*, la niebla y el dibujo solo hablan con
 * esta interfaz: sumar otra forma no toca ninguno de ellos. */
#ifndef FW_GRID_SHAPE_H
#define FW_GRID_SHAPE_H
#include "fw_internal.h"

typedef struct FwGridShape FwGridShape;

typedef struct Grid {
    int32_t  cols, rows;
    int32_t *cells;
    const FwGridShape *shape;
    float    cw, ch, ox, oy;          /* tamano de casilla y origen en el mundo */
    bool     size_set;
} Grid;

#define FW_GRID_MAX_CORNERS 6

struct FwGridShape {
    const char *name;
    int32_t (*directions)(bool diagonal);                 /* vecinos que usa A* */
    void    (*neighbor)(int32_t c, int32_t r, int32_t dir, int32_t *nc, int32_t *nr);
    int32_t (*step_cost)(int32_t dir);                    /* x10: recto 10, diagonal 14 */
    bool    (*corner_cut)(int32_t dir);                   /* el paso necesita libres las dos de al lado */
    int32_t (*estimate)(int32_t c, int32_t r, int32_t tc, int32_t tr, bool diagonal); /* heuristica x10 */
    int32_t (*distance)(int32_t c1, int32_t r1, int32_t c2, int32_t r2);              /* en casillas */
    float   (*radius_distance)(int32_t c1, int32_t r1, int32_t c2, int32_t r2);      /* para alcances "redondos" */
    int32_t (*line)(int32_t c0, int32_t r0, int32_t c1, int32_t r1, int32_t *out, int32_t max); /* pares c,r */
    void    (*center)(const Grid *g, int32_t c, int32_t r, float *x, float *y);
    void    (*cell_at)(const Grid *g, float x, float y, int32_t *c, int32_t *r);
    int32_t (*corners)(const Grid *g, int32_t c, int32_t r, float *xy);              /* contorno */
};

extern const FwGridShape fw__grid_square;
extern const FwGridShape fw__grid_hex;

Grid *fw__grid_peek(FwGrid grid);                 /* sin error si no existe */
bool  fw__grid_inside(const Grid *g, int32_t c, int32_t r);
bool  fw__grid_in_chars(int32_t value, const char *chars);
/* Rango de casillas que se ven en pantalla (incluye un borde de una casilla). */
void  fw__grid_view(const Grid *g, int32_t *c0, int32_t *r0, int32_t *c1, int32_t *r1);
/* Rellena muchas casillas de un color en una sola llamada al backend. */
void  fw__grid_fill(const Grid *g, const int32_t *cells, int32_t count, FwColor color);

#endif
