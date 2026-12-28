/* fw_skeleton.c - Animacion por huesos (fw_skeleton.h).
 *
 * Cada hueso tiene una pose local (x, y, giro, escala) respecto de su
 * padre. Cada cuadro: pose = reposo + animacion (+ mezcla con la anterior)
 * + desvio del juego; despues se arma la matriz del mundo de cada hueso
 * en orden (los padres van antes que los hijos) y cada pieza se dibuja con
 * la matriz de su hueso: su centro, su giro y su escala salen de ahi. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN     48
#define MAX_DISPLAYS 8
#define MAX_EVENTS   16
#define PI_F         3.14159265358979f

enum { T_MOVE, T_TURN, T_SCALE, T_DISPLAY };

typedef struct { float x, y, rot, sx, sy; } Pose;
typedef struct { float a, b, c, d, tx, ty; } Mat;   /* (x, y) -> (a x + c y + tx, b x + d y + ty) */

typedef struct {
    char    name[NAME_LEN];
    int32_t parent;
    float   length;
    Pose    setup, pose, offset, from;               /* from: la pose al empezar la mezcla */
    Mat     world;
} Bone;

typedef struct {
    FwTexture tex;
    float     sx, sy, sw, sh;                        /* region */
    float     dx, dy;                                /* recorte del atlas: centro corrido */
    Pose      at;                                    /* en el hueso */
} Display;

typedef struct {
    char    name[NAME_LEN];
    int32_t bone;
    Display display[MAX_DISPLAYS];
    int32_t ndisplay;
    int32_t base, shown;                             /* la del juego y la de este cuadro */
} Part;

typedef struct { float t, a, b; bool step; } Key;
typedef struct { int32_t kind, target; Key *keys; int32_t n; } Track;
typedef struct { float t; char name[NAME_LEN]; } Event;

typedef struct {
    char    name[NAME_LEN];
    float   length;
    bool    fixed_length;
    Track  *tracks;
    int32_t ntracks;
    Event  *events;
    int32_t nevents;
} Anim;

typedef struct {
    Bone      *bones;
    int32_t    nbones;
    Part      *parts;
    int32_t    nparts;
    Anim      *anims;
    int32_t    nanims;
    FwTexture  owned[8];                             /* texturas que cargo el esqueleto */
    int32_t    nowned;
    int32_t    current;
    bool       loop, finished;
    float      time, speed, mix, mix_left;
    FwColor    tint;
    char       queue[MAX_EVENTS][NAME_LEN];
    int32_t    qhead, qcount;
    Mat        place;                                /* el ultimo draw: posicion, escala y espejo */
    bool       posed;
} Skel;

static FwPool g_pool;

static void destroy(void *item)
{
    Skel *s = item;
    for (int32_t i = 0; i < s->nanims; i++) {
        for (int32_t k = 0; k < s->anims[i].ntracks; k++) free(s->anims[i].tracks[k].keys);
        free(s->anims[i].tracks);
        free(s->anims[i].events);
    }
    for (int32_t i = 0; i < s->nowned; i++) fw_texture_free(s->owned[i]);
    free(s->anims);
    free(s->parts);
    free(s->bones);
    free(s);
}

static bool sk_init(void)     { fw__pool_init(&g_pool); return true; }
static void sk_shutdown(void) { fw__pool_clear(&g_pool, destroy); }
static void sk_debug_text(char *out, size_t size)
{
    snprintf(out, size, "esqueletos: %u", (unsigned)fw__pool_live_count(&g_pool));
}

const FwSubsystem fw__skeleton_subsystem = {
    .name = "skeleton",
    .init = sk_init,
    .shutdown = sk_shutdown,
    .debug_text = sk_debug_text,
};

static Skel *get(FwSkeleton h, const char *fn)
{
    FW_CHECK_INIT(NULL);
    Skel *s = fw__pool_get(&g_pool, h);
    if (!s) fw__set_error("%s: esqueleto invalido (%u)", fn, (unsigned)h);
    return s;
}

/* ---------------------------------------------------------------- matrices */

static Mat mat_local(const Pose *p)
{
    float r = p->rot * PI_F / 180.0f, cs = cosf(r), sn = sinf(r);
    return (Mat){ cs * p->sx, sn * p->sx, -sn * p->sy, cs * p->sy, p->x, p->y };
}

static Mat mat_mul(const Mat *m, const Mat *n)        /* m * n: primero n, despues m */
{
    return (Mat){ m->a * n->a + m->c * n->b, m->b * n->a + m->d * n->b,
                  m->a * n->c + m->c * n->d, m->b * n->c + m->d * n->d,
                  m->a * n->tx + m->c * n->ty + m->tx, m->b * n->tx + m->d * n->ty + m->ty };
}

static void mat_point(const Mat *m, float x, float y, float *ox, float *oy)
{
    *ox = m->a * x + m->c * y + m->tx;
    *oy = m->b * x + m->d * y + m->ty;
}

/* ------------------------------------------------------------------ buscar */

