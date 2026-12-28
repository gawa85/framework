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

#define MAX_LIST    47
#define MAX_REGIONS 4096

typedef struct {
    int8_t  kind;
    int8_t  mode;
    bool    raised;
    int32_t first, count;          /* R_TILE: count variantes desde first */
    int32_t list[MAX_LIST];        /* si nlist > 0: los cuadros salen de la lista, no de first */
    int8_t  nlist;
    int16_t under;                 /* valor que se dibuja abajo (-1 = nada) */
    int32_t steps, stride;         /* animacion */
    float   fps;
    bool    joins[256];
} Rule;

/* Un cuadro con su recorte propio: el punto (ax, ay) de la imagen va en el
 * centro de la casilla (asi una pared alta o un piso ancho caen donde deben) */
typedef struct { float sx, sy, sw, sh, ax, ay; bool set; } Region;

typedef struct {
    FwTexture sheet;
    bool      owns_sheet;
    int32_t   tw, th;
    Region   *regions;             /* NULL si todos los cuadros son de la grilla */
    int32_t   nregions;
    Rule      rules[256];
} Tileset;

static FwPool g_pool;
static double g_clock;             /* reloj de las animaciones (respeta fw_set_time_scale) */
static int32_t g_blob[47];         /* numero de vecinas de cada tile blob */
static int8_t  g_blob_index[256];  /* y al reves */

static void free_tileset(void *p)
{
    Tileset *t = p;
    if (t->owns_sheet && fw__ctx.initialized) fw_texture_free(t->sheet);
    free(t->regions);
    free(t);
}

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
    if (t) free_tileset(t);
}

FW_API void FW_CALL fw_tileset_set_region(FwTileset h, int32_t frame, float sx, float sy, float sw, float sh,
                                          float anchor_x, float anchor_y)
{
    Tileset *t = get(h, "fw_tileset_set_region");
    if (!t) return;
    if (frame < 0 || frame >= MAX_REGIONS || sw <= 0 || sh <= 0) {
        fw__set_error("fw_tileset_set_region: cuadro (0..%d) o tamano invalido", MAX_REGIONS - 1);
        return;
    }
    if (frame >= t->nregions) {
        int32_t n = frame + 1 > t->nregions * 2 ? frame + 1 : t->nregions * 2;
        Region *p = realloc(t->regions, (size_t)n * sizeof *p);
        if (!p) { fw__set_error("fw_tileset_set_region: sin memoria"); return; }
        memset(p + t->nregions, 0, (size_t)(n - t->nregions) * sizeof *p);
        t->regions = p;
        t->nregions = n;
    }
    t->regions[frame] = (Region){ sx, sy, sw, sh, anchor_x, anchor_y, true };
}

/* { "image": "mazmorra.png", "tile_w": 96, "tile_h": 48,
 *   "tiles": [ { "id": 16, "x": 0, "y": 0, "w": 96, "h": 48, "ox": 48, "oy": 24 }, ... ] } */
FW_API FwTileset FW_CALL fw_tileset_load(const char *json_path)
{
    FW_CHECK_INIT(FW_NONE);
    FwData data = json_path ? fw_data_load(json_path) : 0;
    if (!data) { fw__set_error("fw_tileset_load: no se pudo leer '%s'", json_path ? json_path : ""); return FW_NONE; }
    char image[512];
    const char *name = fw_data_get_text(data, "image", "");
    const char *slash = strrchr(json_path, '/'), *back = strrchr(json_path, '\\');
    if (back && (!slash || back > slash)) slash = back;
    int dir = slash ? (int)(slash - json_path + 1) : 0;
    snprintf(image, sizeof image, "%.*s%s", dir, json_path, name);
    FwTexture sheet = name[0] ? fw_texture_load(image) : 0;
    if (!sheet) {
        fw__set_error("fw_tileset_load: no se pudo abrir la imagen '%s'", image);
        fw_data_free(data);
        return FW_NONE;
    }
    FwTileset h = fw_tileset_create(sheet, (int32_t)fw_data_get_number(data, "tile_w", 32),
                                    (int32_t)fw_data_get_number(data, "tile_h", 32));
    Tileset *t = h ? fw__pool_get(&g_pool, h) : NULL;
    if (!t) { fw_texture_free(sheet); fw_data_free(data); return FW_NONE; }
    t->owns_sheet = true;
    int32_t n = fw_data_count(data, "tiles");
    for (int32_t i = 0; i < n; i++) {
        char k[64];
        #define FIELD(f) (snprintf(k, sizeof k, "tiles[%d].%s", (int)i, f), (float)fw_data_get_number(data, k, 0))
        fw_tileset_set_region(h, (int32_t)FIELD("id"), FIELD("x"), FIELD("y"), FIELD("w"), FIELD("h"), FIELD("ox"), FIELD("oy"));
        #undef FIELD
    }
    fw_data_free(data);
    return h;
}

