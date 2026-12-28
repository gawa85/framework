/* fw_procgen.c - Azar por semilla (FwRng), Poisson, biomas, WFC simple y
 * nombres por Markov. Todo sale de un xorshift32: la misma semilla da lo
 * mismo en C, Python y Pascal (las cuentas las hace siempre esta DLL). */
#include "fw_internal.h"
#include "fw_grid_shape.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint32_t state; uint32_t handle; } Rng;

static FwPool g_rngs, g_names;

/* ---- azar ------------------------------------------------------------------ */
static uint32_t xs(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *s = x;
}

static Rng *rng_get(FwRng h) { return h ? fw__pool_get(&g_rngs, h) : NULL; }

/* rng 0 (o invalido) = el azar global de fw_random */
static uint32_t next_u32(FwRng h)
{
    Rng *r = rng_get(h);
    if (r) return xs(&r->state);
    return (uint32_t)fw_random_int(INT32_MIN, INT32_MAX);
}

static int32_t range_int(FwRng h, int32_t min, int32_t max)
{
    if (max < min) { int32_t t = min; min = max; max = t; }
    uint64_t span = (uint64_t)((int64_t)max - (int64_t)min) + 1u;
    return (int32_t)((int64_t)min + (int64_t)(next_u32(h) % span));
}

static float unit(FwRng h) { return (float)(next_u32(h) >> 8) / 16777216.0f; }      /* 0..1 sin el 1 */

FW_API FwRng FW_CALL fw_rng_create(uint32_t seed)
{
    FW_CHECK_INIT(0);
    Rng *r = calloc(1, sizeof *r);
    if (!r) return 0;
    r->state = seed ? seed : 0x9E3779B9u;
    r->handle = fw__pool_add(&g_rngs, r);
    if (!r->handle) { free(r); return 0; }
    return r->handle;
}

FW_API void FW_CALL fw_rng_free(FwRng h) { FW_CHECK_INIT_VOID(); free(fw__pool_remove(&g_rngs, h)); }

FW_API void FW_CALL fw_rng_seed(FwRng h, uint32_t seed)
{
    FW_CHECK_INIT_VOID();
    Rng *r = rng_get(h);
    if (!r) { fw__set_error("fw_rng_seed: azar invalido (%u)", (unsigned)h); return; }
    r->state = seed ? seed : 0x9E3779B9u;
}

FW_API uint32_t FW_CALL fw_rng_state(FwRng h) { FW_CHECK_INIT(0); Rng *r = rng_get(h); return r ? r->state : fw_random_state(); }
FW_API int32_t  FW_CALL fw_rng_int(FwRng h, int32_t min, int32_t max) { FW_CHECK_INIT(0); return range_int(h, min, max); }
FW_API float    FW_CALL fw_rng_float(FwRng h, float min, float max) { FW_CHECK_INIT(0); return min + (max - min) * unit(h); }

FW_API int32_t FW_CALL fw_rng_pick(FwRng h, const char *weights)
{
    FW_CHECK_INIT(0);
    int32_t w[64], n = 0;
    int64_t total = 0;
    for (const char *p = weights ? weights : ""; *p && n < 64; ) {
        w[n] = (int32_t)strtol(p, (char **)&p, 10);
        if (w[n] < 0) w[n] = 0;
        total += w[n++];
        while (*p && *p != ',') p++;
        if (*p == ',') p++;
    }
    if (total <= 0) return 0;
    int64_t r = range_int(h, 0, (int32_t)(total - 1));
    for (int32_t i = 0; i < n; i++) { if (r < w[i]) return i; r -= w[i]; }
    return n - 1;
}

FW_API uint32_t FW_CALL fw_seed_text(const char *text)
{
    uint32_t h = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)(text ? text : ""); *p; p++) { h ^= *p; h *= 16777619u; }
    return h ? h : 1;
}

FW_API uint32_t FW_CALL fw_seed_mix(uint32_t seed, int32_t a, int32_t b)
{
    uint32_t x = seed ^ ((uint32_t)a * 0x9E3779B1u) ^ ((uint32_t)b * 0x85EBCA77u);
    x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16;
    return x ? x : 1;
}

