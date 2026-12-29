/* fw_light.c - Luces y sombras 2D con un mapa de luz.
 *
 * El mapa de luz es una textura del tamano de la pantalla: arranca del color
 * ambiente y cada luz le SUMA su brillo. Para cada luz: en una textura
 * auxiliar se dibuja el degrade, se le pintan de negro las sombras (los
 * bordes de cada obstaculo que miran para atras, estirados lejos de la luz)
 * y el resultado se suma al mapa. Al final el mapa se MULTIPLICA sobre la
 * escena. Todo con el contrato FwRenderApi (destinos de dibujo y mezclas).
 *
 * Relieve: si el juego dibujo normales (fw_light_normals_begin/end), cada
 * luz se pinta con un shader (fw_luz.hlsl) que lee la normal de cada pixel
 * en vez del degrade fijo. Sin shaders se dibuja como siempre.
 *
 * SOLID: los obstaculos de un mapa salen de FwGridShape (sirve en cuadradas
 * y hexagonos); la luz no sabe que forma tienen las casillas. */
#include "fw_grid_shape.h"
#include "shaders/fw_luz_dxil.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LIGHTS 128
#define MAX_OCC 1024
#define MAX_GRIDS 4
#define GLOW 128
#define PI_F 3.14159265f

typedef struct { float x, y, r; FwColor c; bool cone; float angle, spread; } Light;

static struct {
    FwColor ambient;
    bool    shadows;
    Light   light[MAX_LIGHTS]; int32_t nl;
    float   occ[MAX_OCC][4];   int32_t no;
    struct { FwGrid g; char chars[32]; } grid[MAX_GRIDS]; int32_t ng;
    void   *map, *temp, *glow;
    int32_t w, h, last;
    float  *tri; int32_t ntri, cap;     /* floats */
    void   *normals;                    /* normales de la pantalla (relieve) */
    int32_t nw, nh;
    bool    normals_on, normals_open;   /* se dibujaron este frame / se esta dibujando */
    void   *before_normals;
    FwShader shader;
    bool    shader_tried;
    float   height, relief;
} L;

#define B (fw__ctx.backend)

static float height_at(const uint32_t *px, int32_t w, int32_t h, int32_t x, int32_t y)
{
    x = x < 0 ? 0 : x >= w ? w - 1 : x;
    y = y < 0 ? 0 : y >= h ? h - 1 : y;
    uint32_t c = px[y * w + x];
    float lum = 0.299f * (float)(c >> 24) + 0.587f * (float)((c >> 16) & 0xFF) + 0.114f * (float)((c >> 8) & 0xFF);
    return lum / 255.0f * (float)(c & 0xFF) / 255.0f;
}

static float falloff(float t) { return t >= 1 ? 0 : t <= 0 ? 1 : 1 - t * t * (3 - 2 * t); }

static bool light_init(void)
{
    memset(&L, 0, sizeof L);
    L.ambient = 0xFFFFFFFF;
    L.shadows = true;
    L.height = 48;
    L.relief = 1;
    return true;
}
static void free_tex(void **t) { if (*t) { B->render->texture_free(B->self, *t); *t = NULL; } }
static void light_shutdown(void)
{
    if (B) { free_tex(&L.map); free_tex(&L.temp); free_tex(&L.glow); free_tex(&L.normals); }
    free(L.tri);
    memset(&L, 0, sizeof L);                  /* el shader lo libera fw_shader */
}
static void light_begin_frame(void) { L.nl = L.no = L.ng = 0; L.normals_on = false; }
static void light_debug_text(char *out, size_t size) { snprintf(out, size, "luces: %d", (int)L.last); }

const FwSubsystem fw__light_subsystem = {
    .name = "light",
    .init = light_init,
    .shutdown = light_shutdown,
    .begin_frame = light_begin_frame,
    .debug_text = light_debug_text,
};

/* ---- API: juntar luces y obstaculos ------------------------------------------- */
FW_API void FW_CALL fw_light_set_ambient(FwColor c)   { FW_CHECK_INIT_VOID(); L.ambient = c | 0xFF; }
FW_API void FW_CALL fw_light_set_shadows(FwBool on)   { FW_CHECK_INIT_VOID(); L.shadows = on != 0; }

