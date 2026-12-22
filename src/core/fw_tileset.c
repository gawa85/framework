/* fw_tileset.c - Dibujar un FwGrid con imagenes (ver fw_tileset.h).
 * SOLID: el mapa no sabe de imagenes y el tileset no guarda casillas: solo
 * lee el mapa al dibujar. La posicion de cada casilla la da la forma del
 * mapa (fw_grid_shape), asi el mismo codigo sirve en cuadrado e isometrico;
 * en isometrico las imagenes entran en la cola ordenada de fw_iso. */
#include "fw_internal.h"
#include "fw_handles.h"
#include "fw_grid_shape.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { R_NONE, R_TILE, R_AUTO };

typedef struct {
    int8_t  kind;
    int8_t  mode;
    bool    raised;
    int32_t first, count;          /* R_TILE: count variantes desde first */
    int16_t under;                 /* valor que se dibuja abajo (-1 = nada) */
    int32_t steps, stride;         /* animacion */
    float   fps;
    bool    joins[256];
} Rule;

typedef struct {
    FwTexture sheet;
    int32_t   tw, th;
    Rule      rules[256];
} Tileset;

static FwPool g_pool;
static double g_clock;             /* reloj de las animaciones (respeta fw_set_time_scale) */
static int32_t g_blob[47];         /* numero de vecinas de cada tile blob */
static int8_t  g_blob_index[256];  /* y al reves */

static void free_tileset(void *p) { free(p); }

static void build_blob_table(void)
{
    int32_t n = 0;
    for (int32_t m = 0; m < 256; m++) {
        int32_t keep = m & (1 | 4 | 16 | 64);                  /* los lados */
        if ((m & 2) && (m & 1) && (m & 4)) keep |= 2;           /* NE con N y E */
        if ((m & 8) && (m & 4) && (m & 16)) keep |= 8;          /* SE con E y S */
        if ((m & 32) && (m & 16) && (m & 64)) keep |= 32;       /* SO con S y O */
        if ((m & 128) && (m & 64) && (m & 1)) keep |= 128;      /* NO con O y N */
        if (keep == m) { g_blob_index[m] = (int8_t)n; g_blob[n++] = m; }
    }
    for (int32_t m = 0; m < 256; m++) {                        /* los que sobran -> su forma reducida */
        int32_t keep = m & (1 | 4 | 16 | 64);
        if ((m & 2) && (m & 1) && (m & 4)) keep |= 2;
        if ((m & 8) && (m & 4) && (m & 16)) keep |= 8;
        if ((m & 32) && (m & 16) && (m & 64)) keep |= 32;
        if ((m & 128) && (m & 64) && (m & 1)) keep |= 128;
        g_blob_index[m] = g_blob_index[keep];
    }
}

