/* fw_minimap.c - El mapa en chiquito.
 * Cada fila se dibuja como tramos del mismo color (pocos rectangulos aunque el
 * mapa sea grande), agrupados por color: una llamada al backend por color.
 * La forma de las casillas la resuelve FwGridShape (hexagonos: filas corridas). */
#include "fw_grid_shape.h"
#include <stdlib.h>
#include <string.h>

typedef struct { FwColor color; float x0, x1, y0, y1; } Run;

static struct {
    float x, y, w, h;                 /* ultimo minimapa en pantalla */
    float wx, wy, ww, wh;             /* la parte del mundo que muestra */
    bool  drawn;
    FwColor bg, border, view;
    Run  *runs; int32_t cap;
    float *tri; int32_t tcap;
} M;

static bool mm_init(void) { memset(&M, 0, sizeof M); M.bg = 0x000000FF; M.border = 0xC8C8D2FF; M.view = 0xFFFFFFFF; return true; }
static void mm_shutdown(void) { free(M.runs); free(M.tri); memset(&M, 0, sizeof M); }
static void mm_begin_frame(void) { M.drawn = false; }

const FwSubsystem fw__minimap_subsystem = {
    .name = "minimap",
    .init = mm_init,
    .shutdown = mm_shutdown,
    .begin_frame = mm_begin_frame,
};

#define B (fw__ctx.backend)

static int by_color(const void *a, const void *b)
{
    FwColor x = ((const Run *)a)->color, y = ((const Run *)b)->color;
    return x < y ? -1 : x > y;
}

static FwColor shade(FwColor c) { return ((((c >> 24) & 0xFF) / 2) << 24) | ((((c >> 16) & 0xFF) / 2) << 16) | ((((c >> 8) & 0xFF) / 2) << 8) | (c & 0xFF); }

static void flush(int32_t nruns)
{
    qsort(M.runs, (size_t)nruns, sizeof *M.runs, by_color);
    for (int32_t i = 0; i < nruns;) {
        int32_t j = i;
        while (j < nruns && M.runs[j].color == M.runs[i].color) j++;
        int32_t need = (j - i) * 12;
        if (need > M.tcap) {
            float *t = realloc(M.tri, (size_t)need * sizeof *t);
            if (!t) return;
            M.tri = t; M.tcap = need;
        }
        int32_t k = 0;
        for (int32_t q = i; q < j; q++) {
            const Run *r = &M.runs[q];
            float v[12] = { r->x0, r->y0, r->x1, r->y0, r->x1, r->y1, r->x0, r->y0, r->x1, r->y1, r->x0, r->y1 };
            memcpy(M.tri + k, v, sizeof v);
            k += 12;
        }
        B->render->triangles(B->self, M.tri, (j - i) * 6, M.runs[i].color);
        i = j;
    }
}

