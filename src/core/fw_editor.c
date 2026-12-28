/* fw_editor.c - Editor de niveles (fw_editor.h).
 * Pinta sobre un FwGrid con fw_grid_set, asi todo lo que depende del mapa
 * (caminos, autotiling, version) se entera solo. Cada trazo es una accion
 * de deshacer: la lista de casillas que cambio, con el valor de antes y el
 * nuevo. La paleta se dibuja a mano a la izquierda, en pixeles de pantalla. */
#include "fw_internal.h"
#include "fw_grid_shape.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BRUSHES 64
#define MAX_ACTIONS 200
#define PANEL_W     104
#define SWATCH      28
#define TOP_H       14

typedef struct { int32_t col, row, before, after; } Change;
typedef struct { Change *c; int32_t n, cap; } Action;
typedef struct { int32_t value; char name[24]; } Brush;

static struct {
    bool      open, grid_lines, stroke, panning, rect_drag;
    FwGrid    grid;
    char      path[512];
    Brush     brush[MAX_BRUSHES];
    int32_t   nbrush, sel, tool;
    FwTileset ground, objects;
    float     cam_x, cam_y, zoom, pan_mx, pan_my;
    int32_t   hover_c, hover_r, last_c, last_r, rect_c, rect_r;
    Action    undo[MAX_ACTIONS];
    int32_t   nundo, nredo;        /* acciones hechas y deshechas (las deshechas siguen arriba) */
    Action    cur;
    bool      dirty;
} E;

static void free_action(Action *a) { free(a->c); memset(a, 0, sizeof *a); }

static void clear_history(void)
{
    for (int32_t i = 0; i < MAX_ACTIONS; i++) free_action(&E.undo[i]);
    free_action(&E.cur);
    E.nundo = E.nredo = 0;
}

static bool ed_init(void) { memset(&E, 0, sizeof E); return true; }
static void ed_shutdown(void) { clear_history(); memset(&E, 0, sizeof E); }

const FwSubsystem fw__editor_subsystem = {
    .name = "editor",
    .init = ed_init,
    .shutdown = ed_shutdown,
};

/* ---- Cambios y deshacer -------------------------------------------------------- */

static void paint(int32_t c, int32_t r, int32_t value)
{
    Grid *g = fw__grid_peek(E.grid);
    if (!g || !fw__grid_inside(g, c, r)) return;
    int32_t before = g->cells[r * g->cols + c];
    if (before == value) return;
    if (E.cur.n == E.cur.cap) {
        int32_t cap = E.cur.cap ? E.cur.cap * 2 : 64;
        Change *p = realloc(E.cur.c, (size_t)cap * sizeof *p);
        if (!p) return;
        E.cur.c = p; E.cur.cap = cap;
    }
    E.cur.c[E.cur.n++] = (Change){ c, r, before, value };
    fw_grid_set(E.grid, c, r, value);
    E.dirty = true;
}

static void commit(void)
{
    if (!E.cur.n) return;
    for (int32_t i = E.nundo; i < E.nundo + E.nredo && i < MAX_ACTIONS; i++) free_action(&E.undo[i]);
    E.nredo = 0;                                       /* algo nuevo: no se puede rehacer lo de antes */
    if (E.nundo == MAX_ACTIONS) {                      /* lleno: se olvida la mas vieja */
        free_action(&E.undo[0]);
        memmove(&E.undo[0], &E.undo[1], (MAX_ACTIONS - 1) * sizeof E.undo[0]);
        memset(&E.undo[MAX_ACTIONS - 1], 0, sizeof E.undo[0]);
        E.nundo--;
    }
    E.undo[E.nundo++] = E.cur;
    memset(&E.cur, 0, sizeof E.cur);
}

FW_API FwBool FW_CALL fw_editor_undo(void)
{
    FW_CHECK_INIT(FW_FALSE);
    commit();
    if (!E.open || !E.nundo) return FW_FALSE;
    Action *a = &E.undo[--E.nundo];
    for (int32_t i = a->n - 1; i >= 0; i--) fw_grid_set(E.grid, a->c[i].col, a->c[i].row, a->c[i].before);
    E.nredo++;
    E.dirty = true;
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_editor_redo(void)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!E.open || !E.nredo) return FW_FALSE;
    Action *a = &E.undo[E.nundo++];
    for (int32_t i = 0; i < a->n; i++) fw_grid_set(E.grid, a->c[i].col, a->c[i].row, a->c[i].after);
    E.nredo--;
    E.dirty = true;
    return FW_TRUE;
}

