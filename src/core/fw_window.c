/* fw_window.c - Subsistema de ventana: tamano, foco, resolucion logica. */
#include "fw_internal.h"

static struct {
    bool    resized, focused;
    int32_t logical_w, logical_h, scale_mode;
} W;

static bool window_init(void)
{
    W.resized = false;
    W.focused = true;
    W.logical_w = W.logical_h = 0;
    W.scale_mode = FW_SCALE_LETTERBOX;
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
