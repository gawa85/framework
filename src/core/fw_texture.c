/* fw_texture.c - Subsistema de texturas: handles, dibujo con camara, targets. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct Tex {
    void   *native;        /* textura del backend (NULL si es un pedazo de un atlas) */
    int32_t w, h;
    int32_t filter;        /* para volver a ponerlo si se recarga del archivo */
    FwTexture page;        /* atlas (fw_atlas.c): la textura grande donde esta */
    int32_t ox, oy;        /* y en que lugar de ella */
} Tex;

static FwPool g_pool;

static void destroy_tex(void *item)
{
    Tex *t = item;
    if (t->native) fw__ctx.backend->render->texture_free(fw__ctx.backend->self, t->native);
    free(t);
}

static void *g_screen_target;          /* ver fw__screen_target */

void *fw__screen_target(void) { return g_screen_target; }
void  fw__set_screen_target(void *native) { g_screen_target = native; }

/* "La pantalla" cuando nadie captura: NULL, o el lienzo de fw_access si
 * filtra todo el frame. Las capturas de shaders vuelven aca al terminar. */
static void *g_screen_base;
void *fw__screen_base(void) { return g_screen_base; }
void  fw__set_screen_base(void *native) { g_screen_base = native; }

static bool tex_init(void)      { fw__pool_init(&g_pool); g_screen_target = g_screen_base = NULL; return true; }
static void tex_shutdown(void)
{
    fw__ctx.backend->render->set_target(fw__ctx.backend->self, NULL);
    g_screen_target = g_screen_base = NULL;
    fw__pool_clear(&g_pool, destroy_tex);    /* libera lo que el juego olvido */
}

static void tex_debug_text(char *out, size_t size) { snprintf(out, size, "texturas: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__texture_subsystem = {
    .name = "texture",
    .init = tex_init,
    .shutdown = tex_shutdown,
    .debug_text = tex_debug_text,
};

#define B (fw__ctx.backend)

static FwTexture wrap(void *native, int32_t w, int32_t h)
{
    if (!native) return FW_NONE;
    Tex *t = malloc(sizeof *t);
    if (!t) { B->render->texture_free(B->self, native); fw__set_error("textura: sin memoria"); return FW_NONE; }
    t->native = native; t->w = w; t->h = h;
    t->filter = FW_FILTER_NEAREST;
    t->page = FW_NONE; t->ox = t->oy = 0;
    /* Por defecto pixeles nitidos: lo mas comun en juegos 2D simples. */
    B->render->texture_filter(B->self, native, FW_FILTER_NEAREST);
    FwTexture h_ = fw__pool_add(&g_pool, t);
    if (!h_) { destroy_tex(t); fw__set_error("textura: sin memoria"); }
    return h_;
}

static Tex *get(FwTexture tex, const char *fn)
{
    Tex *t = fw__pool_get(&g_pool, tex);
    if (!t) fw__set_error("%s: textura invalida (%u)", fn, (unsigned)tex);
    return t;
}

void *fw__texture_native(FwTexture tex)
{
    Tex *t = fw__pool_get(&g_pool, tex);
    return t ? t->native : NULL;          /* un pedazo de atlas no sirve de destino: NULL */
}

/* Un pedazo de atlas dibuja con la textura de su pagina, corrido */
static Tex *source(Tex *t, float *ox, float *oy, const char *fn)
{
    *ox = *oy = 0;
    if (!t->page) return t;
    Tex *p = fw__pool_get(&g_pool, t->page);
    if (!p) { fw__set_error("%s: el atlas de esta textura ya se libero", fn); return NULL; }
    *ox = (float)t->ox; *oy = (float)t->oy;
    return p;
}

/* fw_atlas.c: la textura pasa a ser un pedazo de 'page' (se suelta la propia) */
bool fw__texture_make_region(FwTexture tex, FwTexture page, int32_t x, int32_t y)
{
    Tex *t = fw__pool_get(&g_pool, tex);
    Tex *p = fw__pool_get(&g_pool, page);
    if (!t || !p || t->page || p->page) return false;
    if (t->native) B->render->texture_free(B->self, t->native);
    t->native = NULL;
    t->page = page; t->ox = x; t->oy = y;
    fw__hotreload_untrack(FW__WATCH_TEXTURE, tex);   /* ya no se recarga sola */
    return true;
}

FW_API FwTexture FW_CALL fw_texture_page(FwTexture tex)
{
    FW_CHECK_INIT(FW_NONE);
    Tex *t = get(tex, __func__);
    return t ? (t->page ? t->page : tex) : FW_NONE;
}

FW_API FwTexture FW_CALL fw_texture_load_memory(const void *data, int32_t size)
{
    FW_CHECK_INIT(FW_NONE);
    if (!data || size <= 0) { fw__set_error("fw_texture_load_memory: datos vacios"); return FW_NONE; }
    int32_t w = 0, h = 0;
    void *n = B->render->texture_load(B->self, data, size, &w, &h);
    return wrap(n, w, h);
}

FW_API FwTexture FW_CALL fw_texture_load(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path) { fw__set_error("fw_texture_load: ruta vacia"); return FW_NONE; }
    size_t size = 0;
    void *data = fw__file_load(path, &size);
    if (!data) return FW_NONE;
    int32_t w = 0, h = 0;
    void *n = B->render->texture_load(B->self, data, (int32_t)size, &w, &h);
    fw__file_free(data);
    if (!n) { fw__logf(FW_LOG_ERROR, "  (archivo: %s)", path); return FW_NONE; }
    FwTexture tex = wrap(n, w, h);
    if (tex) fw__hotreload_track(path, FW__WATCH_TEXTURE, tex);   /* si cambia el archivo, se recarga */
    return tex;
}

