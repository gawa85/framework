/*
 * fw_backend_sdl3.c - Implementacion de los contratos de fw con SDL3.
 * Es el UNICO lugar del proyecto que incluye SDL.
 */
#include "backend/fw_backend.h"
#include "core/fw_internal.h"
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PADS 4

typedef struct SdlState {
    SDL_Window    *window;
    SDL_Renderer  *renderer;
    SDL_Gamepad   *pads[MAX_PADS];   /* slot fw (0..3) -> gamepad SDL */
} SdlState;

/* SDL usa ids de instancia que cambian al reconectar; fw expone slots 0..3. */
static int pad_slot(void *self, SDL_JoystickID id);

#define S ((SdlState *)self)

static void sdl_fail(const char *what) { fw__set_error("%s: %s", what, SDL_GetError()); }

static SDL_FColor fcolor(FwColor c)
{
    SDL_FColor f = { ((c >> 24) & 0xFF) / 255.0f, ((c >> 16) & 0xFF) / 255.0f,
                     ((c >> 8) & 0xFF) / 255.0f, (c & 0xFF) / 255.0f };
    return f;
}

static void draw_color(void *self, FwColor c)
{
    SDL_SetRenderDrawColor(S->renderer, (Uint8)(c >> 24), (Uint8)(c >> 16), (Uint8)(c >> 8), (Uint8)c);
}

/* ==== Plataforma ========================================================== */
static FwBool p_open(void *self, const char *title, int32_t w, int32_t h, uint32_t flags)
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { sdl_fail("SDL_Init"); return FW_FALSE; }

    SDL_WindowFlags wf = 0;
    if (flags & FW_INIT_RESIZABLE)  wf |= SDL_WINDOW_RESIZABLE;
    if (flags & FW_INIT_FULLSCREEN) wf |= SDL_WINDOW_FULLSCREEN;
    if (flags & FW_INIT_BORDERLESS) wf |= SDL_WINDOW_BORDERLESS;
    if (flags & FW_INIT_HIGH_DPI)   wf |= SDL_WINDOW_HIGH_PIXEL_DENSITY;

    if (!SDL_CreateWindowAndRenderer(title, w, h, wf, &S->window, &S->renderer)) {
        sdl_fail("No se pudo crear la ventana");
        SDL_Quit();
        return FW_FALSE;
    }
    SDL_SetRenderVSync(S->renderer, (flags & FW_INIT_NO_VSYNC) ? 0 : 1);
    SDL_SetRenderDrawBlendMode(S->renderer, SDL_BLENDMODE_BLEND);
    return FW_TRUE;
}

static void p_close(void *self)
{
    for (int i = 0; i < MAX_PADS; i++)
        if (S->pads[i]) { SDL_CloseGamepad(S->pads[i]); S->pads[i] = NULL; }
    if (S->renderer) SDL_DestroyRenderer(S->renderer);
    if (S->window)   SDL_DestroyWindow(S->window);
    S->renderer = NULL;
    S->window = NULL;
    SDL_Quit();
}