FW_API int32_t FW_CALL fw_editor_undo_count(void) { FW_CHECK_INIT(0); return E.nundo; }

/* ---- Herramientas ------------------------------------------------------------------ */

static int32_t brush_value(void) { return E.nbrush ? E.brush[E.sel].value : '#'; }

static void line(int32_t c0, int32_t r0, int32_t c1, int32_t r1, int32_t value)
{
    int32_t dc = abs(c1 - c0), dr = -abs(r1 - r0), sc = c0 < c1 ? 1 : -1, sr = r0 < r1 ? 1 : -1, err = dc + dr;
    for (;;) {                                         /* Bresenham: sin huecos al mover rapido */
        paint(c0, r0, value);
        if (c0 == c1 && r0 == r1) break;
        int32_t e2 = 2 * err;
        if (e2 >= dr) { err += dr; c0 += sc; }
        if (e2 <= dc) { err += dc; r0 += sr; }
    }
}

static void fill(int32_t c, int32_t r, int32_t value)
{
    Grid *g = fw__grid_peek(E.grid);
    if (!g || !fw__grid_inside(g, c, r)) return;
    int32_t target = g->cells[r * g->cols + c];
    if (target == value) return;
    int32_t *stack = malloc((size_t)g->cols * (size_t)g->rows * sizeof *stack);
    if (!stack) return;
    int32_t n = 0;
    stack[n++] = r * g->cols + c;
    paint(c, r, value);
    while (n > 0) {
        int32_t i = stack[--n], cc = i % g->cols, rr = i / g->cols;
        const int32_t dc[4] = { 1, -1, 0, 0 }, dr[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++) {
            int32_t nc = cc + dc[k], nr = rr + dr[k];
            if (!fw__grid_inside(g, nc, nr) || g->cells[nr * g->cols + nc] != target) continue;
            paint(nc, nr, value);
            stack[n++] = nr * g->cols + nc;
        }
    }
    free(stack);
}

static void rect_fill(int32_t c0, int32_t r0, int32_t c1, int32_t r1, int32_t value)
{
    if (c0 > c1) { int32_t t = c0; c0 = c1; c1 = t; }
    if (r0 > r1) { int32_t t = r0; r0 = r1; r1 = t; }
    for (int32_t r = r0; r <= r1; r++)
        for (int32_t c = c0; c <= c1; c++) paint(c, r, value);
}

/* ---- Abrir y configurar -------------------------------------------------------------- */

FW_API FwBool FW_CALL fw_editor_open(FwGrid grid, const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!fw__grid_peek(grid)) { fw__set_error("fw_editor_open: mapa invalido (%u)", (unsigned)grid); return FW_FALSE; }
    clear_history();
    E.open = true;
    E.grid = grid;
    snprintf(E.path, sizeof E.path, "%s", path ? path : "");
    E.cam_x = fw_camera_x();
    E.cam_y = fw_camera_y();
    E.zoom = 1;
    E.dirty = false;
    E.stroke = E.panning = E.rect_drag = false;
    E.hover_c = E.hover_r = -1;
    if (E.sel >= E.nbrush) E.sel = 0;
    return FW_TRUE;
}

FW_API void FW_CALL fw_editor_close(void)
{
    FW_CHECK_INIT_VOID();
    commit();
    E.open = false;
}

FW_API FwBool FW_CALL fw_editor_active(void) { FW_CHECK_INIT(FW_FALSE); return E.open; }

FW_API void FW_CALL fw_editor_add_brush(int32_t value, const char *name)
{
    FW_CHECK_INIT_VOID();
    if (E.nbrush == MAX_BRUSHES) { fw__set_error("fw_editor_add_brush: maximo %d", MAX_BRUSHES); return; }
    E.brush[E.nbrush].value = value;
    snprintf(E.brush[E.nbrush].name, sizeof E.brush[0].name, "%s", name ? name : "");
    E.nbrush++;
}