/* ---- puntos repartidos (Bridson) -------------------------------------------- */
#define MAX_POINTS 4096
static float g_px[MAX_POINTS], g_py[MAX_POINTS];
static int32_t g_np;

typedef bool (*Accept)(float x, float y, void *ud);

static int32_t poisson(FwRng rng, float x0, float y0, float w, float h, float r, int32_t max_points,
                       Accept ok, void *ud, float first_x, float first_y)
{
    g_np = 0;
    if (w <= 0 || h <= 0 || r <= 0 || max_points <= 0) return 0;
    if (max_points > MAX_POINTS) max_points = MAX_POINTS;
    float cell = r / 1.41421356f;
    int32_t gw = (int32_t)ceilf(w / cell), gh = (int32_t)ceilf(h / cell);
    if ((int64_t)gw * gh > 4000000) { fw__set_error("fw_scatter: min_dist muy chica para el area"); return 0; }
    int32_t *gridp = malloc((size_t)gw * gh * sizeof *gridp), *active = malloc((size_t)max_points * sizeof *active);
    if (!gridp || !active) { free(gridp); free(active); return 0; }
    for (int32_t i = 0; i < gw * gh; i++) gridp[i] = -1;
    int32_t nact = 0;
    #define ADD(px, py) do { g_px[g_np] = (px); g_py[g_np] = (py); \
        gridp[(int32_t)(((py) - y0) / cell) * gw + (int32_t)(((px) - x0) / cell)] = g_np; active[nact++] = g_np; g_np++; } while (0)
    ADD(first_x, first_y);
    while (nact > 0 && g_np < max_points) {
        int32_t ai = range_int(rng, 0, nact - 1), p = active[ai];
        bool found = false;
        for (int32_t k = 0; k < 30 && !found; k++) {
            float ang = unit(rng) * 6.28318531f, rad = r * (1 + unit(rng));
            float cx = g_px[p] + cosf(ang) * rad, cy = g_py[p] + sinf(ang) * rad;
            if (cx < x0 || cy < y0 || cx >= x0 + w || cy >= y0 + h) continue;
            if (ok && !ok(cx, cy, ud)) continue;
            int32_t gx = (int32_t)((cx - x0) / cell), gy = (int32_t)((cy - y0) / cell);
            bool near = false;
            for (int32_t yy = gy - 2; yy <= gy + 2 && !near; yy++)
                for (int32_t xx = gx - 2; xx <= gx + 2 && !near; xx++) {
                    if (xx < 0 || yy < 0 || xx >= gw || yy >= gh) continue;
                    int32_t q = gridp[yy * gw + xx];
                    if (q >= 0) { float dx = g_px[q] - cx, dy = g_py[q] - cy; near = dx * dx + dy * dy < r * r; }
                }
            if (!near) { ADD(cx, cy); found = true; }
        }
        if (!found) active[ai] = active[--nact];
    }
    #undef ADD
    free(gridp); free(active);
    return g_np;
}

FW_API int32_t FW_CALL fw_scatter(FwRng rng, float x, float y, float w, float h, float min_dist, int32_t max_points)
{
    FW_CHECK_INIT(0);
    float fx = x + unit(rng) * w, fy = y + unit(rng) * h;
    return poisson(rng, x, y, w, h, min_dist, max_points, NULL, NULL, fx, fy);
}

typedef struct { Grid *g; const char *chars; } GridOk;
static bool grid_ok(float x, float y, void *ud)
{
    GridOk *o = ud;
    int32_t c = (int32_t)x, r = (int32_t)y;
    return c >= 0 && r >= 0 && c < o->g->cols && r < o->g->rows && fw__grid_in_chars(o->g->cells[r * o->g->cols + c], o->chars);
}

