/* fw_grid_shapes.c - Las formas de casilla: cuadrada y hexagonal.
 *
 * Hexagonos con punta arriba en coordenadas "offset": las filas impares
 * estan corridas media casilla a la derecha. Asi un mapa hexagonal se guarda
 * igual que uno cuadrado (columnas y filas) y se puede escribir como texto.
 * Por dentro las cuentas se hacen en coordenadas axiales (q, r).
 * Referencia: https://www.redblobgames.com/grids/hexagons/ */
#include "fw_grid_shape.h"
#include <math.h>
#include <stdlib.h>

/* ==== Cuadrada ============================================================= */
static const int k_dc[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
static const int k_dr[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };

static int32_t sq_directions(bool diagonal) { return diagonal ? 8 : 4; }
static void sq_neighbor(int32_t c, int32_t r, int32_t d, int32_t *nc, int32_t *nr) { *nc = c + k_dc[d & 7]; *nr = r + k_dr[d & 7]; }
static int32_t sq_step_cost(int32_t d) { return d >= 4 ? 14 : 10; }
static bool sq_corner_cut(int32_t d) { return d >= 4; }
static int32_t sq_estimate(int32_t c, int32_t r, int32_t tc, int32_t tr, bool diag)
{
    int32_t dx = abs(c - tc), dy = abs(r - tr);
    if (!diag) return 10 * (dx + dy);
    return dx > dy ? 14 * dy + 10 * (dx - dy) : 14 * dx + 10 * (dy - dx);
}
static int32_t sq_distance(int32_t c1, int32_t r1, int32_t c2, int32_t r2)
{
    int32_t dx = abs(c1 - c2), dy = abs(r1 - r2);
    return dx > dy ? dx : dy;
}
static float sq_radius_distance(int32_t c1, int32_t r1, int32_t c2, int32_t r2)
{
    float dx = (float)(c1 - c2), dy = (float)(r1 - r2);
    return sqrtf(dx * dx + dy * dy);
}
static int32_t sq_line(int32_t c0, int32_t r0, int32_t c1, int32_t r1, int32_t *out, int32_t max)
{
    int32_t n = sq_distance(c0, r0, c1, r1), k = 0;
    for (int32_t i = 0; i <= n && k < max; i++) {
        double t = n ? (double)i / n : 0;
        out[2 * k] = (int32_t)floor(c0 + (c1 - c0) * t + 0.5 + 1e-6);
        out[2 * k + 1] = (int32_t)floor(r0 + (r1 - r0) * t + 0.5 + 2e-6);
        k++;
    }
    return k;
}
static void sq_center(const Grid *g, int32_t c, int32_t r, float *x, float *y)
{
    *x = g->ox + ((float)c + 0.5f) * g->cw;
    *y = g->oy + ((float)r + 0.5f) * g->ch;
}
static void sq_cell_at(const Grid *g, float x, float y, int32_t *c, int32_t *r)
{
    *c = (int32_t)floorf((x - g->ox) / g->cw);
    *r = (int32_t)floorf((y - g->oy) / g->ch);
}
static int32_t sq_corners(const Grid *g, int32_t c, int32_t r, float *xy)
{
    float x = g->ox + (float)c * g->cw, y = g->oy + (float)r * g->ch;
    xy[0] = x;         xy[1] = y;
    xy[2] = x + g->cw; xy[3] = y;
    xy[4] = x + g->cw; xy[5] = y + g->ch;
    xy[6] = x;         xy[7] = y + g->ch;
    return 4;
}

const FwGridShape fw__grid_square = {
    .name = "cuadrada",
    .directions = sq_directions, .neighbor = sq_neighbor, .step_cost = sq_step_cost,
    .corner_cut = sq_corner_cut, .estimate = sq_estimate, .distance = sq_distance,
    .radius_distance = sq_radius_distance, .line = sq_line,
    .center = sq_center, .cell_at = sq_cell_at, .corners = sq_corners,
};

/* ==== Hexagonal (punta arriba, filas impares corridas) ====================== */
/* Direcciones: 0 este, 1 noreste, 2 noroeste, 3 oeste, 4 suroeste, 5 sureste */
static const int k_hex_even[6][2] = { { 1, 0 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 }, { 0, 1 } };
static const int k_hex_odd[6][2]  = { { 1, 0 }, { 1, -1 }, { 0, -1 },  { -1, 0 }, { 0, 1 },  { 1, 1 } };

static int32_t to_q(int32_t c, int32_t r) { return c - (r - (r & 1)) / 2; }
static int32_t to_c(int32_t q, int32_t r) { return q + (r - (r & 1)) / 2; }

static void cube_round(double fq, double fr, int32_t *q, int32_t *r)
{
    double fs = -fq - fr, rq = round(fq), rr = round(fr), rs = round(fs);
    double dq = fabs(rq - fq), dr = fabs(rr - fr), ds = fabs(rs - fs);
    if (dq > dr && dq > ds) rq = -rr - rs;
    else if (dr > ds) rr = -rq - rs;
    *q = (int32_t)rq;
    *r = (int32_t)rr;
}

static int32_t hx_directions(bool diagonal) { (void)diagonal; return 6; }
static void hx_neighbor(int32_t c, int32_t r, int32_t d, int32_t *nc, int32_t *nr)
{
    const int *o = (r & 1) ? k_hex_odd[((d % 6) + 6) % 6] : k_hex_even[((d % 6) + 6) % 6];
    *nc = c + o[0];
    *nr = r + o[1];
}
static int32_t hx_step_cost(int32_t d) { (void)d; return 10; }
static bool hx_corner_cut(int32_t d) { (void)d; return false; }
static int32_t hx_distance(int32_t c1, int32_t r1, int32_t c2, int32_t r2)
{
    int32_t dq = to_q(c1, r1) - to_q(c2, r2), dr = r1 - r2;
    return (abs(dq) + abs(dr) + abs(dq + dr)) / 2;
}
static int32_t hx_estimate(int32_t c, int32_t r, int32_t tc, int32_t tr, bool diag) { (void)diag; return 10 * hx_distance(c, r, tc, tr); }
static float hx_radius_distance(int32_t c1, int32_t r1, int32_t c2, int32_t r2) { return (float)hx_distance(c1, r1, c2, r2); }
static int32_t hx_line(int32_t c0, int32_t r0, int32_t c1, int32_t r1, int32_t *out, int32_t max)
{
    int32_t n = hx_distance(c0, r0, c1, r1), k = 0;
    int32_t q0 = to_q(c0, r0), q1 = to_q(c1, r1);
    for (int32_t i = 0; i <= n && k < max; i++) {
        double t = n ? (double)i / n : 0;
        int32_t q, r;
        cube_round(q0 + (q1 - q0) * t + 1e-6, r0 + (r1 - r0) * t + 2e-6, &q, &r);
        out[2 * k] = to_c(q, r);
        out[2 * k + 1] = r;
        k++;
    }
    return k;
}
static void hx_center(const Grid *g, int32_t c, int32_t r, float *x, float *y)
{
    *x = g->ox + g->cw * ((float)c + 0.5f * (float)(r & 1)) + g->cw * 0.5f;
    *y = g->oy + g->ch * 0.75f * (float)r + g->ch * 0.5f;
}
static void hx_cell_at(const Grid *g, float x, float y, int32_t *c, int32_t *r)
{
    double py = (y - g->oy - g->ch * 0.5) / (g->ch * 0.75);
    double px = (x - g->ox - g->cw * 0.5) / g->cw - py * 0.5;
    int32_t q, rr;
    cube_round(px, py, &q, &rr);
    *c = to_c(q, rr);
    *r = rr;
}
static int32_t hx_corners(const Grid *g, int32_t c, int32_t r, float *xy)
{
    float cx, cy, w = g->cw * 0.5f, h = g->ch * 0.5f, q = g->ch * 0.25f;
    hx_center(g, c, r, &cx, &cy);
    xy[0] = cx;     xy[1] = cy - h;
    xy[2] = cx + w; xy[3] = cy - q;
    xy[4] = cx + w; xy[5] = cy + q;
    xy[6] = cx;     xy[7] = cy + h;
    xy[8] = cx - w; xy[9] = cy + q;
    xy[10] = cx - w; xy[11] = cy - q;
    return 6;
}

const FwGridShape fw__grid_hex = {
    .name = "hexagonal",
    .directions = hx_directions, .neighbor = hx_neighbor, .step_cost = hx_step_cost,
    .corner_cut = hx_corner_cut, .estimate = hx_estimate, .distance = hx_distance,
    .radius_distance = hx_radius_distance, .line = hx_line,
    .center = hx_center, .cell_at = hx_cell_at, .corners = hx_corners,
};
