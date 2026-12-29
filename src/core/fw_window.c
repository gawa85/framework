/* fw_window.c - Subsistema de ventana: tamano, foco, resolucion logica. */
#include "fw_internal.h"

static struct {
    bool    resized, focused;
    int32_t logical_w, logical_h, scale_mode;
    int32_t detail, user_detail;     /* el del juego; el que eligio el jugador (0: ninguno) */
} W;

static bool window_init(void)
{
    W.resized = false;
    W.focused = true;
    W.logical_w = W.logical_h = 0;
    W.scale_mode = FW_SCALE_LETTERBOX;
    W.detail = 1;
    W.user_detail = 0;
    return true;
}

static void window_begin_frame(void) { W.resized = false; }

static void window_on_event(const FwEvent *ev)
{
    if (ev->type == FW_EV_WINDOW_RESIZED) W.resized = true;
    else if (ev->type == FW_EV_WINDOW_FOCUS) W.focused = ev->a != 0;
}

const FwSubsystem fw__window_subsystem = {
    .name = "window",
    .init = window_init,
    .begin_frame = window_begin_frame,
    .on_event = window_on_event,
};

#define B (fw__ctx.backend)

FW_API void FW_CALL fw_window_set_title(const char *title)
{
    FW_CHECK_INIT_VOID();
    B->platform->set_title(B->self, title ? title : "");
}

FW_API void FW_CALL fw_window_set_size(int32_t width, int32_t height)
{
    FW_CHECK_INIT_VOID();
    if (width <= 0 || height <= 0) { fw__set_error("fw_window_set_size: tamano invalido"); return; }
    B->platform->set_size(B->self, width, height);
}

FW_API int32_t FW_CALL fw_window_width(void)
{
    FW_CHECK_INIT(0);
    int32_t w, h;
    B->platform->get_size(B->self, &w, &h);
    return w;
}

FW_API int32_t FW_CALL fw_window_height(void)
{
    FW_CHECK_INIT(0);
    int32_t w, h;
    B->platform->get_size(B->self, &w, &h);
    return h;
}

static bool g_fullscreen;
FW_API void FW_CALL fw_window_set_fullscreen(FwBool on)
{
    FW_CHECK_INIT_VOID();
    g_fullscreen = on != 0;
    B->platform->set_fullscreen(B->self, on);
}
FW_API FwBool FW_CALL fw_window_is_fullscreen(void) { FW_CHECK_INIT(FW_FALSE); return g_fullscreen; }
FW_API FwBool FW_CALL fw_window_has_focus(void)     { FW_CHECK_INIT(FW_FALSE); return W.focused; }
FW_API FwBool FW_CALL fw_window_was_resized(void)   { FW_CHECK_INIT(FW_FALSE); return W.resized; }

FW_API void FW_CALL fw_set_logical_size(int32_t width, int32_t height, int32_t scale_mode)
{
    FW_CHECK_INIT_VOID();
    if (width <= 0 || height <= 0) width = height = 0;
    W.logical_w = width;
    W.logical_h = height;
    W.scale_mode = scale_mode;
    B->render->set_logical(B->self, width, height, scale_mode);
}

static int32_t clamp_detail(int32_t k) { return k < 1 ? 1 : (k > 4 ? 4 : k); }
static int32_t current_detail(void) { return W.user_detail ? W.user_detail : W.detail; }

static void send_detail(void)
{
    if (B->render->set_detail) B->render->set_detail(B->self, current_detail());
}

FW_API void FW_CALL fw_set_pixel_detail(int32_t pixels)
{
    FW_CHECK_INIT_VOID();
    W.detail = clamp_detail(pixels);
    send_detail();
}

FW_API int32_t FW_CALL fw_pixel_detail(void) { FW_CHECK_INIT(1); return current_detail(); }

/* La resolucion que eligio el jugador en las opciones (0: la del juego) */
void fw__set_user_detail(int32_t pixels)
{
    W.user_detail = pixels > 0 ? clamp_detail(pixels) : 0;
    send_detail();
}

/* Resolucion logica (false si no hay) y si es FW_SCALE_PIXEL */
bool fw__logical_size(int32_t *w, int32_t *h, bool *pixel)
{
    *w = W.logical_w;
    *h = W.logical_h;
    *pixel = W.scale_mode == FW_SCALE_PIXEL;
    return W.logical_w > 0;
}

/* Cuantos pixeles por lado tiene de verdad cada pixel logico de la pantalla */
int32_t fw__screen_detail(void)
{
    return (W.scale_mode == FW_SCALE_PIXEL && W.logical_w > 0) ? current_detail() : 1;
}

FW_API int32_t FW_CALL fw_window_display_width(void)
{
    FW_CHECK_INIT(0);
    int32_t w = 0, h = 0;
    if (B->platform->display_size) B->platform->display_size(B->self, &w, &h);
    return w;
}

FW_API int32_t FW_CALL fw_window_display_height(void)
{
    FW_CHECK_INIT(0);
    int32_t w = 0, h = 0;
    if (B->platform->display_size) B->platform->display_size(B->self, &w, &h);
    return h;
}

/* Una textura de destino del tamano de la pantalla, con el mismo detalle */
void *fw__screen_texture(int32_t w, int32_t h)
{
    int32_t k = fw__screen_detail();
    void *t = B->render->texture_create(B->self, w * k, h * k);
    if (t && k > 1 && B->render->texture_detail) B->render->texture_detail(B->self, t, k);
    return t;
}

FW_API int32_t FW_CALL fw_screen_width(void)
{
    FW_CHECK_INIT(0);
    if (W.logical_w) return W.logical_w;
    int32_t w, h;
    B->render->output_size(B->self, &w, &h);
    return w;
}

FW_API int32_t FW_CALL fw_screen_height(void)
{
    FW_CHECK_INIT(0);
    if (W.logical_h) return W.logical_h;
    int32_t w, h;
    B->render->output_size(B->self, &w, &h);
    return h;
}

FW_API void FW_CALL fw_cursor_show(FwBool visible)
{
    FW_CHECK_INIT_VOID();
    B->platform->show_cursor(B->self, visible);
}