/* Traduce SDL_Event -> FwEvent. Devuelve false si el evento no interesa. */
static bool translate(void *self, SDL_Event *e, FwEvent *out)
{
    memset(out, 0, sizeof *out);
    SDL_ConvertEventToRenderCoordinates(S->renderer, e);   /* mouse en coords logicas */
    switch (e->type) {
    case SDL_EVENT_QUIT:
        out->type = FW_EV_QUIT; return true;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        out->type = FW_EV_WINDOW_RESIZED; out->a = e->window.data1; out->b = e->window.data2; return true;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        out->type = FW_EV_WINDOW_FOCUS; out->a = e->type == SDL_EVENT_WINDOW_FOCUS_GAINED; return true;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        if (e->key.repeat) return false;
        out->type = FW_EV_KEY; out->a = (int32_t)e->key.scancode; out->b = e->key.down; return true;
    case SDL_EVENT_MOUSE_MOTION:
        out->type = FW_EV_MOUSE_MOVE; out->fx = e->motion.x; out->fy = e->motion.y; return true;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        out->type = FW_EV_MOUSE_BUTTON; out->a = e->button.button; out->b = e->button.down;
        out->fx = e->button.x; out->fy = e->button.y; return true;
    case SDL_EVENT_MOUSE_WHEEL:
        out->type = FW_EV_MOUSE_WHEEL; out->fy = e->wheel.y; return true;
    case SDL_EVENT_GAMEPAD_ADDED: {
        int slot = -1;
        for (int i = 0; i < MAX_PADS; i++) if (!S->pads[i]) { slot = i; break; }
        if (slot < 0) return false;                       /* mas de 4: se ignora */
        S->pads[slot] = SDL_OpenGamepad(e->gdevice.which);
        if (!S->pads[slot]) return false;
        out->type = FW_EV_PAD_ADDED; out->a = slot; return true;
    }
    case SDL_EVENT_GAMEPAD_REMOVED: {
        int slot = pad_slot(self, e->gdevice.which);
        if (slot < 0) return false;
        SDL_CloseGamepad(S->pads[slot]);
        S->pads[slot] = NULL;
        out->type = FW_EV_PAD_REMOVED; out->a = slot; return true;
    }
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP: {
        int slot = pad_slot(self, e->gbutton.which);
        if (slot < 0) return false;
        /* SDL_GamepadButton 0..14 coincide con FW_PAD_A..FW_PAD_DPAD_RIGHT */
        out->type = FW_EV_PAD_BUTTON; out->a = slot; out->b = e->gbutton.button; out->c = e->gbutton.down;
        return true;
    }
    case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
        int slot = pad_slot(self, e->gaxis.which);
        if (slot < 0) return false;
        /* SDL_GamepadAxis 0..5 coincide con FW_AXIS_*; valor -32768..32767 */
        float v = e->gaxis.value / 32767.0f;
        out->type = FW_EV_PAD_AXIS; out->a = slot; out->b = e->gaxis.axis;
        out->fx = v < -1.0f ? -1.0f : v;
        return true;
    }
    case SDL_EVENT_TEXT_INPUT:
        out->type = FW_EV_TEXT;
        SDL_strlcpy(out->text, e->text.text, sizeof out->text);
        return true;
    default:
        return false;
    }
}

static FwBool p_poll(void *self, FwEvent *out)
{
    SDL_Event e;
    while (SDL_PollEvent(&e))
        if (translate(self, &e, out)) return FW_TRUE;
    return FW_FALSE;
}

static void p_set_title(void *self, const char *t)      { SDL_SetWindowTitle(S->window, t); }
static void p_set_size(void *self, int32_t w, int32_t h) { SDL_SetWindowSize(S->window, w, h); }
static void p_get_size(void *self, int32_t *w, int32_t *h)
{
    int iw = 0, ih = 0;
    SDL_GetWindowSize(S->window, &iw, &ih);
    *w = iw; *h = ih;
}
static void p_fullscreen(void *self, FwBool on) { SDL_SetWindowFullscreen(S->window, on != 0); }
static void p_cursor(void *self, FwBool on)     { (void)self; if (on) SDL_ShowCursor(); else SDL_HideCursor(); }
static void p_text_input(void *self, FwBool on) { if (on) SDL_StartTextInput(S->window); else SDL_StopTextInput(S->window); }
static int pad_slot(void *self, SDL_JoystickID id)
{
    for (int i = 0; i < MAX_PADS; i++)
        if (S->pads[i] && SDL_GetGamepadID(S->pads[i]) == id) return i;
    return -1;
}

static void p_rumble(void *self, int32_t pad, float s, int32_t ms)
{
    if (pad < 0 || pad >= MAX_PADS || !S->pads[pad]) return;
    Uint16 v = (Uint16)(s * 65535.0f);
    SDL_RumbleGamepad(S->pads[pad], v, v, ms > 0 ? (Uint32)ms : 0);
}
static uint64_t p_ticks_ns(void *self) { (void)self; return SDL_GetTicksNS(); }
static void p_delay_ns(void *self, uint64_t ns) { (void)self; SDL_DelayPrecise(ns); }

static void *p_load_file(void *self, const char *path, size_t *size)
{
    (void)self;
    void *data = SDL_LoadFile(path, size);        /* rutas UTF-8 en todas las plataformas */
    if (!data) fw__set_error("No se pudo leer '%s': %s", path, SDL_GetError());
    return data;
}
static void p_free_file(void *self, void *data) { (void)self; SDL_free(data); }

