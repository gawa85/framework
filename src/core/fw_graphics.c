/* fw_graphics.c - Color, primitivas, camara y recorte.
 * Todo pasa por la camara aca y llega al backend ya en coords de pantalla. */
#include "fw_internal.h"
#include <math.h>
#include <string.h>

#define B (fw__ctx.backend)
#define PI_F 3.14159265358979f

/* ==== Color (funciones puras: no requieren fw_init) ====================== */
static int32_t clamp255(int32_t v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

FW_API FwColor FW_CALL fw_rgba(int32_t r, int32_t g, int32_t b, int32_t a)
{
    return FW_RGBA(clamp255(r), clamp255(g), clamp255(b), clamp255(a));
}

FW_API FwColor FW_CALL fw_rgb(int32_t r, int32_t g, int32_t b) { return fw_rgba(r, g, b, 255); }

FW_API FwColor FW_CALL fw_hsv(float h, float s, float v, float a)
{
    h = fmodf(h, 360.0f);
    if (h < 0) h += 360.0f;
    float c = v * s, x = c * (1.0f - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f)), m = v - c;
    float r = 0, g = 0, b = 0;
    if (h < 60)       { r = c; g = x; }
    else if (h < 120) { r = x; g = c; }
    else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; }
    else if (h < 300) { r = x; b = c; }
    else              { r = c; b = x; }
    return fw_rgba((int32_t)lroundf((r + m) * 255), (int32_t)lroundf((g + m) * 255),
                   (int32_t)lroundf((b + m) * 255), (int32_t)lroundf(a * 255));
}

FW_API FwColor FW_CALL fw_color_lerp(FwColor from, FwColor to, float t)
{
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    FwColor out = 0;
    for (int shift = 0; shift < 32; shift += 8) {
        float a = (float)((from >> shift) & 0xFF), b = (float)((to >> shift) & 0xFF);
        out |= (FwColor)lroundf(a + (b - a) * t) << shift;
    }
    return out;
}

/* ==== Camara ============================================================== */
/* 'valid': hubo camara alguna vez. fw_camera_reset la apaga (para el HUD) pero
 * guarda posicion y zoom: fw_camera_follow retoma desde ahi el proximo frame. */