FW_API int32_t FW_CALL fw_scatter_grid(FwGrid grid, FwRng rng, const char *chars, float min_cells, int32_t max_points)
{
    FW_CHECK_INIT(0);
    g_np = 0;
    Grid *g = fw__grid_peek(grid);
    if (!g) { fw__set_error("fw_scatter_grid: mapa invalido (%u)", (unsigned)grid); return 0; }
    if (!chars || !*chars) { fw__set_error("fw_scatter_grid: faltan los caracteres"); return 0; }
    int32_t n = g->cols * g->rows, valid = 0;
    for (int32_t i = 0; i < n; i++) valid += fw__grid_in_chars(g->cells[i], chars);
    if (!valid) return 0;
    int32_t pick = range_int(rng, 0, valid - 1), first = 0;
    for (int32_t i = 0; i < n; i++) if (fw__grid_in_chars(g->cells[i], chars) && pick-- == 0) { first = i; break; }
    GridOk o = { g, chars };
    int32_t got = poisson(rng, 0, 0, (float)g->cols, (float)g->rows, min_cells < 1 ? 1 : min_cells, max_points,
                          grid_ok, &o, (float)(first % g->cols) + 0.5f, (float)(first / g->cols) + 0.5f);
    for (int32_t i = 0; i < got; i++) { g_px[i] = floorf(g_px[i]); g_py[i] = floorf(g_py[i]); }
    return got;
}

FW_API float FW_CALL fw_scatter_x(int32_t i) { FW_CHECK_INIT(0); return i >= 0 && i < g_np ? g_px[i] : 0; }
FW_API float FW_CALL fw_scatter_y(int32_t i) { FW_CHECK_INIT(0); return i >= 0 && i < g_np ? g_py[i] : 0; }

/* ---- biomas ------------------------------------------------------------------- */
typedef struct { float v; int32_t i; } Rank;
static int by_value(const void *a, const void *b)
{
    float x = ((const Rank *)a)->v, y = ((const Rank *)b)->v;
    int32_t ia = ((const Rank *)a)->i, ib = ((const Rank *)b)->i;
    return x < y ? -1 : x > y ? 1 : (ia > ib) - (ia < ib);              /* empate: por lugar (estable) */
}

/* puesto de cada casilla (0..n-1) segun su valor: asi cada parte de la tabla ocupa lo mismo */
static bool ranks(Rank *rk, int32_t n, int32_t *out)
{
    qsort(rk, (size_t)n, sizeof *rk, by_value);
    for (int32_t k = 0; k < n; k++) out[rk[k].i] = k;
    return true;
}

FW_API void FW_CALL fw_grid_biomes(FwGrid grid, uint32_t seed, float scale, float island, const char *table)
{
    FW_CHECK_INIT_VOID();
    Grid *g = fw__grid_peek(grid);
    if (!g) { fw__set_error("fw_grid_biomes: mapa invalido (%u)", (unsigned)grid); return; }
    const char *rows[32];
    int32_t lens[32], nrows = 0;
    for (const char *p = table ? table : ""; *p && nrows < 32; ) {
        const char *e = strchr(p, '|');
        int32_t len = e ? (int32_t)(e - p) : (int32_t)strlen(p);
        if (len > 0) { rows[nrows] = p; lens[nrows++] = len; }
        p += len + (e ? 1 : 0);
    }
    if (!nrows) { fw__set_error("fw_grid_biomes: la tabla esta vacia"); return; }
    if (scale <= 0) scale = 0.08f;
    int32_t n = g->cols * g->rows;
    Rank *rk = malloc((size_t)n * sizeof *rk);
    int32_t *hr = malloc((size_t)n * sizeof *hr), *mr = malloc((size_t)n * sizeof *mr);
    if (!rk || !hr || !mr) { free(rk); free(hr); free(mr); fw__set_error("fw_grid_biomes: sin memoria"); return; }
    float off = (float)(seed % 1000u) * 7.31f;
    fw_noise_seed(seed);
    for (int32_t i = 0; i < n; i++) {
        int32_t c = i % g->cols, r = i / g->cols;
        float v = fw_noise_fractal(c * scale + off, r * scale + off, 5);
        if (island > 0) {
            float dx = (c + 0.5f) / g->cols * 2 - 1, dy = (r + 0.5f) / g->rows * 2 - 1;
            v -= island * (dx * dx + dy * dy) * 0.5f;
        }
        rk[i].v = v; rk[i].i = i;
    }
    ranks(rk, n, hr);
    fw_noise_seed(seed ^ 0x5bd1e995u);
    for (int32_t i = 0; i < n; i++) {
        int32_t c = i % g->cols, r = i / g->cols;
        rk[i].v = fw_noise_fractal(c * scale * 1.3f + off + 91.7f, r * scale * 1.3f + off + 13.1f, 3);
        rk[i].i = i;
    }
    ranks(rk, n, mr);
    for (int32_t i = 0; i < n; i++) {
        int32_t row = (int32_t)((int64_t)hr[i] * nrows / n);
        int32_t col = (int32_t)((int64_t)mr[i] * lens[row] / n);
        g->cells[i] = (unsigned char)rows[row][col];
    }
    fw__grid_touch(g);
    free(rk); free(hr); free(mr);
}

