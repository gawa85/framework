/* fw_grid_hpa.c - Caminos rapidos en mapas grandes: A* jerarquico (HPA*).
 *
 * El mapa se parte en bloques (16x16 por defecto). Entre bloques vecinos se
 * eligen "entradas" (el medio de cada tramo abierto del borde, o sus dos
 * puntas si es largo) y adentro de cada bloque se precalcula cuanto cuesta ir
 * de una entrada a otra. Buscar un camino = A* sobre ese grafo chico + A*
 * corto dentro de cada bloque para detallar el tramo. El resultado es casi
 * optimo (unos pocos % mas largo) y cuesta una fraccion del A* completo.
 *
 * Al cambiar el mapa (fw_grid_set, costos, rellenos...) la grilla sube su
 * version; aca se comparan hashes por bloque y solo se rehacen los bloques
 * que cambiaron y sus vecinos. Todo lo que depende de la forma de la casilla
 * pasa por FwGridShape: anda igual con cuadrados y hexagonos. */
#include "fw_grid_shape.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int32_t to, cost, tag; } Edge;      /* tag: -1 adentro del bloque, si no el borde */
typedef struct {
    int32_t cell, cluster, refs;
    Edge   *e; int32_t ne, cap;
    bool    used;
} ANode;

typedef struct { int32_t *v; int32_t n, cap; } IntList;

struct FwHpa {
    uint8_t  walk[256];                 /* 1 = pisable */
    char     walk_chars[257];
    bool     diag;
    int32_t  size, ccols, crows, nclusters, minc;
    uint32_t version;
    uint32_t *hash;                     /* por bloque */
    int32_t *node_at;                   /* por casilla: nodo + 1 (0 = no es entrada) */
    ANode   *nodes; int32_t ncap, top;  /* top: ids usados alguna vez */
    IntList  free_ids;
    IntList *cl;                        /* nodos de cada bloque */
    uint8_t *ready;                     /* bloque con costos internos al dia (se arman al usarlos) */
};

/* ---- utilidades -------------------------------------------------------- */
static bool list_push(IntList *l, int32_t v)
{
    if (l->n == l->cap) {
        int32_t cap = l->cap ? l->cap * 2 : 8;
        int32_t *n = realloc(l->v, (size_t)cap * sizeof *n);
        if (!n) return false;
        l->v = n; l->cap = cap;
    }
    l->v[l->n++] = v;
    return true;
}

static void list_remove(IntList *l, int32_t v)
{
    for (int32_t i = 0; i < l->n; i++) if (l->v[i] == v) { l->v[i] = l->v[--l->n]; return; }
}

static int32_t wcost(const Grid *g, const FwHpa *H, int32_t idx)   /* 0 = no se pisa */
{
    int32_t v = g->cells[idx];
    return v > 0 && v < 256 && H->walk[v] ? fw__grid_cost(g, v) : 0;
}

static bool can_step(const Grid *g, const FwHpa *H, int32_t c, int32_t r, int32_t d, int32_t *nc, int32_t *nr)
{
    g->shape->neighbor(c, r, d, nc, nr);
    if (!fw__grid_inside(g, *nc, *nr) || !wcost(g, H, *nr * g->cols + *nc)) return false;
    if (g->shape->corner_cut(d) && (!wcost(g, H, r * g->cols + *nc) || !wcost(g, H, *nr * g->cols + c))) return false;
    return true;
}

static int32_t cluster_of(const Grid *g, const FwHpa *H, int32_t cell)
{
    return (cell / g->cols) / H->size * H->ccols + (cell % g->cols) / H->size;
}

static void cluster_box(const Grid *g, const FwHpa *H, int32_t k, int32_t *x0, int32_t *y0, int32_t *w, int32_t *h)
{
    *x0 = (k % H->ccols) * H->size; *y0 = (k / H->ccols) * H->size;
    *w = g->cols - *x0 < H->size ? g->cols - *x0 : H->size;
    *h = g->rows - *y0 < H->size ? g->rows - *y0 : H->size;
}

