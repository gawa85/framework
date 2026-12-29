/* fw_grid_gen.c - Generar mapas: terreno por ruido, cuevas por automata y
 * mazmorras de salas y pasillos.
 * Usa solo la forma del mapa (FwGridShape): sirve igual en cuadradas y hexagonos. */
#include "fw_grid_shape.h"
#include <stdlib.h>
#include <string.h>

static Grid *get(FwGrid h, const char *fn)
{
    Grid *g = fw__grid_peek(h);
    if (!g) fw__set_error("%s: mapa invalido (%u)", fn, (unsigned)h);
    return g;
}

typedef struct { float v; int32_t i; } Rank;
static int by_value(const void *a, const void *b)
{
    float x = ((const Rank *)a)->v, y = ((const Rank *)b)->v;
    return x < y ? -1 : x > y;
}

FW_API void FW_CALL fw_grid_generate(FwGrid grid, uint32_t seed, float scale, const char *chars)
{
    FW_CHECK_INIT_VOID();
    Grid *g = get(grid, "fw_grid_generate");
    if (!g) return;
    size_t nchars = chars ? strlen(chars) : 0;
    if (!nchars) { fw__set_error("fw_grid_generate: faltan los caracteres"); return; }
    if (scale <= 0) scale = 0.1f;
    int32_t n = g->cols * g->rows;
    Rank *rk = malloc((size_t)n * sizeof *rk);
    if (!rk) { fw__set_error("fw_grid_generate: sin memoria"); return; }
    fw_noise_seed(seed);
    float off = (float)(seed % 1000u) * 7.31f;               /* otra zona del ruido por semilla */
    for (int32_t i = 0; i < n; i++) {
        float x, y;
        g->shape->center(g, i % g->cols, i / g->cols, &x, &y);   /* en casillas: forma real */
        rk[i].v = fw_noise_fractal((x - g->ox) / g->cw * scale + off, (y - g->oy) / g->cw * scale + off, 4);
        rk[i].i = i;
    }
    /* Por orden: cada caracter ocupa la misma parte del mapa */
    qsort(rk, (size_t)n, sizeof *rk, by_value);
    for (int32_t k = 0; k < n; k++)
        g->cells[rk[k].i] = (unsigned char)chars[(size_t)k * nchars / (size_t)n];
    fw__grid_touch(g);
    free(rk);
}

FW_API void FW_CALL fw_grid_noise(FwGrid grid, uint32_t seed, float scale, const char *chars)
{
    FW_CHECK_INIT_VOID();
    Grid *g = get(grid, "fw_grid_noise");
    if (!g) return;
    size_t nchars = chars ? strlen(chars) : 0;
    if (!nchars) { fw__set_error("fw_grid_noise: faltan los caracteres"); return; }
    if (scale <= 0) scale = 0.1f;
    fw_noise_seed(seed);
    float off = (float)(seed % 1000u) * 7.31f;
    float cw = g->cw > 0 ? g->cw : 1, chh = g->ch > 0 ? g->ch : 1;
    for (int32_t r = 0; r < g->rows; r++)
        for (int32_t c = 0; c < g->cols; c++) {
            float wx = g->ox / cw + (float)c, wy = g->oy / chh + (float)r;   /* casilla en el mundo */
            float v = fw_noise_fractal(wx * scale + off, wy * scale + off, 4);
            v = (v - 0.5f) * 2.4f + 0.5f;                  /* el fractal se junta en el medio: estirar */
            int32_t k = (int32_t)(v * (float)nchars);
            if (k < 0) k = 0;
            if (k >= (int32_t)nchars) k = (int32_t)nchars - 1;
            g->cells[r * g->cols + c] = (unsigned char)chars[k];
        }
    fw__grid_touch(g);
}