/* ---- copiar el estilo (WFC por bloques de 2x2) --------------------------------
 * De la muestra salen todos sus bloques de 2x2 (patrones). En la salida se
 * pone un patron en cada casilla (su esquina de arriba a la izquierda) y dos
 * vecinos tienen que coincidir en lo que se pisan. Se elige siempre la
 * casilla con menos opciones, se decide al azar (con el peso de cuantas veces
 * aparece en la muestra) y se propaga; si algo queda sin opciones, se vuelve
 * a empezar con otro azar. */
#define MAXP  512
static int32_t popc(uint64_t v) { int32_t n = 0; while (v) { v &= v - 1; n++; } return n; }
#define WORDS (MAXP / 64)

typedef struct { int32_t v[4]; } Pat;                 /* arriba-izq, arriba-der, abajo-izq, abajo-der */
typedef struct { uint64_t w[WORDS]; } Set;

static int32_t set_count(const Set *s, int32_t words) { int32_t n = 0; for (int32_t i = 0; i < words; i++) n += popc(s->w[i]); return n; }

FW_API FwBool FW_CALL fw_grid_synthesize(FwGrid grid, FwGrid sample, uint32_t seed, int32_t free_value)
{
    FW_CHECK_INIT(FW_FALSE);
    Grid *g = fw__grid_peek(grid), *s = fw__grid_peek(sample);
    if (!g || !s) { fw__set_error("fw_grid_synthesize: mapa o muestra invalidos"); return FW_FALSE; }
    if (g->cols < 2 || g->rows < 2 || s->cols < 2 || s->rows < 2) { fw__set_error("fw_grid_synthesize: hace falta al menos 2x2"); return FW_FALSE; }
    Pat *pat = malloc(MAXP * sizeof *pat);
    double *weight = calloc(MAXP, sizeof *weight);
    Set *comp = malloc((size_t)4 * MAXP * sizeof *comp);     /* comp[d * MAXP + a]: los b que van en la direccion d */
    if (!pat || !weight || !comp) { free(pat); free(weight); free(comp); return FW_FALSE; }
    int32_t np = 0;
    for (int32_t r = 0; r + 1 < s->rows; r++)
        for (int32_t c = 0; c + 1 < s->cols; c++) {
            Pat p = { { s->cells[r * s->cols + c], s->cells[r * s->cols + c + 1],
                        s->cells[(r + 1) * s->cols + c], s->cells[(r + 1) * s->cols + c + 1] } };
            if (p.v[0] == free_value || p.v[1] == free_value || p.v[2] == free_value || p.v[3] == free_value) continue;
            int32_t k = 0;
            while (k < np && memcmp(&pat[k], &p, sizeof p) != 0) k++;
            if (k == np) {
                if (np == MAXP) continue;
                pat[np++] = p;
            }
            weight[k] += 1;
        }
    if (!np) { free(pat); free(weight); free(comp); fw__set_error("fw_grid_synthesize: la muestra esta vacia"); return FW_FALSE; }
    int32_t words = (np + 63) / 64;
    memset(comp, 0, (size_t)4 * MAXP * sizeof *comp);
    /* d: 0 derecha, 1 abajo, 2 izquierda, 3 arriba */
    for (int32_t a = 0; a < np; a++)
        for (int32_t b = 0; b < np; b++) {
            const int32_t *A = pat[a].v, *B = pat[b].v;
            if (A[1] == B[0] && A[3] == B[2]) { comp[0 * MAXP + a].w[b / 64] |= (uint64_t)1 << (b % 64); comp[2 * MAXP + b].w[a / 64] |= (uint64_t)1 << (a % 64); }
            if (A[2] == B[0] && A[3] == B[1]) { comp[1 * MAXP + a].w[b / 64] |= (uint64_t)1 << (b % 64); comp[3 * MAXP + b].w[a / 64] |= (uint64_t)1 << (a % 64); }
        }
    static const int32_t DC[4] = { 1, 0, -1, 0 }, DR[4] = { 0, 1, 0, -1 };
    int32_t W = g->cols - 1, H = g->rows - 1, n = W * H;       /* lugares de patrones */
    Set *m = malloc((size_t)n * sizeof *m);
    int32_t *stack = malloc((size_t)n * 8 * sizeof *stack);
    uint8_t *queued = malloc((size_t)n);
    if (!m || !stack || !queued) { free(pat); free(weight); free(comp); free(m); free(stack); free(queued); return FW_FALSE; }
    bool done = false;
    for (int32_t attempt = 0; attempt < 16 && !done; attempt++) {
        uint32_t st = fw_seed_mix(seed, attempt, 77);
        int32_t sp = 0;
        bool broken = false;
        /* al principio: todos los patrones que respetan las casillas fijas */
        for (int32_t i = 0; i < n; i++) {
            int32_t c = i % W, r = i / W;
            int32_t cell[4] = { g->cells[r * g->cols + c], g->cells[r * g->cols + c + 1],
                                g->cells[(r + 1) * g->cols + c], g->cells[(r + 1) * g->cols + c + 1] };
            memset(&m[i], 0, sizeof m[i]);
            for (int32_t p = 0; p < np; p++) {
                bool ok = true;
                for (int32_t k = 0; k < 4 && ok; k++) ok = cell[k] == free_value || cell[k] == pat[p].v[k];
                if (ok) m[i].w[p / 64] |= (uint64_t)1 << (p % 64);
            }
            if (!set_count(&m[i], words)) broken = true;
            stack[sp++] = i;
            queued[i] = 1;
        }
        for (;;) {
            while (sp > 0 && !broken) {
                int32_t i = stack[--sp], c = i % W, r = i / W;
                queued[i] = 0;
                for (int32_t d = 0; d < 4 && !broken; d++) {
                    int32_t nc = c + DC[d], nr = r + DR[d];
                    if (nc < 0 || nr < 0 || nc >= W || nr >= H) continue;
                    int32_t ni = nr * W + nc;
                    Set ok;
                    memset(&ok, 0, sizeof ok);
                    for (int32_t a = 0; a < np; a++)
                        if (m[i].w[a / 64] >> (a % 64) & 1)
                            for (int32_t k = 0; k < words; k++) ok.w[k] |= comp[d * MAXP + a].w[k];
                    bool changed = false, empty = true;
                    for (int32_t k = 0; k < words; k++) {
                        uint64_t nw = m[ni].w[k] & ok.w[k];
                        if (nw != m[ni].w[k]) { m[ni].w[k] = nw; changed = true; }
                        if (nw) empty = false;
                    }
                    if (empty) { broken = true; break; }
                    if (changed && !queued[ni]) { stack[sp++] = ni; queued[ni] = 1; }
                }
            }
            if (broken) break;
            int32_t best = -1;
            uint32_t best_key = UINT32_MAX;
            for (int32_t i = 0; i < n; i++) {
                int32_t k = set_count(&m[i], words);
                if (k <= 1) continue;
                uint32_t key = (uint32_t)k << 16 | (xs(&st) & 0xFFFF);
                if (key < best_key) { best_key = key; best = i; }
            }
            if (best < 0) { done = true; break; }
            double total = 0;
            for (int32_t a = 0; a < np; a++) if (m[best].w[a / 64] >> (a % 64) & 1) total += weight[a];
            double pick = (double)(xs(&st) >> 8) / 16777216.0 * total;
            int32_t chosen = -1;
            for (int32_t a = 0; a < np; a++) {
                if (!(m[best].w[a / 64] >> (a % 64) & 1)) continue;
                chosen = a;
                if (pick < weight[a]) break;
                pick -= weight[a];
            }
            memset(&m[best], 0, sizeof m[best]);
            m[best].w[chosen / 64] = (uint64_t)1 << (chosen % 64);
            if (!queued[best]) { stack[sp++] = best; queued[best] = 1; }
        }
    }
    if (done) {
        for (int32_t i = 0; i < n; i++) {
            int32_t c = i % W, r = i / W, p = 0;
            while (!(m[i].w[p / 64] >> (p % 64) & 1)) p++;
            int32_t at[4] = { r * g->cols + c, r * g->cols + c + 1, (r + 1) * g->cols + c, (r + 1) * g->cols + c + 1 };
            for (int32_t k = 0; k < 4; k++) if (g->cells[at[k]] == free_value) g->cells[at[k]] = pat[p].v[k];
        }
        fw__grid_touch(g);
    } else {
        fw__set_error("fw_grid_synthesize: no encontro como encajar todo (probar otra semilla o una muestra mas variada)");
    }
    free(pat); free(weight); free(comp); free(m); free(stack); free(queued);
    return done;
}

