/* fw_anim.c - Animadores: clips con nombre -> cuadro actual.
 * SOLID: el animador calcula el cuadro (responsabilidad unica); dibujar es
 * de quien lo use (fw_anim_draw es solo un atajo sobre fw_draw_texture_ex).
 *
 * Dos clases de hoja:
 *  - grilla: cuadros iguales (fw_anim_create), a fps fijo por animacion;
 *  - atlas: cuadros empaquetados, recortados y con su duracion, como los
 *    exporta Aseprite (fw_anim_create_from_data / fw_anim_load_aseprite).
 * La parte inmutable del atlas (cuadros, slices, textura cargada) se
 * comparte entre copias (fw_anim_copy) con un contador. */
#include "fw_internal.h"
#include "fw_handles.h"
#include "fw_facing.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FRAMES 64
#define NAME_LEN   32
#define FW__ANIM_MAX_PARTS 16

typedef struct { float sx, sy, sw, sh, ox, oy, dur; } AFrame;      /* ox, oy: donde cae en el cuadro */
typedef struct { int32_t frame; float x, y, w, h; } SliceKey;
typedef struct { char name[NAME_LEN]; SliceKey *keys; int32_t n; } Slice;

typedef struct {
    int32_t   refs;
    FwTexture tex;
    bool      owns_tex;
    AFrame   *frames;
    int32_t   nframes;
    Slice    *slices;
    int32_t   nslices;
} Atlas;

typedef struct {
    char     name[NAME_LEN];
    int32_t  frames[MAX_FRAMES], n;  /* cuadros de la hoja; en las de direccion (grilla), columnas */
    float    dur[MAX_FRAMES], total; /* atlas: segundos de cada cuadro */
    float    fps;                    /* grilla: cuadros por segundo (0 en atlas) */
    bool     loop, directional;      /* directional: grilla con una fila por direccion */
    int32_t  row0;
    bool     group;                  /* atlas: una animacion por direccion (caminar_S, caminar_N...) */
    FwFacing facing;
    int32_t  sub[8];                 /* fila de facing -> clip */
} Clip;

typedef struct Anim {
    FwTexture sheet;
    int32_t   fw_, fh;
    Atlas    *atlas;                 /* NULL: hoja en grilla */
    Clip     *clips;
    int32_t   nclips, capclips, cur;
    float     t, speed;
    FwFacing  facing;                /* que fila es cada direccion */
    bool      has_facing;
    int32_t   dir;                   /* hacia donde mira (0 este .. 7 noreste) */
    float     origin_x, origin_y;
    bool      has_origin, changed;
    FwColor   tint;                  /* se multiplica al dibujar; FW_WHITE = tal cual */
    float     scale;
    FwAnimator parts[FW__ANIM_MAX_PARTS];   /* capas pegadas (fw_anim_attach) */
    int32_t   depth[FW__ANIM_MAX_PARTS];    /* < 0 detras del cuerpo, >= 0 delante */
    int32_t   nparts;
} Anim;

static FwPool g_pool;

static void release_atlas(Atlas *at)
{
    if (!at || --at->refs > 0) return;
    if (at->owns_tex) fw_texture_free(at->tex);
    for (int32_t i = 0; i < at->nslices; i++) free(at->slices[i].keys);
    free(at->slices);
    free(at->frames);
    free(at);
}

static void free_anim(void *p)
{
    Anim *a = p;
    release_atlas(a->atlas);
    free(a->clips);
    free(a);
}

/* ---- Tiempo ------------------------------------------------------------------------ */
static const Clip *timeline(const Anim *a);

/* indice dentro del clip para el tiempo t; los que no repiten se quedan en el ultimo */
static int32_t index_at(const Clip *c, float t, bool *done)
{
    *done = false;
    if (c->n <= 0) return 0;
    if (c->fps > 0) {                                   /* grilla: como siempre */
        int32_t i = (int32_t)(t * c->fps);
        *done = !c->loop && i >= c->n;
        return c->loop ? i % c->n : (i >= c->n ? c->n - 1 : i);
    }
    if (c->total <= 0) return 0;
    if (c->loop) t = fmodf(t, c->total);
    else if (t >= c->total) { *done = true; return c->n - 1; }
    for (int32_t i = 0; i < c->n; i++) {
        if (t < c->dur[i]) return i;
        t -= c->dur[i];
    }
    return c->n - 1;
}

static int32_t current_index(const Anim *a, bool *done)
{
    *done = false;
    const Clip *c = timeline(a);
    return c ? index_at(c, a->t, done) : 0;
}

static void advance(void *item, void *ud)
{
    (void)ud;
    Anim *a = item;
    bool done;
    int32_t before = current_index(a, &done);
    a->t += fw_delta() * a->speed;
    a->changed = a->changed || current_index(a, &done) != before;
}

static void clear_changed(void *item, void *ud) { (void)ud; ((Anim *)item)->changed = false; }