/* "16,17,36" -> cuadros; cuantos leyo, -1 si esta mal escrito */
static int32_t parse_frames(const char *text, int32_t *out, int32_t max)
{
    int32_t n = 0;
    const char *s = text ? text : "";
    while (*s) {
        while (*s == ' ' || *s == ',') s++;
        if (!*s) break;
        if (n == max) return -1;
        if (s[0] == '-' && s[1] == '1' && (s[2] < '0' || s[2] > '9')) {   /* -1: no se dibuja nada */
            out[n++] = -1;
            s += 2;
        } else {
            if (*s < '0' || *s > '9') return -1;
            int32_t v = 0;
            while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
            out[n++] = v;
        }
        while (*s == ' ') s++;
        if (*s && *s != ',') return -1;
    }
    return n;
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

FW_API void FW_CALL fw_tileset_set_variant_list(FwTileset h, const char *chars, const char *frames)
{
    Tileset *t = get(h, "fw_tileset_set_variant_list");
    if (!t || !check_chars(chars, "fw_tileset_set_variant_list")) return;
    int32_t list[MAX_LIST];
    int32_t n = parse_frames(frames, list, MAX_LIST);
    if (n <= 0) { fw__set_error("fw_tileset_set_variant_list: lista invalida '%s' (ej: \"16,17,36\", hasta %d)", frames ? frames : "", MAX_LIST); return; }
    EACH_CHAR(chars) {
        Rule *r = &t->rules[*p_];
        r->kind = R_TILE;
        r->first = list[0];
        r->count = n;
        memcpy(r->list, list, sizeof list);
        r->nlist = (int8_t)n;
    }
}

FW_API void FW_CALL fw_tileset_set_autotile_list(FwTileset h, const char *chars, const char *frames,
                                                 int32_t mode, const char *joins)
{
    Tileset *t = get(h, "fw_tileset_set_autotile_list");
    if (!t || !check_chars(chars, "fw_tileset_set_autotile_list")) return;
    int32_t list[MAX_LIST];
    int32_t n = parse_frames(frames, list, MAX_LIST);
    int32_t need = mode == FW_AUTOTILE_EDGES ? 16 : 47;
    if (mode != FW_AUTOTILE_EDGES && mode != FW_AUTOTILE_BLOB) { fw__set_error("fw_tileset_set_autotile_list: modo invalido (%d)", (int)mode); return; }
    if (n != need) { fw__set_error("fw_tileset_set_autotile_list: hacen falta %d cuadros y hay %d", (int)need, (int)n); return; }
    fw_tileset_set_autotile(h, chars, list[0] < 0 ? 0 : list[0], mode, joins);   /* -1 vale en la lista */
    EACH_CHAR(chars) {
        memcpy(t->rules[*p_].list, list, sizeof list);
        t->rules[*p_].nlist = (int8_t)n;
    }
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
        r->nlist = 0;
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
        r->nlist = 0;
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
    int32_t v;
    if (fw__grid_inside(g, c, r)) v = g->cells[r * g->cols + c];
    else if (g->outside && (v = g->outside(g->outside_ctx, g, c, r)) >= 0) {}   /* pedazo vecino */
    else return true;                                         /* el borde del mapa no corta */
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
    int32_t k;
    if (rule->kind == R_TILE) k = rule->count > 1 ? (int32_t)(cell_hash(c, r) % (uint32_t)rule->count) : 0;
    else if (rule->kind == R_AUTO) k = auto_index(g, rule->joins, rule->mode, c, r);
    else return -1;
    f = rule->nlist > 0 ? rule->list[k < rule->nlist ? k : 0] : rule->first + k;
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
    if (frame >= 0 && frame < t->nregions && t->regions[frame].set) {   /* recorte propio */
        const Region *rg = &t->regions[frame];
        float cx, cy;
        g->shape->center(g, c, r, &cx, &cy);
        float x = cx - rg->ax, y = cy - rg->ay;
        if (raised && !iso && fw_sort_is_active()) fw_sort_depth(cy + g->ch * 0.5f);   /* con los personajes */
        if (iso) fw__iso_queue_region(t->sheet, rg->sx, rg->sy, rg->sw, rg->sh, x, y, FW_FLIP_NONE, (float)(c + r + 1), !raised);
        else fw_draw_texture_ex(t->sheet, rg->sx, rg->sy, rg->sw, rg->sh, x, y, rg->sw, rg->sh, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
        return;
    }
    int32_t cols = fw_texture_width(t->sheet) / t->tw;
    if (frame < 0 || cols <= 0) return;
    float sx = (float)((frame % cols) * t->tw), sy = (float)((frame / cols) * t->th);
    if (sy + (float)t->th > (float)fw_texture_height(t->sheet)) return;   /* fuera de la hoja */
    float cx, cy;
    g->shape->center(g, c, r, &cx, &cy);
    float x = cx - (float)t->tw * 0.5f;
    float y = cy + g->ch * 0.5f - (float)t->th;          /* apoyada en el borde de abajo */
    if (raised && !iso && fw_sort_is_active()) fw_sort_depth(cy + g->ch * 0.5f);
    if (iso) fw__iso_queue_region(t->sheet, sx, sy, (float)t->tw, (float)t->th, x, y, FW_FLIP_NONE,
                                  (float)(c + r + 1), !raised);
    else fw_draw_texture_ex(t->sheet, sx, sy, (float)t->tw, (float)t->th, x, y, (float)t->tw, (float)t->th,
                            0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

static void draw_parts(Tileset *t, Grid *g, int first_pass, int last_pass);

static void draw_value(const Tileset *t, int32_t value, float x, float y, float w, float h, int depth)
{
    if (value < 0 || value > 255 || depth > 2) return;
    const Rule *rule = &t->rules[value];
    if (rule->kind == R_NONE) return;
    if (rule->under >= 0) draw_value(t, rule->under, x, y, w, h, depth + 1);   /* el pasto bajo el arbol */
    int32_t k = 0;
    if (rule->kind == R_AUTO) k = rule->mode == FW_AUTOTILE_EDGES ? 15 : g_blob_index[255];
    int32_t f = rule->nlist > 0 ? rule->list[k < rule->nlist ? k : 0] : rule->first + k;
    float sx, sy, sw, sh;
    if (f >= 0 && f < t->nregions && t->regions[f].set) {
        const Region *rg = &t->regions[f];
        sx = rg->sx; sy = rg->sy; sw = rg->sw; sh = rg->sh;
    } else {
        int32_t cols = fw_texture_width(t->sheet) / t->tw;
        if (f < 0 || cols <= 0) return;
        sx = (float)((f % cols) * t->tw); sy = (float)((f / cols) * t->th);
        sw = (float)t->tw; sh = (float)t->th;
    }
    float s = w / sw < h / sh ? w / sw : h / sh;             /* entra entera, apoyada abajo */
    float dw = sw * s, dh = sh * s;
    fw_draw_texture_ex(t->sheet, sx, sy, sw, sh, x + (w - dw) * 0.5f, y + h - dh, dw, dh,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

FW_API void FW_CALL fw_tileset_draw_value(FwTileset h, int32_t value, float x, float y, float w, float hgt)
{
    Tileset *t = get(h, "fw_tileset_draw_value");
    if (t && w > 0 && hgt > 0) draw_value(t, value, x, y, w, hgt, 0);
}

FW_API void FW_CALL fw_tileset_draw(FwTileset h, FwGrid grid)
{
    fw_tileset_draw_part(h, grid, FW_TILESET_ALL);
}

FW_API void FW_CALL fw_tileset_draw_part(FwTileset h, FwGrid grid, int32_t part)
{
    Tileset *t = get(h, "fw_tileset_draw");
    Grid *g = fw__grid_peek(grid);
    if (!t) return;
    if (!g) { fw__set_error("fw_tileset_draw: mapa invalido (%u)", (unsigned)grid); return; }
    if (part < FW_TILESET_ALL || part > FW_TILESET_RAISED) {
        fw__set_error("fw_tileset_draw_part: parte invalida (%d)", (int)part);
        return;
    }
    if (part != FW_TILESET_ALL && g->shape == &fw__grid_iso) {
        fw__set_error("fw_tileset_draw_part: en isometrico se dibuja todo junto");
        return;
    }
    draw_parts(t, g, part == FW_TILESET_RAISED ? 1 : 0, part == FW_TILESET_FLOOR ? 0 : 1);
}

static void draw_parts(Tileset *t, Grid *g, int first_pass, int last_pass)
{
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
    bool sorting = !iso && fw_sort_is_active();
    if (iso) last_pass = 0;
    for (int pass = first_pass; pass <= last_pass; pass++) {
        if (sorting && pass == 0) fw_sort_depth(-1e30f);     /* los pisos, debajo de todo */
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
}