FW_API void FW_CALL fw_minimap_draw(FwGrid grid, FwFog fog, float x, float y, float w, float h)
{
    FW_CHECK_INIT_VOID();
    Grid *g = fw__grid_peek(grid);
    if (!g) { fw__set_error("fw_minimap_draw: mapa invalido (%u)", (unsigned)grid); return; }
    if (w <= 0 || h <= 0) return;
    FW_BEFORE_DRAW();
    float bx, by, bw, bh;
    fw__grid_bounds(g, &bx, &by, &bw, &bh);
    /* que parte del mundo muestra la camara: la ultima que se uso, aunque el
     * juego ya la haya apagado para dibujar la interfaz */
    bool cam = fw__cam_resume();
    float sw = (float)fw_screen_width(), sh = (float)fw_screen_height();
    float vx0 = fw_screen_to_world_x(0, 0), vy0 = fw_screen_to_world_y(0, 0);
    float vx1 = fw_screen_to_world_x(sw, sh), vy1 = fw_screen_to_world_y(sw, sh);
    fw__cam_set_active(false);

    M.x = x; M.y = y; M.w = w; M.h = h;
    M.wx = bx; M.wy = by; M.ww = bw; M.wh = bh;
    M.drawn = true;
    fw_fill_rect(x, y, w, h, M.bg);
    float sx = w / bw, sy = h / bh, rh = fw__grid_row_height(g);
    if (g->rows * g->cols > M.cap) {
        int32_t cap = g->rows * g->cols;
        Run *r = realloc(M.runs, (size_t)cap * sizeof *r);
        if (!r) { fw__cam_set_active(cam); return; }
        M.runs = r; M.cap = cap;
    }
    int32_t nruns = 0;
    for (int32_t r = 0; r < g->rows; r++) {
        int32_t c = 0;
        while (c < g->cols) {
            int32_t v = g->cells[r * g->cols + c];
            FwColor col = fw__grid_color(g, v);
            int32_t st = fog ? fw_fog_state(fog, c, r) : FW_FOG_VISIBLE;
            if (st == FW_FOG_HIDDEN) col = 0;
            else if (st == FW_FOG_SEEN && col) col = shade(col);
            int32_t e = c + 1;
            while (e < g->cols) {                               /* tramo del mismo color */
                int32_t v2 = g->cells[r * g->cols + e];
                FwColor col2 = fw__grid_color(g, v2);
                int32_t st2 = fog ? fw_fog_state(fog, e, r) : FW_FOG_VISIBLE;
                if (st2 == FW_FOG_HIDDEN) col2 = 0;
                else if (st2 == FW_FOG_SEEN && col2) col2 = shade(col2);
                if (col2 != col) break;
                e++;
            }
            if (col) {
                float cx0, cy0, cx1, cy1;
                g->shape->center(g, c, r, &cx0, &cy0);
                g->shape->center(g, e - 1, r, &cx1, &cy1);
                Run *run = &M.runs[nruns++];
                run->color = col;
                run->x0 = x + (cx0 - g->cw / 2 - bx) * sx;
                run->x1 = x + (cx1 + g->cw / 2 - bx) * sx;
                run->y0 = y + (cy0 - rh / 2 - by) * sy;
                run->y1 = y + (cy0 + rh / 2 - by) * sy;
            }
            c = e;
        }
    }
    flush(nruns);
    /* lo que ve la camara, recortado al minimapa */
    float rx0 = x + (vx0 - bx) * sx, ry0 = y + (vy0 - by) * sy, rx1 = x + (vx1 - bx) * sx, ry1 = y + (vy1 - by) * sy;
    rx0 = rx0 < x ? x : rx0; ry0 = ry0 < y ? y : ry0;
    rx1 = rx1 > x + w ? x + w : rx1; ry1 = ry1 > y + h ? y + h : ry1;
    if (rx1 > rx0 && ry1 > ry0) fw_draw_rect(rx0, ry0, rx1 - rx0, ry1 - ry0, M.view);
    fw_draw_rect(x - 1, y - 1, w + 2, h + 2, M.border);
    fw__cam_set_active(cam);
}

FW_API FwBool FW_CALL fw_minimap_is_hovered(void)
{
    FW_CHECK_INIT(FW_FALSE);
    float mx = fw_mouse_x(), my = fw_mouse_y();
    return M.drawn && mx >= M.x && my >= M.y && mx < M.x + M.w && my < M.y + M.h;
}

FW_API float FW_CALL fw_minimap_mouse_x(void) { FW_CHECK_INIT(0); return M.w > 0 ? M.wx + (fw_mouse_x() - M.x) / M.w * M.ww : 0; }
FW_API float FW_CALL fw_minimap_mouse_y(void) { FW_CHECK_INIT(0); return M.h > 0 ? M.wy + (fw_mouse_y() - M.y) / M.h * M.wh : 0; }
FW_API void  FW_CALL fw_minimap_set_colors(FwColor background, FwColor border, FwColor view) { FW_CHECK_INIT_VOID(); M.bg = background; M.border = border; M.view = view; }