static void add(float x, float y, float r, FwColor c, bool cone, float angle, float spread)
{
    if (r <= 0) return;
    if (L.nl >= MAX_LIGHTS) { fw__set_error("fw_light_add: mas de %d luces en un frame", MAX_LIGHTS); return; }
    L.light[L.nl++] = (Light){ x, y, r, c, cone, angle, spread };
}
FW_API void FW_CALL fw_light_add(float x, float y, float r, FwColor c) { FW_CHECK_INIT_VOID(); add(x, y, r, c, false, 0, 180); }
FW_API void FW_CALL fw_light_add_cone(float x, float y, float r, FwColor c, float angle, float spread)
{
    FW_CHECK_INIT_VOID();
    add(x, y, r, c, spread < 180, angle, spread);
}

FW_API void FW_CALL fw_light_add_occluder(float x, float y, float w, float h)
{
    FW_CHECK_INIT_VOID();
    if (L.no >= MAX_OCC) { fw__set_error("fw_light_add_occluder: mas de %d obstaculos", MAX_OCC); return; }
    if (w < 0) { x += w; w = -w; }
    if (h < 0) { y += h; h = -h; }
    L.occ[L.no][0] = x; L.occ[L.no][1] = y; L.occ[L.no][2] = w; L.occ[L.no][3] = h;
    L.no++;
}

FW_API void FW_CALL fw_light_add_occluder_grid(FwGrid grid, const char *chars)
{
    FW_CHECK_INIT_VOID();
    if (!fw__grid_peek(grid)) { fw__set_error("fw_light_add_occluder_grid: mapa invalido (%u)", (unsigned)grid); return; }
    if (L.ng >= MAX_GRIDS) { fw__set_error("fw_light_add_occluder_grid: mas de %d mapas", MAX_GRIDS); return; }
    L.grid[L.ng].g = grid;
    snprintf(L.grid[L.ng].chars, sizeof L.grid[L.ng].chars, "%s", chars ? chars : "");
    L.ng++;
}

/* ---- Relieve: normales de la pantalla ----------------------------------------- */
FW_API void FW_CALL fw_light_set_height(float pixels) { FW_CHECK_INIT_VOID(); L.height = pixels < 1 ? 1 : pixels; }
FW_API void FW_CALL fw_light_set_relief(float strength)
{
    FW_CHECK_INIT_VOID();
    L.relief = strength < 0 ? 0 : strength > 1 ? 1 : strength;
}

static bool load_shader(void)
{
    if (!L.shader_tried) {
        L.shader_tried = true;
        if (fw_shader_formats() & FW_SHADER_FORMAT_DXIL)
            L.shader = fw__shader_from_memory(fw_luz_dxil, sizeof fw_luz_dxil, FW_SHADER_FORMAT_DXIL);
    }
    return L.shader != FW_NONE;
}

FW_API FwBool FW_CALL fw_light_relief_supported(void) { FW_CHECK_INIT(FW_FALSE); return load_shader(); }

FW_API void FW_CALL fw_light_normals_begin(void)
{
    FW_CHECK_INIT_VOID();
    if (L.normals_open) return;
    FW_BEFORE_DRAW();
    const FwRenderApi *R = B->render;
    int32_t w = fw_screen_width(), h = fw_screen_height();
    if (L.normals && (L.nw != w || L.nh != h)) free_tex(&L.normals);
    if (!L.normals) {
        L.normals = R->texture_create(B->self, w, h);
        if (!L.normals) return;
        L.nw = w;
        L.nh = h;
    }
    L.before_normals = fw__screen_target();
    R->set_target(B->self, L.normals);
    R->clear(B->self, 0x8080FFFF);                          /* plano: mira a la camara */
    fw__set_screen_target(L.normals);
    L.normals_open = L.normals_on = true;
}

FW_API void FW_CALL fw_light_normals_end(void)
{
    FW_CHECK_INIT_VOID();
    if (!L.normals_open) return;
    FW_BEFORE_DRAW();
    L.normals_open = false;
    fw__set_screen_target(L.before_normals);
    B->render->set_target(B->self, L.before_normals);
}