FW_API void FW_CALL fw_editor_clear_brushes(void) { FW_CHECK_INIT_VOID(); E.nbrush = 0; E.sel = 0; }

FW_API void FW_CALL fw_editor_set_tilesets(FwTileset ground, FwTileset objects)
{
    FW_CHECK_INIT_VOID();
    E.ground = ground;
    E.objects = objects;
}

FW_API void FW_CALL fw_editor_set_tool(int32_t tool)
{
    FW_CHECK_INIT_VOID();
    if (tool >= FW_EDITOR_PENCIL && tool <= FW_EDITOR_FILL) E.tool = tool;
}
FW_API int32_t FW_CALL fw_editor_tool(void) { FW_CHECK_INIT(0); return E.tool; }

FW_API void FW_CALL fw_editor_set_brush(int32_t index)
{
    FW_CHECK_INIT_VOID();
    if (index >= 0 && index < E.nbrush) E.sel = index;
}
FW_API int32_t FW_CALL fw_editor_brush(void) { FW_CHECK_INIT(0); return E.sel; }

FW_API FwBool FW_CALL fw_editor_save(void)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!E.open) return FW_FALSE;
    if (!E.path[0]) { fw__set_error("fw_editor_save: el mapa se abrio sin archivo"); return FW_FALSE; }
    commit();
    if (!fw_grid_save(E.grid, E.path)) return FW_FALSE;
    E.dirty = false;
    return FW_TRUE;
}

FW_API FwBool  FW_CALL fw_editor_changed(void)   { FW_CHECK_INIT(FW_FALSE); return E.open && E.dirty; }
FW_API int32_t FW_CALL fw_editor_hover_col(void) { FW_CHECK_INIT(-1); return E.hover_c; }
FW_API int32_t FW_CALL fw_editor_hover_row(void) { FW_CHECK_INIT(-1); return E.hover_r; }

/* ---- Cada cuadro ------------------------------------------------------------------------ */

static bool ctrl(void) { return fw_is_key_down(FW_KEY_LCTRL) || fw_is_key_down(FW_KEY_RCTRL); }

static int32_t panel_brush_at(float mx, float my)
{
    if (mx >= PANEL_W || mx < 4 || my < TOP_H + 4) return -1;
    int32_t i = (int32_t)((my - TOP_H - 4) / (SWATCH + 4));       /* una columna: muestra y nombre */
    return i < E.nbrush ? i : -1;
}

static void keys(void)
{
    if (ctrl() && fw_was_key_pressed(FW_KEY_Z)) {
        if (fw_is_key_down(FW_KEY_LSHIFT)) fw_editor_redo(); else fw_editor_undo();
    }
    if (ctrl() && fw_was_key_pressed(FW_KEY_Y)) fw_editor_redo();
    if (ctrl() && fw_was_key_pressed(FW_KEY_S)) fw_editor_save();
    if (ctrl()) return;
    if (fw_was_key_pressed(FW_KEY_B)) E.tool = FW_EDITOR_PENCIL;
    if (fw_was_key_pressed(FW_KEY_R)) E.tool = FW_EDITOR_RECT;
    if (fw_was_key_pressed(FW_KEY_F)) E.tool = FW_EDITOR_FILL;
    if (fw_was_key_pressed(FW_KEY_G)) E.grid_lines = !E.grid_lines;
    for (int32_t i = 0; i < 9; i++) if (fw_was_key_pressed(FW_KEY_1 + i)) fw_editor_set_brush(i);
}

