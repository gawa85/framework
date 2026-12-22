/* fw_iso.c - Mundo isometrico: conversion casilla<->mundo y orden de dibujo.
 *
 * Casilla (col,row): rombo con vertice superior en to_world(col,row).
 *   x = origen_x + (col - row) * ancho/2
 *   y = origen_y + (col + row) * alto/2 - z
 * Profundidad (para ordenar): col + row del CENTRO de lo dibujado.
 * Lo mas lejano (profundidad menor) se dibuja primero.                     */
#include "fw_internal.h"
#include <math.h>
#include <stdlib.h>

enum { L_FLOOR = 0, L_OBJECTS = 1 };          /* capas: piso siempre detras */
enum { K_TEXTURE, K_FRAME, K_DIAMOND, K_REGION, K_BOX };
enum { PRIO_BLOCK = 0, PRIO_SPRITE = 1 };     /* empate: el bloque antes que el sprite */

typedef struct Item {
    int8_t    layer, kind, prio;
    int32_t   seq;
    float     depth;
    FwTexture tex;
    float     x, y;                           /* esquina sup-izq en el mundo */
    int32_t   frame_w, frame_h, frame, flip;
    float     sx, sy, sw, sh;                 /* K_REGION: parte de la textura (tilesets) */
    float     col, row, z;                    /* para rombos y cajas */
    float     size, height;                   /* cajas: lado (en casillas) y alto (pixeles) */
    float     scale;                          /* K_REGION: 0 o 1 = tamano real */
    FwColor   color;
    FwBool    filled;
} Item;

static struct {
    float    tw, th, ox, oy;
    Item    *items;
    int32_t  count, cap, seq;
    float    reveal_x, reveal_y, reveal_r, reveal_depth;   /* paredes que tapan algo: transparentes */
    uint8_t  reveal_alpha;
} ISO;

int32_t fw__iso_pending;

static bool iso_init(void)
{
    fw__cam_clear();                          /* camara y mundo arrancan de cero */
    ISO.tw = 32; ISO.th = 16; ISO.ox = ISO.oy = 0;
    ISO.count = ISO.seq = 0;
    ISO.reveal_r = 0;
    fw__iso_pending = 0;
    return true;
}
static void iso_shutdown(void) { free(ISO.items); ISO.items = NULL; ISO.cap = ISO.count = 0; fw__iso_pending = 0; }
static void iso_begin_frame(void) { ISO.count = 0; fw__iso_pending = 0; }

const FwSubsystem fw__iso_subsystem = {
    .name = "iso",
    .init = iso_init,
    .shutdown = iso_shutdown,
    .begin_frame = iso_begin_frame,
    .end_frame = fw__iso_flush,
};

/* ==== Configuracion y conversion ========================================== */
FW_API void FW_CALL fw_iso_setup(int32_t tile_w, int32_t tile_h)
{
    if (tile_w <= 0 || tile_h <= 0) { fw__set_error("fw_iso_setup: tamano invalido"); return; }
    ISO.tw = (float)tile_w;
    ISO.th = (float)tile_h;
}

FW_API void FW_CALL fw_iso_set_origin(float x, float y) { ISO.ox = x; ISO.oy = y; }

FW_API void FW_CALL fw_iso_set_reveal(float col, float row, float z, float radius, float alpha)
{
    ISO.reveal_x = fw_iso_to_world_x(col + 0.5f, row + 0.5f, z);
    ISO.reveal_y = fw_iso_to_world_y(col + 0.5f, row + 0.5f, z);
    ISO.reveal_r = radius > 0 ? radius : 0;
    ISO.reveal_depth = col + row + 1.0f;
    ISO.reveal_alpha = (uint8_t)(alpha <= 0 ? 0 : alpha >= 1 ? 255 : alpha * 255.0f);
}

/* Un bloque delante de lo que se quiere ver y encima de el en pantalla */
static bool hides_reveal(const Item *it, float w, float h)
{
    if (ISO.reveal_r <= 0 || it->layer != L_OBJECTS || it->prio != PRIO_BLOCK) return false;
    if (it->depth <= ISO.reveal_depth + 0.01f) return false;
    float nx = fmaxf(it->x, fminf(ISO.reveal_x, it->x + w)), ny = fmaxf(it->y, fminf(ISO.reveal_y, it->y + h));
    float dx = ISO.reveal_x - nx, dy = ISO.reveal_y - ny;
    return dx * dx + dy * dy < ISO.reveal_r * ISO.reveal_r;
}

