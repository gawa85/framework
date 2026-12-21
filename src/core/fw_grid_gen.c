/* fw_grid_gen.c - Generar mapas: terreno por ruido y cuevas por automata.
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