/* ---- busqueda acotada a un rectangulo (Dijkstra o A*) ------------------ */
typedef struct { int32_t f, idx; } HNode;
typedef struct { HNode *v; int32_t n, cap; } Heap;
static Heap     hbox, hgraph;           /* una para los bloques y otra para el grafo (se usan a la vez) */
static int32_t *sc_cost, *sc_from, sc_cap;           /* indices locales al rectangulo */
static int32_t  bx, by, bw, bh;

static bool hp_push(Heap *h, int32_t f, int32_t idx)
{
    if (h->n == h->cap) {
        int32_t cap = h->cap ? h->cap * 2 : 256;
        HNode *n = realloc(h->v, (size_t)cap * sizeof *n);
        if (!n) return false;
        h->v = n; h->cap = cap;
    }
    int32_t i = h->n++;
    while (i > 0) { int32_t p = (i - 1) / 2; if (h->v[p].f <= f) break; h->v[i] = h->v[p]; i = p; }
    h->v[i] = (HNode){ f, idx };
    return true;
}

static HNode hp_pop(Heap *h)
{
    HNode top = h->v[0], last = h->v[--h->n];
    int32_t i = 0;
    for (;;) {
        int32_t c = 2 * i + 1;
        if (c >= h->n) break;
        if (c + 1 < h->n && h->v[c + 1].f < h->v[c].f) c++;
        if (h->v[c].f >= last.f) break;
        h->v[i] = h->v[c]; i = c;
    }
    if (h->n > 0) h->v[i] = last;
    return top;
}

/* Desde 'start' (casilla del mapa) dentro de x0,y0,w,h. goal < 0: Dijkstra
 * completo (sc_cost queda con todos los costos). Devuelve el costo a goal o -1. */
static int32_t box_search(const Grid *g, const FwHpa *H, int32_t start, int32_t goal,
                          int32_t x0, int32_t y0, int32_t w, int32_t h)
{
    if (w * h > sc_cap) {
        int32_t *a = realloc(sc_cost, (size_t)w * h * sizeof *a), *b = a ? realloc(sc_from, (size_t)w * h * sizeof *b) : NULL;
        if (a) sc_cost = a;
        if (!a || !b) return -1;
        sc_from = b; sc_cap = w * h;
    }
    bx = x0; by = y0; bw = w; bh = h;
    for (int32_t i = 0; i < w * h; i++) { sc_cost[i] = INT32_MAX; sc_from[i] = -1; }
    const FwGridShape *S = g->shape;
    const int32_t dirs = S->directions(H->diag);
    const int32_t tc = goal >= 0 ? goal % g->cols : 0, tr = goal >= 0 ? goal / g->cols : 0;
    #define LOCAL(c, r) (((r) - y0) * w + ((c) - x0))
    #define EST(c, r) (goal >= 0 ? S->estimate((c), (r), tc, tr, H->diag) * H->minc : 0)
    int32_t sc = start % g->cols, sr = start / g->cols;
    hbox.n = 0;
    sc_cost[LOCAL(sc, sr)] = 0;
    hp_push(&hbox, EST(sc, sr), LOCAL(sc, sr));
    while (hbox.n > 0) {
        HNode cur = hp_pop(&hbox);
        int32_t c = x0 + cur.idx % w, r = y0 + cur.idx / w;
        if (cur.f - EST(c, r) > sc_cost[cur.idx]) continue;
        if (goal >= 0 && r * g->cols + c == goal) { hbox.n = 0; return sc_cost[cur.idx]; }
        for (int32_t d = 0; d < dirs; d++) {
            int32_t nc, nr;
            if (!can_step(g, H, c, r, d, &nc, &nr)) continue;
            if (nc < x0 || nr < y0 || nc >= x0 + w || nr >= y0 + h) continue;
            int32_t li = LOCAL(nc, nr), nuevo = sc_cost[cur.idx] + S->step_cost(d) * wcost(g, H, nr * g->cols + nc);
            if (nuevo < sc_cost[li]) {
                sc_cost[li] = nuevo; sc_from[li] = cur.idx;
                if (!hp_push(&hbox, nuevo + EST(nc, nr), li)) { hbox.n = 0; return -1; }
            }
        }
    }
    #undef EST
    if (goal < 0) return 0;
    int32_t gl = LOCAL(goal % g->cols, goal / g->cols);
    #undef LOCAL
    return sc_cost[gl] == INT32_MAX ? -1 : sc_cost[gl];
}