/* La misma textura (mismo handle) con lo que hay ahora en el archivo. Si no
 * se puede leer (el editor lo esta escribiendo) queda la de antes. */
bool fw__texture_reload(FwTexture tex, const char *path)
{
    Tex *t = fw__pool_get(&g_pool, tex);
    if (!t || t->page) return false;
    size_t size = 0;
    void *data = fw__file_load(path, &size);
    if (!data) return false;
    int32_t w = 0, h = 0;
    void *n = B->render->texture_load(B->self, data, (int32_t)size, &w, &h);
    fw__file_free(data);
    if (!n) return false;
    B->render->texture_free(B->self, t->native);
    t->native = n; t->w = w; t->h = h;
    B->render->texture_filter(B->self, n, t->filter);
    return true;
}

FW_API FwTexture FW_CALL fw_texture_create(int32_t width, int32_t height)
{
    FW_CHECK_INIT(FW_NONE);
    if (width <= 0 || height <= 0) { fw__set_error("fw_texture_create: tamano invalido"); return FW_NONE; }
    return wrap(B->render->texture_create(B->self, width, height), width, height);
}

FW_API FwTexture FW_CALL fw_texture_from_pixels(int32_t width, int32_t height, const void *pixels)
{
    FW_CHECK_INIT(FW_NONE);
    if (width <= 0 || height <= 0 || !pixels) { fw__set_error("fw_texture_from_pixels: tamano o pixeles invalidos"); return FW_NONE; }
    return wrap(B->render->texture_from_pixels(B->self, width, height, pixels), width, height);
}

FW_API void FW_CALL fw_texture_free(FwTexture tex)
{
    FW_CHECK_INIT_VOID();
    Tex *t = fw__pool_remove(&g_pool, tex);
    if (t) destroy_tex(t);
    fw__hotreload_untrack(FW__WATCH_TEXTURE, tex);
}

/* La textura del backend donde estan los pixeles y en que rectangulo (atlas incluidos) */
bool fw__texture_source(FwTexture tex, void **native, float src[4])
{
    Tex *t = fw__pool_get(&g_pool, tex);
    if (!t) return false;
    Tex *page = t->page ? fw__pool_get(&g_pool, t->page) : t;
    if (!page || !page->native) return false;
    *native = page->native;
    src[0] = (float)t->ox; src[1] = (float)t->oy; src[2] = (float)t->w; src[3] = (float)t->h;
    return true;
}

FW_API FwBool  FW_CALL fw_texture_is_valid(FwTexture tex) { FW_CHECK_INIT(FW_FALSE); return fw__pool_get(&g_pool, tex) != NULL; }
FW_API void FW_CALL fw_texture_update(FwTexture tex, const void *pixels)
{
    FW_CHECK_INIT_VOID();
    Tex *t = get(tex, __func__);
    if (!t) return;
    if (!pixels) { fw__set_error("fw_texture_update: sin pixeles"); return; }
    if (t->page) { fw__set_error("fw_texture_update: la textura es parte de un atlas"); return; }
    if (!B->render->texture_update) { fw__set_error("fw_texture_update: el backend no lo soporta"); return; }
    B->render->texture_update(B->self, t->native, t->w, t->h, pixels);
}