static bool ts_init(void) { fw__pool_init(&g_pool); g_clock = 0; build_blob_table(); return true; }
static void ts_shutdown(void) { fw__pool_clear(&g_pool, free_tileset); }
static void ts_begin_frame(void) { g_clock += fw_delta(); }
static void ts_debug_text(char *out, size_t size) { snprintf(out, size, "tilesets: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__tileset_subsystem = {
    .name = "tileset",
    .init = ts_init,
    .shutdown = ts_shutdown,
    .begin_frame = ts_begin_frame,
    .debug_text = ts_debug_text,
};

static Tileset *get(FwTileset h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Tileset *t = fw__pool_get(&g_pool, h);
    if (!t) fw__set_error("%s: tileset invalido (%u)", fn, (unsigned)h);
    return t;
}

FW_API FwTileset FW_CALL fw_tileset_create(FwTexture sheet, int32_t tile_w, int32_t tile_h)
{
    FW_CHECK_INIT(FW_NONE);
    if (tile_w <= 0 || tile_h <= 0) { fw__set_error("fw_tileset_create: tamano de tile invalido"); return FW_NONE; }
    if (!fw_texture_is_valid(sheet)) { fw__set_error("fw_tileset_create: textura invalida (%u)", (unsigned)sheet); return FW_NONE; }
    Tileset *t = calloc(1, sizeof *t);
    if (!t) { fw__set_error("fw_tileset_create: sin memoria"); return FW_NONE; }
    t->sheet = sheet;
    t->tw = tile_w;
    t->th = tile_h;
    for (int i = 0; i < 256; i++) t->rules[i].under = -1;
    FwTileset h = fw__pool_add(&g_pool, t);
    if (!h) { free(t); fw__set_error("fw_tileset_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_tileset_free(FwTileset h)
{
    FW_CHECK_INIT_VOID();
    Tileset *t = fw__pool_remove(&g_pool, h);
    free(t);
}

/* Cada regla se aplica a todos los valores de chars */
#define EACH_CHAR(chars) for (const unsigned char *p_ = (const unsigned char *)(chars); p_ && *p_; p_++)

static bool check_chars(const char *chars, const char *fn)
{
    if (chars && *chars) return true;
    fw__set_error("%s: falta a que casillas se aplica", fn);
    return false;
}

FW_API void FW_CALL fw_tileset_set_tile(FwTileset h, const char *chars, int32_t frame)
{
    fw_tileset_set_variants(h, chars, frame, 1);
}

FW_API void FW_CALL fw_tileset_set_variants(FwTileset h, const char *chars, int32_t first_frame, int32_t count)
{
    Tileset *t = get(h, "fw_tileset_set_variants");
    if (!t || !check_chars(chars, "fw_tileset_set_variants")) return;
    if (first_frame < 0 || count < 1) { fw__set_error("fw_tileset_set_variants: cuadros invalidos"); return; }
    EACH_CHAR(chars) {
        Rule *r = &t->rules[*p_];
        r->kind = R_TILE;
        r->first = first_frame;
        r->count = count;
    }
}

FW_API void FW_CALL fw_tileset_set_autotile(FwTileset h, const char *chars, int32_t first_frame,
                                            int32_t mode, const char *joins)
{
    Tileset *t = get(h, "fw_tileset_set_autotile");
    if (!t || !check_chars(chars, "fw_tileset_set_autotile")) return;
    if (mode != FW_AUTOTILE_EDGES && mode != FW_AUTOTILE_BLOB) { fw__set_error("fw_tileset_set_autotile: modo invalido (%d)", (int)mode); return; }
    if (first_frame < 0) { fw__set_error("fw_tileset_set_autotile: cuadro invalido"); return; }
    if (!joins || !*joins) joins = chars;
    EACH_CHAR(chars) {
        Rule *r = &t->rules[*p_];
        r->kind = R_AUTO;
        r->mode = (int8_t)mode;
        r->first = first_frame;
        memset(r->joins, 0, sizeof r->joins);
        for (const unsigned char *j = (const unsigned char *)joins; *j; j++) r->joins[*j] = true;
    }
}

FW_API void FW_CALL fw_tileset_set_animation(FwTileset h, const char *chars, int32_t steps, float fps, int32_t stride)
{
    Tileset *t = get(h, "fw_tileset_set_animation");
    if (!t || !check_chars(chars, "fw_tileset_set_animation")) return;
    if (steps < 1 || fps <= 0 || stride < 1) { fw__set_error("fw_tileset_set_animation: pasos, velocidad o distancia invalidos"); return; }
    EACH_CHAR(chars) {
        t->rules[*p_].steps = steps;
        t->rules[*p_].fps = fps;
        t->rules[*p_].stride = stride;
    }
}

FW_API void FW_CALL fw_tileset_set_under(FwTileset h, const char *chars, int32_t under)
{
    Tileset *t = get(h, "fw_tileset_set_under");
    if (!t || !check_chars(chars, "fw_tileset_set_under")) return;
    if (under < -1 || under > 255) { fw__set_error("fw_tileset_set_under: valor invalido (%d)", (int)under); return; }
    EACH_CHAR(chars) t->rules[*p_].under = (int16_t)under;
}

FW_API void FW_CALL fw_tileset_set_raised(FwTileset h, const char *chars, FwBool raised)
{
    Tileset *t = get(h, "fw_tileset_set_raised");
    if (!t || !check_chars(chars, "fw_tileset_set_raised")) return;
    EACH_CHAR(chars) t->rules[*p_].raised = raised != 0;
}

FW_API void FW_CALL fw_tileset_clear(FwTileset h, const char *chars)
{
    Tileset *t = get(h, "fw_tileset_clear");
    if (!t || !check_chars(chars, "fw_tileset_clear")) return;
    EACH_CHAR(chars) {
        memset(&t->rules[*p_], 0, sizeof t->rules[*p_]);
        t->rules[*p_].under = -1;
    }
}

/* ---- Autotiling ------------------------------------------------------------------ */
static bool joined(const Grid *g, const bool *joins, int32_t c, int32_t r)
{
    if (!fw__grid_inside(g, c, r)) return true;               /* el borde del mapa no corta */
    int32_t v = g->cells[r * g->cols + c];
    return v >= 0 && v < 256 && joins[v];
}

static int32_t auto_index(const Grid *g, const bool *joins, int32_t mode, int32_t c, int32_t r)
{
    int32_t n = joined(g, joins, c, r - 1), e = joined(g, joins, c + 1, r);
    int32_t s = joined(g, joins, c, r + 1), w = joined(g, joins, c - 1, r);
    if (mode == FW_AUTOTILE_EDGES) return n | e << 1 | s << 2 | w << 3;
    int32_t m = n | e << 2 | s << 4 | w << 6;
    m |= joined(g, joins, c + 1, r - 1) << 1;
    m |= joined(g, joins, c + 1, r + 1) << 3;
    m |= joined(g, joins, c - 1, r + 1) << 5;
    m |= joined(g, joins, c - 1, r - 1) << 7;
    return g_blob_index[m];
}

/* Una variante por casilla, siempre la misma (no titila al moverse la camara) */
static uint32_t cell_hash(int32_t c, int32_t r)
{
    uint32_t h = (uint32_t)c * 73856093u ^ (uint32_t)r * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return h;
}

static int32_t frame_for(const Tileset *t, const Grid *g, int32_t value, int32_t c, int32_t r)
{
    if (value < 0 || value > 255) return -1;
    const Rule *rule = &t->rules[value];
    int32_t f;
    if (rule->kind == R_TILE) f = rule->first + (rule->count > 1 ? (int32_t)(cell_hash(c, r) % (uint32_t)rule->count) : 0);
    else if (rule->kind == R_AUTO) f = rule->first + auto_index(g, rule->joins, rule->mode, c, r);
    else return -1;
    if (rule->steps > 1) f += ((int32_t)floor(g_clock * rule->fps) % rule->steps) * rule->stride;
    return f;
}

static bool can_autotile(const Grid *g) { return g->shape != &fw__grid_hex; }

FW_API int32_t FW_CALL fw_autotile_index(FwGrid grid, int32_t col, int32_t row, int32_t mode, const char *joins)
{
    FW_CHECK_INIT(-1);
    Grid *g = fw__grid_peek(grid);
    if (!g) { fw__set_error("fw_autotile_index: mapa invalido (%u)", (unsigned)grid); return -1; }
    if (mode != FW_AUTOTILE_EDGES && mode != FW_AUTOTILE_BLOB) { fw__set_error("fw_autotile_index: modo invalido (%d)", (int)mode); return -1; }
    if (!fw__grid_inside(g, col, row)) return -1;
    bool j[256] = { false };
    for (const unsigned char *p = (const unsigned char *)(joins ? joins : ""); *p; p++) j[*p] = true;
    return auto_index(g, j, mode, col, row);
}

FW_API int32_t FW_CALL fw_autotile_blob_mask(int32_t index)
{
    FW_CHECK_INIT(-1);
    return index >= 0 && index < 47 ? g_blob[index] : -1;
}

FW_API int32_t FW_CALL fw_tileset_frame(FwTileset h, FwGrid grid, int32_t col, int32_t row)
{
    Tileset *t = get(h, "fw_tileset_frame");
    Grid *g = fw__grid_peek(grid);
    if (!t) return -1;
    if (!g) { fw__set_error("fw_tileset_frame: mapa invalido (%u)", (unsigned)grid); return -1; }
    if (!fw__grid_inside(g, col, row)) return -1;
    return frame_for(t, g, g->cells[row * g->cols + col], col, row);
}

/* ---- Dibujo ----------------------------------------------------------------------- */
static void draw_frame(const Tileset *t, const Grid *g, int32_t frame, int32_t c, int32_t r, bool raised, bool iso)
{
    int32_t cols = fw_texture_width(t->sheet) / t->tw;
    if (frame < 0 || cols <= 0) return;
    float sx = (float)((frame % cols) * t->tw), sy = (float)((frame / cols) * t->th);
    if (sy + (float)t->th > (float)fw_texture_height(t->sheet)) return;   /* fuera de la hoja */
    float cx, cy;
    g->shape->center(g, c, r, &cx, &cy);
    float x = cx - (float)t->tw * 0.5f;
    float y = cy + g->ch * 0.5f - (float)t->th;          /* apoyada en el borde de abajo */
    if (iso) fw__iso_queue_region(t->sheet, sx, sy, (float)t->tw, (float)t->th, x, y, FW_FLIP_NONE,
                                  (float)(c + r + 1), !raised);
    else fw_draw_texture_ex(t->sheet, sx, sy, (float)t->tw, (float)t->th, x, y, (float)t->tw, (float)t->th,
                            0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

FW_API void FW_CALL fw_tileset_draw(FwTileset h, FwGrid grid)
{
    Tileset *t = get(h, "fw_tileset_draw");
    Grid *g = fw__grid_peek(grid);
    if (!t) return;
    if (!g) { fw__set_error("fw_tileset_draw: mapa invalido (%u)", (unsigned)grid); return; }
    if (!can_autotile(g)) {
        for (int i = 0; i < 256; i++)
            if (t->rules[i].kind == R_AUTO) { fw__set_error("fw_tileset_draw: el autotiling es para mapas cuadrados o isometricos"); break; }
    }
    bool iso = g->shape == &fw__grid_iso;
    int32_t c0, r0, c1, r1;
    fw__grid_view(g, &c0, &r0, &c1, &r1);
    r1 += 2;                                             /* lo alto de las de abajo entra desde afuera */
    if (r1 >= g->rows) r1 = g->rows - 1;
    if (iso) { c1 += 2; if (c1 >= g->cols) c1 = g->cols - 1; }
    /* en cuadrado: primero los pisos de todo y despues los altos, fila por fila */
    for (int pass = 0; pass < (iso ? 1 : 2); pass++)
        for (int32_t r = r0; r <= r1; r++)
            for (int32_t c = c0; c <= c1; c++) {
                int32_t v = g->cells[r * g->cols + c];
                if (v < 0 || v > 255) continue;
                const Rule *rule = &t->rules[v];
                if (rule->kind == R_AUTO && !can_autotile(g)) continue;
                bool floor_pass = iso || pass == 0;          /* lo de abajo siempre va con los pisos */
                if (floor_pass && rule->under >= 0)
                    draw_frame(t, g, frame_for(t, g, rule->under, c, r), c, r, false, iso);
                if (iso || rule->raised == (pass == 1))
                    draw_frame(t, g, frame_for(t, g, v, c, r), c, r, rule->raised, iso);
            }
}