typedef struct {
    bool  on, valid;
    float x, y, zoom, rot, cos_r, sin_r;
    float bx, by, bw, bh;
    float dzw, dzh;                  /* zona muerta de fw_camera_follow */
    float shx, shy;                  /* temblor de este frame (no mueve C.x/C.y) */
} Cam;
static Cam C = { false, false, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* La vista (fw_view.c): el rectangulo de pantalla donde dibuja la camara.
 * Apagada = la pantalla entera. */
static struct { bool on; float x, y, w, h; } VP;

static float view_w(void)  { return VP.on ? VP.w : (float)fw_screen_width(); }
static float view_h(void)  { return VP.on ? VP.h : (float)fw_screen_height(); }
static float view_cx(void) { return (VP.on ? VP.x : 0) + view_w() * 0.5f; }
static float view_cy(void) { return (VP.on ? VP.y : 0) + view_h() * 0.5f; }

/* Para fw_view.c: guardar y traer la camara de cada vista */
size_t fw__cam_state_size(void) { return sizeof(Cam); }
void   fw__cam_store(void *out) { memcpy(out, &C, sizeof C); }
void   fw__cam_load(const void *in)
{
    float shx = C.shx, shy = C.shy;              /* el temblor es de la pantalla: vale en todas */
    memcpy(&C, in, sizeof C);
    C.shx = shx; C.shy = shy;
}
void   fw__cam_viewport(bool on, float x, float y, float w, float h)
{
    FW_BEFORE_DRAW();
    VP.on = on; VP.x = x; VP.y = y; VP.w = w; VP.h = h;
}

void fw__cam_clear(void)
{
    C.on = C.valid = false; C.zoom = 1.0f; C.rot = 0.0f; C.cos_r = 1.0f; C.sin_r = 0.0f;
    C.bw = C.bh = 0; C.dzw = C.dzh = 0; C.shx = C.shy = 0;
}

void fw__cam_set_shake(float x, float y) { C.shx = x; C.shy = y; }

FW_API void FW_CALL fw_camera_set_deadzone(float w, float h)
{
    FW_CHECK_INIT_VOID();
    C.dzw = w > 0 ? w : 0; C.dzh = h > 0 ? h : 0;
}

/* Mantiene la vista (sin rotacion) dentro de los limites. */
static void clamp_to_bounds(void)
{
    if (C.bw <= 0 || C.bh <= 0) return;
    float hw = view_w() * 0.5f / C.zoom, hh = view_h() * 0.5f / C.zoom;
    C.x = C.bw <= 2 * hw ? C.bx + C.bw * 0.5f : fw_clamp(C.x, C.bx + hw, C.bx + C.bw - hw);
    C.y = C.bh <= 2 * hh ? C.by + C.bh * 0.5f : fw_clamp(C.y, C.by + hh, C.by + C.bh - hh);
}

bool fw__cam_resume(void) { bool was = C.on; if (C.valid) C.on = true; return was; }
void fw__cam_set_active(bool on) { C.on = on && C.valid; }

FW_API void FW_CALL fw_camera_set_bounds(float x, float y, float w, float h)
{
    C.bx = x; C.by = y; C.bw = w; C.bh = h;
    if (C.valid) clamp_to_bounds();
}

bool  fw__cam_active(void)   { return C.on; }
float fw__cam_zoom(void)     { return C.on ? C.zoom : 1.0f; }
float fw__cam_rotation(void) { return C.on ? C.rot : 0.0f; }

void fw__cam_apply(float *x, float *y)
{
    if (!C.on) return;
    float dx = *x - (C.x + C.shx), dy = *y - (C.y + C.shy);
    *x = view_cx() + (dx * C.cos_r - dy * C.sin_r) * C.zoom;
    *y = view_cy() + (dx * C.sin_r + dy * C.cos_r) * C.zoom;
}

FW_API void FW_CALL fw_camera_set(float x, float y, float zoom, float rotation_deg)
{
    FW_BEFORE_DRAW();                 /* lo isometrico acumulado usa la camara anterior */
    C.on = C.valid = true;
    C.x = x; C.y = y;
    C.zoom = zoom > 0.0f ? zoom : 1.0f;
    C.rot = rotation_deg;
    C.cos_r = cosf(rotation_deg * PI_F / 180.0f);
    C.sin_r = sinf(rotation_deg * PI_F / 180.0f);
    clamp_to_bounds();
}

FW_API void FW_CALL fw_camera_reset(void) { FW_BEFORE_DRAW(); C.on = false; }

FW_API void FW_CALL fw_camera_follow(float x, float y, float speed)
{
    FW_BEFORE_DRAW();
    if (!C.valid) { fw_camera_set(x, y, 1.0f, 0.0f); return; }
    C.on = true;
    /* zona muerta: el objetivo se mueve adentro sin que la camara lo siga */
    if (C.dzw > 0) { float h = C.dzw * 0.5f; x = x > C.x + h ? x - h : x < C.x - h ? x + h : C.x; }
    if (C.dzh > 0) { float h = C.dzh * 0.5f; y = y > C.y + h ? y - h : y < C.y - h ? y + h : C.y; }
    /* acercamiento exponencial: igual de suave a cualquier FPS */
    float t = speed <= 0.0f ? 1.0f : 1.0f - expf(-speed * fw_delta());
    C.x += (x - C.x) * t;
    C.y += (y - C.y) * t;
    clamp_to_bounds();
}

/* Ultima camara usada (aunque este apagada para el HUD). */
FW_API float FW_CALL fw_camera_x(void)    { return C.valid ? C.x : view_cx(); }
FW_API float FW_CALL fw_camera_y(void)    { return C.valid ? C.y : view_cy(); }
FW_API float FW_CALL fw_camera_zoom(void) { return C.valid ? C.zoom : 1.0f; }

static void cam_inverse(float sx, float sy, float *wx, float *wy)
{
    if (!C.on) { *wx = sx; *wy = sy; return; }
    float dx = (sx - view_cx()) / C.zoom;
    float dy = (sy - view_cy()) / C.zoom;
    *wx = C.x + C.shx + dx * C.cos_r + dy * C.sin_r;
    *wy = C.y + C.shy - dx * C.sin_r + dy * C.cos_r;
}

FW_API float FW_CALL fw_screen_to_world_x(float sx, float sy) { float x, y; cam_inverse(sx, sy, &x, &y); return x; }
FW_API float FW_CALL fw_screen_to_world_y(float sx, float sy) { float x, y; cam_inverse(sx, sy, &x, &y); return y; }

/* ==== Pantalla ============================================================ */
FW_API void FW_CALL fw_set_clear_color(FwColor color) { fw__ctx.clear_color = color; }

FW_API void FW_CALL fw_clear(FwColor color)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    B->render->clear(B->self, color);
}