static bool an_init(void) { fw__pool_init(&g_pool); return true; }
static void an_shutdown(void) { fw__pool_clear(&g_pool, free_anim); }
static void an_begin_frame(void)
{
    fw__pool_each(&g_pool, clear_changed, NULL);
    fw__pool_each(&g_pool, advance, NULL);
}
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

static FwAnimator add_anim(Anim *a, const char *fn)
{
    FwAnimator h = fw__pool_add(&g_pool, a);
    if (!h) { free_anim(a); fw__set_error("%s: sin memoria", fn); }
    return h;
}

FW_API FwAnimator FW_CALL fw_anim_create(FwTexture sheet, int32_t frame_w, int32_t frame_h)
{
    FW_CHECK_INIT(FW_NONE);
    if (frame_w <= 0 || frame_h <= 0) { fw__set_error("fw_anim_create: tamano de cuadro invalido"); return FW_NONE; }
    Anim *a = calloc(1, sizeof *a);
    if (!a) { fw__set_error("fw_anim_create: sin memoria"); return FW_NONE; }
    a->sheet = sheet; a->fw_ = frame_w; a->fh = frame_h; a->cur = -1; a->speed = 1; a->dir = FW_DIR_SOUTH;
    a->tint = FW_WHITE; a->scale = 1;
    return add_anim(a, "fw_anim_create");
}

FW_API void FW_CALL fw_anim_free(FwAnimator h)
{
    FW_CHECK_INIT_VOID();
    Anim *a = fw__pool_remove(&g_pool, h);
    if (a) free_anim(a);
}

FW_API FwAnimator FW_CALL fw_anim_copy(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_copy");
    if (!a) return FW_NONE;
    Anim *b = malloc(sizeof *b);
    Clip *clips = a->nclips ? malloc((size_t)a->nclips * sizeof *clips) : NULL;
    if (!b || (a->nclips && !clips)) { free(b); free(clips); fw__set_error("fw_anim_copy: sin memoria"); return FW_NONE; }
    *b = *a;
    if (a->nclips) memcpy(clips, a->clips, (size_t)a->nclips * sizeof *clips);
    b->clips = clips;
    b->capclips = a->nclips;
    b->cur = -1;
    b->t = 0;
    b->nparts = 0;                                       /* las capas son de cada uno */
    if (b->atlas) b->atlas->refs++;
    return add_anim(b, "fw_anim_copy");
}

static Clip *clip_slot(Anim *a, const char *name, const char *fn)
{
    if (!name || !*name || strlen(name) >= NAME_LEN) { fw__set_error("%s: nombre invalido", fn); return NULL; }
    for (int32_t i = 0; i < a->nclips; i++) if (!strcmp(a->clips[i].name, name)) return &a->clips[i];  /* reemplaza */
    if (a->nclips == a->capclips) {
        int32_t cap = a->capclips ? a->capclips * 2 : 8;
        Clip *bigger = realloc(a->clips, (size_t)cap * sizeof *bigger);
        if (!bigger) { fw__set_error("%s: sin memoria", fn); return NULL; }
        a->clips = bigger;
        a->capclips = cap;
    }
    Clip *c = &a->clips[a->nclips++];
    memset(c, 0, sizeof *c);
    strcpy(c->name, name);
    return c;
}