/* ---- nombres (Markov sobre letras UTF-8) --------------------------------------- */
typedef struct {
    uint32_t handle;
    int32_t  order;
    uint32_t *text; int32_t len;          /* los ejemplos seguidos, separados por 0 */
    char     out[128];
} Names;

static int32_t utf8_next(const char **p)
{
    const unsigned char *s = (const unsigned char *)*p;
    int32_t c = s[0], n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    if (n == 1) { *p += 1; return c; }
    c &= n == 2 ? 0x1F : n == 3 ? 0x0F : 0x07;
    for (int32_t i = 1; i < n; i++) { if ((s[i] & 0xC0) != 0x80) { *p += i; return '?'; } c = c << 6 | (s[i] & 0x3F); }
    *p += n;
    return c;
}

static int32_t utf8_put(char *o, int32_t c)
{
    if (c < 0x80) { o[0] = (char)c; return 1; }
    if (c < 0x800) { o[0] = (char)(0xC0 | c >> 6); o[1] = (char)(0x80 | (c & 0x3F)); return 2; }
    if (c < 0x10000) { o[0] = (char)(0xE0 | c >> 12); o[1] = (char)(0x80 | (c >> 6 & 0x3F)); o[2] = (char)(0x80 | (c & 0x3F)); return 3; }
    o[0] = (char)(0xF0 | c >> 18); o[1] = (char)(0x80 | (c >> 12 & 0x3F)); o[2] = (char)(0x80 | (c >> 6 & 0x3F)); o[3] = (char)(0x80 | (c & 0x3F));
    return 4;
}