static int32_t box_cost_at(const Grid *g, int32_t cell)      /* despues de un Dijkstra */
{
    int32_t c = cell % g->cols - bx, r = cell / g->cols - by;
    if (c < 0 || r < 0 || c >= bw || r >= bh) return -1;
    return sc_cost[r * bw + c] == INT32_MAX ? -1 : sc_cost[r * bw + c];
}

/* ---- grafo de entradas ------------------------------------------------- */
static bool add_edge(ANode *n, int32_t to, int32_t cost, int32_t tag)
{
    if (n->ne == n->cap) {
        int32_t cap = n->cap ? n->cap * 2 : 8;
        Edge *e = realloc(n->e, (size_t)cap * sizeof *e);
        if (!e) return false;
        n->e = e; n->cap = cap;
    }
    n->e[n->ne++] = (Edge){ to, cost, tag };
    return true;
}

static int32_t remove_edges(ANode *n, int32_t tag)       /* devuelve cuantas saco */
{
    int32_t k = 0, out = 0;
    for (int32_t i = 0; i < n->ne; i++) {
        if (n->e[i].tag == tag) out++;
        else n->e[k++] = n->e[i];
    }
    n->ne = k;
    return out;
}

static int32_t node_for(const Grid *g, FwHpa *H, int32_t cell)   /* busca o crea; -1 sin memoria */
{
    if (H->node_at[cell]) return H->node_at[cell] - 1;
    int32_t id;
    if (H->free_ids.n) id = H->free_ids.v[--H->free_ids.n];
    else {
        id = H->top++;
        if (id == H->ncap) {
            int32_t cap = H->ncap ? H->ncap * 2 : 256;
            ANode *n = realloc(H->nodes, (size_t)cap * sizeof *n);
            if (!n) return -1;
            memset(n + H->ncap, 0, (size_t)(cap - H->ncap) * sizeof *n);
            H->nodes = n; H->ncap = cap;
        }
    }
    ANode *n = &H->nodes[id];
    n->used = true; n->cell = cell; n->cluster = cluster_of(g, H, cell); n->refs = 0; n->ne = 0;
    H->node_at[cell] = id + 1;
    list_push(&H->cl[n->cluster], id);
    return id;
}

static void drop_node(FwHpa *H, int32_t id)
{
    ANode *n = &H->nodes[id];
    H->node_at[n->cell] = 0;
    list_remove(&H->cl[n->cluster], id);
    n->used = false; n->ne = 0;
    list_push(&H->free_ids, id);
}

/* Vecinos de un bloque que tienen borde "propio" (para no contarlos dos veces) */
static const int32_t k_slot_dx[4] = { 1, 0, 1, -1 }, k_slot_dy[4] = { 0, 1, 1, 1 };

static int32_t slot_neighbor(const FwHpa *H, int32_t k, int32_t s)
{
    int32_t cx = k % H->ccols + k_slot_dx[s], cy = k / H->ccols + k_slot_dy[s];
    return cx < 0 || cy < 0 || cx >= H->ccols || cy >= H->crows ? -1 : cy * H->ccols + cx;
}

