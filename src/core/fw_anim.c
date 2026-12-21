/* fw_anim.c - Animadores: clips con nombre -> cuadro actual.
 * SOLID: el animador calcula el cuadro (responsabilidad unica); dibujar es
 * de quien lo use (fw_anim_draw es solo un atajo sobre fw_draw_frame). */
#include "fw_internal.h"
#include "fw_handles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CLIPS  32
#define MAX_FRAMES 64

typedef struct { char name[32]; int32_t frames[MAX_FRAMES], n; float fps; bool loop; } Clip;
typedef struct Anim {
    FwTexture sheet;
    int32_t   fw_, fh, nclips, cur;
    Clip      clips[MAX_CLIPS];
    float     t, speed;
} Anim;

static FwPool g_pool;

static void advance(void *item, void *ud) { (void)ud; Anim *a = item; a->t += fw_delta() * a->speed; }

static bool an_init(void) { fw__pool_init(&g_pool); return true; }
static void an_shutdown(void) { fw__pool_clear(&g_pool, free); }
static void an_begin_frame(void) { fw__pool_each(&g_pool, advance, NULL); }
static void an_debug_text(char *out, size_t size) { snprintf(out, size, "animadores: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__anim_subsystem = {
    .name = "anim",
    .init = an_init,
    .shutdown = an_shutdown,
    .begin_frame = an_begin_frame,
    .debug_text = an_debug_text,
};

static Anim *get(FwAnimator h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Anim *a = fw__pool_get(&g_pool, h);
    if (!a) fw__set_error("%s: animador invalido (%u)", fn, (unsigned)h);
    return a;
}

FW_API FwAnimator FW_CALL fw_anim_create(FwTexture sheet, int32_t frame_w, int32_t frame_h)
{
    FW_CHECK_INIT(FW_NONE);
    if (frame_w <= 0 || frame_h <= 0) { fw__set_error("fw_anim_create: tamano de cuadro invalido"); return FW_NONE; }
    Anim *a = calloc(1, sizeof *a);
    if (!a) { fw__set_error("fw_anim_create: sin memoria"); return FW_NONE; }
    a->sheet = sheet; a->fw_ = frame_w; a->fh = frame_h; a->cur = -1; a->speed = 1;
    FwAnimator h = fw__pool_add(&g_pool, a);
    if (!h) { free(a); fw__set_error("fw_anim_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_anim_free(FwAnimator h) { FW_CHECK_INIT_VOID(); free(fw__pool_remove(&g_pool, h)); }

static Clip *clip_slot(Anim *a, const char *name, const char *fn)
{
    if (!name || !*name || strlen(name) >= sizeof a->clips[0].name) { fw__set_error("%s: nombre invalido", fn); return NULL; }
    for (int32_t i = 0; i < a->nclips; i++) if (!strcmp(a->clips[i].name, name)) return &a->clips[i];  /* reemplaza */
    if (a->nclips == MAX_CLIPS) { fw__set_error("%s: demasiadas animaciones", fn); return NULL; }
    Clip *c = &a->clips[a->nclips++];
    memset(c, 0, sizeof *c);
    strcpy(c->name, name);
    return c;
}

FW_API void FW_CALL fw_anim_add(FwAnimator h, const char *name, int32_t first, int32_t count, float fps, FwBool loop)
{
    Anim *a = get(h, "fw_anim_add");
    if (!a) return;
    if (count <= 0 || count > MAX_FRAMES || first < 0) { fw__set_error("fw_anim_add: cuadros invalidos"); return; }
    Clip *c = clip_slot(a, name, "fw_anim_add");
    if (!c) return;
    for (int32_t i = 0; i < count; i++) c->frames[i] = first + i;
    c->n = count; c->fps = fps > 0 ? fps : 1; c->loop = loop != 0;
}

FW_API void FW_CALL fw_anim_add_frames(FwAnimator h, const char *name, const char *frames, float fps, FwBool loop)
{
    Anim *a = get(h, "fw_anim_add_frames");
    if (!a) return;
    int32_t tmp[MAX_FRAMES], n = 0;
    for (const char *p = frames ? frames : ""; *p && n < MAX_FRAMES;) {
        if (*p >= '0' && *p <= '9') { tmp[n++] = (int32_t)strtol(p, (char **)&p, 10); }
        else p++;
    }
    if (n == 0) { fw__set_error("fw_anim_add_frames: lista vacia (ej: \"0,1,2,1\")"); return; }
    Clip *c = clip_slot(a, name, "fw_anim_add_frames");
    if (!c) return;
    memcpy(c->frames, tmp, (size_t)n * sizeof *tmp);
    c->n = n; c->fps = fps > 0 ? fps : 1; c->loop = loop != 0;
}

FW_API void FW_CALL fw_anim_play(FwAnimator h, const char *name)
{
    Anim *a = get(h, "fw_anim_play");
    if (!a || !name) return;
    if (a->cur >= 0 && !strcmp(a->clips[a->cur].name, name)) return;   /* ya esta: no reinicia */
    for (int32_t i = 0; i < a->nclips; i++)
        if (!strcmp(a->clips[i].name, name)) { a->cur = i; a->t = 0; return; }
    fw__set_error("fw_anim_play: no hay una animacion '%s'", name);
}

FW_API void FW_CALL fw_anim_restart(FwAnimator h) { Anim *a = get(h, "fw_anim_restart"); if (a) a->t = 0; }
FW_API void FW_CALL fw_anim_set_speed(FwAnimator h, float m) { Anim *a = get(h, "fw_anim_set_speed"); if (a) a->speed = m < 0 ? 0 : m; }

FW_API const char *FW_CALL fw_anim_current(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_current");
    return a && a->cur >= 0 ? a->clips[a->cur].name : "";
}

/* indice dentro del clip; los clips sin loop se quedan en el ultimo cuadro */
static int32_t step_index(const Anim *a, bool *done)
{
    const Clip *c = &a->clips[a->cur];
    int32_t i = (int32_t)(a->t * c->fps);
    *done = !c->loop && i >= c->n;
    return c->loop ? i % c->n : (i >= c->n ? c->n - 1 : i);
}

FW_API FwBool FW_CALL fw_anim_finished(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_finished");
    if (!a || a->cur < 0) return FW_FALSE;
    bool done;
    step_index(a, &done);
    return done;
}

FW_API int32_t FW_CALL fw_anim_frame(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_frame");
    if (!a || a->cur < 0) return 0;
    bool done;
    return a->clips[a->cur].frames[step_index(a, &done)];
}

FW_API void FW_CALL fw_anim_draw(FwAnimator h, float x, float y, int32_t flip)
{
    Anim *a = get(h, "fw_anim_draw");
    if (a) fw_draw_frame(a->sheet, a->fw_, a->fh, fw_anim_frame(h), x, y, flip);
}