static int32_t lower(int32_t c)
{
    if (c >= 'A' && c <= 'Z') return c + 32;
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 32;               /* latin-1: Á -> á, Ñ -> ñ */
    return c;
}
static int32_t upper(int32_t c)
{
    if (c >= 'a' && c <= 'z') return c - 32;
    if (c >= 0xE0 && c <= 0xFE && c != 0xF7) return c - 32;
    return c;
}

FW_API FwNames FW_CALL fw_names_create(const char *examples, int32_t order)
{
    FW_CHECK_INIT(0);
    if (!examples || !*examples) { fw__set_error("fw_names_create: faltan ejemplos"); return 0; }
    Names *nm = calloc(1, sizeof *nm);
    if (!nm) return 0;
    nm->order = order < 1 ? 1 : order > 4 ? 4 : order;
    size_t cap = strlen(examples) + 2;
    nm->text = malloc(cap * sizeof *nm->text);
    if (!nm->text) { free(nm); return 0; }
    const char *p = examples;
    bool in_word = false;
    while (*p) {
        if (*p == ',' || *p == '\n') { if (in_word) nm->text[nm->len++] = 0; in_word = false; p++; continue; }
        if (*p == ' ' && !in_word) { p++; continue; }
        nm->text[nm->len++] = (uint32_t)lower(utf8_next(&p));
        in_word = true;
    }
    if (in_word) nm->text[nm->len++] = 0;
    nm->handle = fw__pool_add(&g_names, nm);
    if (!nm->handle) { free(nm->text); free(nm); return 0; }
    return nm->handle;
}