/* Rehace las entradas del borde entre k y su vecino del slot s */
static void build_border(const Grid *g, FwHpa *H, int32_t k, int32_t s)
{
    int32_t k2 = slot_neighbor(H, k, s), tag = 4 * k + s;
    if (k2 < 0) return;
    for (int32_t pass = 0; pass < 2; pass++) {         /* sacar las viejas */
        IntList *l = &H->cl[pass ? k2 : k];
        for (int32_t i = 0; i < l->n; i++) H->nodes[l->v[i]].refs -= remove_edges(&H->nodes[l->v[i]], tag);
    }
    int32_t x0, y0, w, h;
    cluster_box(g, H, k, &x0, &y0, &w, &h);
    const int32_t dirs = g->shape->directions(H->diag);
    /* pares (a en k, b en k2) ordenados por posicion sobre el borde */
    int32_t pa[512], pb[512], pd[512], pos[512], n = 0;
    for (int32_t r = y0; r < y0 + h; r++)
        for (int32_t c = x0; c < x0 + w; c++) {
            if (c != x0 && c != x0 + w - 1 && r != y0 && r != y0 + h - 1) continue;   /* solo el contorno */
            if (!wcost(g, H, r * g->cols + c)) continue;
            for (int32_t d = 0; d < dirs && n < 512; d++) {
                int32_t nc, nr;
                if (!can_step(g, H, c, r, d, &nc, &nr) || cluster_of(g, H, nr * g->cols + nc) != k2) continue;
                pa[n] = r * g->cols + c; pb[n] = nr * g->cols + nc; pd[n] = d;
                pos[n] = s == 0 ? r : s == 1 ? c : r * 2 + c;
                n++;
                break;                                   /* un par por casilla alcanza */
            }
        }
    /* tramos de posiciones seguidas: el medio, o las dos puntas si es largo */
    for (int32_t i = 0; i < n;) {
        int32_t j = i;
        while (j + 1 < n && pos[j + 1] - pos[j] == 1) j++;
        int32_t pick[2] = { (i + j) / 2, -1 };
        if (j - i + 1 >= 6) { pick[0] = i; pick[1] = j; }
        for (int32_t t = 0; t < 2 && pick[t] >= 0; t++) {
            int32_t p = pick[t];
            int32_t a = node_for(g, H, pa[p]), b = node_for(g, H, pb[p]);
            if (a < 0 || b < 0) return;
            int32_t step = g->shape->step_cost(pd[p]);
            add_edge(&H->nodes[a], b, step * wcost(g, H, pb[p]), tag); H->nodes[a].refs++;
            add_edge(&H->nodes[b], a, step * wcost(g, H, pa[p]), tag); H->nodes[b].refs++;
        }
        i = j + 1;
    }
}

/* Costos entre entradas del mismo bloque */
static void build_inside(const Grid *g, FwHpa *H, int32_t k)
{
    IntList *l = &H->cl[k];
    for (int32_t i = 0; i < l->n; i++) remove_edges(&H->nodes[l->v[i]], -1);
    int32_t x0, y0, w, h;
    cluster_box(g, H, k, &x0, &y0, &w, &h);
    for (int32_t i = 0; i < l->n; i++) {
        ANode *a = &H->nodes[l->v[i]];
        if (box_search(g, H, a->cell, -1, x0, y0, w, h) < 0) continue;
        for (int32_t j = 0; j < l->n; j++) {
            if (i == j) continue;
            int32_t c = box_cost_at(g, H->nodes[l->v[j]].cell);
            if (c >= 0) add_edge(a, l->v[j], c, -1);
        }
    }
}

static uint32_t cluster_hash(const Grid *g, const FwHpa *H, int32_t k)
{
    int32_t x0, y0, w, h;
    cluster_box(g, H, k, &x0, &y0, &w, &h);
    uint32_t hash = 2166136261u;
    for (int32_t r = y0; r < y0 + h; r++)
        for (int32_t c = x0; c < x0 + w; c++) { hash ^= (uint32_t)wcost(g, H, r * g->cols + c); hash *= 16777619u; }
    return hash;
}

/* Rehace lo que cambio desde la ultima vez (todo, la primera) */
static bool refresh(const Grid *g, FwHpa *H, bool all)
{
    uint8_t *dirty = calloc((size_t)H->nclusters, 1), *touched = calloc((size_t)H->nclusters, 1);
    if (!dirty || !touched) { free(dirty); free(touched); return false; }
    bool any = false;
    for (int32_t k = 0; k < H->nclusters; k++) {
        uint32_t hs = cluster_hash(g, H, k);
        if (all || hs != H->hash[k]) { dirty[k] = 1; any = true; }
        H->hash[k] = hs;
    }
    if (any) {
        for (int32_t k = 0; k < H->nclusters; k++)
            for (int32_t s = 0; s < 4; s++) {
                int32_t k2 = slot_neighbor(H, k, s);
                if (k2 < 0 || (!dirty[k] && !dirty[k2])) continue;
                build_border(g, H, k, s);
                touched[k] = touched[k2] = 1;
            }
        for (int32_t k = 0; k < H->nclusters; k++) {
            if (!touched[k] && !dirty[k]) continue;
            IntList *l = &H->cl[k];
            for (int32_t i = 0; i < l->n; i++) remove_edges(&H->nodes[l->v[i]], -1);
            for (int32_t i = l->n - 1; i >= 0; i--) if (H->nodes[l->v[i]].refs <= 0) drop_node(H, l->v[i]);
            H->ready[k] = 0;                         /* los costos internos, recien cuando se usen */
        }
    }
    free(dirty); free(touched);
    H->version = g->version;
    return true;
}

