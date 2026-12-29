/*
 * fw_backend_sdl3.c - Implementacion de los contratos de fw con SDL3.
 * Es el UNICO lugar del proyecto que incluye SDL.
 */
#include "backend/fw_backend.h"
#include "core/fw_internal.h"
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PADS   4
#define MAX_VOICES 32             /* sonidos simultaneos */
#define TEXT_CACHE 128            /* textos TTF recordados entre frames */

/* Cache de textos: dibujar el mismo string cada frame no lo re-arma. */
typedef struct CachedText {
    TTF_Font *font;
    uint32_t  mode;          /* 0 = como venga; si no: direccion y escritura del tramo */
    uint32_t  script;
    char     *str;
    TTF_Text *text;
    uint64_t  last_used;
} CachedText;

typedef struct SdlState {
    SDL_Window    *window;
    SDL_Renderer  *renderer;
    SDL_Gamepad   *pads[MAX_PADS];   /* slot fw (0..3) -> gamepad SDL */
    /* audio */
    MIX_Mixer     *mixer;
    MIX_Track     *voices[MAX_VOICES];
    uint8_t        voice_gen[MAX_VOICES];
    int            next_voice;
    MIX_Track     *music[FW_MUSIC_CHANNELS];
    MIX_Track     *layers[FW_SCORE_LAYERS];
    int32_t        nlayers;
    MIX_Group     *sfx;              /* las voces (no la musica): pasan por el filtro */
    FwAudioFilter  filter;
    void          *filter_data;
    FwAudioFilter  master_filter;    /* sobre todo lo que suena (fw_audio_stun) */
    void          *master_data;
    struct { FwAudioFilter fn; void *ud; } voice_fx[MAX_VOICES];
    /* texto */
    TTF_TextEngine *engine;
    CachedText      texts[TEXT_CACHE];
    uint64_t        frame;
    /* FW_SCALE_PIXEL: se dibuja en este lienzo y se agranda al presentar */
    SDL_Texture    *canvas;
    int             canvas_w, canvas_h;        /* logicos */
    int             detail;                    /* pixeles del lienzo por pixel logico */
    int             log_w, log_h, log_mode;    /* para rehacer el lienzo */
    /* FW_INIT_SHADERS: el renderer es el de la GPU */
    SDL_GPUDevice  *gpu;
} SdlState;

typedef struct SdlShader {
    SDL_GPUShader      *shader;
    SDL_GPURenderState *state;
} SdlShader;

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

    S->gpu = NULL;
    if (flags & FW_INIT_SHADERS) {
#ifdef _WIN32
        /* los .dxil salen del dxc de Windows; FW_GPU_DRIVER / SDL_GPU_DRIVER eligen otro */
        SDL_SetHintWithPriority(SDL_HINT_GPU_DRIVER, "direct3d12", SDL_HINT_DEFAULT);
#endif
        const char *forced = SDL_getenv("FW_GPU_DRIVER");
        if (forced && *forced) SDL_SetHint(SDL_HINT_GPU_DRIVER, forced);
        S->window = SDL_CreateWindow(title, w, h, wf);
        if (S->window) S->renderer = SDL_CreateRenderer(S->window, SDL_GPU_RENDERER);
        if (S->renderer) S->gpu = SDL_GetGPURendererDevice(S->renderer);
        else if (S->window) {
            fw__logf(FW_LOG_WARN, "sin renderer GPU (%s): sin shaders", SDL_GetError());
            S->renderer = SDL_CreateRenderer(S->window, NULL);
        }
    } else {
        SDL_CreateWindowAndRenderer(title, w, h, wf, &S->window, &S->renderer);
    }
    if (!S->window || !S->renderer) {
        sdl_fail("No se pudo crear la ventana");
        if (S->window) SDL_DestroyWindow(S->window);
        S->window = NULL;
        SDL_Quit();
        return FW_FALSE;
    }
    SDL_SetRenderVSync(S->renderer, (flags & FW_INIT_NO_VSYNC) ? 0 : 1);
    SDL_SetRenderDrawBlendMode(S->renderer, SDL_BLENDMODE_BLEND);
    if (TTF_Init()) S->engine = TTF_CreateRendererTextEngine(S->renderer);
    if (!S->engine) fw__logf(FW_LOG_WARN, "texto TTF no disponible: %s", SDL_GetError());
    return FW_TRUE;
}

static void text_cache_purge(void *self, TTF_Font *font)   /* font NULL = todo */
{
    for (int i = 0; i < TEXT_CACHE; i++) {
        CachedText *c = &S->texts[i];
        if (c->text && (!font || c->font == font)) {
            TTF_DestroyText(c->text);
            SDL_free(c->str);
            memset(c, 0, sizeof *c);
        }
    }
}