static int32_t find_bone(const Skel *s, const char *name)
{
    if (!name) return -1;
    for (int32_t i = 0; i < s->nbones; i++) if (!strcmp(s->bones[i].name, name)) return i;
    return -1;
}

static int32_t find_part(const Skel *s, const char *name)
{
    if (!name) return -1;
    for (int32_t i = 0; i < s->nparts; i++) if (!strcmp(s->parts[i].name, name)) return i;
    return -1;
}

static int32_t find_anim(const Skel *s, const char *name)
{
    if (!name) return -1;
    for (int32_t i = 0; i < s->nanims; i++) if (!strcmp(s->anims[i].name, name)) return i;
    return -1;
}

static Anim *anim_get(Skel *s, const char *name)      /* la crea si no esta */
{
    int32_t i = find_anim(s, name);
    if (i >= 0) return &s->anims[i];
    if (!name || !*name) return NULL;
    Anim *n = realloc(s->anims, (size_t)(s->nanims + 1) * sizeof *n);
    if (!n) return NULL;
    s->anims = n;
    Anim *a = &s->anims[s->nanims++];
    memset(a, 0, sizeof *a);
    snprintf(a->name, sizeof a->name, "%s", name);
    return a;
}

static Track *track_get(Anim *a, int32_t kind, int32_t target)
{
    for (int32_t i = 0; i < a->ntracks; i++)
        if (a->tracks[i].kind == kind && a->tracks[i].target == target) return &a->tracks[i];
    Track *n = realloc(a->tracks, (size_t)(a->ntracks + 1) * sizeof *n);
    if (!n) return NULL;
    a->tracks = n;
    Track *t = &a->tracks[a->ntracks++];
    memset(t, 0, sizeof *t);
    t->kind = kind;
    t->target = target;
    return t;
}

/* Llave en orden de tiempo; si ya hay una en ese momento, la reemplaza */
static void add_key(Anim *a, int32_t kind, int32_t target, float t, float va, float vb, bool step)
{
    Track *tr = track_get(a, kind, target);
    if (!tr) return;
    if (t < 0) t = 0;
    int32_t i = 0;
    while (i < tr->n && tr->keys[i].t < t) i++;
    if (i < tr->n && fabsf(tr->keys[i].t - t) < 1e-6f) {
        tr->keys[i] = (Key){ t, va, vb, step };
        return;
    }
    Key *n = realloc(tr->keys, (size_t)(tr->n + 1) * sizeof *n);
    if (!n) return;
    tr->keys = n;
    memmove(&tr->keys[i + 1], &tr->keys[i], (size_t)(tr->n - i) * sizeof *n);
    tr->keys[i] = (Key){ t, va, vb, step };
    tr->n++;
    if (!a->fixed_length && t > a->length) a->length = t;
}

/* --------------------------------------------------------------- armar */