void fw__hpa_free(FwHpa *H)
{
    if (!H) return;
    for (int32_t i = 0; i < H->ncap; i++) free(H->nodes[i].e);
    for (int32_t k = 0; k < H->nclusters; k++) free(H->cl[k].v);
    free(H->nodes); free(H->cl); free(H->hash); free(H->node_at); free(H->free_ids.v); free(H->ready);
    free(H);
}

static FwHpa *hpa_create(const Grid *g, const char *walkable, bool diag, int32_t size)
{
    FwHpa *H = calloc(1, sizeof *H);
    if (!H) return NULL;
    H->size = size; H->diag = diag;
    snprintf(H->walk_chars, sizeof H->walk_chars, "%s", walkable);
    H->minc = 1000;
    for (const unsigned char *p = (const unsigned char *)walkable; *p; p++) {
        H->walk[*p] = 1;
        if (fw__grid_cost(g, *p) < H->minc) H->minc = fw__grid_cost(g, *p);
    }
    H->ccols = (g->cols + size - 1) / size; H->crows = (g->rows + size - 1) / size;
    H->nclusters = H->ccols * H->crows;
    H->hash = calloc((size_t)H->nclusters, sizeof *H->hash);
    H->cl = calloc((size_t)H->nclusters, sizeof *H->cl);
    H->node_at = calloc((size_t)g->cols * (size_t)g->rows, sizeof *H->node_at);
    H->ready = calloc((size_t)H->nclusters, 1);
    if (!H->hash || !H->cl || !H->node_at || !H->ready || !refresh(g, H, true)) { fw__hpa_free(H); return NULL; }
    return H;
}

/* ---- busqueda ----------------------------------------------------------- */
static int32_t *a_cost, *a_from, a_cap;
static int32_t *g_cost_to_goal;
static int32_t *out_path, out_cap;              /* pares col,fila */

static bool out_push(int32_t *len, int32_t cell, int32_t cols)
{
    if (2 * (*len + 1) > out_cap) {
        int32_t cap = out_cap ? out_cap * 2 : 256;
        while (cap < 2 * (*len + 1)) cap *= 2;
        int32_t *n = realloc(out_path, (size_t)cap * sizeof *n);
        if (!n) return false;
        out_path = n; out_cap = cap;
    }
    out_path[2 * *len] = cell % cols; out_path[2 * *len + 1] = cell / cols;
    (*len)++;
    return true;
}

static int32_t search(const Grid *g, FwHpa *H, int32_t start, int32_t goal, bool diag, int32_t *cost10);

/* Deja H al dia con el mapa y los parametros (NULL si no hay memoria) */
static FwHpa *ensure(Grid *g, const char *walkable, bool diag)
{
    FwHpa *H = g->hpa;
    const int32_t size = g->cluster_size ? g->cluster_size : 16;
    if (H && (H->diag != diag || strcmp(H->walk_chars, walkable) != 0 || H->size != size)) {
        fw__hpa_free(H); H = g->hpa = NULL;                 /* otros parametros: de cero */
    }
    if (!H) {
        H = g->hpa = hpa_create(g, walkable, diag, size);
        if (H) H->version = g->version;
    } else if (H->version != g->version) {
        H->minc = 1000;
        for (int32_t v = 1; v < 256; v++) if (H->walk[v] && fw__grid_cost(g, v) < H->minc) H->minc = fw__grid_cost(g, v);
        if (!refresh(g, H, false)) return NULL;
    }
    return H;
}