/* Relieve desde el brillo: lo claro sobresale. Normales como en OpenGL
 * (verde = arriba); el alfa se copia, asi lo transparente no tapa. */
void fw__normal_map_pixels(const uint32_t *in, uint32_t *out, int32_t w, int32_t h, float strength)
{
    #define ALTO_EN(x, y) height_at(in, w, h, x, y)
    for (int32_t y = 0; y < h; y++)
        for (int32_t x = 0; x < w; x++) {
            float gx = (ALTO_EN(x + 1, y - 1) + 2 * ALTO_EN(x + 1, y) + ALTO_EN(x + 1, y + 1))
                     - (ALTO_EN(x - 1, y - 1) + 2 * ALTO_EN(x - 1, y) + ALTO_EN(x - 1, y + 1));
            float gy = (ALTO_EN(x - 1, y + 1) + 2 * ALTO_EN(x, y + 1) + ALTO_EN(x + 1, y + 1))
                     - (ALTO_EN(x - 1, y - 1) + 2 * ALTO_EN(x, y - 1) + ALTO_EN(x + 1, y - 1));
            float nx = -gx * strength, ny = gy * strength, nz = 1;      /* ny: verde = arriba */
            float len = sqrtf(nx * nx + ny * ny + nz * nz);
            uint32_t r = (uint32_t)((nx / len * 0.5f + 0.5f) * 255 + 0.5f);
            uint32_t g = (uint32_t)((ny / len * 0.5f + 0.5f) * 255 + 0.5f);
            uint32_t b = (uint32_t)((nz / len * 0.5f + 0.5f) * 255 + 0.5f);
            out[y * w + x] = r << 24 | g << 16 | b << 8 | (in[y * w + x] & 0xFF);
        }
    #undef ALTO_EN
}

FW_API FwTexture FW_CALL fw_texture_normal_map(FwTexture tex, float strength)
{
    FW_CHECK_INIT(FW_NONE);
    void *native;
    float src[4];
    if (!fw__texture_source(tex, &native, src)) { fw__set_error("fw_texture_normal_map: textura invalida (%u)", (unsigned)tex); return FW_NONE; }
    const FwRenderApi *R = B->render;
    if (!R->read_pixels) { fw__set_error("fw_texture_normal_map: este backend no lee pixeles"); return FW_NONE; }
    int32_t w = (int32_t)src[2], h = (int32_t)src[3], rw = 0, rh = 0;
    void *copia = R->texture_create(B->self, w, h);
    if (!copia) return FW_NONE;
    FW_BEFORE_DRAW();
    R->set_target(B->self, copia);
    R->clear(B->self, 0x00000000);
    R->texture_blend(B->self, native, FW_BLEND_NONE);       /* copia exacta, con su alfa */
    float dst[4] = { 0, 0, (float)w, (float)h };
    R->texture_draw(B->self, native, src, dst, 0, 0, 0, FW_FLIP_NONE, 0xFFFFFFFF);
    R->texture_blend(B->self, native, FW_BLEND_ALPHA);
    uint32_t *px = R->read_pixels(B->self, &rw, &rh);
    R->set_target(B->self, fw__screen_target());
    R->texture_free(B->self, copia);
    if (!px) return FW_NONE;
    if (rw != w || rh != h) { free(px); fw__set_error("fw_texture_normal_map: no se pudieron leer los pixeles"); return FW_NONE; }
    uint32_t *out = malloc((size_t)w * (size_t)h * sizeof *out);
    if (!out) { free(px); return FW_NONE; }
    fw__normal_map_pixels(px, out, w, h, strength);
    FwTexture result = fw_texture_from_pixels(w, h, out);
    free(px);
    free(out);
    return result;
}

/* ---- Sombras ------------------------------------------------------------------- */
static void push_tri(float ax, float ay, float bx, float by, float cx, float cy)
{
    if (L.ntri + 6 > L.cap) {
        int32_t cap = L.cap ? L.cap * 2 : 1536;
        float *t = realloc(L.tri, (size_t)cap * sizeof *t);
        if (!t) return;
        L.tri = t; L.cap = cap;
    }
    float v[6] = { ax, ay, bx, by, cx, cy };
    for (int i = 0; i < 6; i += 2) fw__cam_apply(&v[i], &v[i + 1]);
    memcpy(L.tri + L.ntri, v, sizeof v);
    L.ntri += 6;
}