static int32_t find_clip(const Anim *a, const char *name)
{
    for (int32_t i = 0; i < a->nclips; i++) if (!strcmp(a->clips[i].name, name)) return i;
    return -1;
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

FW_API void FW_CALL fw_anim_set_loop(FwAnimator h, const char *name, FwBool loop)
{
    Anim *a = get(h, "fw_anim_set_loop");
    if (!a) return;
    int32_t i = name ? find_clip(a, name) : -1;
    if (i < 0) { fw__set_error("fw_anim_set_loop: no hay una animacion '%s'", name ? name : ""); return; }
    a->clips[i].loop = loop != 0;
    if (a->clips[i].group)
        for (int32_t r = 0; r < 8; r++) if (a->clips[i].sub[r] >= 0) a->clips[a->clips[i].sub[r]].loop = loop != 0;
}

FW_API void FW_CALL fw_anim_play(FwAnimator h, const char *name)
{
    Anim *a = get(h, "fw_anim_play");
    if (!a || !name) return;
    if (a->cur >= 0 && !strcmp(a->clips[a->cur].name, name)) return;   /* ya esta: no reinicia */
    int32_t i = find_clip(a, name);
    if (i < 0) { fw__set_error("fw_anim_play: no hay una animacion '%s'", name); return; }
    a->cur = i;
    a->t = 0;
    a->changed = true;
}

/* Capas de un mismo personaje (cuerpo, armadura, espada): la que sigue usa la
 * misma animacion, el mismo momento y la misma direccion que la que manda */
FW_API void FW_CALL fw_anim_sync(FwAnimator follower, FwAnimator leader)
{
    Anim *f = get(follower, "fw_anim_sync"), *l = get(leader, "fw_anim_sync");
    if (!f || !l || f == l) return;
    if (l->cur >= 0) {
        const char *name = l->clips[l->cur].name;
        if (f->cur < 0 || strcmp(f->clips[f->cur].name, name) != 0) {
            int32_t i = find_clip(f, name);
            if (i < 0) { fw__set_error("fw_anim_sync: la capa no tiene la animacion '%s'", name); return; }
            f->cur = i;
        }
    }
    f->t = l->t;
    f->speed = l->speed;
    f->dir = l->dir;
    f->changed = l->changed;
}

FW_API void FW_CALL fw_anim_restart(FwAnimator h) { Anim *a = get(h, "fw_anim_restart"); if (a) { a->t = 0; a->changed = true; } }
FW_API void FW_CALL fw_anim_set_speed(FwAnimator h, float m) { Anim *a = get(h, "fw_anim_set_speed"); if (a) a->speed = m < 0 ? 0 : m; }

FW_API const char *FW_CALL fw_anim_current(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_current");
    return a && a->cur >= 0 ? a->clips[a->cur].name : "";
}

static void resolve(const Anim *a, int32_t *row, int32_t *flip)
{
    if (a->has_facing) fw__facing_resolve(&a->facing, a->dir, row, flip);
    else { *row = 0; *flip = FW_FLIP_NONE; }
}

/* El clip que marca el tiempo: en un grupo, el de la direccion actual */
static const Clip *timeline(const Anim *a)
{
    if (a->cur < 0) return NULL;
    const Clip *c = &a->clips[a->cur];
    if (!c->group) return c;
    int32_t row, flip;
    fw__facing_resolve(&c->facing, a->dir, &row, &flip);
    return row >= 0 && row < 8 && c->sub[row] >= 0 ? &a->clips[c->sub[row]] : NULL;
}

FW_API FwBool FW_CALL fw_anim_finished(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_finished");
    if (!a || a->cur < 0) return FW_FALSE;
    bool done;
    current_index(a, &done);
    return done;
}

/* ---- Progreso: la animacion puesta en un momento, con otro reloj -------------------- */
static float clip_length(const Clip *c)
{
    if (!c) return 0;
    return c->fps > 0 ? (float)c->n / c->fps : c->total;
}

FW_API float FW_CALL fw_anim_length(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_length");
    return a ? clip_length(timeline(a)) : 0;
}

FW_API float FW_CALL fw_anim_progress(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_progress");
    if (!a) return 0;
    const Clip *c = timeline(a);
    float largo = clip_length(c);
    if (largo <= 0) return 0;
    float t = c->loop ? fmodf(a->t, largo) : a->t;
    float p = t / largo;
    return p < 0 ? 0 : (p > 1 ? 1 : p);
}

FW_API void FW_CALL fw_anim_set_progress(FwAnimator h, float progress)
{
    Anim *a = get(h, "fw_anim_set_progress");
    if (!a || a->cur < 0) return;
    const Clip *c = timeline(a);
    float largo = clip_length(c);
    if (largo <= 0) return;
    if (progress < 0) progress = 0;
    if (progress > 1) progress = 1;
    if (c->loop && progress >= 1) progress = 0;          /* la vuelta entera es el principio */
    bool done;
    int32_t antes = current_index(a, &done);
    a->t = progress * largo;
    if (!c->loop && progress >= 1) a->t = largo;         /* el ultimo cuadro, terminada */
    a->changed = a->changed || current_index(a, &done) != antes;
}

FW_API int32_t FW_CALL fw_anim_frame_index(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_frame_index");
    bool done;
    return a ? current_index(a, &done) : 0;
}

FW_API FwBool FW_CALL fw_anim_frame_changed(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_frame_changed");
    return a && a->changed;
}

FW_API int32_t FW_CALL fw_anim_frame(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_frame");
    if (!a || a->cur < 0) return 0;
    bool done;
    const Clip *c = timeline(a);
    if (!c) return 0;
    int32_t f = c->frames[index_at(c, a->t, &done)];
    if (!c->directional) return f;
    int32_t row, flip, cols = fw_texture_width(a->sheet) / a->fw_;
    resolve(a, &row, &flip);
    return (c->row0 + row) * (cols > 0 ? cols : 1) + f;
}

FW_API int32_t FW_CALL fw_anim_flip(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_flip");
    if (!a || a->cur < 0) return FW_FLIP_NONE;
    const Clip *c = &a->clips[a->cur];
    int32_t row, flip;
    if (c->group) { fw__facing_resolve(&c->facing, a->dir, &row, &flip); return flip; }
    if (!c->directional) return FW_FLIP_NONE;
    resolve(a, &row, &flip);
    return flip;
}

/* ---- Donde dibujar ------------------------------------------------------------------ *
 * Parte de la textura del cuadro actual y desde donde se dibuja, relativo al
 * punto de anclaje (el origen, o si no hay: arriba a la izquierda, o los pies
 * si feet). Lo usan fw_anim_draw y fw_iso_draw_anim.                                   */
bool fw__anim_region(FwAnimator h, bool feet, int32_t extra_flip, FwTexture *tex,
                     float *sx, float *sy, float *sw, float *sh, float *dx, float *dy, int32_t *flip)
{
    Anim *a = get(h, "fw_anim_draw");
    if (!a) return false;
    int32_t f = fw_anim_frame(h);
    *flip = extra_flip ^ fw_anim_flip(h);
    float ox = 0, oy = 0, w = 0, hgt = 0;                /* lugar del recorte dentro del cuadro */
    if (a->atlas) {
        if (f < 0 || f >= a->atlas->nframes) return false;
        const AFrame *fr = &a->atlas->frames[f];
        *tex = a->atlas->tex;
        *sx = fr->sx; *sy = fr->sy; *sw = fr->sw; *sh = fr->sh;
        ox = fr->ox; oy = fr->oy; w = fr->sw; hgt = fr->sh;
    } else {
        int32_t cols = fw_texture_width(a->sheet) / a->fw_;
        if (cols <= 0) cols = 1;
        *tex = a->sheet;
        *sx = (float)((f % cols) * a->fw_); *sy = (float)((f / cols) * a->fh);
        *sw = (float)a->fw_; *sh = (float)a->fh;
        w = *sw; hgt = *sh;
    }
    float ax = 0, ay = 0;                                /* el ancla dentro del cuadro */
    if (a->has_origin) { ax = a->origin_x; ay = a->origin_y; }
    else if (feet) { ax = (float)a->fw_ * 0.5f; ay = (float)a->fh; }
    if (*flip & FW_FLIP_H) { ox = (float)a->fw_ - ox - w; if (a->has_origin || feet) ax = (float)a->fw_ - ax; }
    if (*flip & FW_FLIP_V) { oy = (float)a->fh - oy - hgt; if (a->has_origin || feet) ay = (float)a->fh - ay; }
    *dx = (ox - ax) * a->scale;
    *dy = (oy - ay) * a->scale;
    return true;
}

/* Color y escala con los que se dibuja (para fw_iso_draw_anim) */
void fw__anim_look(FwAnimator h, FwColor *tint, float *scale)
{
    Anim *a = fw__pool_get(&g_pool, h);
    *tint = a ? a->tint : FW_WHITE;
    *scale = a ? a->scale : 1;
}

static uint32_t mul8(uint32_t a, uint32_t b) { return (a * b + 127) / 255; }
static FwColor color_mul(FwColor a, FwColor b)
{
    return (FwColor)((mul8(a >> 24, b >> 24) << 24) | (mul8((a >> 16) & 255, (b >> 16) & 255) << 16) |
                     (mul8((a >> 8) & 255, (b >> 8) & 255) << 8) | mul8(a & 255, b & 255));
}

/* ---- Capas pegadas ---------------------------------------------------------------- */
FW_API FwBool FW_CALL fw_anim_attach(FwAnimator base, FwAnimator part, int32_t depth)
{
    Anim *a = get(base, "fw_anim_attach");
    Anim *p = get(part, "fw_anim_attach");
    if (!a || !p) return FW_FALSE;
    if (base == part) { fw__set_error("fw_anim_attach: una animacion no se pega a si misma"); return FW_FALSE; }
    if (p->nparts) { fw__set_error("fw_anim_attach: la capa tiene sus propias capas"); return FW_FALSE; }
    int32_t i = 0;
    while (i < a->nparts && a->parts[i] != part) i++;
    if (i == a->nparts) {
        if (a->nparts == FW__ANIM_MAX_PARTS) { fw__set_error("fw_anim_attach: hasta %d capas", FW__ANIM_MAX_PARTS); return FW_FALSE; }
        a->nparts++;
    } else {                                             /* ya estaba: cambia de lugar */
        for (; i + 1 < a->nparts; i++) { a->parts[i] = a->parts[i + 1]; a->depth[i] = a->depth[i + 1]; }
        i = a->nparts - 1;
    }
    /* en orden de profundidad; con la misma, la ultima pegada queda arriba */
    while (i > 0 && a->depth[i - 1] > depth) { a->parts[i] = a->parts[i - 1]; a->depth[i] = a->depth[i - 1]; i--; }
    a->parts[i] = part;
    a->depth[i] = depth;
    return FW_TRUE;
}

FW_API void FW_CALL fw_anim_detach(FwAnimator base, FwAnimator part)
{
    Anim *a = get(base, "fw_anim_detach");
    if (!a) return;
    int32_t j = 0;
    for (int32_t i = 0; i < a->nparts; i++)
        if (a->parts[i] != part) { a->parts[j] = a->parts[i]; a->depth[j] = a->depth[i]; j++; }
    a->nparts = j;
}

FW_API void FW_CALL fw_anim_detach_all(FwAnimator base)
{
    Anim *a = get(base, "fw_anim_detach_all");
    if (a) a->nparts = 0;
}

FW_API int32_t FW_CALL fw_anim_attached_count(FwAnimator base)
{
    Anim *a = get(base, "fw_anim_attached_count");
    return a ? a->nparts : 0;
}

/* Lo que se dibuja, de atras hacia adelante: las capas de atras, el cuerpo y las de
 * adelante. Cada capa copia la animacion, el momento, la direccion y la escala del
 * cuerpo; su tinte se multiplica por el del cuerpo. Las capas borradas o sin esa
 * animacion (un arma sin "muerte") no se dibujan. */
int32_t fw__anim_layers(FwAnimator h, FwAnimator *out, FwColor *tints, int32_t max)
{
    Anim *a = fw__pool_get(&g_pool, h);
    if (!a || max < 1) return 0;
    int32_t n = 0;
    bool cuerpo = false;
    for (int32_t i = 0; i <= a->nparts && n < max; i++) {
        if (!cuerpo && (i == a->nparts || a->depth[i] >= 0)) {
            out[n] = h;
            tints[n++] = a->tint;
            cuerpo = true;
            if (n == max) break;
        }
        if (i == a->nparts) break;
        Anim *p = fw__pool_get(&g_pool, a->parts[i]);
        if (!p) continue;
        if (a->cur >= 0) {
            int32_t c = find_clip(p, a->clips[a->cur].name);
            if (c < 0) continue;
            p->cur = c;
        }
        p->t = a->t;
        p->speed = a->speed;
        p->dir = a->dir;
        p->changed = a->changed;
        p->scale = a->scale;
        out[n] = a->parts[i];
        tints[n++] = color_mul(p->tint, a->tint);
    }
    return n;
}

FW_API void FW_CALL fw_anim_draw(FwAnimator h, float x, float y, int32_t flip)
{
    FwTexture tex;
    float sx, sy, sw, sh, dx, dy, scale;
    int32_t fl;
    FwColor tint;
    FwAnimator capas[FW__ANIM_MAX_PARTS + 1];
    FwColor tintes[FW__ANIM_MAX_PARTS + 1];
    if (!get(h, "fw_anim_draw")) return;
    int32_t n = fw__anim_layers(h, capas, tintes, FW__ANIM_MAX_PARTS + 1);
    for (int32_t i = 0; i < n; i++) {
        if (!fw__anim_region(capas[i], false, flip, &tex, &sx, &sy, &sw, &sh, &dx, &dy, &fl)) continue;
        fw__anim_look(capas[i], &tint, &scale);
        fw_draw_texture_ex(tex, sx, sy, sw, sh, x + dx, y + dy, sw * scale, sh * scale, 0, 0, 0, fl, tintes[i]);
    }
}

FW_API void FW_CALL fw_anim_set_tint(FwAnimator h, FwColor color)
{
    Anim *a = get(h, "fw_anim_set_tint");
    if (a) a->tint = color;
}

FW_API FwColor FW_CALL fw_anim_tint(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_tint");
    return a ? a->tint : FW_WHITE;
}

FW_API void FW_CALL fw_anim_set_scale(FwAnimator h, float scale)
{
    Anim *a = get(h, "fw_anim_set_scale");
    if (!a) return;
    if (scale <= 0) { fw__set_error("fw_anim_set_scale: escala invalida (%g)", (double)scale); return; }
    a->scale = scale;
}

FW_API float FW_CALL fw_anim_scale(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_scale");
    return a ? a->scale : 1;
}

FW_API void FW_CALL fw_anim_set_origin(FwAnimator h, float x, float y)
{
    Anim *a = get(h, "fw_anim_set_origin");
    if (!a) return;
    a->origin_x = x;
    a->origin_y = y;
    a->has_origin = true;
}

FW_API float   FW_CALL fw_anim_origin_x(FwAnimator h) { Anim *a = get(h, "fw_anim_origin_x"); return a ? a->origin_x : 0; }
FW_API float   FW_CALL fw_anim_origin_y(FwAnimator h) { Anim *a = get(h, "fw_anim_origin_y"); return a ? a->origin_y : 0; }
FW_API int32_t FW_CALL fw_anim_frame_width(FwAnimator h) { Anim *a = get(h, "fw_anim_frame_width"); return a ? a->fw_ : 0; }
FW_API int32_t FW_CALL fw_anim_frame_height(FwAnimator h) { Anim *a = get(h, "fw_anim_frame_height"); return a ? a->fh : 0; }

/* ---- Slices: rectangulos con nombre por cuadro (zona de golpe, punto de apoyo) ---- */
static const SliceKey *slice_now(FwAnimator h, const char *name, const char *fn, Anim **out)
{
    Anim *a = get(h, fn);
    *out = a;
    if (!a || !a->atlas || !name || a->cur < 0) return NULL;
    int32_t f = fw_anim_frame(h);
    for (int32_t i = 0; i < a->atlas->nslices; i++) {
        const Slice *s = &a->atlas->slices[i];
        if (strcmp(s->name, name) != 0) continue;
        const SliceKey *k = NULL;
        for (int32_t j = 0; j < s->n; j++) if (s->keys[j].frame <= f) k = &s->keys[j];   /* la ultima que ya empezo */
        return k && k->w > 0 && k->h > 0 ? k : NULL;
    }
    return NULL;
}

FW_API FwBool FW_CALL fw_anim_slice_has(FwAnimator h, const char *name)
{
    Anim *a;
    return slice_now(h, name, "fw_anim_slice_has", &a) != NULL;
}

/* Relativo al origen, y espejado si la direccion usa el espejo */
static float slice_value(FwAnimator h, const char *name, int which, const char *fn)
{
    Anim *a;
    const SliceKey *k = slice_now(h, name, fn, &a);
    if (!k) return 0;
    bool mirror = (fw_anim_flip(h) & FW_FLIP_H) != 0;
    float ax = a->has_origin ? a->origin_x : 0, ay = a->has_origin ? a->origin_y : 0;
    float x = k->x;
    if (mirror) { x = (float)a->fw_ - k->x - k->w; ax = a->has_origin ? (float)a->fw_ - ax : 0; }
    switch (which) {
    case 0:  return x - ax;
    case 1:  return k->y - ay;
    case 2:  return k->w;
    default: return k->h;
    }
}

FW_API float FW_CALL fw_anim_slice_x(FwAnimator h, const char *name) { return slice_value(h, name, 0, "fw_anim_slice_x"); }
FW_API float FW_CALL fw_anim_slice_y(FwAnimator h, const char *name) { return slice_value(h, name, 1, "fw_anim_slice_y"); }
FW_API float FW_CALL fw_anim_slice_w(FwAnimator h, const char *name) { return slice_value(h, name, 2, "fw_anim_slice_w"); }
FW_API float FW_CALL fw_anim_slice_h(FwAnimator h, const char *name) { return slice_value(h, name, 3, "fw_anim_slice_h"); }

/* ---- Aseprite ---------------------------------------------------------------------- */
#define K(...) (snprintf(k, sizeof k, __VA_ARGS__), k)

static const char *const DIR_SUFFIX[] = { "E", "SE", "S", "SW", "W", "NW", "N", "NE", "O", "SO", "NO" };

/* "caminar_SW" -> base "caminar", sufijo "SW"; false si no termina en direccion */
static bool split_direction(const char *tag, char *base, const char **suffix)
{
    const char *u = strrchr(tag, '_');
    if (!u || u == tag) return false;
    for (size_t i = 0; i < sizeof DIR_SUFFIX / sizeof *DIR_SUFFIX; i++) {
        if (strcmp(u + 1, DIR_SUFFIX[i]) != 0) continue;
        size_t n = (size_t)(u - tag);
        if (n >= NAME_LEN) return false;
        memcpy(base, tag, n);
        base[n] = 0;
        *suffix = DIR_SUFFIX[i];
        return true;
    }
    return false;
}

/* Las animaciones con sufijo de direccion se juntan en una con el nombre base */
static void build_groups(Anim *a)
{
    int32_t n = a->nclips;
    for (int32_t i = 0; i < n; i++) {
        char base[NAME_LEN];
        const char *suffix;
        if (!split_direction(a->clips[i].name, base, &suffix) || find_clip(a, base) >= 0) continue;
        char order[64] = "";
        int32_t members[8], count = 0;
        for (int32_t j = i; j < n && count < 8; j++) {
            char other[NAME_LEN];
            const char *s;
            if (!split_direction(a->clips[j].name, other, &s) || strcmp(other, base) != 0) continue;
            if (count) strcat(order, ",");
            strcat(order, s);
            members[count++] = j;
        }
        FwFacing facing;
        if (!fw__facing_parse(order, &facing)) continue;
        Clip *g = clip_slot(a, base, "fw_anim_create_from_data");
        if (!g) return;
        g->group = true;
        g->facing = facing;
        g->loop = a->clips[members[0]].loop;
        for (int32_t r = 0; r < 8; r++) g->sub[r] = r < count ? members[r] : -1;
        if (!a->has_facing) { a->facing = facing; a->has_facing = true; }
    }
}

static void add_tag_clip(Anim *a, const char *tag, int32_t from, int32_t to,
                         const char *direction, int32_t repeat)
{
    int32_t seq[MAX_FRAMES], n = 0;
    bool reverse = strncmp(direction, "reverse", 7) == 0 || strcmp(direction, "pingpong_reverse") == 0;
    bool pingpong = strncmp(direction, "pingpong", 8) == 0;
    int32_t times = repeat > 0 ? repeat : 1;
    for (int32_t r = 0; r < times; r++) {
        for (int32_t i = 0; i <= to - from && n < MAX_FRAMES; i++) seq[n++] = reverse ? to - i : from + i;
        for (int32_t i = to - from - 1; pingpong && i >= 1 && n < MAX_FRAMES; i--) seq[n++] = reverse ? to - i : from + i;
    }
    Clip *c = clip_slot(a, tag, "fw_anim_create_from_data");
    if (!c) return;
    c->n = n;
    c->loop = repeat <= 0;                   /* Aseprite: sin "repeat" se repite siempre */
    for (int32_t i = 0; i < n; i++) {
        c->frames[i] = seq[i];
        c->dur[i] = a->atlas->frames[seq[i]].dur;
        c->total += c->dur[i];
    }
}

FW_API FwAnimator FW_CALL fw_anim_create_from_data(FwTexture sheet, FwData data, const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    char k[400], root[300], fr[340];
    snprintf(root, sizeof root, "%s%s", path ? path : "", path && *path ? "." : "");
    int32_t nframes = fw_data_count(data, K("%sframes", root));
    if (nframes <= 0) { fw__set_error("fw_anim_create_from_data: no hay 'frames' en '%s'", path ? path : ""); return FW_NONE; }
    Anim *a = calloc(1, sizeof *a);
    Atlas *at = calloc(1, sizeof *at);
    AFrame *frames = calloc((size_t)nframes, sizeof *frames);
    if (!a || !at || !frames) { free(a); free(at); free(frames); fw__set_error("fw_anim_create_from_data: sin memoria"); return FW_NONE; }
    at->refs = 1;
    at->tex = sheet;
    at->frames = frames;
    at->nframes = nframes;
    a->atlas = at;
    a->sheet = sheet; a->cur = -1; a->speed = 1; a->dir = FW_DIR_SOUTH;
    a->tint = FW_WHITE; a->scale = 1;
    for (int32_t i = 0; i < nframes; i++) {             /* lista u objeto: [i] sirve para los dos */
        snprintf(fr, sizeof fr, "%sframes[%d]", root, (int)i);
        if (fw_data_get_bool(data, K("%s.rotated", fr), FW_FALSE)) {
            free_anim(a);
            fw__set_error("fw_anim_create_from_data: el cuadro %d esta rotado (exportar sin rotar)", (int)i);
            return FW_NONE;
        }
        AFrame *f = &frames[i];
        f->sx = (float)fw_data_get_number(data, K("%s.frame.x", fr), 0);
        f->sy = (float)fw_data_get_number(data, K("%s.frame.y", fr), 0);
        f->sw = (float)fw_data_get_number(data, K("%s.frame.w", fr), 0);
        f->sh = (float)fw_data_get_number(data, K("%s.frame.h", fr), 0);
        f->ox = (float)fw_data_get_number(data, K("%s.spriteSourceSize.x", fr), 0);
        f->oy = (float)fw_data_get_number(data, K("%s.spriteSourceSize.y", fr), 0);
        f->dur = (float)fw_data_get_number(data, K("%s.duration", fr), 100) / 1000.0f;
        if (f->dur <= 0) f->dur = 0.1f;
        if (i == 0) {
            a->fw_ = (int32_t)fw_data_get_number(data, K("%s.sourceSize.w", fr), f->sw);
            a->fh = (int32_t)fw_data_get_number(data, K("%s.sourceSize.h", fr), f->sh);
        }
    }
    /* etiquetas = animaciones; sin etiquetas, una con todo */
    int32_t ntags = fw_data_count(data, K("%smeta.frameTags", root));
    for (int32_t t = 0; t < ntags; t++) {
        char name[NAME_LEN], direction[24];
        snprintf(name, sizeof name, "%s", fw_data_get_text(data, K("%smeta.frameTags[%d].name", root, (int)t), ""));
        snprintf(direction, sizeof direction, "%s", fw_data_get_text(data, K("%smeta.frameTags[%d].direction", root, (int)t), "forward"));
        int32_t from = (int32_t)fw_data_get_number(data, K("%smeta.frameTags[%d].from", root, (int)t), 0);
        int32_t to = (int32_t)fw_data_get_number(data, K("%smeta.frameTags[%d].to", root, (int)t), 0);
        K("%smeta.frameTags[%d].repeat", root, (int)t);
        int32_t repeat = fw_data_type(data, k) == FW_DATA_TEXT ? (int32_t)fw_parse_number(fw_data_get_text(data, k, "0"), 0)
                                                               : (int32_t)fw_data_get_number(data, k, 0);
        if (!name[0] || from < 0 || to < from || to >= nframes) {
            fw__set_error("fw_anim_create_from_data: la etiqueta %d ('%s') tiene cuadros invalidos", (int)t, name);
            continue;
        }
        add_tag_clip(a, name, from, to, direction, repeat);
    }
    if (ntags <= 0) add_tag_clip(a, "default", 0, nframes - 1 < MAX_FRAMES ? nframes - 1 : MAX_FRAMES - 1, "forward", 0);
    build_groups(a);
    /* slices: rectangulos con nombre; la primera con 'pivot' da el origen */
    int32_t nslices = fw_data_count(data, K("%smeta.slices", root));
    at->slices = nslices > 0 ? calloc((size_t)nslices, sizeof *at->slices) : NULL;
    for (int32_t s = 0; s < nslices && at->slices; s++) {
        Slice *sl = &at->slices[at->nslices];
        snprintf(sl->name, sizeof sl->name, "%s", fw_data_get_text(data, K("%smeta.slices[%d].name", root, (int)s), ""));
        int32_t nkeys = fw_data_count(data, K("%smeta.slices[%d].keys", root, (int)s));
        if (!sl->name[0] || nkeys <= 0) continue;
        sl->keys = calloc((size_t)nkeys, sizeof *sl->keys);
        if (!sl->keys) break;
        for (int32_t j = 0; j < nkeys; j++) {
            snprintf(fr, sizeof fr, "%smeta.slices[%d].keys[%d]", root, (int)s, (int)j);
            SliceKey *key = &sl->keys[j];
            key->frame = (int32_t)fw_data_get_number(data, K("%s.frame", fr), 0);
            key->x = (float)fw_data_get_number(data, K("%s.bounds.x", fr), 0);
            key->y = (float)fw_data_get_number(data, K("%s.bounds.y", fr), 0);
            key->w = (float)fw_data_get_number(data, K("%s.bounds.w", fr), 0);
            key->h = (float)fw_data_get_number(data, K("%s.bounds.h", fr), 0);
            if (!a->has_origin && fw_data_has(data, K("%s.pivot", fr))) {
                a->origin_x = key->x + (float)fw_data_get_number(data, K("%s.pivot.x", fr), 0);
                a->origin_y = key->y + (float)fw_data_get_number(data, K("%s.pivot.y", fr), 0);
                a->has_origin = true;
            }
        }
        sl->n = nkeys;
        at->nslices++;
    }
    return add_anim(a, "fw_anim_create_from_data");
}

FW_API FwAnimator FW_CALL fw_anim_load_aseprite(const char *json_path)
{
    FW_CHECK_INIT(FW_NONE);
    FwData data = fw_data_load(json_path);
    if (!data) return FW_NONE;                       /* fw_data_load ya dijo por que */
    char image[600];
    const char *name = fw_data_get_text(data, "meta.image", "");
    const char *slash = NULL;
    for (const char *c = json_path; *c; c++) if (*c == '/' || *c == '\\') slash = c;
    int dir_len = slash ? (int)(slash - json_path + 1) : 0;
    snprintf(image, sizeof image, "%.*s%s", dir_len, json_path, name);   /* la imagen, al lado del .json */
    FwTexture tex = name[0] ? fw_texture_load(image) : FW_NONE;
    if (!tex) {
        fw_data_free(data);
        fw__set_error("fw_anim_load_aseprite: no se pudo abrir la imagen '%s' de %s", image, json_path);
        return FW_NONE;
    }
    FwAnimator h = fw_anim_create_from_data(tex, data, "");
    fw_data_free(data);
    Anim *a = h ? fw__pool_get(&g_pool, h) : NULL;
    if (!a) { fw_texture_free(tex); return FW_NONE; }
    a->atlas->owns_tex = true;                       /* se va con el ultimo animador que la use */
    return h;
}
#undef K

/* ==== Direcciones (hojas con una fila por direccion) ========================= */
FW_API void FW_CALL fw_anim_set_directions(FwAnimator h, const char *order)
{
    Anim *a = get(h, "fw_anim_set_directions");
    if (!a) return;
    FwFacing f;
    if (!fw__facing_parse(order, &f)) {
        fw__set_error("fw_anim_set_directions: orden invalido '%s' (ej: \"E,SE,S,SW,W,NW,N,NE\")", order ? order : "");
        return;
    }
    a->facing = f;
    a->has_facing = true;
}

FW_API void FW_CALL fw_anim_add_directional(FwAnimator h, const char *name, int32_t first_row, int32_t first_col,
                                            int32_t count, float fps, FwBool loop)
{
    Anim *a = get(h, "fw_anim_add_directional");
    if (!a) return;
    if (count <= 0 || count > MAX_FRAMES || first_row < 0 || first_col < 0) { fw__set_error("fw_anim_add_directional: cuadros invalidos"); return; }
    if (!a->has_facing) fw_anim_set_directions(h, "E,SE,S,SW,W,NW,N,NE");
    Clip *c = clip_slot(a, name, "fw_anim_add_directional");
    if (!c) return;
    for (int32_t i = 0; i < count; i++) c->frames[i] = first_col + i;
    c->n = count; c->fps = fps > 0 ? fps : 1; c->loop = loop != 0;
    c->directional = true; c->row0 = first_row;
}

FW_API void FW_CALL fw_anim_set_angle(FwAnimator h, float degrees)
{
    Anim *a = get(h, "fw_anim_set_angle");
    if (!a) return;
    FwFacing def;
    if (!a->has_facing) fw__facing_parse("E,SE,S,SW,W,NW,N,NE", &def);
    a->dir = fw__facing_quantize(a->has_facing ? &a->facing : &def, degrees, a->dir);
}

FW_API void FW_CALL fw_anim_face(FwAnimator h, float dx, float dy)
{
    if (fabsf(dx) < 1e-4f && fabsf(dy) < 1e-4f) { get(h, "fw_anim_face"); return; }   /* quieto: sigue mirando igual */
    fw_anim_set_angle(h, atan2f(dy, dx) * 57.2957795f);
}

FW_API void FW_CALL fw_anim_set_direction(FwAnimator h, int32_t dir)
{
    Anim *a = get(h, "fw_anim_set_direction");
    if (a) a->dir = ((dir % 8) + 8) % 8;
}

FW_API int32_t FW_CALL fw_anim_direction(FwAnimator h)
{
    Anim *a = get(h, "fw_anim_direction");
    return a ? a->dir : FW_DIR_SOUTH;
}