static FwBool p_set_icon(void *self, const void *img, int32_t size)
{
    SDL_Surface *s = IMG_Load_IO(SDL_IOFromConstMem(img, (size_t)size), true);
    if (!s) { sdl_fail("fw_window_set_icon"); return FW_FALSE; }
    bool ok = SDL_SetWindowIcon(S->window, s);
    SDL_DestroySurface(s);
    return ok ? FW_TRUE : FW_FALSE;
}

static const FwPlatformApi k_platform = {
    p_open, p_close, p_poll, p_set_title, p_set_size, p_get_size,
    p_fullscreen, p_cursor, p_text_input, p_rumble, p_ticks_ns, p_delay_ns,
    p_load_file, p_free_file, p_set_icon
};

/* ==== Render ============================================================== */
static FwBool r_begin(void *self)   { (void)self; return FW_TRUE; }
static void   r_present(void *self) { SDL_RenderPresent(S->renderer); }
static void   r_clear(void *self, FwColor c) { draw_color(self, c); SDL_RenderClear(S->renderer); }

static void r_logical(void *self, int32_t w, int32_t h, int32_t mode)
{
    SDL_RendererLogicalPresentation m = SDL_LOGICAL_PRESENTATION_LETTERBOX;
    switch (mode) {
    case FW_SCALE_STRETCH:  m = SDL_LOGICAL_PRESENTATION_STRETCH; break;
    case FW_SCALE_INTEGER:  m = SDL_LOGICAL_PRESENTATION_INTEGER_SCALE; break;
    case FW_SCALE_OVERSCAN: m = SDL_LOGICAL_PRESENTATION_OVERSCAN; break;
    default: break;
    }
    if (w <= 0 || h <= 0) { w = h = 0; m = SDL_LOGICAL_PRESENTATION_DISABLED; }
    SDL_SetRenderLogicalPresentation(S->renderer, w, h, m);
}

static void r_blend(void *self, int32_t mode)
{
    SDL_BlendMode b = SDL_BLENDMODE_BLEND;
    switch (mode) {
    case FW_BLEND_NONE: b = SDL_BLENDMODE_NONE; break;
    case FW_BLEND_ADD:  b = SDL_BLENDMODE_ADD; break;
    case FW_BLEND_MUL:  b = SDL_BLENDMODE_MUL; break;
    default: break;
    }
    SDL_SetRenderDrawBlendMode(S->renderer, b);
}

static void r_clip(void *self, int32_t x, int32_t y, int32_t w, int32_t h, FwBool on)
{
    SDL_Rect r = { x, y, w, h };
    SDL_SetRenderClipRect(S->renderer, on ? &r : NULL);
}

/* float xy[2n] tiene el mismo layout que SDL_FPoint[n] */
static void r_lines(void *self, const float *xy, int32_t n, FwColor c)
{
    draw_color(self, c);
    SDL_RenderLines(S->renderer, (const SDL_FPoint *)xy, n);
}
static void r_points(void *self, const float *xy, int32_t n, FwColor c)
{
    draw_color(self, c);
    SDL_RenderPoints(S->renderer, (const SDL_FPoint *)xy, n);
}
static void r_fill_rect(void *self, float x, float y, float w, float h, FwColor c)
{
    SDL_FRect r = { x, y, w, h };
    draw_color(self, c);
    SDL_RenderFillRect(S->renderer, &r);
}

static void r_triangles(void *self, const float *xy, int32_t n, FwColor c)
{
    enum { BATCH = 3 * 128 };
    SDL_Vertex v[BATCH];
    SDL_FColor fc = fcolor(c);
    while (n > 0) {
        int32_t k = n > BATCH ? BATCH : n - n % 3;
        if (k <= 0) break;
        for (int32_t i = 0; i < k; i++) {
            v[i].position.x = xy[2 * i];
            v[i].position.y = xy[2 * i + 1];
            v[i].color = fc;
            v[i].tex_coord.x = v[i].tex_coord.y = 0.0f;
        }
        SDL_RenderGeometry(S->renderer, NULL, v, k, NULL, 0);
        xy += 2 * k;
        n -= k;
    }
}

