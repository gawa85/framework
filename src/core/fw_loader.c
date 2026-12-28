/* fw_loader.c - Carga de a poco (fw_loader.h).
 * Una lista de pedidos; en begin_frame se cargan los que entren en el
 * presupuesto de tiempo. Cada pedido usa la funcion de carga de siempre. */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int32_t  kind;
    char    *path;
    float    size_px;
    uint32_t handle;
    bool     tried, ok;
} Item;

static struct {
    Item   *items;
    int32_t count, cap;
    int32_t next;              /* el proximo por cargar */
    bool    started;
    float   budget_ms;
    float   min_time, elapsed;
    char    current[256];
} LD;

static void forget(void)
{
    for (int32_t i = 0; i < LD.count; i++) free(LD.items[i].path);
    free(LD.items);
    LD.items = NULL;
    LD.count = LD.cap = LD.next = 0;
    LD.started = false;
    LD.elapsed = 0;
    LD.current[0] = 0;
}

static bool ld_init(void)
{
    memset(&LD, 0, sizeof LD);
    LD.budget_ms = 12;
    return true;
}

static void ld_shutdown(void) { forget(); }

static uint64_t now_ns(void) { return fw__ctx.backend->platform->ticks_ns(fw__ctx.backend->self); }

static void load_one(Item *it)
{
    it->tried = true;
    switch (it->kind) {
    case FW_LOAD_TEXTURE: it->handle = fw_texture_load(it->path); break;
    case FW_LOAD_SOUND:   it->handle = fw_sound_load(it->path); break;
    case FW_LOAD_MUSIC:   it->handle = fw_music_load(it->path); break;
    case FW_LOAD_DATA:    it->handle = fw_data_load(it->path); break;
    case FW_LOAD_LANG:    it->handle = fw_lang_load(it->path) ? 1u : 0u; break;
    case FW_LOAD_FONT:    it->handle = fw_font_load(it->path, it->size_px); break;
    default: break;
    }
    it->ok = it->handle != 0;
    if (!it->ok) fw__logf(FW_LOG_WARN, "fw_loader: no se pudo cargar '%s'", it->path);
}

static void set_current(void)
{
    if (LD.next < LD.count) snprintf(LD.current, sizeof LD.current, "%s", LD.items[LD.next].path);
    else LD.current[0] = 0;
}

static void ld_begin_frame(void)
{
    if (!LD.started) return;
    LD.elapsed += fw_delta_unscaled();
    bool fixed = LD.budget_ms <= 0 || fw_replay_is_active() || fw_record_is_active();
    uint64_t t0 = fixed ? 0 : now_ns();
    uint64_t limit = (uint64_t)(LD.budget_ms * 1e6f);
    while (LD.next < LD.count) {
        Item *it = &LD.items[LD.next];
        if (it->kind == FW_LOAD_STEP) break;            /* espera a fw_loader_step_done */
        load_one(it);
        LD.next++;
        if (fixed || now_ns() - t0 >= limit) break;
    }
    set_current();
}

static void ld_debug_text(char *out, size_t size)
{
    snprintf(out, size, "carga: %d/%d%s", (int)LD.next, (int)LD.count, LD.started ? "" : " (parada)");
}

const FwSubsystem fw__loader_subsystem = {
    .name = "loader",
    .init = ld_init,
    .shutdown = ld_shutdown,
    .begin_frame = ld_begin_frame,
    .debug_text = ld_debug_text,
};

static void push(int32_t kind, const char *path, float px, const char *fn)
{
    FW_CHECK_INIT_VOID();
    if (!path || !*path) { fw__set_error("%s: ruta vacia", fn); return; }
    for (int32_t i = 0; i < LD.count; i++)                 /* el mismo pedido dos veces: uno */
        if (LD.items[i].kind == kind && LD.items[i].size_px == px && strcmp(LD.items[i].path, path) == 0)
            return;
    if (LD.count == LD.cap) {
        int32_t cap = LD.cap ? LD.cap * 2 : 32;
        Item *n = realloc(LD.items, (size_t)cap * sizeof *n);
        if (!n) { fw__set_error("%s: sin memoria", fn); return; }
        LD.items = n;
        LD.cap = cap;
    }
    Item *it = &LD.items[LD.count];
    memset(it, 0, sizeof *it);
    it->path = malloc(strlen(path) + 1);
    if (!it->path) { fw__set_error("%s: sin memoria", fn); return; }
    strcpy(it->path, path);
    it->kind = kind;
    it->size_px = px;
    LD.count++;
    if (LD.started) set_current();
}

FW_API void FW_CALL fw_loader_add(int32_t kind, const char *path)
{
    if (kind < FW_LOAD_TEXTURE || kind > FW_LOAD_LANG) {
        fw__set_error("fw_loader_add: tipo %d (fuentes con fw_loader_add_font, pasos con fw_loader_add_step)", (int)kind);
        return;
    }
    push(kind, path, 0, __func__);
}

FW_API void FW_CALL fw_loader_add_font(const char *path, float size_px) { push(FW_LOAD_FONT, path, size_px, __func__); }
FW_API void FW_CALL fw_loader_add_step(const char *name) { push(FW_LOAD_STEP, name, 0, __func__); }

FW_API void FW_CALL fw_loader_start(void)
{
    FW_CHECK_INIT_VOID();
    LD.started = true;
    LD.elapsed = 0;
    set_current();
}

FW_API void FW_CALL fw_loader_clear(void) { FW_CHECK_INIT_VOID(); forget(); }
FW_API void FW_CALL fw_loader_set_budget(float ms) { FW_CHECK_INIT_VOID(); LD.budget_ms = ms > 0 ? ms : 0; }
FW_API void FW_CALL fw_loader_set_min_time(float s) { FW_CHECK_INIT_VOID(); LD.min_time = s > 0 ? s : 0; }

