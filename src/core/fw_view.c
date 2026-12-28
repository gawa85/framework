/* fw_view.c - Vistas: rectangulos de pantalla con su propia camara (fw_view.h).
 * La camara vive en fw_graphics.c; aca se guarda una copia por vista y se
 * intercambia al entrar y salir. */
#include "fw_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CAM_BYTES 128

typedef struct {
    bool  set;
    float x, y, w, h;
    bool  cam_ready;              /* ya tiene camara propia */
    _Alignas(8) unsigned char cam[CAM_BYTES];
} View;

static struct {
    View    views[FW_MAX_VIEWS];
    int32_t current;
    _Alignas(8) unsigned char main_cam[CAM_BYTES];
} VW;

static bool view_init(void)
{
    memset(&VW, 0, sizeof VW);
    VW.current = -1;
    return fw__cam_state_size() <= CAM_BYTES;
}

static void view_end_frame(void)
{
    if (VW.current >= 0) fw_view_end();          /* se olvido de cerrarla: igual queda bien */
}

static void view_debug_text(char *out, size_t size)
{
    snprintf(out, size, "vistas: %d (actual %d)", (int)fw_view_count(), (int)VW.current);
}

const FwSubsystem fw__view_subsystem = {
    .name = "view",
    .init = view_init,
    .end_frame = view_end_frame,
    .debug_text = view_debug_text,
};

static View *get(int32_t view, const char *fn)
{
    if (view < 0 || view >= FW_MAX_VIEWS) { fw__set_error("%s: vista %d (van de 0 a %d)", fn, (int)view, FW_MAX_VIEWS - 1); return NULL; }
    return &VW.views[view];
}

FW_API void FW_CALL fw_view_set(int32_t view, float x, float y, float w, float h)
{
    FW_CHECK_INIT_VOID();
    View *v = get(view, __func__);
    if (!v) return;
    v->set = w > 0 && h > 0;
    v->x = x; v->y = y; v->w = w; v->h = h;
    if (VW.current == view) fw__cam_viewport(true, x, y, w, h);
}

FW_API void FW_CALL fw_view_split(int32_t count, FwBool stacked)
{
    FW_CHECK_INIT_VOID();
    float sw = (float)fw_screen_width(), sh = (float)fw_screen_height();
    float hw = floorf(sw / 2), hh = floorf(sh / 2);
    for (int32_t i = 0; i < FW_MAX_VIEWS; i++) VW.views[i].set = false;
    switch (count) {
    case 1: fw_view_set(0, 0, 0, sw, sh); break;
    case 2:
        if (stacked) { fw_view_set(0, 0, 0, sw, hh); fw_view_set(1, 0, hh, sw, sh - hh); }
        else         { fw_view_set(0, 0, 0, hw, sh); fw_view_set(1, hw, 0, sw - hw, sh); }
        break;
    case 3:                                       /* una arriba entera, dos abajo */
        fw_view_set(0, 0, 0, sw, hh);
        fw_view_set(1, 0, hh, hw, sh - hh);
        fw_view_set(2, hw, hh, sw - hw, sh - hh);
        break;
    case 4:
        fw_view_set(0, 0, 0, hw, hh);
        fw_view_set(1, hw, 0, sw - hw, hh);
        fw_view_set(2, 0, hh, hw, sh - hh);
        fw_view_set(3, hw, hh, sw - hw, sh - hh);
        break;
    default:
        fw__set_error("fw_view_split: de 1 a %d vistas", FW_MAX_VIEWS);
        break;
    }
}

FW_API void FW_CALL fw_view_clear(void)
{
    FW_CHECK_INIT_VOID();
    if (VW.current >= 0) fw_view_end();
    for (int32_t i = 0; i < FW_MAX_VIEWS; i++) { VW.views[i].set = false; VW.views[i].cam_ready = false; }
}

FW_API int32_t FW_CALL fw_view_count(void)
{
    FW_CHECK_INIT(0);
    int32_t n = 0;
    for (int32_t i = 0; i < FW_MAX_VIEWS; i++) n += VW.views[i].set;
    return n;
}

FW_API void FW_CALL fw_view_begin(int32_t view)
{
    FW_CHECK_INIT_VOID();
    View *v = get(view, __func__);
    if (!v) return;
    if (!v->set) { fw__set_error("fw_view_begin: la vista %d no esta armada (fw_view_set)", (int)view); return; }
    if (VW.current >= 0) fw_view_end();
    fw__cam_store(VW.main_cam);
    if (!v->cam_ready) { memcpy(v->cam, VW.main_cam, sizeof v->cam); v->cam_ready = true; }
    fw__cam_load(v->cam);
    fw__cam_viewport(true, v->x, v->y, v->w, v->h);
    fw__cam_set_active(true);                    /* si ya tenia camara, prendida */
    if (!fw__cam_active())                       /* nunca hubo camara: (0,0) arriba a la izquierda */
        fw_camera_set(v->w * 0.5f, v->h * 0.5f, 1, 0);
    fw_clip_set((int32_t)v->x, (int32_t)v->y, (int32_t)v->w, (int32_t)v->h);
    VW.current = view;
}

FW_API void FW_CALL fw_view_end(void)
{
    FW_CHECK_INIT_VOID();
    if (VW.current < 0) return;
    fw__cam_store(VW.views[VW.current].cam);
    fw__cam_viewport(false, 0, 0, 0, 0);
    fw__cam_load(VW.main_cam);
    fw_clip_reset();
    VW.current = -1;
}

FW_API int32_t FW_CALL fw_view_current(void) { FW_CHECK_INIT(-1); return VW.current; }

FW_API int32_t FW_CALL fw_view_at(float sx, float sy)
{
    FW_CHECK_INIT(-1);
    for (int32_t i = FW_MAX_VIEWS - 1; i >= 0; i--) {      /* la ultima armada queda arriba */
        const View *v = &VW.views[i];
        if (v->set && sx >= v->x && sx < v->x + v->w && sy >= v->y && sy < v->y + v->h) return i;
    }
    return -1;
}

FW_API float FW_CALL fw_view_x(int32_t view) { FW_CHECK_INIT(0); View *v = get(view, __func__); return v && v->set ? v->x : 0; }
FW_API float FW_CALL fw_view_y(int32_t view) { FW_CHECK_INIT(0); View *v = get(view, __func__); return v && v->set ? v->y : 0; }
FW_API float FW_CALL fw_view_width(int32_t view) { FW_CHECK_INIT(0); View *v = get(view, __func__); return v && v->set ? v->w : 0; }
FW_API float FW_CALL fw_view_height(int32_t view) { FW_CHECK_INIT(0); View *v = get(view, __func__); return v && v->set ? v->h : 0; }