static int32_t g_blend = FW_BLEND_ALPHA;
int32_t fw__blend_mode(void) { return g_blend; }

FW_API void FW_CALL fw_set_blend_mode(int32_t mode)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    g_blend = mode;
    B->render->set_blend(B->self, mode);
}

FW_API FwBool FW_CALL fw_save_screenshot(const char *bmp_path)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!bmp_path || !*bmp_path) { fw__set_error("fw_save_screenshot: ruta vacia"); return FW_FALSE; }
    return B->render->screenshot(B->self, bmp_path);
}

/* ==== Primitivas ========================================================== */
FW_API void FW_CALL fw_draw_pixel(float x, float y, FwColor color)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    float p[2] = { x, y };
    fw__cam_apply(&p[0], &p[1]);
    float z = fw__cam_zoom();
    if (z > 1.0f) B->render->fill_rect(B->self, p[0], p[1], z, z, color);   /* pixel "gordo" con zoom */
    else B->render->points(B->self, p, 1, color);
}

FW_API void FW_CALL fw_draw_line(float x1, float y1, float x2, float y2, FwColor color)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    float p[4] = { x1, y1, x2, y2 };
    fw__cam_apply(&p[0], &p[1]);
    fw__cam_apply(&p[2], &p[3]);
    B->render->lines(B->self, p, 2, color);
}

static void rect_corners(float x, float y, float w, float h, float p[8])
{
    p[0] = x;     p[1] = y;
    p[2] = x + w; p[3] = y;
    p[4] = x + w; p[5] = y + h;
    p[6] = x;     p[7] = y + h;
    for (int i = 0; i < 4; i++) fw__cam_apply(&p[2 * i], &p[2 * i + 1]);
}

FW_API void FW_CALL fw_draw_rect(float x, float y, float w, float h, FwColor color)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    float c[8], p[10];
    /* El contorno ocupa los pixeles x .. x+w-1 (queda dentro del area, como fill_rect) */
    rect_corners(x, y, w > 1 ? w - 1 : w, h > 1 ? h - 1 : h, c);
    for (int i = 0; i < 8; i++) p[i] = c[i];
    p[8] = c[0]; p[9] = c[1];                 /* cerrar el contorno */
    B->render->lines(B->self, p, 5, color);
}

FW_API void FW_CALL fw_fill_rect(float x, float y, float w, float h, FwColor color)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    if (fw__cam_rotation() == 0.0f) {         /* caso comun: sigue siendo un rectangulo */
        float x2 = x + w, y2 = y + h;
        fw__cam_apply(&x, &y);
        fw__cam_apply(&x2, &y2);
        B->render->fill_rect(B->self, x, y, x2 - x, y2 - y, color);
        return;
    }
    float c[8];
    rect_corners(x, y, w, h, c);
    float t[12] = { c[0], c[1], c[2], c[3], c[4], c[5], c[0], c[1], c[4], c[5], c[6], c[7] };
    B->render->triangles(B->self, t, 6, color);
}