static void camera(void)
{
    float dt = fw_delta_unscaled();
    float speed = 400.0f / E.zoom;
    if (!ctrl()) {
        if (fw_is_key_down(FW_KEY_A) || fw_is_key_down(FW_KEY_LEFT))  E.cam_x -= speed * dt;
        if (fw_is_key_down(FW_KEY_D) || fw_is_key_down(FW_KEY_RIGHT)) E.cam_x += speed * dt;
        if (fw_is_key_down(FW_KEY_W) || fw_is_key_down(FW_KEY_UP))    E.cam_y -= speed * dt;
        if (fw_is_key_down(FW_KEY_S) || fw_is_key_down(FW_KEY_DOWN))  E.cam_y += speed * dt;
    }
    float wheel = fw_mouse_wheel();
    if (wheel > 0) E.zoom *= 1.25f;
    if (wheel < 0) E.zoom /= 1.25f;
    if (E.zoom < 0.25f) E.zoom = 0.25f;
    if (E.zoom > 4) E.zoom = 4;
    float mx = fw_mouse_x(), my = fw_mouse_y();
    if (fw_was_mouse_pressed(FW_MOUSE_MIDDLE)) { E.panning = true; E.pan_mx = mx; E.pan_my = my; }
    if (!fw_is_mouse_down(FW_MOUSE_MIDDLE)) E.panning = false;
    if (E.panning) {                                   /* arrastrar el mapa con el boton del medio */
        E.cam_x -= (mx - E.pan_mx) / E.zoom;
        E.cam_y -= (my - E.pan_my) / E.zoom;
        E.pan_mx = mx; E.pan_my = my;
    }
    fw_camera_set(E.cam_x, E.cam_y, E.zoom, 0);
}

FW_API void FW_CALL fw_editor_update(void)
{
    FW_CHECK_INIT_VOID();
    if (!E.open) return;
    if (!fw__grid_peek(E.grid)) { E.open = false; return; }   /* el mapa se libero */
    keys();
    camera();
    float mx = fw_mouse_x(), my = fw_mouse_y();
    Grid *g = fw__grid_peek(E.grid);
    int32_t c = fw_grid_mouse_col(E.grid), r = fw_grid_mouse_row(E.grid);
    bool on_map = mx >= PANEL_W && my >= TOP_H && fw__grid_inside(g, c, r);
    E.hover_c = on_map ? c : -1;
    E.hover_r = on_map ? r : -1;

    if (fw_was_mouse_pressed(FW_MOUSE_LEFT) && mx < PANEL_W) {         /* la paleta */
        int32_t i = panel_brush_at(mx, my);
        if (i >= 0) E.sel = i;
        return;
    }
    if (fw_was_mouse_pressed(FW_MOUSE_RIGHT) && on_map) {               /* gotero */
        int32_t v = g->cells[r * g->cols + c];
        for (int32_t i = 0; i < E.nbrush; i++) if (E.brush[i].value == v) E.sel = i;
    }
    int32_t value = brush_value();
    switch (E.tool) {
    case FW_EDITOR_PENCIL:
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT) && on_map) { E.stroke = true; E.last_c = c; E.last_r = r; }
        if (E.stroke && fw_is_mouse_down(FW_MOUSE_LEFT) && on_map) {
            line(E.last_c, E.last_r, c, r, value);
            E.last_c = c; E.last_r = r;
        }
        if (E.stroke && !fw_is_mouse_down(FW_MOUSE_LEFT)) { E.stroke = false; commit(); }
        break;
    case FW_EDITOR_RECT:
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT) && on_map) { E.rect_drag = true; E.rect_c = c; E.rect_r = r; }
        if (E.rect_drag && !fw_is_mouse_down(FW_MOUSE_LEFT)) {
            E.rect_drag = false;
            int32_t ec = c < 0 ? 0 : c >= g->cols ? g->cols - 1 : c;
            int32_t er = r < 0 ? 0 : r >= g->rows ? g->rows - 1 : r;
            rect_fill(E.rect_c, E.rect_r, ec, er, value);
            commit();
        }
        break;
    case FW_EDITOR_FILL:
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT) && on_map) { fill(c, r, value); commit(); }
        break;
    }
}

/* ---- Dibujo ------------------------------------------------------------------------------ */

static void outline_cells(int32_t c0, int32_t r0, int32_t c1, int32_t r1, FwColor color)
{
    if (c0 > c1) { int32_t t = c0; c0 = c1; c1 = t; }
    if (r0 > r1) { int32_t t = r0; r0 = r1; r1 = t; }
    float x0 = fw_grid_cell_x(E.grid, c0, r0), y0 = fw_grid_cell_y(E.grid, c0, r0);
    float x1 = fw_grid_cell_x(E.grid, c1, r1), y1 = fw_grid_cell_y(E.grid, c1, r1);
    Grid *g = fw__grid_peek(E.grid);
    float hw = g->cw * 0.5f, hh = g->ch * 0.5f;
    fw_draw_rect(x0 - hw, y0 - hh, x1 - x0 + g->cw, y1 - y0 + g->ch, color);
}