/* Poligono en el mundo (sentido horario en pantalla): cada borde que mira
 * para el lado contrario a la luz tira una sombra larga. */
static void shadow_poly(const Light *l, const float *xy, int32_t n)
{
    float far = l->r * 3;
    for (int32_t i = 0; i < n; i++) {
        int32_t j = (i + 1) % n;
        float ax = xy[2 * i], ay = xy[2 * i + 1], bx = xy[2 * j], by = xy[2 * j + 1];
        float nx = by - ay, ny = -(bx - ax);                        /* normal hacia afuera */
        float mx = (ax + bx) / 2 - l->x, my = (ay + by) / 2 - l->y;
        if (nx * mx + ny * my <= 0) continue;                       /* mira a la luz: iluminado */
        float da = sqrtf((ax - l->x) * (ax - l->x) + (ay - l->y) * (ay - l->y)) + 1e-4f;
        float db = sqrtf((bx - l->x) * (bx - l->x) + (by - l->y) * (by - l->y)) + 1e-4f;
        float fax = ax + (ax - l->x) / da * far, fay = ay + (ay - l->y) / da * far;
        float fbx = bx + (bx - l->x) / db * far, fby = by + (by - l->y) / db * far;
        push_tri(ax, ay, bx, by, fbx, fby);
        push_tri(ax, ay, fbx, fby, fax, fay);
    }
}

static void collect_shadows(const Light *l)
{
    L.ntri = 0;
    for (int32_t i = 0; i < L.no; i++) {
        const float *o = L.occ[i];
        if (o[0] > l->x + l->r || o[1] > l->y + l->r || o[0] + o[2] < l->x - l->r || o[1] + o[3] < l->y - l->r) continue;
        float xy[8] = { o[0], o[1], o[0] + o[2], o[1], o[0] + o[2], o[1] + o[3], o[0], o[1] + o[3] };
        shadow_poly(l, xy, 4);
    }
    for (int32_t k = 0; k < L.ng; k++) {
        const Grid *g = fw__grid_peek(L.grid[k].g);
        if (!g) continue;
        int32_t c0, r0, c1, r1, lc, lr;
        g->shape->cell_at(g, l->x - l->r, l->y - l->r, &c0, &r0);
        g->shape->cell_at(g, l->x + l->r, l->y + l->r, &c1, &r1);
        g->shape->cell_at(g, l->x, l->y, &lc, &lr);      /* la casilla de la luz no la tapa: */
        float xy[FW_GRID_MAX_CORNERS * 2];               /* una antorcha pegada a la pared   */
        for (int32_t r = r0 - 1; r <= r1 + 1; r++)
            for (int32_t c = c0 - 1; c <= c1 + 1; c++) {
                if (c == lc && r == lr) continue;
                if (!fw__grid_inside(g, c, r) || !fw__grid_in_chars(g->cells[r * g->cols + c], L.grid[k].chars)) continue;
                shadow_poly(l, xy, g->shape->corners(g, c, r, xy));
            }
    }
}

/* Cono: tapa de negro todo lo que queda fuera del angulo. */
static void cone_mask(const Light *l)
{
    float far = l->r * 1.5f, a0 = (l->angle + l->spread) * PI_F / 180, a1 = (l->angle + 360 - l->spread) * PI_F / 180;
    int32_t steps = 24;
    for (int32_t i = 0; i < steps; i++) {
        float t0 = a0 + (a1 - a0) * (float)i / (float)steps, t1 = a0 + (a1 - a0) * (float)(i + 1) / (float)steps;
        push_tri(l->x, l->y, l->x + cosf(t0) * far, l->y + sinf(t0) * far, l->x + cosf(t1) * far, l->y + sinf(t1) * far);
    }
}