FW_API int32_t FW_CALL fw_texture_width(FwTexture tex)    { FW_CHECK_INIT(0); Tex *t = get(tex, __func__); return t ? t->w : 0; }
FW_API int32_t FW_CALL fw_texture_height(FwTexture tex)   { FW_CHECK_INIT(0); Tex *t = get(tex, __func__); return t ? t->h : 0; }

FW_API void FW_CALL fw_texture_set_filter(FwTexture tex, int32_t filter)
{
    FW_CHECK_INIT_VOID();
    Tex *t = get(tex, __func__);
    float ox, oy;
    Tex *s = t ? source(t, &ox, &oy, __func__) : NULL;     /* en un atlas: toda la pagina */
    if (s) { s->filter = t->filter = filter; B->render->texture_filter(B->self, s->native, filter); }
}

/* ==== Dibujo ============================================================== */
FW_API void FW_CALL fw_draw_texture_ex(FwTexture tex,
                                       float src_x, float src_y, float src_w, float src_h,
                                       float dst_x, float dst_y, float dst_w, float dst_h,
                                       float origin_x, float origin_y, float rotation_deg,
                                       int32_t flip, FwColor tint)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    Tex *t = get(tex, __func__);
    if (!t) return;
    if (src_w <= 0 || src_h <= 0) { src_x = src_y = 0; src_w = (float)t->w; src_h = (float)t->h; }
    if (dst_w <= 0 || dst_h <= 0) { dst_w = src_w; dst_h = src_h; }
    float ox, oy;
    Tex *s = source(t, &ox, &oy, __func__);
    if (!s) return;
    src_x += ox; src_y += oy;

    /* Camara: se transforma el pivote y se escala/rota alrededor de el. */
    float px = dst_x + origin_x, py = dst_y + origin_y;
    fw__cam_apply(&px, &py);
    float z = fw__cam_zoom();
    float src[4] = { src_x, src_y, src_w, src_h };
    float dst[4] = { px - origin_x * z, py - origin_y * z, dst_w * z, dst_h * z };
    B->render->texture_draw(B->self, s->native, src, dst, origin_x * z, origin_y * z,
                            rotation_deg + fw__cam_rotation(), flip, tint);
}

FW_API void FW_CALL fw_draw_texture(FwTexture tex, float x, float y)
{
    fw_draw_texture_ex(tex, 0, 0, 0, 0, x, y, 0, 0, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

FW_API void FW_CALL fw_draw_frame(FwTexture sheet, int32_t frame_w, int32_t frame_h,
                                  int32_t frame, float x, float y, int32_t flip)
{
    FW_CHECK_INIT_VOID();
    Tex *t = get(sheet, __func__);
    if (!t) return;
    if (frame_w <= 0 || frame_h <= 0) { fw__set_error("fw_draw_frame: tamano de cuadro invalido"); return; }
    int32_t cols = t->w / frame_w, rows = t->h / frame_h;
    if (cols <= 0 || rows <= 0) { fw__set_error("fw_draw_frame: el cuadro es mas grande que la imagen"); return; }
    int32_t total = cols * rows;
    frame %= total;                      /* fw_draw_frame(..., contador, ...) da la vuelta solo */
    if (frame < 0) frame += total;
    fw_draw_texture_ex(sheet, (float)((frame % cols) * frame_w), (float)((frame / cols) * frame_h),
                       (float)frame_w, (float)frame_h, x, y, 0, 0, 0, 0, 0, flip, FW_WHITE);
}

FW_API void FW_CALL fw_target_set(FwTexture tex)
{
    FW_CHECK_INIT_VOID();
    FW_BEFORE_DRAW();
    if (tex == FW_NONE) { B->render->set_target(B->self, g_screen_target); return; }
    Tex *t = get(tex, __func__);
    if (t && t->page) { fw__set_error("fw_target_set: un pedazo de atlas no sirve de destino"); return; }
    if (t) B->render->set_target(B->self, t->native);
}

/* ==== Icono de ventana (fw_window.h) ====================================== */
FW_API void FW_CALL fw_window_set_icon(const char *image_path)
{
    FW_CHECK_INIT_VOID();
    size_t size = 0;
    void *data = fw__file_load(image_path ? image_path : "", &size);
    if (!data) return;
    B->platform->set_icon(B->self, data, (int32_t)size);
    fw__file_free(data);
}