bool fw__hpa_prepare(Grid *g, const char *walkable, bool diag)
{
    FwHpa *H = ensure(g, walkable, diag);
    if (!H) return false;
    for (int32_t k = 0; k < H->nclusters; k++)
        if (!H->ready[k]) { build_inside(g, H, k); H->ready[k] = 1; }
    return true;
}

int32_t fw__hpa_find(Grid *g, int32_t start, int32_t goal, const char *walkable, bool diag,
                     const int32_t **path, int32_t *cost10)
{
    *path = NULL; *cost10 = 0;
    FwHpa *H = ensure(g, walkable, diag);
    if (!H) return -1;
    if (wcost(g, H, start)) {
        int32_t n = search(g, H, start, goal, diag, cost10);
        if (n > 0) *path = out_path;
        return n;
    }
    /* Parado en algo no pisable (como en fw_grid_find_path, se puede salir):
     * probar cada primer paso y quedarse con el mas barato. */
    int32_t *best = NULL, best_n = 0, best_cost = INT32_MAX;
    const int32_t dirs = g->shape->directions(diag);
    for (int32_t d = 0; d < dirs; d++) {
        int32_t nc, nr, c10;
        if (!can_step(g, H, start % g->cols, start / g->cols, d, &nc, &nr)) continue;
        int32_t first = nr * g->cols + nc, step = g->shape->step_cost(d) * wcost(g, H, first);
        int32_t n = first == goal ? 0 : search(g, H, first, goal, diag, &c10);
        if (n < 0) { free(best); return -1; }
        if (first != goal && n == 0) continue;
        if (first == goal) c10 = 0;
        if (step + c10 >= best_cost) continue;
        int32_t *b = realloc(best, (size_t)(n + 1) * 2 * sizeof *b);
        if (!b) { free(best); return -1; }
        best = b; best_n = n + 1; best_cost = step + c10;
        best[0] = nc; best[1] = nr;
        if (n) memcpy(best + 2, out_path, (size_t)n * 2 * sizeof *best);
    }
    if (!best) return 0;
    int32_t len = 0;
    for (int32_t i = 0; i < best_n; i++) if (!out_push(&len, best[2 * i + 1] * g->cols + best[2 * i], g->cols)) { free(best); return -1; }
    free(best);
    *path = out_path; *cost10 = best_cost;
    return len;
}