FW_API float FW_CALL fw_iso_to_world_x(float col, float row, float z) { (void)z; return ISO.ox + (col - row) * ISO.tw * 0.5f; }
FW_API float FW_CALL fw_iso_to_world_y(float col, float row, float z) { return ISO.oy + (col + row) * ISO.th * 0.5f - z; }

FW_API float FW_CALL fw_iso_col_at(float wx, float wy)
{
    float u = (wx - ISO.ox) / (ISO.tw * 0.5f), v = (wy - ISO.oy) / (ISO.th * 0.5f);
    return (u + v) * 0.5f;
}

FW_API float FW_CALL fw_iso_row_at(float wx, float wy)
{
    float u = (wx - ISO.ox) / (ISO.tw * 0.5f), v = (wy - ISO.oy) / (ISO.th * 0.5f);
    return (v - u) * 0.5f;
}

FW_API int32_t FW_CALL fw_iso_mouse_col(void)
{
    FW_CHECK_INIT(0);
    float mx = fw_mouse_x(), my = fw_mouse_y();
    return (int32_t)floorf(fw_iso_col_at(fw_screen_to_world_x(mx, my), fw_screen_to_world_y(mx, my)));
}

FW_API int32_t FW_CALL fw_iso_mouse_row(void)
{
    FW_CHECK_INIT(0);
    float mx = fw_mouse_x(), my = fw_mouse_y();
    return (int32_t)floorf(fw_iso_row_at(fw_screen_to_world_x(mx, my), fw_screen_to_world_y(mx, my)));
}

/* ==== Cola ================================================================ */
static Item *push(int8_t layer, int8_t kind, int8_t prio, float depth)
{
    if (ISO.count == ISO.cap) {
        int32_t cap = ISO.cap ? ISO.cap * 2 : 256;
        Item *n = realloc(ISO.items, (size_t)cap * sizeof *n);
        if (!n) { fw__set_error("iso: sin memoria"); return NULL; }
        ISO.items = n;
        ISO.cap = cap;
    }
    Item *it = &ISO.items[ISO.count++];
    *it = (Item){ 0 };
    it->layer = layer; it->kind = kind; it->prio = prio; it->depth = depth;
    it->seq = ISO.seq++;
    it->color = FW_WHITE;
    fw__iso_pending = 1;
    return it;
}

/* Bloques y piso: borde superior de la imagen en el vertice de arriba. */
static void queue_top_anchored(FwTexture tex, float col, float row, float z, int8_t layer)
{
    FW_CHECK_INIT_VOID();
    if (!fw_texture_is_valid(tex)) { fw__set_error("fw_iso: textura invalida (%u)", (unsigned)tex); return; }
    Item *it = push(layer, K_TEXTURE, PRIO_BLOCK, col + row + 1.0f);
    if (!it) return;
    it->tex = tex;
    it->x = fw_iso_to_world_x(col, row, z) - (float)fw_texture_width(tex) * 0.5f;
    it->y = fw_iso_to_world_y(col, row, z);
}

FW_API void FW_CALL fw_iso_draw_floor(FwTexture tex, float col, float row)          { queue_top_anchored(tex, col, row, 0, L_FLOOR); }
FW_API void FW_CALL fw_iso_draw_block(FwTexture tex, float col, float row, float z) { queue_top_anchored(tex, col, row, z, L_OBJECTS); }

/* Sprites: los pies (centro-abajo de la imagen) en el centro de la casilla. */
static Item *queue_feet(FwTexture tex, int32_t w, int32_t h, float col, float row, float z, int8_t kind)
{
    Item *it = push(L_OBJECTS, kind, PRIO_SPRITE, col + row + 1.0f);
    if (!it) return NULL;
    it->tex = tex;
    it->x = fw_iso_to_world_x(col + 0.5f, row + 0.5f, z) - (float)w * 0.5f;
    it->y = fw_iso_to_world_y(col + 0.5f, row + 0.5f, z) - (float)h;
    return it;
}

FW_API void FW_CALL fw_iso_draw_sprite(FwTexture tex, float col, float row, float z, int32_t flip)
{
    FW_CHECK_INIT_VOID();
    if (!fw_texture_is_valid(tex)) { fw__set_error("fw_iso_draw_sprite: textura invalida (%u)", (unsigned)tex); return; }
    Item *it = queue_feet(tex, fw_texture_width(tex), fw_texture_height(tex), col, row, z, K_TEXTURE);
    if (it) it->flip = flip;
}