FW_API void FW_CALL fw_grid_cave(FwGrid grid, uint32_t seed, float fill, const char *wall, const char *floor_, int32_t steps)
{
    FW_CHECK_INIT_VOID();
    Grid *g = get(grid, "fw_grid_cave");
    if (!g) return;
    if (!wall || !*wall || !floor_ || !*floor_) { fw__set_error("fw_grid_cave: faltan pared y piso"); return; }
    int32_t W = (unsigned char)wall[0], F = (unsigned char)floor_[0], n = g->cols * g->rows;
    uint8_t *a = malloc((size_t)n), *b = malloc((size_t)n);
    if (!a || !b) { free(a); free(b); fw__set_error("fw_grid_cave: sin memoria"); return; }
    uint32_t s = seed * 2654435761u + 1;
    for (int32_t i = 0; i < n; i++) {
        s = s * 1664525u + 1013904223u;
        int32_t c = i % g->cols, r = i / g->cols;
        bool borde = c == 0 || r == 0 || c == g->cols - 1 || r == g->rows - 1;
        a[i] = borde || (float)(s >> 8) / 16777216.0f < fill;
    }
    const int32_t dirs = g->shape->directions(true);         /* 8 en cuadradas, 6 en hexagonos */
    for (int32_t k = 0; k < steps; k++) {
        for (int32_t i = 0; i < n; i++) {
            int32_t c = i % g->cols, r = i / g->cols, walls = 0;
            for (int32_t d = 0; d < dirs; d++) {
                int32_t nc, nr;
                g->shape->neighbor(c, r, d, &nc, &nr);
                walls += !fw__grid_inside(g, nc, nr) || a[nr * g->cols + nc];
            }
            b[i] = walls * 2 > dirs ? 1 : walls * 2 < dirs ? 0 : a[i];   /* mayoria */
        }
        memcpy(a, b, (size_t)n);
    }
    for (int32_t i = 0; i < n; i++) g->cells[i] = a[i] ? W : F;
    fw__grid_touch(g);
    free(a); free(b);
}

/* ==== Mazmorras: salas unidas por pasillos ================================== *
 * 1. Salas rectangulares al azar, sin tocarse (queda pared entre ellas).
 * 2. Se ordenan en cadena: desde la mas cercana a la esquina (0,0), siempre
 *    a la mas cercana que falta. Asi la primera y la ultima quedan lejos
 *    (entrada y escalera).
 * 3. Un pasillo en L de cada sala a la siguiente, y algunos de mas (cada
 *    cuatro salas) para que haya vueltas y no sea un solo camino.
 * Los pasillos van por columnas y filas: en cualquier forma de casilla son
 * vecinos, asi que todo queda conectado. */
#define MAX_ROOMS 256
#define MAX_RESERVED 32
typedef struct { int32_t c, r, w, h, tag; } Room;   /* tag: numero de reserva, -1 = al azar */
static Room    g_rooms[MAX_ROOMS];
static int32_t g_nrooms;
static int32_t g_reserved_w[MAX_RESERVED], g_reserved_h[MAX_RESERVED];
static int32_t g_nreserved;
static int32_t g_corridor_width = 1;

static uint32_t rnd_next(uint32_t *s) { *s = *s * 1664525u + 1013904223u; return *s >> 8; }
static int32_t  rnd_range(uint32_t *s, int32_t lo, int32_t hi) { return lo + (int32_t)(rnd_next(s) % (uint32_t)(hi - lo + 1)); }

static void carve(Grid *g, int32_t c, int32_t r, int32_t F)
{
    if (c > 0 && r > 0 && c < g->cols - 1 && r < g->rows - 1) g->cells[r * g->cols + c] = F;   /* el borde queda pared */
}

/* un tramo de pasillo: con ancho > 1 se ensancha hacia abajo y a la derecha */
static void carve_wide(Grid *g, int32_t c, int32_t r, int32_t F)
{
    for (int32_t dr = 0; dr < g_corridor_width; dr++)
        for (int32_t dc = 0; dc < g_corridor_width; dc++) carve(g, c + dc, r + dr, F);
}

static void corridor(Grid *g, uint32_t *s, const Room *a, const Room *b, int32_t F)
{
    int32_t c0 = a->c + a->w / 2, r0 = a->r + a->h / 2, c1 = b->c + b->w / 2, r1 = b->r + b->h / 2;
    bool horizontal_first = rnd_next(s) & 1;
    int32_t codo_c = horizontal_first ? c1 : c0, codo_r = horizontal_first ? r0 : r1;
    for (int32_t c = c0; c != codo_c; c += c0 < codo_c ? 1 : -1) carve_wide(g, c, r0, F);
    for (int32_t r = r0; r != codo_r; r += r0 < codo_r ? 1 : -1) carve_wide(g, c0, r, F);
    carve_wide(g, codo_c, codo_r, F);
    for (int32_t c = codo_c; c != c1; c += codo_c < c1 ? 1 : -1) carve_wide(g, c, codo_r, F);
    for (int32_t r = codo_r; r != r1; r += codo_r < r1 ? 1 : -1) carve_wide(g, codo_c, r, F);
}