static void free_names(void *it) { Names *n = it; free(n->text); free(n); }

FW_API void FW_CALL fw_names_free(FwNames h) { FW_CHECK_INIT_VOID(); Names *n = fw__pool_remove(&g_names, h); if (n) free_names(n); }

static bool is_example(const Names *n, const int32_t *word, int32_t wl)
{
    for (int32_t s = 0; s < n->len; ) {
        int32_t e = s;
        while (e < n->len && n->text[e]) e++;
        if (e - s == wl) {
            int32_t j = 0;
            while (j < wl && (int32_t)n->text[s + j] == word[j]) j++;
            if (j == wl) return true;
        }
        s = e + 1;
    }
    return false;
}

FW_API const char *FW_CALL fw_names_make(FwNames h, FwRng rng, int32_t min_len, int32_t max_len)
{
    FW_CHECK_INIT("");
    Names *n = fw__pool_get(&g_names, h);
    if (!n) { fw__set_error("fw_names_make: generador invalido (%u)", (unsigned)h); return ""; }
    if (max_len < 1 || max_len > 30) max_len = 30;
    if (min_len > max_len) min_len = max_len;
    int32_t *cand = malloc((size_t)(n->len + 1) * sizeof *cand);
    if (!cand) return "";
    int32_t word[32], wl = 0;
    for (int32_t attempt = 0; attempt < 60; attempt++) {
        wl = 0;
        while (wl < max_len) {
            int32_t pre[4];                                    /* las ultimas letras (-1 = antes del comienzo) */
            for (int32_t j = 0; j < n->order; j++) {
                int32_t at = wl - n->order + j;
                pre[j] = at < 0 ? -1 : word[at];
            }
            int32_t nc = 0, ws = 0;                            /* ws: donde empieza el ejemplo de i */
            for (int32_t i = 0; i < n->len; i++) {             /* que sigue a ese prefijo en los ejemplos */
                if (i > 0 && n->text[i - 1] == 0) ws = i;
                bool ok = true;
                for (int32_t j = 0; j < n->order && ok; j++) {
                    int32_t pos = i - (n->order - j);
                    int32_t e = pos < ws ? -1 : (int32_t)n->text[pos];
                    ok = e == pre[j];
                }
                if (ok) cand[nc++] = (int32_t)n->text[i];
            }
            if (!nc) break;
            int32_t c = cand[range_int(rng, 0, nc - 1)];
            if (c == 0) break;                                 /* aca termina */
            word[wl++] = c;
        }
        if (wl >= min_len && !is_example(n, word, wl)) break;
    }
    free(cand);
    int32_t o = 0;
    for (int32_t i = 0; i < wl && o < (int32_t)sizeof n->out - 5; i++)
        o += utf8_put(n->out + o, i == 0 ? upper(word[i]) : word[i]);
    n->out[o] = '\0';
    return n->out;
}

/* ---- subsistema ------------------------------------------------------------------ */
static void free_item(void *it) { free(it); }
static bool procgen_init(void) { fw__pool_init(&g_rngs); fw__pool_init(&g_names); g_np = 0; return true; }
static void procgen_shutdown(void) { fw__pool_clear(&g_rngs, free_item); fw__pool_clear(&g_names, free_names); }

const FwSubsystem fw__procgen_subsystem = { .name = "procgen", .init = procgen_init, .shutdown = procgen_shutdown };