static void draw_swatch(int32_t i, float x, float y)
{
    int32_t v = E.brush[i].value;
    Grid *g = fw__grid_peek(E.grid);
    fw_fill_rect(x - 1, y - 1, SWATCH + 2, SWATCH + 2, i == E.sel ? fw_rgb(255, 220, 80) : fw_rgb(70, 70, 80));
    FwColor color = g ? fw__grid_color(g, v) : 0;
    fw_fill_rect(x, y, SWATCH, SWATCH, color ? color : fw_rgb(30, 30, 36));
    if (E.ground) fw_tileset_draw_value(E.ground, v, x, y, SWATCH, SWATCH);
    if (E.objects) fw_tileset_draw_value(E.objects, v, x, y, SWATCH, SWATCH);
    char label[32];
    if (i < 9) snprintf(label, sizeof label, "%d", (int)(i + 1));
    else label[0] = '\0';
    FwColor ink = i == E.sel ? fw_rgb(255, 220, 80) : fw_rgb(220, 220, 230);
    fw_draw_debug_text(label, x + SWATCH + 4, y + 4, ink);
    snprintf(label, sizeof label, "%.8s", E.brush[i].name);
    fw_draw_debug_text(label, x + SWATCH + 4, y + 16, ink);
}

FW_API void FW_CALL fw_editor_draw(void)
{
    FW_CHECK_INIT_VOID();
    if (!E.open || !fw__grid_peek(E.grid)) return;
    Grid *g = fw__grid_peek(E.grid);
    if (E.grid_lines) {                                /* la grilla, solo lo que se ve */
        int32_t c0, r0, c1, r1;
        fw__grid_view(g, &c0, &r0, &c1, &r1);
        for (int32_t r = r0; r <= r1; r++)
            for (int32_t c = c0; c <= c1; c++) fw_grid_draw_cell(E.grid, c, r, fw_rgba(255, 255, 255, 40), FW_FALSE);
    }
    outline_cells(0, 0, g->cols - 1, g->rows - 1, fw_rgba(255, 255, 255, 120));   /* borde del mapa */
    if (E.rect_drag && E.hover_c >= 0) outline_cells(E.rect_c, E.rect_r, E.hover_c, E.hover_r, fw_rgb(255, 220, 80));
    else if (E.hover_c >= 0) fw_grid_draw_cell(E.grid, E.hover_c, E.hover_r, fw_rgb(255, 255, 255), FW_FALSE);

    fw_camera_reset();                                 /* lo de arriba, en la pantalla */
    float sh = (float)fw_screen_height(), sw = (float)fw_screen_width();
    fw_fill_rect(0, 0, PANEL_W, sh, fw_rgba(20, 20, 26, 220));
    for (int32_t i = 0; i < E.nbrush; i++)
        draw_swatch(i, 5, TOP_H + 5 + (float)i * (SWATCH + 4));
    static const char *tools[3] = { "B lapiz", "R rectangulo", "F balde" };
    for (int32_t t = 0; t < 3; t++) {
        float y = sh - 50 + (float)t * 12;
        fw_draw_debug_text(tools[t], 6, y, t == E.tool ? fw_rgb(255, 220, 80) : fw_rgb(160, 160, 170));
    }
    fw_draw_debug_text("G grilla", 6, sh - 14, fw_rgb(160, 160, 170));
    fw_fill_rect(0, 0, sw, TOP_H, fw_rgba(20, 20, 26, 230));
    char top[160];
    int32_t v = E.hover_c >= 0 ? g->cells[E.hover_r * g->cols + E.hover_c] : 0;
    const char *name = strrchr(E.path, '/');
    name = name ? name + 1 : E.path;
    snprintf(top, sizeof top, "EDITOR %.40s%s  %d,%d '%c'  deshacer %d  Ctrl+S guardar",
             name[0] ? name : "(sin archivo)", E.dirty ? " *" : "",
             (int)E.hover_c, (int)E.hover_r, v >= 32 && v < 127 ? (char)v : ' ', (int)E.nundo);
    fw_draw_debug_text(top, 4, 3, fw_rgb(240, 240, 240));
    fw_camera_set(E.cam_x, E.cam_y, E.zoom, 0);         /* la camara queda como estaba */
}