FW_API void FW_CALL fw_iso_draw_frame(FwTexture sheet, int32_t frame_w, int32_t frame_h, int32_t frame,
                                      float col, float row, float z, int32_t flip)
{
    FW_CHECK_INIT_VOID();
    if (!fw_texture_is_valid(sheet)) { fw__set_error("fw_iso_draw_frame: textura invalida (%u)", (unsigned)sheet); return; }
    Item *it = queue_feet(sheet, frame_w, frame_h, col, row, z, K_FRAME);
    if (!it) return;
    it->frame_w = frame_w; it->frame_h = frame_h; it->frame = frame; it->flip = flip;
}

bool fw__anim_region(FwAnimator h, bool feet, int32_t extra_flip, FwTexture *tex,
                     float *sx, float *sy, float *sw, float *sh, float *dx, float *dy, int32_t *flip);
void fw__anim_look(FwAnimator h, FwColor *tint, float *scale);

FW_API void FW_CALL fw_iso_draw_anim(FwAnimator anim, float col, float row, float z, int32_t flip)
{
    FW_CHECK_INIT_VOID();
    FwTexture tex;
    float sx, sy, sw, sh, dx, dy;
    int32_t fl;
    if (!fw__anim_region(anim, true, flip, &tex, &sx, &sy, &sw, &sh, &dx, &dy, &fl)) return;
    Item *it = push(L_OBJECTS, K_REGION, PRIO_SPRITE, col + row + 1.0f);
    if (!it) return;
    it->tex = tex; it->flip = fl;
    it->sx = sx; it->sy = sy; it->sw = sw; it->sh = sh;
    fw__anim_look(anim, &it->color, &it->scale);
    it->x = fw_iso_to_world_x(col + 0.5f, row + 0.5f, z) + dx;
    it->y = fw_iso_to_world_y(col + 0.5f, row + 0.5f, z) + dy;
}

FW_API void FW_CALL fw_iso_draw_diamond(float col, float row, float z, FwColor color, FwBool filled)
{
    FW_CHECK_INIT_VOID();
    Item *it = push(L_FLOOR, K_DIAMOND, PRIO_BLOCK, col + row + 1.0f);
    if (!it) return;
    it->col = col; it->row = row; it->z = z; it->color = color; it->filled = filled;
}

/* Caja de color: el centro de la base en el centro de la casilla, como los
 * pies de un sprite. Las chicas se ordenan como sprites y las de una casilla
 * entera como bloques. */
FW_API void FW_CALL fw_iso_draw_box(float col, float row, float z, float size, float height, FwColor color)
{
    FW_CHECK_INIT_VOID();
    if (size <= 0 || height < 0) { fw__set_error("fw_iso_draw_box: tamano invalido"); return; }
    Item *it = push(L_OBJECTS, K_BOX, size >= 1 ? PRIO_BLOCK : PRIO_SPRITE, col + row + 1.0f);
    if (!it) return;
    it->col = col; it->row = row; it->z = z; it->size = size; it->height = height; it->color = color;
}

/* Para fw_tilemap: un tile de un tileset, ya ubicado en el mundo. */
void fw__iso_queue_region(FwTexture tex, float sx, float sy, float sw, float sh,
                          float x, float y, int32_t flip, float depth, bool floor)
{
    Item *it = push(floor ? L_FLOOR : L_OBJECTS, K_REGION, PRIO_BLOCK, depth);
    if (!it) return;
    it->tex = tex; it->x = x; it->y = y; it->flip = flip;
    it->sx = sx; it->sy = sy; it->sw = sw; it->sh = sh;
}

/* ==== Dibujo ordenado ===================================================== */
static int cmp_items(const void *a, const void *b)
{
    const Item *p = a, *q = b;
    if (p->layer != q->layer) return p->layer - q->layer;
    if (p->layer == L_OBJECTS) {                  /* el piso respeta el orden de llamada */
        if (p->depth != q->depth) return p->depth < q->depth ? -1 : 1;
        if (p->prio != q->prio) return p->prio - q->prio;
    }
    return p->seq < q->seq ? -1 : 1;
}

static void draw_diamond(const Item *it)
{
    float x[4], y[4];
    const float cc[4] = { 0, 1, 1, 0 }, rr[4] = { 0, 0, 1, 1 };   /* arriba, der, abajo, izq */
    for (int i = 0; i < 4; i++) {
        x[i] = fw_iso_to_world_x(it->col + cc[i], it->row + rr[i], it->z);
        y[i] = fw_iso_to_world_y(it->col + cc[i], it->row + rr[i], it->z);
    }
    if (it->filled) {
        fw_fill_triangle(x[0], y[0], x[1], y[1], x[2], y[2], it->color);
        fw_fill_triangle(x[0], y[0], x[2], y[2], x[3], y[3], it->color);
    } else {
        for (int i = 0; i < 4; i++) fw_draw_line(x[i], y[i], x[(i + 1) % 4], y[(i + 1) % 4], it->color);
    }
}