/* ---- Dibujo ---------------------------------------------------------------------- */
static bool ensure_textures(int32_t w, int32_t h)
{
    const FwRenderApi *R = B->render;
    if (!L.glow) {
        uint32_t *px = malloc((size_t)GLOW * GLOW * sizeof *px);
        if (!px) return false;
        for (int32_t y = 0; y < GLOW; y++)
            for (int32_t x = 0; x < GLOW; x++) {
                float dx = ((float)x + 0.5f) / (GLOW / 2) - 1, dy = ((float)y + 0.5f) / (GLOW / 2) - 1;
                uint32_t v = (uint32_t)(falloff(sqrtf(dx * dx + dy * dy)) * 255.0f + 0.5f);
                px[y * GLOW + x] = (v << 24) | (v << 16) | (v << 8) | 0xFF;
            }
        L.glow = R->texture_from_pixels(B->self, GLOW, GLOW, px);
        free(px);
        if (!L.glow) return false;
        R->texture_filter(B->self, L.glow, FW_FILTER_LINEAR);
    }
    if (!L.map || L.w != w || L.h != h) {
        free_tex(&L.map); free_tex(&L.temp);
        L.map = R->texture_create(B->self, w, h);
        L.temp = R->texture_create(B->self, w, h);
        if (!L.map || !L.temp) { free_tex(&L.map); free_tex(&L.temp); return false; }
        L.w = w; L.h = h;
    }
    return true;
}

FW_API void FW_CALL fw_light_draw(void)
{
    FW_CHECK_INIT_VOID();
    if (fw_sort_is_active()) fw_sort_end();                    /* la luz va encima de todo lo ordenado */
    FW_BEFORE_DRAW();
    if (L.normals_open) fw_light_normals_end();
    L.last = L.nl;
    if (L.ambient == 0xFFFFFFFF) return;                       /* de dia: nada que hacer */
    const FwRenderApi *R = B->render;
    void *self = B->self;
    int32_t w = fw_screen_width(), h = fw_screen_height();
    if (w <= 0 || h <= 0 || !ensure_textures(w, h)) return;
    float zoom = fw__cam_zoom();
    bool relief = L.normals_on && L.relief > 0 && L.nw == w && L.nh == h && load_shader();
    FwShader before = relief ? fw_shader_current() : FW_NONE;

    R->set_target(self, L.map);
    R->clear(self, L.ambient);
    for (int32_t i = 0; i < L.nl; i++) {
        const Light *l = &L.light[i];
        float sx = l->x, sy = l->y, rs = l->r * zoom;
        fw__cam_apply(&sx, &sy);
        float x0 = floorf(sx - rs), y0 = floorf(sy - rs), x1 = ceilf(sx + rs), y1 = ceilf(sy + rs);
        if (x1 <= 0 || y1 <= 0 || x0 >= (float)w || y0 >= (float)h) continue;
        x0 = x0 < 0 ? 0 : x0; y0 = y0 < 0 ? 0 : y0;
        x1 = x1 > (float)w ? (float)w : x1; y1 = y1 > (float)h ? (float)h : y1;
        float box[4] = { x0, y0, x1 - x0, y1 - y0 };

        R->set_target(self, L.temp);
        R->set_blend(self, FW_BLEND_NONE);
        R->fill_rect(self, box[0], box[1], box[2], box[3], 0x000000FF);
        if (relief) {                                           /* la luz lee las normales */
            fw_shader_set(L.shader, 0, sx);
            fw_shader_set(L.shader, 1, sy);
            fw_shader_set(L.shader, 2, rs);
            fw_shader_set(L.shader, 3, L.height * zoom);
            fw_shader_set(L.shader, 4, L.relief);
            fw_shader_begin(L.shader);
            R->texture_blend(self, L.normals, FW_BLEND_ADD);
            R->texture_draw(self, L.normals, box, box, 0, 0, 0, FW_FLIP_NONE, l->c);
            fw_shader_end();
        } else {
            float src[4] = { 0, 0, GLOW, GLOW }, dst[4] = { sx - rs, sy - rs, rs * 2, rs * 2 };
            R->texture_blend(self, L.glow, FW_BLEND_ADD);
            R->texture_draw(self, L.glow, src, dst, 0, 0, 0, FW_FLIP_NONE, l->c);
        }
        L.ntri = 0;
        if (L.shadows) collect_shadows(l);
        if (l->cone) cone_mask(l);
        if (L.ntri) R->triangles(self, L.tri, L.ntri / 2, 0x000000FF);

        R->set_target(self, L.map);
        R->texture_blend(self, L.temp, FW_BLEND_ADD);
        R->texture_draw(self, L.temp, box, box, 0, 0, 0, FW_FLIP_NONE, 0xFFFFFFFF);
    }
    if (before) fw_shader_begin(before);
    R->set_target(self, fw__screen_target());
    float all[4] = { 0, 0, (float)w, (float)h };
    R->texture_blend(self, L.map, FW_BLEND_MUL);
    R->texture_draw(self, L.map, all, all, 0, 0, 0, FW_FLIP_NONE, 0xFFFFFFFF);
    R->set_blend(self, fw__blend_mode());
}