static int32_t room_gap(const Room *a, const Room *b)       /* distancia entre centros (manhattan) */
{
    int32_t dc = (a->c * 2 + a->w) - (b->c * 2 + b->w), dr = (a->r * 2 + a->h) - (b->r * 2 + b->h);
    return abs(dc) + abs(dr);
}

FW_API int32_t FW_CALL fw_grid_dungeon(FwGrid grid, uint32_t seed, int32_t rooms, int32_t min_size,
                                       int32_t max_size, const char *wall, const char *floor_)
{
    FW_CHECK_INIT(0);
    g_nrooms = 0;
    Grid *g = get(grid, "fw_grid_dungeon");
    if (!g) return 0;
    if (!wall || !*wall || !floor_ || !*floor_) { fw__set_error("fw_grid_dungeon: faltan pared y piso"); return 0; }
    if (rooms < 1 || rooms > MAX_ROOMS) { fw__set_error("fw_grid_dungeon: salas va de 1 a %d", MAX_ROOMS); return 0; }
    if (min_size < 2 || max_size < min_size) { fw__set_error("fw_grid_dungeon: tamano de sala invalido (%d a %d)", (int)min_size, (int)max_size); return 0; }
    if (min_size > g->cols - 2 || min_size > g->rows - 2) { fw__set_error("fw_grid_dungeon: el mapa es muy chico para salas de %d", (int)min_size); return 0; }
    int32_t W = (unsigned char)wall[0], F = (unsigned char)floor_[0];
    for (int32_t i = 0; i < g->cols * g->rows; i++) g->cells[i] = W;

    /* 1. salas: primero las reservadas (tamano fijo), despues las de al azar */
    uint32_t s = seed * 2654435761u + 7;
    Room found[MAX_ROOMS];
    int32_t n = 0;
    int32_t reservadas = g_nreserved;
    g_nreserved = 0;                                     /* valen para una sola mazmorra */
    for (int32_t intento = 0; intento < rooms * 60 && n < rooms; intento++) {
        Room a;
        int32_t cual = -1;                               /* la proxima reservada que falta */
        for (int32_t k = 0; k < reservadas && cual < 0; k++) {
            bool puesta = false;
            for (int32_t j = 0; j < n; j++) puesta = puesta || found[j].tag == k;
            if (!puesta && intento < (k + 1) * 200) cual = k;
        }
        if (cual >= 0) {
            a.w = g_reserved_w[cual];
            a.h = g_reserved_h[cual];
            if (a.w > g->cols - 2 || a.h > g->rows - 2) continue;
        } else {
            a.w = rnd_range(&s, min_size, max_size < g->cols - 2 ? max_size : g->cols - 2);
            a.h = rnd_range(&s, min_size, max_size < g->rows - 2 ? max_size : g->rows - 2);
        }
        a.tag = cual;
        a.c = rnd_range(&s, 1, g->cols - 1 - a.w);
        a.r = rnd_range(&s, 1, g->rows - 1 - a.h);
        bool libre = true;
        for (int32_t k = 0; k < n && libre; k++) {          /* con una pared de por medio */
            const Room *b = &found[k];
            libre = a.c > b->c + b->w || b->c > a.c + a.w || a.r > b->r + b->h || b->r > a.r + a.h;
        }
        if (libre) found[n++] = a;
    }

    /* 2. en cadena, desde la mas cercana a la esquina */
    int32_t first = 0;
    for (int32_t k = 1; k < n; k++)
        if (found[k].c + found[k].r < found[first].c + found[first].r) first = k;
    bool used[MAX_ROOMS] = { false };
    g_rooms[0] = found[first];
    used[first] = true;
    for (int32_t i = 1; i < n; i++) {
        int32_t best = -1;
        for (int32_t k = 0; k < n; k++)
            if (!used[k] && (best < 0 || room_gap(&g_rooms[i - 1], &found[k]) < room_gap(&g_rooms[i - 1], &found[best]))) best = k;
        g_rooms[i] = found[best];
        used[best] = true;
    }
    g_nrooms = n;

    /* 3. salas y pasillos */
    for (int32_t i = 0; i < n; i++)
        for (int32_t r = g_rooms[i].r; r < g_rooms[i].r + g_rooms[i].h; r++)
            for (int32_t c = g_rooms[i].c; c < g_rooms[i].c + g_rooms[i].w; c++) carve(g, c, r, F);
    for (int32_t i = 0; i + 1 < n; i++) corridor(g, &s, &g_rooms[i], &g_rooms[i + 1], F);
    for (int32_t i = 0; i + 2 < n; i += 4) corridor(g, &s, &g_rooms[i], &g_rooms[i + 2], F);   /* vueltas */
    fw__grid_touch(g);
    return n;
}