static FwColor shade(FwColor c, float f)          /* mas oscuro, mismo alfa */
{
    uint32_t r = (uint32_t)((float)((c >> 24) & 255) * f), g = (uint32_t)((float)((c >> 16) & 255) * f);
    uint32_t b = (uint32_t)((float)((c >> 8) & 255) * f);
    return (r << 24) | (g << 16) | (b << 8) | (c & 255);
}

/* Tres caras: arriba el color, los costados de adelante mas oscuros
 * (la luz viene de arriba a la izquierda). */
static void draw_box(const Item *it)
{
    float h = it->size * 0.5f, cc = it->col + 0.5f, rr = it->row + 0.5f;
    const float oc[4] = { -h, h, h, -h }, orr[4] = { -h, -h, h, h };     /* arriba, der, abajo, izq */
    float bx[4], by[4], tx[4], ty[4];
    for (int i = 0; i < 4; i++) {
        bx[i] = fw_iso_to_world_x(cc + oc[i], rr + orr[i], it->z);
        by[i] = fw_iso_to_world_y(cc + oc[i], rr + orr[i], it->z);
        tx[i] = bx[i];
        ty[i] = fw_iso_to_world_y(cc + oc[i], rr + orr[i], it->z + it->height);
    }
    FwColor izq = shade(it->color, 0.72f), der = shade(it->color, 0.55f);
    fw_fill_triangle(bx[3], by[3], bx[2], by[2], tx[2], ty[2], izq);            /* izquierda-adelante */
    fw_fill_triangle(bx[3], by[3], tx[2], ty[2], tx[3], ty[3], izq);
    fw_fill_triangle(bx[2], by[2], bx[1], by[1], tx[1], ty[1], der);            /* derecha-adelante */
    fw_fill_triangle(bx[2], by[2], tx[1], ty[1], tx[2], ty[2], der);
    fw_fill_triangle(tx[0], ty[0], tx[1], ty[1], tx[2], ty[2], it->color);      /* tapa */
    fw_fill_triangle(tx[0], ty[0], tx[2], ty[2], tx[3], ty[3], it->color);
}

void fw__iso_flush(void)
{
    if (!fw__iso_pending || !fw__ctx.initialized) return;
    fw__iso_pending = 0;                           /* antes de dibujar: evita reentrar */
    int32_t n = ISO.count;
    ISO.count = 0;
    qsort(ISO.items, (size_t)n, sizeof *ISO.items, cmp_items);
    float vx0, vy0, vx1, vy1;                  /* lo que no se ve no se dibuja (mapas grandes) */
    fw__view_rect(&vx0, &vy0, &vx1, &vy1);
    for (int32_t i = 0; i < n; i++) {
        const Item *it = &ISO.items[i];
        float w = 0, h = 0;
        if (it->kind == K_TEXTURE) { w = (float)fw_texture_width(it->tex); h = (float)fw_texture_height(it->tex); }
        else if (it->kind == K_FRAME) { w = (float)it->frame_w; h = (float)it->frame_h; }
        else if (it->kind == K_REGION) { float s = it->scale > 0 ? it->scale : 1; w = it->sw * s; h = it->sh * s; }
        if (it->kind != K_DIAMOND && it->kind != K_BOX && (it->x > vx1 || it->y > vy1 || it->x + w < vx0 || it->y + h < vy0)) continue;
        FwColor tint = it->kind == K_REGION ? it->color : FW_WHITE;
        if (hides_reveal(it, w, h)) tint = (tint & 0xFFFFFF00u) | (uint32_t)((tint & 0xFFu) * ISO.reveal_alpha / 255u);
        switch (it->kind) {
        case K_REGION:
            fw_draw_texture_ex(it->tex, it->sx, it->sy, it->sw, it->sh, it->x, it->y, w, h, 0, 0, 0, it->flip, tint);
            break;
        case K_TEXTURE:
            fw_draw_texture_ex(it->tex, 0, 0, 0, 0, it->x, it->y, 0, 0, 0, 0, 0, it->flip, tint);
            break;
        case K_FRAME:
            fw_draw_frame(it->tex, it->frame_w, it->frame_h, it->frame, it->x, it->y, it->flip);
            break;
        case K_BOX:
            draw_box(it);
            break;
        default:
            draw_diamond(it);
            break;
        }
    }
}

FW_API void FW_CALL fw_iso_flush(void) { FW_CHECK_INIT_VOID(); fw__iso_flush(); }