static void p_close(void *self)
{
    text_cache_purge(self, NULL);
    if (S->engine) { TTF_DestroyRendererTextEngine(S->engine); S->engine = NULL; }
    if (TTF_WasInit()) TTF_Quit();
    for (int i = 0; i < MAX_PADS; i++)
        if (S->pads[i]) { SDL_CloseGamepad(S->pads[i]); S->pads[i] = NULL; }
    if (S->canvas) { SDL_DestroyTexture(S->canvas); S->canvas = NULL; }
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
    if (S->canvas) {                                       /* la conversion es de la ventana */
        SDL_Texture *target = SDL_GetRenderTarget(S->renderer);
        SDL_SetRenderTarget(S->renderer, NULL);
        SDL_ConvertEventToRenderCoordinates(S->renderer, e);
        SDL_SetRenderTarget(S->renderer, target);
    } else {
        SDL_ConvertEventToRenderCoordinates(S->renderer, e);   /* mouse en coords logicas */
    }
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
static void p_set_size(void *self, int32_t w, int32_t h)
{
    SDL_SetWindowSize(S->window, w, h);
    if (!(SDL_GetWindowFlags(S->window) & SDL_WINDOW_FULLSCREEN))      /* que no quede afuera */
        SDL_SetWindowPosition(S->window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
}
static void p_display_size(void *self, int32_t *w, int32_t *h)
{
    SDL_Rect r = { 0, 0, 0, 0 };
    SDL_DisplayID d = SDL_GetDisplayForWindow(S->window);
    if (!d) d = SDL_GetPrimaryDisplay();
    SDL_GetDisplayUsableBounds(d, &r);
    *w = r.w; *h = r.h;
}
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

static FwBool p_save_file(void *self, const char *path, const void *data, size_t size)
{
    (void)self;
    /* Primero a un .tmp y despues se renombra: si se corta a la mitad (se
     * apaga la PC, se cierra el juego) queda el archivo anterior entero. */
    char tmp[1024];
    if (SDL_snprintf(tmp, sizeof tmp, "%s.tmp", path) >= (int)sizeof tmp) { fw__set_error("Ruta muy larga: '%s'", path); return FW_FALSE; }
    if (SDL_SaveFile(tmp, data, size) && SDL_RenamePath(tmp, path)) return FW_TRUE;
    fw__set_error("No se pudo escribir '%s': %s", path, SDL_GetError());
    SDL_RemovePath(tmp);
    return FW_FALSE;
}

static FwBool p_file_exists(void *self, const char *path)
{
    (void)self;
    SDL_PathInfo info;
    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static FwBool p_dir_exists(void *self, const char *path)
{
    (void)self;
    SDL_PathInfo info;
    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

static FwBool p_base_path(void *self, char *out, size_t cap)
{
    (void)self;
    const char *p = SDL_GetBasePath();        /* de SDL: no se libera */
    if (!p) { sdl_fail("fw_base_path"); return FW_FALSE; }
    SDL_strlcpy(out, p, cap);
    return FW_TRUE;
}

static FwBool p_pref_path(void *self, const char *org, const char *app, char *out, size_t cap)
{
    (void)self;
    char *p = SDL_GetPrefPath(org, app);      /* la crea si no existe */
    if (!p) { sdl_fail("fw_save_path"); return FW_FALSE; }
    SDL_strlcpy(out, p, cap);
    SDL_free(p);
    return FW_TRUE;
}

static FwBool p_locale(void *self, char *out, size_t cap)
{
    (void)self;
    int count = 0;
    SDL_Locale **list = SDL_GetPreferredLocales(&count);
    if (!list || count == 0 || !list[0]->language) { SDL_free(list); return FW_FALSE; }
    if (list[0]->country) SDL_snprintf(out, cap, "%s_%s", list[0]->language, list[0]->country);
    else SDL_strlcpy(out, list[0]->language, cap);
    SDL_free(list);
    return FW_TRUE;
}

static FwBool p_remove_file(void *self, const char *path)
{
    (void)self;
    if (SDL_RemovePath(path)) return FW_TRUE;
    fw__set_error("No se pudo borrar '%s': %s", path, SDL_GetError());
    return FW_FALSE;
}

static FwBool p_wall_clock(void *self, int32_t out[6])
{
    (void)self;
    SDL_Time ahora;
    SDL_DateTime f;
    if (!SDL_GetCurrentTime(&ahora) || !SDL_TimeToDateTime(ahora, &f, true)) return FW_FALSE;
    out[0] = f.year; out[1] = f.month; out[2] = f.day;
    out[3] = f.hour; out[4] = f.minute; out[5] = f.second;
    return FW_TRUE;
}

static FwBool p_read_range(void *self, const char *path, uint64_t offset, void *out, size_t size)
{
    (void)self;
    SDL_IOStream *io = SDL_IOFromFile(path, "rb");
    if (!io) { fw__set_error("No se pudo abrir '%s': %s", path, SDL_GetError()); return FW_FALSE; }
    bool ok = SDL_SeekIO(io, (Sint64)offset, SDL_IO_SEEK_SET) >= 0 && SDL_ReadIO(io, out, size) == size;
    SDL_CloseIO(io);
    if (!ok) fw__set_error("No se pudo leer '%s'", path);
    return ok;
}

typedef struct {
    const char *dir;
    void (*cb)(void *ud, const char *name, FwBool is_dir);
    void *ud;
} ListDir;

static SDL_EnumerationResult list_one(void *ud, const char *dirname, const char *fname)
{
    ListDir *l = ud;
    char full[1024];
    SDL_snprintf(full, sizeof full, "%s%s", dirname, fname);
    SDL_PathInfo info;
    bool is_dir = SDL_GetPathInfo(full, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
    l->cb(l->ud, fname, is_dir);
    return SDL_ENUM_CONTINUE;
}

static FwBool p_list_dir(void *self, const char *dir,
                         void (*cb)(void *ud, const char *name, FwBool is_dir), void *ud)
{
    (void)self;
    ListDir l = { dir, cb, ud };
    if (SDL_EnumerateDirectory(dir, list_one, &l)) return FW_TRUE;
    fw__set_error("No se pudo leer la carpeta '%s': %s", dir, SDL_GetError());
    return FW_FALSE;
}

/* Un SDL_IOStream sobre memoria que es suya: la libera al cerrarse. Asi el
 * audio en streaming y las fuentes (que leen mientras viven) pueden salir de
 * un paquete sin que nadie mas tenga que acordarse del buffer. */
typedef struct { Uint8 *p; size_t n, pos; } OwnedMem;

static Sint64 om_size(void *u) { return (Sint64)((OwnedMem *)u)->n; }
static Sint64 om_seek(void *u, Sint64 off, SDL_IOWhence whence)
{
    OwnedMem *m = u;
    Sint64 base = whence == SDL_IO_SEEK_SET ? 0 : whence == SDL_IO_SEEK_CUR ? (Sint64)m->pos : (Sint64)m->n;
    Sint64 to = base + off;
    if (to < 0 || to > (Sint64)m->n) return -1;
    m->pos = (size_t)to;
    return to;
}
static size_t om_read(void *u, void *buf, size_t size, SDL_IOStatus *status)
{
    OwnedMem *m = u;
    size_t left = m->n - m->pos;
    if (size > left) size = left;
    memcpy(buf, m->p + m->pos, size);
    m->pos += size;
    if (size == 0) *status = SDL_IO_STATUS_EOF;
    return size;
}
static bool om_close(void *u)
{
    OwnedMem *m = u;
    free(m->p);
    free(m);
    return true;
}

static SDL_IOStream *io_owned(void *data, size_t size)
{
    OwnedMem *m = malloc(sizeof *m);
    if (!m) { free(data); return NULL; }
    m->p = data; m->n = size; m->pos = 0;
    SDL_IOStreamInterface iface;
    SDL_INIT_INTERFACE(&iface);
    iface.size = om_size;
    iface.seek = om_seek;
    iface.read = om_read;
    iface.close = om_close;
    SDL_IOStream *io = SDL_OpenIO(&iface, m);
    if (!io) om_close(m);
    return io;
}

static FwBool p_make_dir(void *self, const char *path)
{
    (void)self;
    if (SDL_CreateDirectory(path)) return FW_TRUE;
    fw__set_error("No se pudo crear la carpeta '%s': %s", path, SDL_GetError());
    return FW_FALSE;
}

static int32_t p_pad_type(void *self, int32_t pad)
{
    if (pad < 0 || pad >= MAX_PADS || !S->pads[pad]) return 0;
    switch (SDL_GetGamepadType(S->pads[pad])) {
    case SDL_GAMEPAD_TYPE_XBOX360:
    case SDL_GAMEPAD_TYPE_XBOXONE:
        return 1;
    case SDL_GAMEPAD_TYPE_PS3:
    case SDL_GAMEPAD_TYPE_PS4:
    case SDL_GAMEPAD_TYPE_PS5:
        return 2;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return 3;
    default:
        return 0;
    }
}

static const FwPlatformApi k_platform = {
    p_open, p_close, p_poll, p_set_title, p_set_size, p_get_size,
    p_fullscreen, p_cursor, p_text_input, p_rumble, p_ticks_ns, p_delay_ns,
    p_load_file, p_free_file, p_set_icon, p_save_file, p_file_exists, p_base_path, p_pref_path,
    p_locale, p_remove_file, p_wall_clock, p_read_range, p_list_dir,
    NULL, NULL, p_dir_exists, p_pad_type, p_make_dir, p_display_size
};

/* ==== Render ============================================================== */
static FwBool r_begin(void *self)
{
    if (S->canvas) SDL_SetRenderTarget(S->renderer, S->canvas);
    return FW_TRUE;
}

/* Con lienzo: se pasa a la ventana agrandado (la presentacion logica pone la escala entera) */
static void r_present(void *self)
{
    if (S->canvas) {
        SDL_FRect all = { 0, 0, (float)S->canvas_w, (float)S->canvas_h };
        SDL_SetRenderTarget(S->renderer, NULL);
        SDL_SetRenderClipRect(S->renderer, NULL);
        SDL_SetRenderDrawColor(S->renderer, 0, 0, 0, 255);
        SDL_RenderClear(S->renderer);
        SDL_RenderTexture(S->renderer, S->canvas, NULL, &all);
    }
    SDL_RenderPresent(S->renderer);
    if (S->canvas) SDL_SetRenderTarget(S->renderer, S->canvas);
    S->frame++;
}
static void   r_clear(void *self, FwColor c) { draw_color(self, c); SDL_RenderClear(S->renderer); }

static void r_logical(void *self, int32_t w, int32_t h, int32_t mode)
{
    SDL_RendererLogicalPresentation m = SDL_LOGICAL_PRESENTATION_LETTERBOX;
    switch (mode) {
    case FW_SCALE_STRETCH:  m = SDL_LOGICAL_PRESENTATION_STRETCH; break;
    case FW_SCALE_INTEGER:  m = SDL_LOGICAL_PRESENTATION_INTEGER_SCALE; break;
    case FW_SCALE_OVERSCAN: m = SDL_LOGICAL_PRESENTATION_OVERSCAN; break;
    case FW_SCALE_PIXEL:    m = SDL_LOGICAL_PRESENTATION_INTEGER_SCALE; break;
    default: break;
    }
    if (w <= 0 || h <= 0) { w = h = 0; m = SDL_LOGICAL_PRESENTATION_DISABLED; }
    S->log_w = w;
    S->log_h = h;
    S->log_mode = mode;
    int k = S->detail > 1 ? S->detail : 1;
    if (S->canvas) {
        SDL_SetRenderTarget(S->renderer, NULL);
        SDL_DestroyTexture(S->canvas);
        S->canvas = NULL;
    }
    SDL_SetRenderLogicalPresentation(S->renderer, w, h, m);
    if (mode == FW_SCALE_PIXEL && w > 0) {
        S->canvas = SDL_CreateTexture(S->renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                      w * k, h * k);
        if (!S->canvas) { sdl_fail("fw_set_logical_size (lienzo)"); return; }
        SDL_SetTextureScaleMode(S->canvas, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(S->canvas, SDL_BLENDMODE_NONE);
        S->canvas_w = w;
        S->canvas_h = h;
        SDL_SetRenderTarget(S->renderer, S->canvas);
        SDL_SetRenderScale(S->renderer, (float)k, (float)k);   /* la escala es de este destino */
    }
}

static void r_set_detail(void *self, int32_t k)
{
    S->detail = k;
    if (S->canvas) r_logical(self, S->log_w, S->log_h, S->log_mode);
}

static void r_tex_detail(void *self, void *tex, int32_t k)
{
    SDL_Texture *before = SDL_GetRenderTarget(S->renderer);
    SDL_SetRenderTarget(S->renderer, tex);
    SDL_SetRenderScale(S->renderer, (float)k, (float)k);
    SDL_SetRenderTarget(S->renderer, before);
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
static void r_target(void *self, void *tex) { SDL_SetRenderTarget(S->renderer, tex ? tex : S->canvas); }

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

/* Una superficie cualquiera a pixeles 0xRRGGBBAA (malloc) */
static uint32_t *surface_pixels(SDL_Surface *s, int32_t *w, int32_t *h)
{
    SDL_Surface *c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA8888);
    if (!c) { sdl_fail("convertir la imagen"); return NULL; }
    uint32_t *out = malloc((size_t)c->w * (size_t)c->h * 4);
    if (out)
        for (int y = 0; y < c->h; y++)
            memcpy(out + (size_t)y * (size_t)c->w, (const uint8_t *)c->pixels + (size_t)y * (size_t)c->pitch, (size_t)c->w * 4);
    *w = c->w;
    *h = c->h;
    SDL_DestroySurface(c);
    return out;
}

static uint32_t *r_read_pixels(void *self, int32_t *w, int32_t *h)
{
    SDL_Surface *s = SDL_RenderReadPixels(S->renderer, NULL);
    if (!s) { sdl_fail("leer la pantalla"); return NULL; }
    uint32_t *out = surface_pixels(s, w, h);
    SDL_DestroySurface(s);
    return out;
}

static uint32_t *r_image_decode(void *self, const void *data, int32_t size, int32_t *w, int32_t *h)
{
    (void)self;
    SDL_Surface *s = IMG_Load_IO(SDL_IOFromConstMem(data, (size_t)size), true);
    if (!s) { fw__set_error("No se pudo leer la imagen: %s", SDL_GetError()); return NULL; }
    uint32_t *out = surface_pixels(s, w, h);
    SDL_DestroySurface(s);
    return out;
}

static FwBool r_image_save(void *self, const char *path, const uint32_t *rgba, int32_t w, int32_t h)
{
    (void)self;
    SDL_Surface *s = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA8888, (void *)rgba, w * 4);
    if (!s) { sdl_fail("guardar la imagen"); return FW_FALSE; }
    bool ok = IMG_SavePNG(s, path);
    SDL_DestroySurface(s);
    if (!ok) { fw__set_error("No se pudo guardar '%s': %s", path, SDL_GetError()); return FW_FALSE; }
    return FW_TRUE;
}

static void *r_tex_pixels(void *self, int32_t w, int32_t h, const uint32_t *rgba)
{
    SDL_Texture *t = SDL_CreateTexture(S->renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (!t) { sdl_fail("No se pudo crear la textura"); return NULL; }
    SDL_UpdateTexture(t, NULL, rgba, w * 4);
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    return t;
}

static void r_tex_update(void *self, void *tex, int32_t w, int32_t h, const uint32_t *rgba)
{
    (void)self;
    (void)h;
    SDL_UpdateTexture(tex, NULL, rgba, w * 4);
}

static void r_tex_blend(void *self, void *tex, int32_t mode)
{
    (void)self;
    SDL_BlendMode b = SDL_BLENDMODE_BLEND;
    switch (mode) {
    case FW_BLEND_NONE: b = SDL_BLENDMODE_NONE; break;
    case FW_BLEND_ADD:  b = SDL_BLENDMODE_ADD; break;
    case FW_BLEND_MUL:  b = SDL_BLENDMODE_MOD; break;    /* textura x destino */
    default: break;
    }
    SDL_SetTextureBlendMode(tex, b);
}

/* ---- Shaders (SDL_GPURenderState) ---- */
static int32_t r_shader_formats(void *self)
{
    if (!S->gpu) return 0;
    SDL_GPUShaderFormat f = SDL_GetGPUShaderFormats(S->gpu);
    int32_t out = 0;
    if (f & SDL_GPU_SHADERFORMAT_SPIRV) out |= FW_SHADER_FORMAT_SPIRV;
    if (f & SDL_GPU_SHADERFORMAT_DXIL)  out |= FW_SHADER_FORMAT_DXIL;
    if (f & SDL_GPU_SHADERFORMAT_MSL)   out |= FW_SHADER_FORMAT_MSL;
    return out;
}

static void *r_shader_create(void *self, const void *code, size_t size, int32_t format)
{
    if (!S->gpu) return NULL;
    SDL_GPUShaderCreateInfo info;
    SDL_zero(info);
    info.code = code;
    info.code_size = size;
    info.entrypoint = format == FW_SHADER_FORMAT_MSL ? "main0" : "main";
    info.format = format == FW_SHADER_FORMAT_DXIL ? SDL_GPU_SHADERFORMAT_DXIL
                : format == FW_SHADER_FORMAT_MSL ? SDL_GPU_SHADERFORMAT_MSL : SDL_GPU_SHADERFORMAT_SPIRV;
    info.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    info.num_samplers = 1;
    info.num_uniform_buffers = 1;
    SdlShader *sh = SDL_calloc(1, sizeof *sh);
    if (!sh) return NULL;
    sh->shader = SDL_CreateGPUShader(S->gpu, &info);
    if (!sh->shader) { sdl_fail("fw_shader_load"); SDL_free(sh); return NULL; }
    SDL_GPURenderStateCreateInfo ci;
    SDL_zero(ci);
    ci.fragment_shader = sh->shader;
    sh->state = SDL_CreateGPURenderState(S->renderer, &ci);
    if (!sh->state) {
        sdl_fail("fw_shader_load (estado)");
        SDL_ReleaseGPUShader(S->gpu, sh->shader);
        SDL_free(sh);
        return NULL;
    }
    return sh;
}

static void r_shader_free(void *self, void *shader)
{
    SdlShader *sh = shader;
    if (!sh) return;
    SDL_DestroyGPURenderState(sh->state);
    SDL_ReleaseGPUShader(S->gpu, sh->shader);
    SDL_free(sh);
}

static FwBool r_shader_use(void *self, void *shader, const float params[16])
{
    SdlShader *sh = shader;
    if (sh && params) SDL_SetGPURenderStateFragmentUniforms(sh->state, 0, params, 16 * sizeof(float));
    if (!SDL_SetGPURenderState(S->renderer, sh ? sh->state : NULL)) { sdl_fail("fw_shader_begin"); return FW_FALSE; }
    return FW_TRUE;
}

static const FwRenderApi k_render = {
    r_begin, r_present, r_clear, r_logical, r_blend, r_clip, r_lines, r_points,
    r_fill_rect, r_triangles, r_tex_load, r_tex_create, r_tex_free, r_tex_filter,
    r_tex_draw, r_target, r_debug_text, r_output_size, r_screenshot,
    r_tex_pixels, r_tex_blend,
    r_shader_formats, r_shader_create, r_shader_free, r_shader_use,
    r_tex_update, r_read_pixels, r_image_decode, r_image_save,
    r_set_detail, r_tex_detail
};

/* ==== Audio (SDL3_mixer) ================================================== */
static FwBool a_open(void *self)
{
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) { sdl_fail("audio"); return FW_FALSE; }
    if (!MIX_Init()) { sdl_fail("SDL_mixer"); SDL_QuitSubSystem(SDL_INIT_AUDIO); return FW_FALSE; }
    S->mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if (!S->mixer) { sdl_fail("dispositivo de audio"); MIX_Quit(); SDL_QuitSubSystem(SDL_INIT_AUDIO); return FW_FALSE; }
    S->sfx = MIX_CreateGroup(S->mixer);
    for (int i = 0; i < MAX_VOICES; i++) {
        S->voices[i] = MIX_CreateTrack(S->mixer);
        if (S->sfx) MIX_SetTrackGroup(S->voices[i], S->sfx);
    }
    for (int i = 0; i < FW_MUSIC_CHANNELS; i++) S->music[i] = MIX_CreateTrack(S->mixer);
    for (int i = 0; i < FW_SCORE_LAYERS; i++) S->layers[i] = MIX_CreateTrack(S->mixer);
    return FW_TRUE;
}

static void a_close(void *self)
{
    if (!S->mixer) return;
    MIX_DestroyMixer(S->mixer);          /* destruye tambien sus tracks */
    S->mixer = NULL;
    S->sfx = NULL;
    S->filter = NULL;
    memset(S->voices, 0, sizeof S->voices);
    memset(S->music, 0, sizeof S->music);
    MIX_Quit();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

static void *a_load(void *self, const char *path, bool predecode)
{
    MIX_Audio *a = MIX_LoadAudio(S->mixer, path, predecode);
    if (!a) fw__set_error("No se pudo cargar el audio '%s': %s", path, SDL_GetError());
    return a;
}
static void *a_sound_load(void *self, const char *path) { return a_load(self, path, true); }
static void *a_load_memory(void *self, void *data, size_t size, FwBool stream)
{
    SDL_IOStream *io = io_owned(data, size);
    MIX_Audio *a = io ? MIX_LoadAudio_IO(S->mixer, io, !stream, true) : NULL;
    if (!a) fw__set_error("No se pudo cargar el audio del paquete: %s", SDL_GetError());
    return a;
}
static void *a_music_load(void *self, const char *path) { return a_load(self, path, false); }
static void  a_free(void *self, void *a) { (void)self; MIX_DestroyAudio(a); }  /* seguro aunque suene */

/* Voz = (generacion << 8) | (slot + 1): una voz vieja no controla al sonido nuevo del slot. */
static MIX_Track *voice_track(void *self, int32_t voice)
{
    int slot = (voice & 0xFF) - 1;
    if (slot < 0 || slot >= MAX_VOICES || S->voice_gen[slot] != (uint8_t)(voice >> 8)) return NULL;
    return S->voices[slot];
}

static void set_pan(MIX_Track *t, float pan)
{
    if (pan < -1) pan = -1;
    if (pan > 1) pan = 1;
    MIX_StereoGains g = { pan > 0 ? 1.0f - pan : 1.0f, pan < 0 ? 1.0f + pan : 1.0f };
    MIX_SetTrackStereo(t, pan == 0.0f ? NULL : &g);
}

static int32_t a_sound_play(void *self, void *snd, float vol, float pan, float pitch, FwBool loop)
{
    /* Busca un track libre; si estan todos ocupados reutiliza el mas viejo. */
    int slot = -1;
    for (int i = 0; i < MAX_VOICES; i++) {
        int s = (S->next_voice + i) % MAX_VOICES;
        if (!MIX_TrackPlaying(S->voices[s])) { slot = s; break; }
    }
    if (slot < 0) slot = S->next_voice;
    S->next_voice = (slot + 1) % MAX_VOICES;

    MIX_Track *t = S->voices[slot];
    MIX_StopTrack(t, 0);
    if (S->voice_fx[slot].fn) {                           /* el filtro era del sonido anterior */
        MIX_SetTrackCookedCallback(t, NULL, NULL);
        S->voice_fx[slot].fn = NULL;
    }
    MIX_SetTrackAudio(t, snd);
    MIX_SetTrackGain(t, vol < 0 ? 0 : vol);
    MIX_SetTrackFrequencyRatio(t, pitch > 0.01f ? pitch : 1.0f);
    set_pan(t, pan);
    SDL_PropertiesID p = SDL_CreateProperties();
    SDL_SetNumberProperty(p, MIX_PROP_PLAY_LOOPS_NUMBER, loop ? -1 : 0);
    bool ok = MIX_PlayTrack(t, p);
    SDL_DestroyProperties(p);
    if (!ok) { sdl_fail("fw_sound_play"); return 0; }
    S->voice_gen[slot]++;
    return ((int32_t)S->voice_gen[slot] << 8) | (slot + 1);
}

static void a_voice_stop(void *self, int32_t v)          { MIX_Track *t = voice_track(self, v); if (t) MIX_StopTrack(t, 0); }
static void a_voice_volume(void *self, int32_t v, float g) { MIX_Track *t = voice_track(self, v); if (t) MIX_SetTrackGain(t, g); }
static void a_voice_pan(void *self, int32_t v, float pan)  { MIX_Track *t = voice_track(self, v); if (t) set_pan(t, pan); }
static FwBool a_voice_playing(void *self, int32_t v)     { MIX_Track *t = voice_track(self, v); return t && MIX_TrackPlaying(t); }

static void a_stop_all(void *self)
{
    for (int i = 0; i < MAX_VOICES; i++) MIX_StopTrack(S->voices[i], 0);
}

static MIX_Track *music_track(void *self, int32_t ch) { return ch >= 0 && ch < FW_MUSIC_CHANNELS ? S->music[ch] : NULL; }

static void a_music_play(void *self, int32_t ch, void *mus, FwBool loop)
{
    MIX_Track *t = music_track(self, ch);
    if (!t) return;
    MIX_StopTrack(t, 0);
    MIX_SetTrackAudio(t, mus);
    SDL_PropertiesID p = SDL_CreateProperties();
    SDL_SetNumberProperty(p, MIX_PROP_PLAY_LOOPS_NUMBER, loop ? -1 : 0);
    if (!MIX_PlayTrack(t, p)) sdl_fail("fw_music_play");
    SDL_DestroyProperties(p);
}

static void a_music_stop(void *self, int32_t ch) { MIX_Track *t = music_track(self, ch); if (t) MIX_StopTrack(t, 0); }
static void a_music_pause(void *self, int32_t ch, FwBool p)
{
    MIX_Track *t = music_track(self, ch);
    if (t) { if (p) MIX_PauseTrack(t); else MIX_ResumeTrack(t); }
}
static void   a_music_volume(void *self, int32_t ch, float g) { MIX_Track *t = music_track(self, ch); if (t) MIX_SetTrackGain(t, g); }
static FwBool a_music_playing(void *self, int32_t ch)
{
    MIX_Track *t = music_track(self, ch);
    return t && (MIX_TrackPlaying(t) || MIX_TrackPaused(t));
}
static void   a_master(void *self, float g)      { MIX_SetMixerGain(S->mixer, g); }

/* Capas: el mezclador queda trabado mientras arrancan, asi empiezan en el mismo cuadro */
static FwBool a_layers_play(void *self, void *const *audio, int32_t count, FwBool loop)
{
    if (count > FW_SCORE_LAYERS) count = FW_SCORE_LAYERS;
    SDL_PropertiesID p = SDL_CreateProperties();
    SDL_SetNumberProperty(p, MIX_PROP_PLAY_LOOPS_NUMBER, loop ? -1 : 0);
    bool ok = true;
    MIX_LockMixer(S->mixer);
    for (int32_t i = 0; i < FW_SCORE_LAYERS; i++) MIX_StopTrack(S->layers[i], 0);
    for (int32_t i = 0; i < count; i++) {
        MIX_SetTrackAudio(S->layers[i], audio[i]);
        MIX_SetTrackGain(S->layers[i], 0);
        ok = MIX_PlayTrack(S->layers[i], p) && ok;
    }
    MIX_UnlockMixer(S->mixer);
    SDL_DestroyProperties(p);
    S->nlayers = count;
    if (!ok) sdl_fail("fw_score_play");
    return ok;
}
static void a_layers_stop(void *self)
{
    for (int32_t i = 0; i < FW_SCORE_LAYERS; i++) MIX_StopTrack(S->layers[i], 0);
    S->nlayers = 0;
}
static void a_layers_pause(void *self, FwBool paused)
{
    MIX_LockMixer(S->mixer);
    for (int32_t i = 0; i < S->nlayers; i++) {
        if (paused) MIX_PauseTrack(S->layers[i]);
        else MIX_ResumeTrack(S->layers[i]);
    }
    MIX_UnlockMixer(S->mixer);
}
static void a_layer_volume(void *self, int32_t i, float g) { if (i >= 0 && i < FW_SCORE_LAYERS) MIX_SetTrackGain(S->layers[i], g); }
static double a_layers_position(void *self)
{
    if (!S->nlayers) return -1;
    Sint64 frames = MIX_GetTrackPlaybackPosition(S->layers[0]);
    if (frames < 0) return -1;
    return (double)MIX_TrackFramesToMS(S->layers[0], frames) / 1000.0;
}

static void *a_from_pcm(void *self, const float *pcm, int32_t frames, int32_t rate)
{
    SDL_AudioSpec spec = { SDL_AUDIO_F32, 1, rate };
    MIX_Audio *a = MIX_LoadRawAudio(S->mixer, pcm, (size_t)frames * sizeof(float), &spec);
    if (!a) fw__set_error("No se pudo crear el sonido: %s", SDL_GetError());
    return a;
}

static void *a_from_pcm_channels(void *self, const float *pcm, int32_t frames, int32_t rate, int32_t channels)
{
    SDL_AudioSpec spec = { SDL_AUDIO_F32, channels, rate };
    MIX_Audio *a = MIX_LoadRawAudio(S->mixer, pcm, (size_t)frames * (size_t)channels * sizeof(float), &spec);
    if (!a) fw__set_error("No se pudo crear el sonido: %s", SDL_GetError());
    return a;
}

static void SDLCALL sfx_postmix(void *ud, MIX_Group *g, const SDL_AudioSpec *spec, float *pcm, int samples)
{
    (void)g;
    SdlState *s = ud;
    if (s->filter) s->filter(s->filter_data, pcm, samples, spec->channels, spec->freq);
}

static void a_set_filter(void *self, FwAudioFilter filter, void *userdata)
{
    if (!S->sfx) return;
    MIX_LockMixer(S->mixer);
    S->filter = filter;
    S->filter_data = userdata;
    MIX_UnlockMixer(S->mixer);
    MIX_SetGroupPostMixCallback(S->sfx, filter ? sfx_postmix : NULL, S);
}

static void SDLCALL master_postmix(void *ud, MIX_Mixer *m, const SDL_AudioSpec *spec, float *pcm, int samples)
{
    (void)m;
    SdlState *s = ud;
    if (s->master_filter) s->master_filter(s->master_data, pcm, samples, spec->channels, spec->freq);
}

static void a_set_master_filter(void *self, FwAudioFilter filter, void *userdata)
{
    MIX_LockMixer(S->mixer);
    S->master_filter = filter;
    S->master_data = userdata;
    MIX_UnlockMixer(S->mixer);
    MIX_SetPostMixCallback(S->mixer, filter ? master_postmix : NULL, S);
}

static void SDLCALL voice_cooked(void *ud, MIX_Track *t, const SDL_AudioSpec *spec, float *pcm, int samples)
{
    (void)t;
    SdlState *s = ud;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (s->voices[i] != t || !s->voice_fx[i].fn) continue;
        s->voice_fx[i].fn(s->voice_fx[i].ud, pcm, samples, spec->channels, spec->freq);
        return;
    }
}

static void a_voice_filter(void *self, int32_t v, FwAudioFilter filter, void *userdata)
{
    MIX_Track *t = voice_track(self, v);
    if (!t) return;
    int slot = (v & 0xFF) - 1;
    MIX_LockMixer(S->mixer);
    S->voice_fx[slot].fn = filter;
    S->voice_fx[slot].ud = userdata;
    MIX_UnlockMixer(S->mixer);
    MIX_SetTrackCookedCallback(t, filter ? voice_cooked : NULL, S);
}

static void a_set_speed(void *self, float ratio) { MIX_SetMixerFrequencyRatio(S->mixer, ratio); }

static const FwAudioApi k_audio = {
    .open = a_open, .close = a_close,
    .sound_load = a_sound_load, .sound_free = a_free, .sound_play = a_sound_play,
    .voice_stop = a_voice_stop, .voice_volume = a_voice_volume, .voice_pan = a_voice_pan,
    .voice_playing = a_voice_playing, .stop_all_sounds = a_stop_all,
    .load_memory = a_load_memory,
    .music_load = a_music_load, .music_free = a_free, .music_play = a_music_play, .music_stop = a_music_stop,
    .music_pause = a_music_pause, .music_volume = a_music_volume, .music_playing = a_music_playing,
    .layers_play = a_layers_play, .layers_stop = a_layers_stop, .layers_pause = a_layers_pause,
    .layer_volume = a_layer_volume, .layers_position = a_layers_position,
    .master_volume = a_master,
    .sound_from_pcm = a_from_pcm, .set_sfx_filter = a_set_filter,
    .sound_from_pcm_channels = a_from_pcm_channels,
    .set_master_filter = a_set_master_filter, .voice_filter = a_voice_filter, .set_speed = a_set_speed,
};

/* ==== Fuentes (SDL3_ttf) ==================================================
 * El texto se rasteriza a la resolucion REAL de la ventana (tamano * escala)
 * y se ubica convirtiendo las coords logicas: queda nitido aunque el juego
 * use fw_set_logical_size. Para el juego, todas las medidas son logicas.   */
#define MAX_FALLBACKS 8
typedef struct FontWrap {
    TTF_Font *font;
    float     base_size;     /* tamano pedido por el juego (pixeles logicos) */
    float     scale;         /* escala con la que esta rasterizada ahora     */
    struct FontWrap *fallbacks[MAX_FALLBACKS];   /* se agrandan junto con esta */
    int       fallback_count;
} FontWrap;

/* Escala logico->ventana actual; r = rectangulo de la imagen en la ventana. */
static float text_scale(void *self, SDL_FRect *r)
{
    int lw = 0, lh = 0;
    SDL_RendererLogicalPresentation mode = SDL_LOGICAL_PRESENTATION_DISABLED;
    if (SDL_GetRenderTarget(S->renderer)) return 1.0f;            /* dibujando en textura */
    if (!SDL_GetRenderLogicalPresentation(S->renderer, &lw, &lh, &mode) ||
        mode == SDL_LOGICAL_PRESENTATION_DISABLED || lw <= 0) return 1.0f;
    if (!SDL_GetRenderLogicalPresentationRect(S->renderer, r) || r->w <= 0) return 1.0f;
    return r->w / (float)lw;
}

static void font_fit(void *self, FontWrap *f, float scale)
{
    for (int i = 0; i < f->fallback_count; i++) font_fit(self, f->fallbacks[i], scale);
    if (fabsf(f->scale - scale) < 0.001f) return;
    text_cache_purge(self, f->font);                  /* los textos viejos tienen otro tamano */
    TTF_SetFontSize(f->font, f->base_size * scale);
    f->scale = scale;
}

static void *f_load(void *self, const char *path, float size)
{
    if (!S->engine) { fw__set_error("fw_font_load: SDL3_ttf no esta disponible"); return NULL; }
    FontWrap *w = malloc(sizeof *w);
    if (!w) { fw__set_error("fw_font_load: sin memoria"); return NULL; }
    w->font = TTF_OpenFont(path, size);
    if (!w->font) {
        fw__set_error("No se pudo cargar la fuente '%s': %s", path, SDL_GetError());
        free(w);
        return NULL;
    }
    w->base_size = size;
    w->scale = 1.0f;
    w->fallback_count = 0;
    return w;
}

static void *f_load_memory(void *self, void *data, size_t size, float px)
{
    if (!S->engine) { free(data); fw__set_error("fw_font_load: SDL3_ttf no esta disponible"); return NULL; }
    FontWrap *w = malloc(sizeof *w);
    SDL_IOStream *io = w ? io_owned(data, size) : NULL;
    if (!w) free(data);
    w = io ? w : (free(w), NULL);
    if (!w) { fw__set_error("fw_font_load: sin memoria"); return NULL; }
    w->font = TTF_OpenFontIO(io, true, px);
    if (!w->font) {
        fw__set_error("No se pudo cargar la fuente del paquete: %s", SDL_GetError());
        free(w);
        return NULL;
    }
    w->base_size = px;
    w->scale = 1.0f;
    w->fallback_count = 0;
    return w;
}

static void f_free(void *self, void *font)
{
    FontWrap *w = font;
    text_cache_purge(self, w->font);
    TTF_CloseFont(w->font);
    free(w);
}

static TTF_Text *cached_text_ex(void *self, TTF_Font *font, const char *str, uint32_t mode, uint32_t script)
{
    CachedText *victim = &S->texts[0];
    for (int i = 0; i < TEXT_CACHE; i++) {
        CachedText *c = &S->texts[i];
        if (c->text && c->font == font && c->mode == mode && c->script == script && strcmp(c->str, str) == 0) {
            c->last_used = S->frame;
            return c->text;
        }
        if (!c->text) victim = c;                              /* hueco libre */
        else if (victim->text && c->last_used < victim->last_used) victim = c;  /* el menos usado */
    }
    if (victim->text) { TTF_DestroyText(victim->text); SDL_free(victim->str); }
    victim->text = TTF_CreateText(S->engine, font, str, 0);
    victim->str = SDL_strdup(str);
    victim->font = font;
    victim->mode = mode;
    victim->script = script;
    victim->last_used = S->frame;
    if (victim->text && mode) {
        TTF_SetTextDirection(victim->text, mode == 2 ? TTF_DIRECTION_RTL : TTF_DIRECTION_LTR);
        if (script) TTF_SetTextScript(victim->text, script);
    }
    return victim->text;
}

static void draw_text_ex(void *self, void *font, const char *str, float x, float y, FwColor c, uint32_t run_mode,
                         uint32_t script)
{
    if (!*str) return;
    FontWrap *w = font;
    SDL_FRect r = { 0, 0, 0, 0 };
    float s = text_scale(self, &r);
    font_fit(self, w, s);
    TTF_Text *t = cached_text_ex(self, w->font, str, run_mode, script);
    if (!t) return;
    TTF_SetTextColor(t, (Uint8)(c >> 24), (Uint8)(c >> 16), (Uint8)(c >> 8), (Uint8)c);
    if (r.w <= 0) { TTF_DrawRendererText(t, x, y); return; }

    /* Dibujar en pixeles de ventana: se apaga un instante la resolucion logica. */
    int lw, lh;
    SDL_RendererLogicalPresentation mode;
    SDL_GetRenderLogicalPresentation(S->renderer, &lw, &lh, &mode);
    SDL_SetRenderLogicalPresentation(S->renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
    TTF_DrawRendererText(t, floorf(r.x + x * s + 0.5f), floorf(r.y + y * s + 0.5f));
    SDL_SetRenderLogicalPresentation(S->renderer, lw, lh, mode);
}

static void f_draw(void *self, void *font, const char *str, float x, float y, FwColor c)
{
    draw_text_ex(self, font, str, x, y, c, 0, 0);
}

/* Los tramos que arma el nucleo pueden empezar o terminar en espacios, y
 * SDL_ttf no los dibuja en los bordes: se sacan y se cuentan aparte. */
typedef struct { char text[1024]; int lead, trail; } TrimmedRun;

static void trim_run(const char *str, TrimmedRun *t)
{
    size_t n = strlen(str), a = 0;
    while (a < n && str[a] == ' ') a++;
    while (n > a && str[n - 1] == ' ') n--;
    t->lead = (int)a;
    t->trail = (int)(strlen(str) - n);
    size_t len = n - a < sizeof t->text - 1 ? n - a : sizeof t->text - 1;
    memcpy(t->text, str + a, len);
    t->text[len] = '\0';
}

static float space_advance(TTF_Font *font)
{
    int advance = 0;
    TTF_GetGlyphMetrics(font, ' ', NULL, NULL, NULL, NULL, &advance);
    return (float)advance;
}

static void f_draw_run(void *self, void *font, const char *str, float x, float y, FwColor c, FwBool rtl,
                       uint32_t script)
{
    FontWrap *w = font;
    SDL_FRect r;
    float s = text_scale(self, &r);
    font_fit(self, w, s);
    TrimmedRun t;
    trim_run(str, &t);
    int before = rtl ? t.trail : t.lead;                     /* los que quedan a la izquierda */
    draw_text_ex(self, font, t.text, x + (float)before * space_advance(w->font) / s, y, c, rtl ? 2 : 1, script);
}

static void f_measure_run(void *self, void *font, const char *str, FwBool rtl, uint32_t script, int32_t *w,
                          int32_t *h)
{
    FontWrap *fw_ = font;
    SDL_FRect r;
    float s = text_scale(self, &r);
    font_fit(self, fw_, s);
    TrimmedRun tr;
    trim_run(str, &tr);
    int iw = 0, ih = 0;
    TTF_Text *t = tr.text[0] ? cached_text_ex(self, fw_->font, tr.text, rtl ? 2 : 1, script) : NULL;
    if (t) TTF_GetTextSize(t, &iw, &ih);
    if (!ih) ih = TTF_GetFontHeight(fw_->font);
    float total = (float)iw + (float)(tr.lead + tr.trail) * space_advance(fw_->font);
    *w = (int32_t)ceilf(total / s);
    *h = (int32_t)ceilf((float)ih / s);
}

static FwBool f_add_fallback(void *self, void *font, void *fallback)
{
    FontWrap *w = font, *fb = fallback;
    if (w->fallback_count >= MAX_FALLBACKS) { fw__set_error("fw_font_add_fallback: demasiados respaldos"); return FW_FALSE; }
    if (!TTF_AddFallbackFont(w->font, fb->font)) {
        fw__set_error("fw_font_add_fallback: %s", SDL_GetError());
        return FW_FALSE;
    }
    w->fallbacks[w->fallback_count++] = fb;
    fb->scale = -1.0f;                                /* que se ajuste en el proximo dibujo */
    w->scale = -1.0f;
    text_cache_purge(self, w->font);
    return FW_TRUE;
}

static void f_remove_fallback(void *self, void *font, void *fallback)
{
    FontWrap *w = font, *fb = fallback;
    TTF_RemoveFallbackFont(w->font, fb->font);
    for (int i = 0; i < w->fallback_count; i++)
        if (w->fallbacks[i] == fb) w->fallbacks[i] = w->fallbacks[--w->fallback_count];
    text_cache_purge(self, w->font);
}

static void f_measure(void *self, void *font, const char *str, int32_t *w, int32_t *h)
{
    FontWrap *fw_ = font;
    SDL_FRect r;
    float s = text_scale(self, &r);
    font_fit(self, fw_, s);
    int iw = 0, ih = 0;
    TTF_GetStringSize(fw_->font, str, 0, &iw, &ih);
    if (!ih) ih = TTF_GetFontHeight(fw_->font);
    *w = (int32_t)ceilf((float)iw / s);
    *h = (int32_t)ceilf((float)ih / s);
}

static int32_t f_height(void *self, void *font)
{
    FontWrap *w = font;
    SDL_FRect r;
    float s = text_scale(self, &r);
    font_fit(self, w, s);
    return (int32_t)ceilf((float)TTF_GetFontHeight(w->font) / s);
}

static void f_set_size(void *self, void *font, float size)
{
    FontWrap *f = font;
    text_cache_purge(self, f->font);
    f->base_size = size;
    TTF_SetFontSize(f->font, f->base_size * f->scale);
}

static const FwFontApi k_font = { f_load, f_free, f_draw, f_measure, f_height, f_load_memory,
                                  f_draw_run, f_measure_run, f_add_fallback, f_remove_fallback,
                                  f_set_size };

/* ==== Fabrica ============================================================= */
static void sdl3_destroy(FwBackend *b)
{
    if (!b) return;
    free(b->self);
    free(b);
}

/* ---- Hilos (SDL_thread / SDL_mutex) ----------------------------------- */
static int32_t th_cpu_count(void) { return SDL_GetNumLogicalCPUCores(); }
static void *th_start(int (*fn)(void *), void *data, const char *name) { return SDL_CreateThread(fn, name, data); }
static void th_join(void *t) { SDL_WaitThread((SDL_Thread *)t, NULL); }
static void *th_mutex_create(void) { return SDL_CreateMutex(); }
static void th_lock(void *m) { SDL_LockMutex((SDL_Mutex *)m); }
static void th_unlock(void *m) { SDL_UnlockMutex((SDL_Mutex *)m); }
static void th_mutex_free(void *m) { SDL_DestroyMutex((SDL_Mutex *)m); }
static void *th_signal_create(void) { return SDL_CreateSemaphore(0); }
static void th_signal_post(void *s) { SDL_SignalSemaphore((SDL_Semaphore *)s); }
static FwBool th_signal_wait(void *s, int32_t ms) { return SDL_WaitSemaphoreTimeout((SDL_Semaphore *)s, ms) ? FW_TRUE : FW_FALSE; }
static void th_signal_free(void *s) { SDL_DestroySemaphore((SDL_Semaphore *)s); }

#ifdef _WIN32
const FwSpeechApi *fw__speech_sapi(void);   /* backend/win32/fw_speech_sapi.c */
const FwCrashApi  *fw__crash_win32(void);   /* backend/win32/fw_crash_win32.c */
#endif

static const FwThreadApi k_threads = {
    th_cpu_count, th_start, th_join, th_mutex_create, th_lock, th_unlock, th_mutex_free,
    th_signal_create, th_signal_post, th_signal_wait, th_signal_free,
};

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
    b->audio = &k_audio;
    b->font = &k_font;
    b->net = &fw__net_sockets;          /* la red no pasa por SDL: sockets del sistema */
    b->threads = &k_threads;
#ifdef _WIN32
    b->speech = fw__speech_sapi();
    b->crash = fw__crash_win32();
#endif
    return b;
}