FW_API FwSkeleton FW_CALL fw_skeleton_create(void)
{
    FW_CHECK_INIT(FW_NONE);
    Skel *s = calloc(1, sizeof *s);
    if (!s) { fw__set_error("fw_skeleton_create: sin memoria"); return FW_NONE; }
    s->current = -1;
    s->speed = 1;
    s->mix = 0.15f;
    s->tint = FW_WHITE;
    s->place = (Mat){ 1, 0, 0, 1, 0, 0 };
    FwSkeleton h = fw__pool_add(&g_pool, s);
    if (!h) { free(s); fw__set_error("fw_skeleton_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_skeleton_free(FwSkeleton h)
{
    Skel *s = fw__pool_remove(&g_pool, h);
    if (s) destroy(s);
}

static int32_t add_bone(Skel *s, const char *name, int32_t parent, Pose setup, float length)
{
    Bone *n = realloc(s->bones, (size_t)(s->nbones + 1) * sizeof *n);
    if (!n) return -1;
    s->bones = n;
    Bone *b = &s->bones[s->nbones];
    memset(b, 0, sizeof *b);
    snprintf(b->name, sizeof b->name, "%s", name);
    b->parent = parent;
    b->length = length;
    b->setup = b->pose = b->from = setup;
    b->offset = (Pose){ 0, 0, 0, 1, 1 };
    s->posed = false;
    return s->nbones++;
}

FW_API int32_t FW_CALL fw_skeleton_add_bone(FwSkeleton h, const char *name, const char *parent,
                                            float x, float y, float rotation, float length)
{
    Skel *s = get(h, __func__);
    if (!s) return -1;
    if (!name || !*name || find_bone(s, name) >= 0) {
        fw__set_error("fw_skeleton_add_bone: nombre vacio o repetido ('%s')", name ? name : "");
        return -1;
    }
    int32_t p = -1;
    if (parent && *parent) {
        p = find_bone(s, parent);
        if (p < 0) { fw__set_error("fw_skeleton_add_bone: no hay hueso '%s'", parent); return -1; }
    }
    return add_bone(s, name, p, (Pose){ x, y, rotation, 1, 1 }, length);
}

static int32_t add_display(Part *p, Display d)
{
    if (p->ndisplay == MAX_DISPLAYS) return -1;
    p->display[p->ndisplay] = d;
    return p->ndisplay++;
}

static int32_t add_part(Skel *s, const char *name, int32_t bone)
{
    Part *n = realloc(s->parts, (size_t)(s->nparts + 1) * sizeof *n);
    if (!n) return -1;
    s->parts = n;
    Part *p = &s->parts[s->nparts];
    memset(p, 0, sizeof *p);
    snprintf(p->name, sizeof p->name, "%s", name);
    p->bone = bone;
    return s->nparts++;
}

FW_API int32_t FW_CALL fw_skeleton_add_part(FwSkeleton h, const char *name, const char *bone,
                                            FwTexture texture, float src_x, float src_y, float src_w,
                                            float src_h, float x, float y, float rotation)
{
    Skel *s = get(h, __func__);
    if (!s) return -1;
    int32_t b = find_bone(s, bone);
    if (b < 0) { fw__set_error("fw_skeleton_add_part: no hay hueso '%s'", bone ? bone : ""); return -1; }
    if (!name || !*name || find_part(s, name) >= 0) {
        fw__set_error("fw_skeleton_add_part: nombre vacio o repetido ('%s')", name ? name : "");
        return -1;
    }
    int32_t i = add_part(s, name, b);
    if (i < 0) return -1;
    add_display(&s->parts[i], (Display){ texture, src_x, src_y, src_w, src_h, 0, 0, { x, y, rotation, 1, 1 } });
    return i;
}

FW_API int32_t FW_CALL fw_skeleton_add_display(FwSkeleton h, const char *part, FwTexture texture,
                                               float src_x, float src_y, float src_w, float src_h,
                                               float x, float y, float rotation)
{
    Skel *s = get(h, __func__);
    if (!s) return -1;
    int32_t i = find_part(s, part);
    if (i < 0) { fw__set_error("fw_skeleton_add_display: no hay pieza '%s'", part ? part : ""); return -1; }
    return add_display(&s->parts[i], (Display){ texture, src_x, src_y, src_w, src_h, 0, 0, { x, y, rotation, 1, 1 } });
}

static Anim *key_target(FwSkeleton h, const char *fn, const char *anim, const char *bone, int32_t *b)
{
    Skel *s = get(h, fn);
    if (!s) return NULL;
    *b = find_bone(s, bone);
    if (*b < 0) { fw__set_error("%s: no hay hueso '%s'", fn, bone ? bone : ""); return NULL; }
    Anim *a = anim_get(s, anim);
    if (!a) fw__set_error("%s: animacion sin nombre", fn);
    return a;
}

FW_API void FW_CALL fw_skeleton_key_move(FwSkeleton h, const char *anim, const char *bone, float t, float x, float y)
{
    int32_t b;
    Anim *a = key_target(h, __func__, anim, bone, &b);
    if (a) add_key(a, T_MOVE, b, t, x, y, false);
}

FW_API void FW_CALL fw_skeleton_key_turn(FwSkeleton h, const char *anim, const char *bone, float t, float degrees)
{
    int32_t b;
    Anim *a = key_target(h, __func__, anim, bone, &b);
    if (a) add_key(a, T_TURN, b, t, degrees, 0, false);
}

FW_API void FW_CALL fw_skeleton_key_scale(FwSkeleton h, const char *anim, const char *bone, float t, float sx, float sy)
{
    int32_t b;
    Anim *a = key_target(h, __func__, anim, bone, &b);
    if (a) add_key(a, T_SCALE, b, t, sx, sy, false);
}

FW_API void FW_CALL fw_skeleton_key_display(FwSkeleton h, const char *anim, const char *part, float t, int32_t display)
{
    Skel *s = get(h, __func__);
    if (!s) return;
    int32_t p = find_part(s, part);
    if (p < 0) { fw__set_error("fw_skeleton_key_display: no hay pieza '%s'", part ? part : ""); return; }
    Anim *a = anim_get(s, anim);
    if (a) add_key(a, T_DISPLAY, p, t, (float)display, 0, true);
}

static void add_event(Anim *a, float t, const char *name)
{
    Event *n = realloc(a->events, (size_t)(a->nevents + 1) * sizeof *n);
    if (!n) return;
    a->events = n;
    Event *e = &a->events[a->nevents++];
    e->t = t;
    snprintf(e->name, sizeof e->name, "%s", name);
    if (!a->fixed_length && t > a->length) a->length = t;
}

FW_API void FW_CALL fw_skeleton_add_event(FwSkeleton h, const char *anim, float t, const char *name)
{
    Skel *s = get(h, __func__);
    if (!s || !name || !*name) return;
    Anim *a = anim_get(s, anim);
    if (a) add_event(a, t, name);
}

FW_API void FW_CALL fw_skeleton_set_length(FwSkeleton h, const char *anim, float seconds)
{
    Skel *s = get(h, __func__);
    if (!s) return;
    Anim *a = anim_get(s, anim);
    if (!a) return;
    a->length = seconds > 0 ? seconds : 0;
    a->fixed_length = seconds > 0;
}

/* ------------------------------------------------------------- calcular */

static float lerp(float a, float b, float t) { return a + (b - a) * t; }

/* El valor de una pista en el tiempo t (antes de la primera llave: la primera) */
static void sample(const Track *tr, float t, float *va, float *vb)
{
    const Key *k = tr->keys;
    if (t <= k[0].t || tr->n == 1) { *va = k[0].a; *vb = k[0].b; return; }
    for (int32_t i = 0; i + 1 < tr->n; i++) {
        if (t < k[i + 1].t) {
            if (k[i].step) { *va = k[i].a; *vb = k[i].b; return; }
            float f = (t - k[i].t) / (k[i + 1].t - k[i].t);
            *va = lerp(k[i].a, k[i + 1].a, f);
            *vb = lerp(k[i].b, k[i + 1].b, f);
            return;
        }
    }
    *va = k[tr->n - 1].a;
    *vb = k[tr->n - 1].b;
}

static void pose_bones(Skel *s)
{
    for (int32_t i = 0; i < s->nbones; i++) s->bones[i].pose = s->bones[i].setup;
    for (int32_t i = 0; i < s->nparts; i++) s->parts[i].shown = s->parts[i].base;
    if (s->current >= 0) {
        const Anim *a = &s->anims[s->current];
        for (int32_t i = 0; i < a->ntracks; i++) {
            const Track *tr = &a->tracks[i];
            if (!tr->n) continue;
            float va, vb;
            sample(tr, s->time, &va, &vb);
            if (tr->kind == T_DISPLAY) { s->parts[tr->target].shown = (int32_t)va; continue; }
            Pose *p = &s->bones[tr->target].pose;
            if (tr->kind == T_MOVE) { p->x += va; p->y += vb; }
            else if (tr->kind == T_TURN) p->rot += va;
            else { p->sx *= va; p->sy *= vb; }
        }
    }
    if (s->mix_left > 0 && s->mix > 0) {                  /* mezcla con la pose de antes */
        float w = 1 - s->mix_left / s->mix;
        for (int32_t i = 0; i < s->nbones; i++) {
            Pose *p = &s->bones[i].pose;
            const Pose *f = &s->bones[i].from;
            p->x = lerp(f->x, p->x, w);
            p->y = lerp(f->y, p->y, w);
            p->rot = lerp(f->rot, p->rot, w);
            p->sx = lerp(f->sx, p->sx, w);
            p->sy = lerp(f->sy, p->sy, w);
        }
    }
    for (int32_t i = 0; i < s->nbones; i++) {
        Bone *b = &s->bones[i];
        Pose p = b->pose;
        p.x += b->offset.x;
        p.y += b->offset.y;
        p.rot += b->offset.rot;
        Mat local = mat_local(&p);
        b->world = b->parent >= 0 ? mat_mul(&s->bones[b->parent].world, &local) : local;
    }
    s->posed = true;
}

static void push_event(Skel *s, const char *name)
{
    if (s->qcount == MAX_EVENTS) return;
    snprintf(s->queue[(s->qhead + s->qcount) % MAX_EVENTS], NAME_LEN, "%s", name);
    s->qcount++;
}

/* Avisos con tiempo en (desde, hasta] */
static void fire_events(Skel *s, const Anim *a, float from, float to)
{
    for (int32_t i = 0; i < a->nevents; i++)
        if (a->events[i].t > from && a->events[i].t <= to) push_event(s, a->events[i].name);
}

FW_API void FW_CALL fw_skeleton_play(FwSkeleton h, const char *anim, FwBool loop)
{
    Skel *s = get(h, __func__);
    if (!s) return;
    int32_t i = find_anim(s, anim);
    if (i < 0) { fw__set_error("fw_skeleton_play: no hay animacion '%s'", anim ? anim : ""); return; }
    if (i == s->current && (loop || !s->finished)) { s->loop = loop != 0; return; }
    if (!s->posed) pose_bones(s);
    for (int32_t k = 0; k < s->nbones; k++) s->bones[k].from = s->bones[k].pose;
    s->mix_left = s->current >= 0 ? s->mix : 0;
    s->current = i;
    s->loop = loop != 0;
    s->finished = false;
    s->time = 0;
    fire_events(s, &s->anims[i], -1, 0);
    pose_bones(s);
}

FW_API void FW_CALL fw_skeleton_update(FwSkeleton h, float dt)
{
    Skel *s = get(h, __func__);
    if (!s) return;
    dt *= s->speed;
    if (dt < 0) dt = 0;
    if (s->mix_left > 0) s->mix_left = s->mix_left > dt ? s->mix_left - dt : 0;
    if (s->current >= 0 && !s->finished) {
        const Anim *a = &s->anims[s->current];
        float t = s->time + dt;
        if (a->length <= 0) { t = 0; if (!s->loop) s->finished = true; }
        else if (t >= a->length && s->loop) {
            fire_events(s, a, s->time, a->length);
            t = fmodf(t, a->length);
            fire_events(s, a, -1, t);
        } else if (t >= a->length) {
            fire_events(s, a, s->time, a->length);
            t = a->length;
            s->finished = true;
        } else fire_events(s, a, s->time, t);
        s->time = t;
    }
    pose_bones(s);
}

FW_API void FW_CALL fw_skeleton_set_mix(FwSkeleton h, float seconds)
{
    Skel *s = get(h, __func__);
    if (s) s->mix = seconds > 0 ? seconds : 0;
}

FW_API void FW_CALL fw_skeleton_set_speed(FwSkeleton h, float speed)
{
    Skel *s = get(h, __func__);
    if (s) s->speed = speed;
}

FW_API const char *FW_CALL fw_skeleton_animation(FwSkeleton h)
{
    Skel *s = get(h, __func__);
    return s && s->current >= 0 ? s->anims[s->current].name : "";
}

FW_API float FW_CALL fw_skeleton_time(FwSkeleton h)
{
    Skel *s = get(h, __func__);
    return s ? s->time : 0;
}

FW_API FwBool FW_CALL fw_skeleton_finished(FwSkeleton h)
{
    Skel *s = get(h, __func__);
    return s && s->finished;
}

FW_API const char *FW_CALL fw_skeleton_poll_event(FwSkeleton h)
{
    static char out[NAME_LEN];
    Skel *s = get(h, __func__);
    if (!s || !s->qcount) return "";
    snprintf(out, sizeof out, "%s", s->queue[s->qhead]);
    s->qhead = (s->qhead + 1) % MAX_EVENTS;
    s->qcount--;
    return out;
}

FW_API int32_t FW_CALL fw_skeleton_animation_count(FwSkeleton h)
{
    Skel *s = get(h, __func__);
    return s ? s->nanims : 0;
}

FW_API const char *FW_CALL fw_skeleton_animation_name(FwSkeleton h, int32_t i)
{
    Skel *s = get(h, __func__);
    return s && i >= 0 && i < s->nanims ? s->anims[i].name : "";
}

FW_API float FW_CALL fw_skeleton_animation_length(FwSkeleton h, const char *anim)
{
    Skel *s = get(h, __func__);
    if (!s) return 0;
    int32_t i = find_anim(s, anim);
    return i >= 0 ? s->anims[i].length : 0;
}

/* --------------------------------------------------------------- dibujar */

FW_API void FW_CALL fw_skeleton_draw(FwSkeleton h, float x, float y, float scale, FwBool flip)
{
    Skel *s = get(h, __func__);
    if (!s) return;
    if (!s->posed) pose_bones(s);
    s->place = (Mat){ flip ? -scale : scale, 0, 0, scale, x, y };
    for (int32_t i = 0; i < s->nparts; i++) {
        const Part *p = &s->parts[i];
        if (p->shown < 0 || p->shown >= p->ndisplay) continue;
        const Display *d = &p->display[p->shown];
        if (!d->tex) continue;
        Mat local = mat_local(&d->at);
        Mat bone = mat_mul(&s->place, &s->bones[p->bone].world);
        Mat m = mat_mul(&bone, &local);
        float cx, cy;
        mat_point(&m, d->dx, d->dy, &cx, &cy);
        float sx = sqrtf(m.a * m.a + m.b * m.b);
        float det = m.a * m.d - m.b * m.c;
        if (sx <= 0) continue;
        float sy = det / sx;                              /* negativa: la imagen va espejada */
        float rot = atan2f(m.b, m.a) * 180.0f / PI_F;
        float w = d->sw * sx, hh = d->sh * fabsf(sy);
        fw_draw_texture_ex(d->tex, d->sx, d->sy, d->sw, d->sh, cx - w / 2, cy - hh / 2, w, hh,
                           w / 2, hh / 2, rot, sy < 0 ? FW_FLIP_V : FW_FLIP_NONE, s->tint);
    }
}

FW_API void FW_CALL fw_skeleton_set_color(FwSkeleton h, FwColor tint)
{
    Skel *s = get(h, __func__);
    if (s) s->tint = tint;
}

static void bone_point(const Skel *s, int32_t b, float along, float *x, float *y)
{
    Mat m = mat_mul(&s->place, &s->bones[b].world);
    mat_point(&m, s->bones[b].length * along, 0, x, y);
}

FW_API void FW_CALL fw_skeleton_draw_bones(FwSkeleton h, FwColor color)
{
    Skel *s = get(h, __func__);
    if (!s) return;
    if (!s->posed) pose_bones(s);
    for (int32_t i = 0; i < s->nbones; i++) {
        float x0, y0, x1, y1;
        bone_point(s, i, 0, &x0, &y0);
        bone_point(s, i, 1, &x1, &y1);
        fw_draw_line(x0, y0, x1, y1, color);
        fw_fill_circle(x0, y0, 2, color);
    }
}

/* ------------------------------------------------------------- del juego */

FW_API void FW_CALL fw_skeleton_bone_offset(FwSkeleton h, const char *bone, float x, float y, float rotation)
{
    Skel *s = get(h, __func__);
    if (!s) return;
    int32_t b = find_bone(s, bone);
    if (b < 0) { fw__set_error("fw_skeleton_bone_offset: no hay hueso '%s'", bone ? bone : ""); return; }
    s->bones[b].offset = (Pose){ x, y, rotation, 1, 1 };
    pose_bones(s);
}

FW_API void FW_CALL fw_skeleton_set_display(FwSkeleton h, const char *part, int32_t display)
{
    Skel *s = get(h, __func__);
    if (!s) return;
    int32_t p = find_part(s, part);
    if (p < 0) { fw__set_error("fw_skeleton_set_display: no hay pieza '%s'", part ? part : ""); return; }
    s->parts[p].base = display;
    pose_bones(s);
}

static int32_t bone_or_error(FwSkeleton h, const char *fn, const char *bone, Skel **out)
{
    Skel *s = get(h, fn);
    *out = s;
    if (!s) return -1;
    int32_t b = find_bone(s, bone);
    if (b < 0) fw__set_error("%s: no hay hueso '%s'", fn, bone ? bone : "");
    else if (!s->posed) pose_bones(s);
    return b;
}

FW_API float FW_CALL fw_skeleton_bone_x(FwSkeleton h, const char *bone, float along)
{
    Skel *s;
    int32_t b = bone_or_error(h, __func__, bone, &s);
    if (b < 0) return 0;
    float x, y;
    bone_point(s, b, along, &x, &y);
    return x;
}

FW_API float FW_CALL fw_skeleton_bone_y(FwSkeleton h, const char *bone, float along)
{
    Skel *s;
    int32_t b = bone_or_error(h, __func__, bone, &s);
    if (b < 0) return 0;
    float x, y;
    bone_point(s, b, along, &x, &y);
    return y;
}

FW_API float FW_CALL fw_skeleton_bone_rotation(FwSkeleton h, const char *bone)
{
    Skel *s;
    int32_t b = bone_or_error(h, __func__, bone, &s);
    if (b < 0) return 0;
    Mat m = mat_mul(&s->place, &s->bones[b].world);
    return atan2f(m.b, m.a) * 180.0f / PI_F;
}

FW_API int32_t FW_CALL fw_skeleton_bone_count(FwSkeleton h)
{
    Skel *s = get(h, __func__);
    return s ? s->nbones : 0;
}

FW_API int32_t FW_CALL fw_skeleton_part_count(FwSkeleton h)
{
    Skel *s = get(h, __func__);
    return s ? s->nparts : 0;
}

/* ============================================================ DragonBones
 * Formato JSON 5.x. Armadura: la primera. Huesos con transform {x, y, skY
 * (giro), scX, scY}; slots = piezas (en orden de dibujo) con las imagenes
 * del primer skin; animaciones en cuadros (frameRate) con translateFrame,
 * rotateFrame, scaleFrame y displayFrame. Sin "tweenEasing" (o null) la
 * llave se mantiene hasta la siguiente; con numero o "curve", se
 * interpola. Avisos en "frame":[{"events":[{"name"}]}] o "event". */

static char g_path[400];

static const char *path(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_path, sizeof g_path, fmt, ap);
    va_end(ap);
    return g_path;
}

static float dnum(FwData d, double def, const char *fmt, ...)
{
    char p[400];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(p, sizeof p, fmt, ap);
    va_end(ap);
    return (float)fw_data_get_number(d, p, def);
}

static Pose read_transform(FwData d, const char *base)
{
    Pose p;
    p.x = dnum(d, 0, "%s.transform.x", base);
    p.y = dnum(d, 0, "%s.transform.y", base);
    char k[400];
    snprintf(k, sizeof k, "%s.transform.skY", base);
    p.rot = fw_data_has(d, k) ? dnum(d, 0, "%s", k) : dnum(d, 0, "%s.transform.skX", base);
    p.sx = dnum(d, 1, "%s.transform.scX", base);
    p.sy = dnum(d, 1, "%s.transform.scY", base);
    return p;
}

typedef struct { char name[96]; float x, y, w, h, fx, fy, fw, fh; } Sub;

static Sub *read_atlas(Skel *s, const char *atlas_path, int32_t *count, FwTexture *tex)
{
    FwData d = fw_data_load(atlas_path);
    if (!d) { fw__set_error("dragonbones: no se pudo leer el atlas '%s'", atlas_path); return NULL; }
    char dir[400], full[800];
    snprintf(dir, sizeof dir, "%s", atlas_path);
    char *a = strrchr(dir, '/'), *b = strrchr(dir, '\\');
    char *cut = a > b ? a : b;
    if (cut) cut[1] = '\0'; else dir[0] = '\0';
    snprintf(full, sizeof full, "%s%s", dir, fw_data_get_text(d, "imagePath", ""));
    *tex = fw_texture_load(full);
    if (!*tex) { fw_data_free(d); fw__set_error("dragonbones: no se pudo cargar '%s'", full); return NULL; }
    s->owned[s->nowned++] = *tex;
    int32_t n = fw_data_count(d, "SubTexture");
    Sub *subs = calloc((size_t)(n ? n : 1), sizeof *subs);
    if (!subs) { fw_data_free(d); return NULL; }
    for (int32_t i = 0; i < n; i++) {
        Sub *u = &subs[i];
        snprintf(u->name, sizeof u->name, "%s", fw_data_get_text(d, path("SubTexture[%d].name", (int)i), ""));
        u->x = dnum(d, 0, "SubTexture[%d].x", (int)i);
        u->y = dnum(d, 0, "SubTexture[%d].y", (int)i);
        u->w = dnum(d, 0, "SubTexture[%d].width", (int)i);
        u->h = dnum(d, 0, "SubTexture[%d].height", (int)i);
        u->fx = dnum(d, 0, "SubTexture[%d].frameX", (int)i);
        u->fy = dnum(d, 0, "SubTexture[%d].frameY", (int)i);
        u->fw = dnum(d, u->w, "SubTexture[%d].frameWidth", (int)i);
        u->fh = dnum(d, u->h, "SubTexture[%d].frameHeight", (int)i);
    }
    fw_data_free(d);
    *count = n;
    return subs;
}

/* Una pista de cuadros: cada cuadro dura "duration" cuadros de animacion */
static void read_frames(FwData d, Anim *a, const char *list, float fps, int32_t kind, int32_t target)
{
    int32_t n = fw_data_count(d, list);
    float t = 0;
    for (int32_t i = 0; i < n; i++) {
        char k[400];
        float va, vb;
        if (kind == T_MOVE) { va = dnum(d, 0, "%s[%d].x", list, (int)i); vb = dnum(d, 0, "%s[%d].y", list, (int)i); }
        else if (kind == T_TURN) { va = dnum(d, 0, "%s[%d].rotate", list, (int)i); vb = 0; }
        else if (kind == T_SCALE) { va = dnum(d, 1, "%s[%d].x", list, (int)i); vb = dnum(d, 1, "%s[%d].y", list, (int)i); }
        else { va = dnum(d, 0, "%s[%d].value", list, (int)i); vb = 0; }
        snprintf(k, sizeof k, "%s[%d].tweenEasing", list, (int)i);
        bool tween = fw_data_type(d, k) == FW_DATA_NUMBER;
        snprintf(k, sizeof k, "%s[%d].curve", list, (int)i);
        if (fw_data_has(d, k)) tween = true;
        add_key(a, kind, target, t, va, vb, kind == T_DISPLAY || !tween);
        t += dnum(d, 1, "%s[%d].duration", list, (int)i) / fps;
    }
}

static bool read_dragonbones(Skel *s, FwData d, const Sub *subs, int32_t nsubs, FwTexture tex)
{
    const char *arm = "armature[0]";
    if (!fw_data_has(d, arm)) { fw__set_error("dragonbones: no hay armadura"); return false; }
    float fps = dnum(d, dnum(d, 24, "frameRate"), "%s.frameRate", arm);
    if (fps <= 0) fps = 24;
    char base[320], k[400];

    for (int32_t i = 0; i < fw_data_count(d, path("%s.bone", arm)); i++) {
        snprintf(base, sizeof base, "%s.bone[%d]", arm, (int)i);
        char name[NAME_LEN], parent[NAME_LEN];
        snprintf(name, sizeof name, "%s", fw_data_get_text(d, path("%s.name", base), ""));
        snprintf(parent, sizeof parent, "%s", fw_data_get_text(d, path("%s.parent", base), ""));
        int32_t p = parent[0] ? find_bone(s, parent) : -1;
        if (add_bone(s, name, p, read_transform(d, base), dnum(d, 0, "%s.length", base)) < 0) return false;
    }
    for (int32_t i = 0; i < fw_data_count(d, path("%s.slot", arm)); i++) {
        snprintf(base, sizeof base, "%s.slot[%d]", arm, (int)i);
        char name[NAME_LEN], parent[NAME_LEN];
        snprintf(name, sizeof name, "%s", fw_data_get_text(d, path("%s.name", base), ""));
        snprintf(parent, sizeof parent, "%s", fw_data_get_text(d, path("%s.parent", base), ""));
        int32_t b = find_bone(s, parent);
        int32_t p = add_part(s, name, b < 0 ? 0 : b);
        if (p < 0) return false;
        s->parts[p].base = (int32_t)dnum(d, 0, "%s.displayIndex", base);
    }
    /* el primer skin: que imagenes tiene cada pieza */
    char skin[100];
    snprintf(skin, sizeof skin, "%s.skin[0].slot", arm);
    for (int32_t i = 0; i < fw_data_count(d, skin); i++) {
        int32_t p = find_part(s, fw_data_get_text(d, path("%s[%d].name", skin, (int)i), ""));
        if (p < 0) continue;
        for (int32_t j = 0; j < fw_data_count(d, path("%s[%d].display", skin, (int)i)); j++) {
            snprintf(base, sizeof base, "%s[%d].display[%d]", skin, (int)i, (int)j);
            const char *img = fw_data_get_text(d, path("%s.path", base), "");
            char name[96];
            snprintf(name, sizeof name, "%s", img[0] ? img : fw_data_get_text(d, path("%s.name", base), ""));
            Display disp;
            memset(&disp, 0, sizeof disp);
            disp.at = read_transform(d, base);
            for (int32_t u = 0; u < nsubs; u++) {
                if (strcmp(subs[u].name, name)) continue;
                disp.tex = tex;
                disp.sx = subs[u].x;
                disp.sy = subs[u].y;
                disp.sw = subs[u].w;
                disp.sh = subs[u].h;
                disp.dx = -subs[u].fx + subs[u].w / 2 - subs[u].fw / 2;   /* imagen recortada */
                disp.dy = -subs[u].fy + subs[u].h / 2 - subs[u].fh / 2;
                break;
            }
            add_display(&s->parts[p], disp);              /* sin imagen: queda vacia (no se dibuja) */
        }
    }
    for (int32_t i = 0; i < fw_data_count(d, path("%s.animation", arm)); i++) {
        char an[100];
        snprintf(an, sizeof an, "%s.animation[%d]", arm, (int)i);
        Anim *a = anim_get(s, fw_data_get_text(d, path("%s.name", an), ""));
        if (!a) continue;
        a->length = dnum(d, 0, "%s.duration", an) / fps;
        a->fixed_length = true;
        for (int32_t j = 0; j < fw_data_count(d, path("%s.bone", an)); j++) {
            snprintf(base, sizeof base, "%s.bone[%d]", an, (int)j);
            int32_t b = find_bone(s, fw_data_get_text(d, path("%s.name", base), ""));
            if (b < 0) continue;
            snprintf(k, sizeof k, "%s.translateFrame", base);
            read_frames(d, a, k, fps, T_MOVE, b);
            snprintf(k, sizeof k, "%s.rotateFrame", base);
            read_frames(d, a, k, fps, T_TURN, b);
            snprintf(k, sizeof k, "%s.scaleFrame", base);
            read_frames(d, a, k, fps, T_SCALE, b);
        }
        for (int32_t j = 0; j < fw_data_count(d, path("%s.slot", an)); j++) {
            snprintf(base, sizeof base, "%s.slot[%d]", an, (int)j);
            int32_t p = find_part(s, fw_data_get_text(d, path("%s.name", base), ""));
            if (p < 0) continue;
            snprintf(k, sizeof k, "%s.displayFrame", base);
            read_frames(d, a, k, fps, T_DISPLAY, p);
        }
        float t = 0;
        for (int32_t j = 0; j < fw_data_count(d, path("%s.frame", an)); j++) {
            snprintf(base, sizeof base, "%s.frame[%d]", an, (int)j);
            for (int32_t e = 0; e < fw_data_count(d, path("%s.events", base)); e++)
                add_event(a, t, fw_data_get_text(d, path("%s.events[%d].name", base, (int)e), ""));
            const char *ev = fw_data_get_text(d, path("%s.event", base), "");
            if (ev[0]) add_event(a, t, ev);
            t += dnum(d, 1, "%s.duration", base) / fps;
        }
    }
    const char *start = fw_data_get_text(d, path("%s.defaultActions[0].gotoAndPlay", arm), "");
    int32_t first = find_anim(s, start);
    if (first < 0 && s->nanims) first = 0;
    if (first >= 0) {
        s->current = first;
        s->loop = true;
    }
    return true;
}

FW_API FwSkeleton FW_CALL fw_skeleton_load_dragonbones(const char *ske_path, const char *atlas_path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!ske_path || !*ske_path) { fw__set_error("fw_skeleton_load_dragonbones: ruta vacia"); return FW_NONE; }
    char atlas[400];
    if (atlas_path && *atlas_path) snprintf(atlas, sizeof atlas, "%s", atlas_path);
    else {
        snprintf(atlas, sizeof atlas, "%s", ske_path);
        char *p = strstr(atlas, "_ske.json");
        if (p) memcpy(p, "_tex", 4);
        else { fw__set_error("fw_skeleton_load_dragonbones: falta el atlas (_tex.json)"); return FW_NONE; }
    }
    FwData d = fw_data_load(ske_path);
    if (!d) { fw__set_error("fw_skeleton_load_dragonbones: no se pudo leer '%s'", ske_path); return FW_NONE; }
    FwSkeleton h = fw_skeleton_create();
    Skel *s = fw__pool_get(&g_pool, h);
    if (!s) { fw_data_free(d); return FW_NONE; }
    int32_t nsubs = 0;
    FwTexture tex = FW_NONE;
    Sub *subs = read_atlas(s, atlas, &nsubs, &tex);
    bool ok = subs && read_dragonbones(s, d, subs, nsubs, tex);
    free(subs);
    fw_data_free(d);
    if (!ok) { fw_skeleton_free(h); return FW_NONE; }
    pose_bones(s);
    return h;
}