FW_API int32_t FW_CALL fw_dungeon_reserve(int32_t cols, int32_t rows)
{
    FW_CHECK_INIT(-1);
    if (cols < 2 || rows < 2) { fw__set_error("fw_dungeon_reserve: sala muy chica (%dx%d)", (int)cols, (int)rows); return -1; }
    if (g_nreserved >= MAX_RESERVED) { fw__set_error("fw_dungeon_reserve: hasta %d salas reservadas", MAX_RESERVED); return -1; }
    g_reserved_w[g_nreserved] = cols;
    g_reserved_h[g_nreserved] = rows;
    return g_nreserved++;
}

FW_API void FW_CALL fw_dungeon_set_corridor_width(int32_t cells)
{
    FW_CHECK_INIT_VOID();
    g_corridor_width = cells < 1 ? 1 : (cells > 4 ? 4 : cells);
}

FW_API FwBool FW_CALL fw_grid_stamp(FwGrid grid, FwGrid piece, int32_t col, int32_t row, const char *skip)
{
    FW_CHECK_INIT(FW_FALSE);
    Grid *g = get(grid, "fw_grid_stamp");
    Grid *p = get(piece, "fw_grid_stamp");
    if (!g || !p) return FW_FALSE;
    for (int32_t r = 0; r < p->rows; r++)
        for (int32_t c = 0; c < p->cols; c++) {
            int32_t gc = col + c, gr = row + r;
            if (gc < 0 || gr < 0 || gc >= g->cols || gr >= g->rows) continue;
            int32_t v = p->cells[r * p->cols + c];
            if (skip && v > 0 && v < 256 && strchr(skip, v)) continue;
            g->cells[gr * g->cols + gc] = v;
        }
    fw__grid_touch(g);
    return FW_TRUE;
}

static const Room *room(int32_t i) { return i >= 0 && i < g_nrooms ? &g_rooms[i] : NULL; }
FW_API int32_t FW_CALL fw_room_count(void)       { return g_nrooms; }
FW_API int32_t FW_CALL fw_room_col(int32_t i)    { const Room *a = room(i); return a ? a->c : -1; }
FW_API int32_t FW_CALL fw_room_row(int32_t i)    { const Room *a = room(i); return a ? a->r : -1; }
FW_API int32_t FW_CALL fw_room_cols(int32_t i)   { const Room *a = room(i); return a ? a->w : 0; }
FW_API int32_t FW_CALL fw_room_rows(int32_t i)   { const Room *a = room(i); return a ? a->h : 0; }
FW_API int32_t FW_CALL fw_room_center_col(int32_t i) { const Room *a = room(i); return a ? a->c + a->w / 2 : -1; }
FW_API int32_t FW_CALL fw_room_center_row(int32_t i) { const Room *a = room(i); return a ? a->r + a->h / 2 : -1; }
FW_API int32_t FW_CALL fw_room_reserved(int32_t i)   { const Room *a = room(i); return a ? a->tag : -1; }
FW_API int32_t FW_CALL fw_room_find_reserved(int32_t number)
{
    for (int32_t i = 0; i < g_nrooms; i++) if (g_rooms[i].tag == number && number >= 0) return i;
    return -1;
}