/* Segmentos segun el tamano en pantalla: circulos chicos baratos, grandes suaves. */
static int circle_segments(float radius)
{
    int n = (int)(2.0f * PI_F * radius * fw__cam_zoom() / 6.0f);
    return n < 16 ? 16 : n > 256 ? 256 : n;
}

FW_API void FW_CALL fw_draw_circle(float cx, float cy, float radius, FwColor color)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    float p[2 * 257];
    int n = circle_segments(radius);
    for (int i = 0; i <= n; i++) {
        float a = 2.0f * PI_F * (float)i / (float)n;
        p[2 * i] = cx + cosf(a) * radius;
        p[2 * i + 1] = cy + sinf(a) * radius;
        fw__cam_apply(&p[2 * i], &p[2 * i + 1]);
    }
    B->render->lines(B->self, p, n + 1, color);
}

FW_API void FW_CALL fw_fill_circle(float cx, float cy, float radius, FwColor color)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    float t[6 * 256];
    int n = circle_segments(radius);
    float ccx = cx, ccy = cy;
    fw__cam_apply(&ccx, &ccy);
    float px = cx + radius, py = cy;
    fw__cam_apply(&px, &py);
    for (int i = 1; i <= n; i++) {
        float a = 2.0f * PI_F * (float)i / (float)n;
        float qx = cx + cosf(a) * radius, qy = cy + sinf(a) * radius;
        fw__cam_apply(&qx, &qy);
        float *v = &t[6 * (i - 1)];
        v[0] = ccx; v[1] = ccy; v[2] = px; v[3] = py; v[4] = qx; v[5] = qy;
        px = qx; py = qy;
    }
    B->render->triangles(B->self, t, 3 * n, color);
}

FW_API void FW_CALL fw_fill_triangle(float x1, float y1, float x2, float y2, float x3, float y3, FwColor color)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    float t[6] = { x1, y1, x2, y2, x3, y3 };
    for (int i = 0; i < 3; i++) fw__cam_apply(&t[2 * i], &t[2 * i + 1]);
    B->render->triangles(B->self, t, 3, color);
}

/* ==== Recorte ============================================================= */
FW_API void FW_CALL fw_clip_set(int32_t x, int32_t y, int32_t w, int32_t h)
{
    FW_CHECK_INIT_VOID();
    B->render->set_clip(B->self, x, y, w, h, FW_TRUE);
}

FW_API void FW_CALL fw_clip_reset(void)
{
    FW_CHECK_INIT_VOID();
    B->render->set_clip(B->self, 0, 0, 0, 0, FW_FALSE);
}

/* ==== Texto de debug (fw_text.h): coords de pantalla, sin camara ========== */
FW_API void FW_CALL fw_draw_debug_text(const char *text, float x, float y, FwColor color)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    if (!text) return;
    fw__cam_apply(&x, &y);          /* la posicion sigue a la camara (el tamano no se escala) */
    B->render->debug_text(B->self, text, x, y, color);
}

void fw__view_rect(float *x0, float *y0, float *x1, float *y1)
{
    float sw = (float)fw_screen_width(), sh = (float)fw_screen_height();
    float cx[4] = { 0, sw, 0, sw }, cy[4] = { 0, 0, sh, sh };
    *x0 = *y0 = 1e30f; *x1 = *y1 = -1e30f;
    for (int i = 0; i < 4; i++) {
        float wx = fw_screen_to_world_x(cx[i], cy[i]), wy = fw_screen_to_world_y(cx[i], cy[i]);
        if (wx < *x0) *x0 = wx;
        if (wx > *x1) *x1 = wx;
        if (wy < *y0) *y0 = wy;
        if (wy > *y1) *y1 = wy;
    }
}