/* Texturas: SDL3_image entiende PNG, JPG, BMP, GIF, WEBP, QOI, TGA... */
static void *r_tex_load(void *self, const void *data, int32_t size, int32_t *w, int32_t *h)
{
    SDL_Texture *t = IMG_LoadTexture_IO(S->renderer, SDL_IOFromConstMem(data, (size_t)size), true);
    if (!t) { sdl_fail("No se pudo leer la imagen"); return NULL; }
    float fw_, fh_;
    SDL_GetTextureSize(t, &fw_, &fh_);
    *w = (int32_t)fw_; *h = (int32_t)fh_;
    return t;
}
static void *r_tex_create(void *self, int32_t w, int32_t h)
{
    SDL_Texture *t = SDL_CreateTexture(S->renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, w, h);
    if (!t) sdl_fail("No se pudo crear la textura");
    else SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    return t;
}
static void r_tex_free(void *self, void *tex) { (void)self; SDL_DestroyTexture(tex); }
static void r_tex_filter(void *self, void *tex, int32_t f)
{
    (void)self;
    SDL_SetTextureScaleMode(tex, f == FW_FILTER_NEAREST ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR);
}
static void r_tex_draw(void *self, void *tex, const float src[4], const float dst[4],
                       float ox, float oy, float angle, int32_t flip, FwColor tint)
{
    SDL_FRect s = { src[0], src[1], src[2], src[3] };
    SDL_FRect d = { dst[0], dst[1], dst[2], dst[3] };
    SDL_FPoint center = { ox, oy };
    int f = SDL_FLIP_NONE;
    if (flip & FW_FLIP_H) f |= SDL_FLIP_HORIZONTAL;
    if (flip & FW_FLIP_V) f |= SDL_FLIP_VERTICAL;
    SDL_SetTextureColorMod(tex, (Uint8)(tint >> 24), (Uint8)(tint >> 16), (Uint8)(tint >> 8));
    SDL_SetTextureAlphaMod(tex, (Uint8)tint);
    SDL_RenderTextureRotated(S->renderer, tex, &s, &d, angle, &center, (SDL_FlipMode)f);
}
static void r_target(void *self, void *tex) { SDL_SetRenderTarget(S->renderer, tex); }

static void r_debug_text(void *self, const char *t, float x, float y, FwColor c)
{
    draw_color(self, c);
    SDL_RenderDebugText(S->renderer, x, y, t);
}

static void r_output_size(void *self, int32_t *w, int32_t *h)
{
    int iw = 0, ih = 0;
    SDL_GetCurrentRenderOutputSize(S->renderer, &iw, &ih);
    *w = iw; *h = ih;
}

static FwBool r_screenshot(void *self, const char *path)
{
    SDL_Surface *s = SDL_RenderReadPixels(S->renderer, NULL);
    if (!s) { sdl_fail("fw_save_screenshot"); return FW_FALSE; }
    bool ok = SDL_SaveBMP(s, path);
    SDL_DestroySurface(s);
    if (!ok) { sdl_fail("fw_save_screenshot"); return FW_FALSE; }
    return FW_TRUE;
}

static const FwRenderApi k_render = {
    r_begin, r_present, r_clear, r_logical, r_blend, r_clip, r_lines, r_points,
    r_fill_rect, r_triangles, r_tex_load, r_tex_create, r_tex_free, r_tex_filter,
    r_tex_draw, r_target, r_debug_text, r_output_size, r_screenshot
};

/* ==== Fabrica ============================================================= */
static void sdl3_destroy(FwBackend *b)
{
    if (!b) return;
    free(b->self);
    free(b);
}

FwBackend *fw_backend_sdl3_create(void)
{
    FwBackend *b = calloc(1, sizeof *b);
    SdlState  *s = calloc(1, sizeof *s);
    if (!b || !s) {
        free(b); free(s);
        fw__set_error("backend sdl3: sin memoria");
        return NULL;
    }
    b->name = "sdl3";
    b->destroy = sdl3_destroy;
    b->self = s;
    b->platform = &k_platform;
    b->render = &k_render;
    b->audio = NULL;   /* paso de audio (SDL3_mixer) */
    b->font = NULL;    /* paso de texto (SDL3_ttf)   */
    return b;
}