/* Inicio pisable: A* sobre el grafo de entradas + detalle de cada tramo */
static int32_t search(const Grid *g, FwHpa *H, int32_t start, int32_t goal, bool diag, int32_t *cost10)
{
    *cost10 = 0;
    /* Cerca (hasta 2 bloques): A* en el rectangulo que los contiene + un bloque
     * de margen. Mas preciso que pasar por las entradas, y igual de barato. */
    {
        int32_t sc = start % g->cols, sr = start / g->cols, gc = goal % g->cols, gr = goal / g->cols;
        if (g->shape->distance(sc, sr, gc, gr) <= 2 * H->size) {
            int32_t x0 = (sc < gc ? sc : gc) - H->size, y0 = (sr < gr ? sr : gr) - H->size;
            int32_t x1 = (sc > gc ? sc : gc) + H->size, y1 = (sr > gr ? sr : gr) + H->size;
            if (x0 < 0) x0 = 0;
            if (y0 < 0) y0 = 0;
            if (x1 >= g->cols) x1 = g->cols - 1;
            if (y1 >= g->rows) y1 = g->rows - 1;
            int32_t w = x1 - x0 + 1, c = box_search(g, H, start, goal, x0, y0, w, y1 - y0 + 1);
            if (c >= 0) {
                int32_t len = 0, steps = 0, gi = (gr - y0) * w + (gc - x0);
                for (int32_t i = gi; sc_from[i] >= 0; i = sc_from[i]) steps++;
                for (int32_t s = 0; s < steps; s++) if (!out_push(&len, 0, g->cols)) return -1;
                int32_t k = steps;
                for (int32_t i = gi; sc_from[i] >= 0; i = sc_from[i]) { k--; out_path[2 * k] = x0 + i % w; out_path[2 * k + 1] = y0 + i / w; }
                *cost10 = c;
                return len;
            }
        }
    }

    /* espacio: nodos del grafo + inicio (S) + destino (G) */
    const int32_t S = H->ncap, G = H->ncap + 1, N = H->ncap + 2;
    if (N > a_cap) {
        int32_t *a = realloc(a_cost, (size_t)N * sizeof *a), *b = a ? realloc(a_from, (size_t)N * sizeof *b) : NULL;
        if (a) a_cost = a;
        int32_t *c = b ? realloc(g_cost_to_goal, (size_t)N * sizeof *c) : NULL;
        if (b) a_from = b;
        if (!a || !b || !c) return -1;
        g_cost_to_goal = c; a_cap = N;
    }
    for (int32_t i = 0; i < N; i++) { a_cost[i] = INT32_MAX; a_from[i] = -1; g_cost_to_goal[i] = -1; }

    const int32_t ks = cluster_of(g, H, start), kg = cluster_of(g, H, goal);
    int32_t x0, y0, w, h;
    /* costo de cada entrada del bloque destino hasta el destino */
    cluster_box(g, H, kg, &x0, &y0, &w, &h);
    IntList *lg = &H->cl[kg];
    for (int32_t i = 0; i < lg->n; i++) g_cost_to_goal[lg->v[i]] = box_search(g, H, H->nodes[lg->v[i]].cell, goal, x0, y0, w, h);
    /* desde el inicio a las entradas de su bloque (y directo, si estan en el mismo) */
    cluster_box(g, H, ks, &x0, &y0, &w, &h);
    if (box_search(g, H, start, -1, x0, y0, w, h) < 0) return -1;
    IntList *ls = &H->cl[ks];
    int32_t *s_cost = malloc((size_t)(ls->n + 1) * sizeof *s_cost);
    if (!s_cost) return -1;
    for (int32_t i = 0; i < ls->n; i++) s_cost[i] = box_cost_at(g, H->nodes[ls->v[i]].cell);
    int32_t direct = ks == kg ? box_cost_at(g, goal) : -1;

    const FwGridShape *Sh = g->shape;
    const int32_t tc = goal % g->cols, tr = goal / g->cols;
    #define HEUR(cell) (Sh->estimate((cell) % g->cols, (cell) / g->cols, tc, tr, diag) * H->minc)
    /* A* sobre el grafo: la cola guarda f; los ids van de 0 a N-1 */
    hgraph.n = 0;
    a_cost[S] = 0;
    hp_push(&hgraph, HEUR(start), S);
    bool found = false;
    while (hgraph.n > 0) {
        HNode cur = hp_pop(&hgraph);
        int32_t u = cur.idx, ucell = u == S ? start : u == G ? goal : H->nodes[u].cell;
        if (cur.f - (u == G ? 0 : HEUR(ucell)) > a_cost[u]) continue;
        if (u == G) { found = true; break; }
        #define RELAX(v, vcell, c) do { int32_t nv_ = a_cost[u] + (c); \
            if (nv_ < a_cost[v]) { a_cost[v] = nv_; a_from[v] = u; hp_push(&hgraph, nv_ + ((v) == G ? 0 : HEUR(vcell)), (v)); } } while (0)
        if (u == S) {
            for (int32_t i = 0; i < ls->n; i++) if (s_cost[i] >= 0) RELAX(ls->v[i], H->nodes[ls->v[i]].cell, s_cost[i]);
            if (direct >= 0) RELAX(G, goal, direct);
            continue;
        }
        if (!H->ready[H->nodes[u].cluster]) { build_inside(g, H, H->nodes[u].cluster); H->ready[H->nodes[u].cluster] = 1; }
        ANode *n = &H->nodes[u];
        for (int32_t i = 0; i < n->ne; i++) RELAX(n->e[i].to, H->nodes[n->e[i].to].cell, n->e[i].cost);
        if (g_cost_to_goal[u] >= 0) RELAX(G, goal, g_cost_to_goal[u]);
        #undef RELAX
    }
    #undef HEUR
    free(s_cost);
    hgraph.n = 0;
    if (!found) return 0;

    /* secuencia de nodos (al reves) y detalle de cada tramo */
    int32_t seq_n = 0;
    for (int32_t v = G; v != -1; v = a_from[v]) seq_n++;
    int32_t *seq = malloc((size_t)seq_n * sizeof *seq);
    if (!seq) return -1;
    int32_t k = seq_n;
    for (int32_t v = G; v != -1; v = a_from[v]) seq[--k] = v;
    /* Detalle por ventanas: desde cada punto, A* directo hasta el nodo mas
     * lejano que entra en una ventana de 3x3 bloques. Corta los desvios por las
     * entradas y nunca sale mas caro (el camino por las entradas esta adentro). */
    int32_t len = 0, total = 0;
    for (int32_t i = 0; i < seq_n - 1;) {
        int32_t from_cell = seq[i] == S ? start : H->nodes[seq[i]].cell;
        int32_t cx0 = (from_cell % g->cols) / H->size, cx1 = cx0, cy0 = (from_cell / g->cols) / H->size, cy1 = cy0;
        int32_t j = i + 1, best = i + 1;
        int32_t bx0 = cx0, bx1 = cx1, by0 = cy0, by1 = cy1;
        for (; j < seq_n; j++) {
            int32_t cell = seq[j] == G ? goal : H->nodes[seq[j]].cell;
            int32_t cx = (cell % g->cols) / H->size, cy = (cell / g->cols) / H->size;
            int32_t nx0 = cx < cx0 ? cx : cx0, nx1 = cx > cx1 ? cx : cx1, ny0 = cy < cy0 ? cy : cy0, ny1 = cy > cy1 ? cy : cy1;
            if (nx1 - nx0 >= 3 || ny1 - ny0 >= 3) break;
            cx0 = nx0; cx1 = nx1; cy0 = ny0; cy1 = ny1;
            best = j; bx0 = cx0; bx1 = cx1; by0 = cy0; by1 = cy1;
        }
        int32_t to_cell = seq[best] == G ? goal : H->nodes[seq[best]].cell;
        int32_t x0 = bx0 * H->size, y0 = by0 * H->size;
        int32_t x1 = (bx1 + 1) * H->size, y1 = (by1 + 1) * H->size;
        if (x1 > g->cols) x1 = g->cols;
        if (y1 > g->rows) y1 = g->rows;
        int32_t w = x1 - x0, c = box_search(g, H, from_cell, to_cell, x0, y0, w, y1 - y0);
        if (c < 0) { free(seq); return -1; }                 /* no deberia pasar */
        int32_t steps = 0, ti = (to_cell / g->cols - y0) * w + (to_cell % g->cols - x0);
        for (int32_t q = ti; sc_from[q] >= 0; q = sc_from[q]) steps++;
        for (int32_t s = 0; s < steps; s++) if (!out_push(&len, 0, g->cols)) { free(seq); return -1; }
        int32_t k2 = len;
        for (int32_t q = ti; sc_from[q] >= 0; q = sc_from[q]) { k2--; out_path[2 * k2] = x0 + q % w; out_path[2 * k2 + 1] = y0 + q / w; }
        total += c;
        i = best;
    }
    free(seq);
    *cost10 = total;
    return len;
}

void fw__hpa_release_scratch(void)
{
    free(hbox.v); free(hgraph.v); memset(&hbox, 0, sizeof hbox); memset(&hgraph, 0, sizeof hgraph);
    free(sc_cost); free(sc_from); sc_cost = sc_from = NULL; sc_cap = 0;
    free(a_cost); free(a_from); free(g_cost_to_goal); a_cost = a_from = g_cost_to_goal = NULL; a_cap = 0;
    free(out_path); out_path = NULL; out_cap = 0;
}

int32_t fw__hpa_node_count(const Grid *g)
{
    if (!g->hpa) return 0;
    int32_t n = 0;
    for (int32_t i = 0; i < g->hpa->ncap; i++) n += g->hpa->nodes[i].used;
    return n;
}