FW_API FwBool FW_CALL fw_loader_done(void)
{
    FW_CHECK_INIT(FW_FALSE);
    return LD.started && LD.next >= LD.count && LD.elapsed >= LD.min_time;
}

FW_API FwBool FW_CALL fw_loader_loading(void) { FW_CHECK_INIT(FW_FALSE); return LD.started && !fw_loader_done(); }

FW_API float FW_CALL fw_loader_progress(void)
{
    FW_CHECK_INIT(0);
    float items = LD.count ? (float)LD.next / (float)LD.count : 1.0f;
    float time = LD.min_time > 0 ? LD.elapsed / LD.min_time : 1.0f;
    float p = items < time ? items : time;                  /* la barra no se adelanta al minimo */
    return p > 1 ? 1 : p;
}

FW_API int32_t FW_CALL fw_loader_count(void)  { FW_CHECK_INIT(0); return LD.count; }
FW_API int32_t FW_CALL fw_loader_loaded(void) { FW_CHECK_INIT(0); return LD.next; }
FW_API const char *FW_CALL fw_loader_current(void) { FW_CHECK_INIT(""); return LD.current; }

FW_API int32_t FW_CALL fw_loader_failed(void)
{
    FW_CHECK_INIT(0);
    int32_t n = 0;
    for (int32_t i = 0; i < LD.next; i++) n += LD.items[i].tried && !LD.items[i].ok;
    return n;
}

FW_API const char *FW_CALL fw_loader_failed_path(int32_t index)
{
    FW_CHECK_INIT("");
    for (int32_t i = 0; i < LD.next; i++)
        if (LD.items[i].tried && !LD.items[i].ok && index-- == 0) return LD.items[i].path;
    return "";
}

FW_API FwBool FW_CALL fw_loader_step_pending(const char *name)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!LD.started || LD.next >= LD.count) return FW_FALSE;
    const Item *it = &LD.items[LD.next];
    return it->kind == FW_LOAD_STEP && (!name || strcmp(it->path, name) == 0);
}

FW_API void FW_CALL fw_loader_step_done(void)
{
    FW_CHECK_INIT_VOID();
    if (!fw_loader_step_pending(NULL)) { fw__set_error("fw_loader_step_done: no hay un paso esperando"); return; }
    LD.items[LD.next].tried = LD.items[LD.next].ok = true;
    LD.next++;
    set_current();
}

static uint32_t find(int32_t kind, const char *path, float px)
{
    if (!path) return 0;
    for (int32_t i = 0; i < LD.count; i++) {
        const Item *it = &LD.items[i];
        if (it->kind == kind && it->ok && it->size_px == px && strcmp(it->path, path) == 0) return it->handle;
    }
    return 0;
}

FW_API FwTexture FW_CALL fw_loader_texture(const char *p) { FW_CHECK_INIT(FW_NONE); return find(FW_LOAD_TEXTURE, p, 0); }
FW_API FwSound   FW_CALL fw_loader_sound(const char *p)   { FW_CHECK_INIT(FW_NONE); return find(FW_LOAD_SOUND, p, 0); }
FW_API FwMusic   FW_CALL fw_loader_music(const char *p)   { FW_CHECK_INIT(FW_NONE); return find(FW_LOAD_MUSIC, p, 0); }
FW_API FwData    FW_CALL fw_loader_data(const char *p)    { FW_CHECK_INIT(FW_NONE); return find(FW_LOAD_DATA, p, 0); }
FW_API FwFont    FW_CALL fw_loader_font(const char *p, float px) { FW_CHECK_INIT(FW_NONE); return find(FW_LOAD_FONT, p, px); }

/* ---- Pantalla lista ---- */
static void text(FwFont font, const char *s, float x, float y, FwColor c)
{
    if (font) fw_draw_text(font, s, x, y, c);
    else fw_draw_debug_text(s, x, y, c);
}

static float text_w(FwFont font, const char *s) { return font ? (float)fw_text_width(font, s) : 8.0f * (float)strlen(s); }

FW_API void FW_CALL fw_loader_draw(FwFont font, const char *title)
{
    FW_CHECK_INIT_VOID();
    float w = (float)fw_screen_width(), h = (float)fw_screen_height();
    bool cam = fw__cam_active();
    fw__cam_set_active(false);
    fw_clear(fw_rgb(12, 12, 16));
    float bw = w * 0.6f, bh = 14, bx = (w - bw) / 2, by = h * 0.55f;
    if (title && *title) text(font, title, (w - text_w(font, title)) / 2, by - 44, fw_rgb(235, 225, 200));
    fw_fill_rect(bx - 2, by - 2, bw + 4, bh + 4, fw_rgb(60, 56, 50));
    fw_fill_rect(bx, by, bw, bh, fw_rgb(25, 24, 22));
    fw_fill_rect(bx, by, bw * fw_loader_progress(), bh, fw_rgb(200, 160, 80));
    char pct[16];
    snprintf(pct, sizeof pct, "%d%%", (int)(fw_loader_progress() * 100.0f + 0.5f));
    text(font, pct, (w - text_w(font, pct)) / 2, by + bh + 10, fw_rgb(200, 190, 170));
    const char *cur = LD.current;
    const char *slash = strrchr(cur, '/');
    if (slash) cur = slash + 1;
    if (*cur) text(font, cur, (w - text_w(font, cur)) / 2, by + bh + 32, fw_rgb(120, 115, 105));
    fw__cam_set_active(cam);
}
