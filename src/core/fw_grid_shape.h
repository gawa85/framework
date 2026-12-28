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
typedef struct FwHpa FwHpa;               /* caminos rapidos (fw_grid_hpa.c) */

typedef struct Grid {
    int32_t  cols, rows;
    int32_t *cells;
    const FwGridShape *shape;
    float    cw, ch, ox, oy;          /* tamano de casilla y origen en el mundo */
    bool     size_set;
    FwColor  color[256];              /* color de cada valor (0 = no se dibuja) */
    uint16_t cost[256];               /* costo de entrar (0 = 1)                */
    uint32_t version;                 /* sube con cada cambio de casillas o costos */
    int32_t  cluster_size;            /* bloques de fw_grid_find_path_fast (0 = 16) */
    FwHpa   *hpa;
    /* Que hay afuera del mapa (-1 = no se sabe). Lo pone fw_chunks para que el
     * autotiling vea el pedazo vecino; NULL = el borde no corta. */
    int32_t (*outside)(void *ctx, const struct Grid *g, int32_t col, int32_t row);
    void    *outside_ctx;
} Grid;

/* Avisar que cambio el mapa (lo usan los caminos rapidos). */
static inline void fw__grid_touch(Grid *g) { g->version++; }

/* HPA*: camino casi optimo en mapas grandes. Devuelve pasos (0 = no hay,
 * -1 = sin memoria); path apunta a pares col,fila internos. */
int32_t fw__hpa_find(Grid *g, int32_t start, int32_t goal, const char *walkable, bool diag,
                     const int32_t **path, int32_t *cost10);
void    fw__hpa_free(FwHpa *hpa);
bool    fw__hpa_prepare(Grid *g, const char *walkable, bool diag);
void    fw__hpa_release_scratch(void);
int32_t fw__hpa_node_count(const Grid *g);

/* A* reentrante (fw_grid.c): cada hilo trae su cola de prioridad. */
typedef struct { int32_t f, idx; } FwAstarNode;
typedef struct { FwAstarNode *v; int32_t n, cap; } FwAstarHeap;
int32_t fw__grid_astar(const Grid *g, int32_t fc, int32_t fr, int32_t tc, int32_t tr,
                       const char *walkable, bool diag, FwAstarHeap *heap, int32_t **path, int32_t *cost10);

static inline int32_t fw__grid_cost(const Grid *g, int32_t value) { return value >= 0 && value < 256 && g->cost[value] ? g->cost[value] : 1; }
static inline FwColor fw__grid_color(const Grid *g, int32_t value) { return value >= 0 && value < 256 ? g->color[value] : 0; }

#define FW_GRID_MAX_CORNERS 6

struct FwGridShape {
    const char *name;
    int32_t     id;                                       /* FW_GRID_SQUARE, FW_GRID_HEX... */
    float       default_w, default_h;                     /* casilla si el juego no la cambia */
    float       row_height;                               /* alto de una fila / alto de casilla;
                                                           * 0 = las filas no son horizontales */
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
extern const FwGridShape fw__grid_iso;

/* La forma de cada FW_GRID_* (NULL si no existe). Una forma nueva se suma
 * aca y en fw_grid_shapes.c: el resto del mapa no cambia. */
const FwGridShape *fw__grid_shape_by_id(int32_t id);

Grid *fw__grid_peek(FwGrid grid);                 /* sin error si no existe */
bool  fw__grid_inside(const Grid *g, int32_t c, int32_t r);
bool  fw__grid_in_chars(int32_t value, const char *chars);
/* Rango de casillas que se ven en pantalla (incluye un borde de una casilla). */
void  fw__grid_view(const Grid *g, int32_t *c0, int32_t *r0, int32_t *c1, int32_t *r1);
/* Rellena muchas casillas de un color en una sola llamada al backend. */
void  fw__grid_fill(const Grid *g, const int32_t *cells, int32_t count, FwColor color);
/* Caja del mapa en el mundo y alto de una fila (para el minimapa). */
void  fw__grid_bounds(const Grid *g, float *x, float *y, float *w, float *h);
float fw__grid_row_height(const Grid *g);

#endif