/* ---- Cuanta luz hay en un punto (en la CPU, misma formula que el dibujo) -------- */
static bool seg_hits_rect(float x0, float y0, float x1, float y1, const float *o)
{
    float t0 = 0, t1 = 1, d[2] = { x1 - x0, y1 - y0 }, p[2] = { x0, y0 };
    float lo[2] = { o[0], o[1] }, hi[2] = { o[0] + o[2], o[1] + o[3] };
    for (int k = 0; k < 2; k++) {
        if (fabsf(d[k]) < 1e-6f) { if (p[k] < lo[k] || p[k] > hi[k]) return false; continue; }
        float a = (lo[k] - p[k]) / d[k], b = (hi[k] - p[k]) / d[k];
        if (a > b) { float t = a; a = b; b = t; }
        if (a > t0) t0 = a;
        if (b < t1) t1 = b;
        if (t0 > t1) return false;
    }
    return true;
}

static bool blocked(const Light *l, float x, float y)
{
    if (!L.shadows) return false;
    for (int32_t i = 0; i < L.no; i++) if (seg_hits_rect(l->x, l->y, x, y, L.occ[i])) return true;
    for (int32_t k = 0; k < L.ng; k++) {
        const Grid *g = fw__grid_peek(L.grid[k].g);
        if (!g) continue;
        int32_t lc, lr, pc, pr, line[512 * 2];
        g->shape->cell_at(g, l->x, l->y, &lc, &lr);
        g->shape->cell_at(g, x, y, &pc, &pr);
        int32_t n = g->shape->line(lc, lr, pc, pr, line, 512);
        for (int32_t i = 1; i < n - 1; i++) {                   /* ni la de la luz ni la del punto */
            int32_t c = line[2 * i], r = line[2 * i + 1];
            if (fw__grid_inside(g, c, r) && fw__grid_in_chars(g->cells[r * g->cols + c], L.grid[k].chars)) return true;
        }
    }
    return false;
}

FW_API float FW_CALL fw_light_level(float x, float y)
{
    FW_CHECK_INIT(1);
    float rgb[3] = { (float)((L.ambient >> 24) & 0xFF), (float)((L.ambient >> 16) & 0xFF), (float)((L.ambient >> 8) & 0xFF) };
    for (int32_t i = 0; i < L.nl; i++) {
        const Light *l = &L.light[i];
        float dx = x - l->x, dy = y - l->y, d = sqrtf(dx * dx + dy * dy);
        float f = falloff(d / l->r);
        if (f <= 0) continue;
        if (l->cone && d > 0.001f) {
            float a = atan2f(dy, dx) * 180 / PI_F - l->angle;
            while (a > 180) a -= 360;
            while (a < -180) a += 360;
            if (fabsf(a) > l->spread) continue;
        }
        if (blocked(l, x, y)) continue;
        float k = f * (float)(l->c & 0xFF) / 255.0f;
        rgb[0] += k * (float)((l->c >> 24) & 0xFF);
        rgb[1] += k * (float)((l->c >> 16) & 0xFF);
        rgb[2] += k * (float)((l->c >> 8) & 0xFF);
    }
    float m = fmaxf(rgb[0], fmaxf(rgb[1], rgb[2])) / 255.0f;
    return m > 1 ? 1 : m;
}
