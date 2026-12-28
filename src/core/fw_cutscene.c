/* fw_cutscene.c - Cinematicas en texto (fw_cutscene.h).
 * Los pasos se leen una vez. Al reproducir, un cursor arranca pasos hasta
 * encontrar uno que bloquea (wait, camera con tiempo, text, fade,
 * wait_signal, wait_input); los efectos que duran (camara, subtitulo,
 * fundido, franjas) son estado con comienzo y duracion, el ultimo pisa. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ST_CAMERA, ST_WAIT, ST_TEXT, ST_SHAKE, ST_FLASH, ST_FADE_OUT, ST_FADE_IN, ST_BARS,
       ST_EVENT, ST_WAIT_SIGNAL, ST_WAIT_INPUT };

typedef struct {
    int32_t kind;
    float   v[6];
    int32_t nv;
    char   *text;              /* text, event, wait_signal */
    bool    together;          /* & adelante: no espera ni hace esperar */
} Step;

typedef struct { float from, to, t0, dur; } Tween;

#define MAX_EVENTS 32

typedef struct {
    Step   *steps;
    int32_t count;
    /* reproduccion */
    bool    playing, finished;
    int32_t next;
    float   time;
    float   block_until;       /* < 0: espera senal o entrada */
    int32_t waiting;           /* paso que espera senal/entrada; -1 ninguno */
    bool    camera_on;
    float   cam_from[3], cam_to[3], cam_t0, cam_dur;
    char   *text;
    float   text_t0, text_dur;
    Tween   fade, bars;
    FwColor fade_color;
    FwFont  font;
    char   *events[MAX_EVENTS];
    int32_t ev_head, ev_count;
    char    event_out[256];
    char    signal[64];
} Cut;

static FwPool g_pool;

static void clear_events(Cut *c)
{
    for (int i = 0; i < c->ev_count; i++) free(c->events[(c->ev_head + i) % MAX_EVENTS]);
    c->ev_head = c->ev_count = 0;
}

static void destroy(void *item)
{
    Cut *c = item;
    for (int32_t i = 0; i < c->count; i++) free(c->steps[i].text);
    free(c->steps);
    free(c->text);
    clear_events(c);
    free(c);
}

static void update_one(Cut *c, float dt);

static bool cs_init(void) { fw__pool_init(&g_pool); return true; }
static void cs_shutdown(void) { fw__pool_clear(&g_pool, destroy); }
static void advance(void *item, void *ud)
{
    Cut *c = item;
    if (c->playing) update_one(c, *(float *)ud);
}

static void cs_begin_frame(void)
{
    float dt = fw_delta_unscaled();
    fw__pool_each(&g_pool, advance, &dt);
}
static void cs_debug_text(char *out, size_t size) { snprintf(out, size, "cinematicas: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__cutscene_subsystem = {
    .name = "cutscene",
    .init = cs_init,
    .shutdown = cs_shutdown,
    .begin_frame = cs_begin_frame,
    .debug_text = cs_debug_text,
};

static Cut *get(FwCutscene h, const char *fn)
{
    Cut *c = fw__pool_get(&g_pool, h);
    if (!c) fw__set_error("%s: cinematica invalida (%u)", fn, (unsigned)h);
    return c;
}

/* ---- Lectura del texto ---- */

static char *dup_range(const char *a, size_t n)
{
    char *s = malloc(n + 1);
    if (s) { memcpy(s, a, n); s[n] = 0; }
    return s;
}

static const char *skip_spaces(const char *p) { while (*p == ' ' || *p == '\t') p++; return p; }

/* Lee hasta 6 numeros; devuelve cuantos */
static int32_t numbers(const char *p, float *out)
{
    int32_t n = 0;
    while (n < 6) {
        p = skip_spaces(p);
        if (!*p) break;
        char *end;
        double v = strtod(p, &end);
        if (end == p) return -1;
        out[n++] = (float)v;
        p = end;
    }
    return *skip_spaces(p) ? -1 : n;
}

static bool parse_line(const char *line, Step *s, char *err, size_t errsize)
{
    memset(s, 0, sizeof *s);
    const char *p = skip_spaces(line);
    if (*p == '&') { s->together = true; p = skip_spaces(p + 1); }
    const char *w = p;
    while (*p && *p != ' ' && *p != '\t') p++;
    size_t wl = (size_t)(p - w);
    char word[24];
    if (wl == 0 || wl >= sizeof word) { snprintf(err, errsize, "falta el paso"); return false; }
    memcpy(word, w, wl);
    word[wl] = 0;
    p = skip_spaces(p);
    static const struct { const char *name; int32_t kind, min, max; } K[] = {
        { "camera", ST_CAMERA, 2, 4 }, { "wait", ST_WAIT, 1, 1 }, { "shake", ST_SHAKE, 2, 2 },
        { "flash", ST_FLASH, 5, 5 }, { "fade_out", ST_FADE_OUT, 1, 4 }, { "fade_in", ST_FADE_IN, 1, 4 },
        { "wait_input", ST_WAIT_INPUT, 0, 0 },
    };
    for (size_t i = 0; i < sizeof K / sizeof K[0]; i++) {
        if (strcmp(word, K[i].name) != 0) continue;
        s->kind = K[i].kind;
        s->nv = numbers(p, s->v);
        if (s->nv < K[i].min || s->nv > K[i].max) {
            snprintf(err, errsize, "'%s' lleva de %d a %d numeros", word, (int)K[i].min, (int)K[i].max);
            return false;
        }
        return true;
    }
    if (strcmp(word, "text") == 0) {
        s->kind = ST_TEXT;
        if (*p != '"') { snprintf(err, errsize, "text: el texto va entre comillas"); return false; }
        const char *close = strchr(p + 1, '"');
        if (!close) { snprintf(err, errsize, "text: falta cerrar las comillas"); return false; }
        s->text = dup_range(p + 1, (size_t)(close - p - 1));
        s->nv = numbers(close + 1, s->v);
        if (s->nv < 0 || s->nv > 1) { snprintf(err, errsize, "text: despues del texto, solo los segundos"); return false; }
        return s->text != NULL;
    }
    if (strcmp(word, "bars") == 0) {
        s->kind = ST_BARS;
        bool on = strncmp(p, "on", 2) == 0, off = strncmp(p, "off", 3) == 0;
        if (!on && !off) { snprintf(err, errsize, "bars: on u off"); return false; }
        s->nv = numbers(p + (on ? 2 : 3), s->v + 1);
        if (s->nv < 0 || s->nv > 1) { snprintf(err, errsize, "bars: on|off [segundos]"); return false; }
        s->v[0] = on ? 1.0f : 0.0f;
        if (s->nv == 0) s->v[1] = 0.4f;
        return true;
    }
    if (strcmp(word, "event") == 0 || strcmp(word, "wait_signal") == 0) {
        s->kind = word[0] == 'e' ? ST_EVENT : ST_WAIT_SIGNAL;
        size_t n = strlen(p);
        while (n && (p[n - 1] == ' ' || p[n - 1] == '\t')) n--;
        if (n == 0) { snprintf(err, errsize, "%s: falta el nombre", word); return false; }
        if (n > 200) { snprintf(err, errsize, "%s: muy largo", word); return false; }
        s->text = dup_range(p, n);
        return s->text != NULL;
    }
    snprintf(err, errsize, "no se que es '%s'", word);
    return false;
}

FW_API FwCutscene FW_CALL fw_cutscene_create(const char *script)
{
    FW_CHECK_INIT(FW_NONE);
    if (!script) { fw__set_error("fw_cutscene_create: texto vacio"); return FW_NONE; }
    Cut *c = calloc(1, sizeof *c);
    if (!c) { fw__set_error("fw_cutscene_create: sin memoria"); return FW_NONE; }
    c->waiting = -1;
    int32_t cap = 0, line_no = 0;
    const char *p = script;
    while (*p) {
        const char *end = strchr(p, '\n');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        line_no++;
        char line[512];
        if (len >= sizeof line) { fw__set_error("fw_cutscene_create: linea %d muy larga", (int)line_no); destroy(c); return FW_NONE; }
        memcpy(line, p, len);
        line[len] = 0;
        if (len && line[len - 1] == '\r') line[len - 1] = 0;
        p = end ? end + 1 : p + len;
        const char *t = skip_spaces(line);
        if (!*t || *t == '#') continue;
        char *hash = NULL;                                   /* comentario al final (fuera de comillas) */
        bool quoted = false;
        for (char *q = line; *q; q++) { if (*q == '"') quoted = !quoted; if (*q == '#' && !quoted) { hash = q; break; } }
        if (hash) *hash = 0;
        if (c->count == cap) {
            cap = cap ? cap * 2 : 16;
            Step *grown = realloc(c->steps, (size_t)cap * sizeof *grown);
            if (!grown) { fw__set_error("fw_cutscene_create: sin memoria"); destroy(c); return FW_NONE; }
            c->steps = grown;
        }
        char err[160];
        if (!parse_line(line, &c->steps[c->count], err, sizeof err)) {
            fw__set_error("fw_cutscene_create: linea %d: %s", (int)line_no, err);
            destroy(c);
            return FW_NONE;
        }
        c->count++;
    }
    FwCutscene h = fw__pool_add(&g_pool, c);
    if (!h) { destroy(c); fw__set_error("fw_cutscene_create: sin memoria"); }
    return h;
}

FW_API FwCutscene FW_CALL fw_cutscene_load(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    size_t size = 0;
    char *data = path ? fw__file_load(path, &size) : NULL;
    if (!data) { fw__set_error("fw_cutscene_load: no se pudo leer '%s'", path ? path : ""); return FW_NONE; }
    char *text = malloc(size + 1);
    FwCutscene h = FW_NONE;
    if (text) {
        memcpy(text, data, size);
        text[size] = 0;
        h = fw_cutscene_create(text);
        free(text);
    }
    fw__file_free(data);
    return h;
}

FW_API void FW_CALL fw_cutscene_free(FwCutscene h)
{
    FW_CHECK_INIT_VOID();
    Cut *c = fw__pool_remove(&g_pool, h);
    if (c) destroy(c);
}

/* ---- Reproduccion ---- */

static float smooth(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
static float tween_value(const Tween *tw, float now)
{
    if (tw->dur <= 0) return tw->to;
    return tw->from + (tw->to - tw->from) * smooth((now - tw->t0) / tw->dur);
}

static void push_event(Cut *c, const char *text)
{
    if (c->ev_count == MAX_EVENTS) return;
    size_t n = strlen(text);
    char *copy = dup_range(text, n);
    if (!copy) return;
    c->events[(c->ev_head + c->ev_count++) % MAX_EVENTS] = copy;
}

static float text_seconds(const Step *s, const char *shown)
{
    if (s->nv >= 1) return s->v[0];
    return 1.5f + 0.06f * (float)fw_utf8_length(shown);         /* lo que tarda en leerse */
}

/* Arranca un paso; devuelve hasta cuando bloquea (o -1: senal/entrada; 0: no bloquea) */
static float start_step(Cut *c, int32_t index, bool instant)
{
    Step *s = &c->steps[index];
    float now = c->time;
    float until = 0;
    switch (s->kind) {
    case ST_CAMERA: {
        if (!c->camera_on) {
            c->cam_to[0] = fw_camera_x(); c->cam_to[1] = fw_camera_y(); c->cam_to[2] = fw_camera_zoom();
        }
        float cur[3];
        for (int i = 0; i < 3; i++) {
            float k = c->cam_dur > 0 ? smooth((now - c->cam_t0) / c->cam_dur) : 1;
            cur[i] = c->camera_on ? c->cam_from[i] + (c->cam_to[i] - c->cam_from[i]) * k : c->cam_to[i];
        }
        memcpy(c->cam_from, cur, sizeof cur);
        c->cam_to[0] = s->v[0];
        c->cam_to[1] = s->v[1];
        c->cam_to[2] = s->nv >= 3 ? s->v[2] : cur[2];
        c->cam_t0 = now;
        c->cam_dur = instant ? 0 : (s->nv >= 4 ? s->v[3] : 0);
        c->camera_on = true;
        until = now + c->cam_dur;
        break;
    }
    case ST_WAIT: until = now + (instant ? 0 : s->v[0]); break;
    case ST_TEXT: {
        free(c->text);
        c->text = NULL;
        if (instant) break;
        const char *shown = s->text[0] == '@' ? fw_tr(s->text + 1) : s->text;
        c->text = dup_range(shown, strlen(shown));
        c->text_t0 = now;
        c->text_dur = text_seconds(s, shown);
        until = now + c->text_dur;
        break;
    }
    case ST_SHAKE: if (!instant) fw_camera_shake(s->v[0], s->v[1]); break;
    case ST_FLASH:
        if (!instant) fw_post_flash(fw_rgba((int)s->v[0], (int)s->v[1], (int)s->v[2], (int)s->v[3]), s->v[4]);
        break;
    case ST_FADE_OUT:
    case ST_FADE_IN:
        c->fade.from = tween_value(&c->fade, now);
        c->fade.to = s->kind == ST_FADE_OUT ? 1.0f : 0.0f;
        c->fade.t0 = now;
        c->fade.dur = instant ? 0 : s->v[0];
        if (s->nv >= 4) c->fade_color = fw_rgb((int)s->v[1], (int)s->v[2], (int)s->v[3]);
        else if (s->kind == ST_FADE_OUT) c->fade_color = FW_BLACK;
        until = now + c->fade.dur;
        break;
    case ST_BARS:
        c->bars.from = tween_value(&c->bars, now);
        c->bars.to = s->v[0];
        c->bars.t0 = now;
        c->bars.dur = instant ? 0 : s->v[1];
        break;                                                  /* no bloquea */
    case ST_EVENT: push_event(c, s->text); break;
    case ST_WAIT_SIGNAL:
        if (instant) break;
        if (strcmp(c->signal, s->text) == 0) { c->signal[0] = 0; break; }   /* ya habia llegado */
        until = -1;
        break;
    case ST_WAIT_INPUT: until = instant ? 0 : -1; break;
    default: break;
    }
    return until;
}

static bool input_pressed(void)
{
    return fw_was_key_pressed(FW_KEY_SPACE) || fw_was_key_pressed(FW_KEY_ENTER) ||
           fw_was_mouse_pressed(FW_MOUSE_LEFT);
}

/* Arranca un paso y junta lo que hace esperar */
static void begin(Cut *c, int32_t index)
{
    float until = start_step(c, index, false);
    if (until < 0) { if (c->waiting < 0) c->waiting = index; }
    else if (until > c->block_until) c->block_until = until;
}

static void update_one(Cut *c, float dt)
{
    c->time += dt;
    for (int guard = 0; guard < 10000; guard++) {
        /* & adelante: arranca ya, junto con el anterior (aunque este espere) */
        if (c->next > 0 && c->next < c->count && c->steps[c->next].together) {
            begin(c, c->next++);
            continue;
        }
        if (c->waiting >= 0) {
            Step *s = &c->steps[c->waiting];
            bool done = s->kind == ST_WAIT_INPUT ? input_pressed()
                                                 : strcmp(c->signal, s->text) == 0;
            if (!done) return;
            if (s->kind == ST_WAIT_SIGNAL) c->signal[0] = 0;
            c->waiting = -1;
        }
        if (c->time < c->block_until) return;
        if (c->next >= c->count) {
            bool effects = (c->text && c->time < c->text_t0 + c->text_dur);
            if (!effects) { c->playing = false; c->finished = true; }
            return;
        }
        begin(c, c->next++);
    }
}

FW_API void FW_CALL fw_cutscene_play(FwCutscene h)
{
    FW_CHECK_INIT_VOID();
    Cut *c = get(h, __func__);
    if (!c) return;
    free(c->text);
    c->text = NULL;
    clear_events(c);
    c->playing = true;
    c->finished = false;
    c->next = 0;
    c->time = 0;
    c->block_until = 0;
    c->waiting = -1;
    c->camera_on = false;
    c->cam_dur = 0;
    memset(&c->fade, 0, sizeof c->fade);
    memset(&c->bars, 0, sizeof c->bars);
    c->fade_color = FW_BLACK;
    c->signal[0] = 0;
    update_one(c, 0);                                         /* lo instantaneo del principio, ya */
}

FW_API void FW_CALL fw_cutscene_stop(FwCutscene h)
{
    FW_CHECK_INIT_VOID();
    Cut *c = get(h, __func__);
    if (!c) return;
    c->playing = false;
    c->camera_on = false;
    free(c->text);
    c->text = NULL;
}

FW_API void FW_CALL fw_cutscene_skip(FwCutscene h)
{
    FW_CHECK_INIT_VOID();
    Cut *c = get(h, __func__);
    if (!c || !c->playing) return;
    while (c->next < c->count) start_step(c, c->next++, true);
    c->waiting = -1;
    c->block_until = 0;
    free(c->text);
    c->text = NULL;
    c->fade.dur = 0;
    c->bars.dur = 0;
    c->cam_dur = 0;
    if (c->camera_on) fw_camera_set(c->cam_to[0], c->cam_to[1], c->cam_to[2], 0);
    c->playing = false;
    c->finished = true;
}

FW_API FwBool FW_CALL fw_cutscene_playing(FwCutscene h) { FW_CHECK_INIT(FW_FALSE); Cut *c = get(h, __func__); return c && c->playing; }
FW_API FwBool FW_CALL fw_cutscene_finished(FwCutscene h) { FW_CHECK_INIT(FW_FALSE); Cut *c = get(h, __func__); return c && c->finished; }
FW_API int32_t FW_CALL fw_cutscene_step(FwCutscene h)
{
    FW_CHECK_INIT(0);
    Cut *c = get(h, __func__);
    if (!c) return 0;
    return c->next > 0 ? c->next - 1 : 0;
}
FW_API int32_t FW_CALL fw_cutscene_step_count(FwCutscene h) { FW_CHECK_INIT(0); Cut *c = get(h, __func__); return c ? c->count : 0; }
FW_API float FW_CALL fw_cutscene_time(FwCutscene h) { FW_CHECK_INIT(0); Cut *c = get(h, __func__); return c ? c->time : 0; }

FW_API void FW_CALL fw_cutscene_signal(FwCutscene h, const char *name)
{
    FW_CHECK_INIT_VOID();
    Cut *c = get(h, __func__);
    if (c) snprintf(c->signal, sizeof c->signal, "%s", name ? name : "");
}

FW_API const char *FW_CALL fw_cutscene_event(FwCutscene h)
{
    FW_CHECK_INIT("");
    Cut *c = get(h, __func__);
    if (!c || c->ev_count == 0) return "";
    char *e = c->events[c->ev_head];
    c->ev_head = (c->ev_head + 1) % MAX_EVENTS;
    c->ev_count--;
    snprintf(c->event_out, sizeof c->event_out, "%s", e);
    free(e);
    return c->event_out;
}

FW_API FwBool FW_CALL fw_cutscene_camera(FwCutscene h)
{
    FW_CHECK_INIT(FW_FALSE);
    Cut *c = get(h, __func__);
    if (!c || !c->playing || !c->camera_on) return FW_FALSE;
    float k = c->cam_dur > 0 ? smooth((c->time - c->cam_t0) / c->cam_dur) : 1;
    float v[3];
    for (int i = 0; i < 3; i++) v[i] = c->cam_from[i] + (c->cam_to[i] - c->cam_from[i]) * k;
    fw_camera_set(v[0], v[1], v[2], 0);
    return FW_TRUE;
}

FW_API void FW_CALL fw_cutscene_set_font(FwCutscene h, FwFont font)
{
    FW_CHECK_INIT_VOID();
    Cut *c = get(h, __func__);
    if (c) c->font = font;
}

FW_API const char *FW_CALL fw_cutscene_text(FwCutscene h)
{
    FW_CHECK_INIT("");
    Cut *c = get(h, __func__);
    if (!c || !c->playing || !c->text || c->time >= c->text_t0 + c->text_dur) return "";
    return c->text;
}

FW_API void FW_CALL fw_cutscene_draw(FwCutscene h)
{
    FW_CHECK_INIT_VOID();
    Cut *c = get(h, __func__);
    if (!c || !c->playing) return;
    float w = (float)fw_screen_width(), hgt = (float)fw_screen_height();
    float fade = tween_value(&c->fade, c->time);
    if (fade > 0.001f) {
        FwColor col = c->fade_color;
        int a = (int)(fade * 255 + 0.5f);
        fw_fill_rect(0, 0, w, hgt, fw_rgba(col >> 24 & 255, col >> 16 & 255, col >> 8 & 255, a));
    }
    float bars = tween_value(&c->bars, c->time);
    float bar_h = floorf(hgt * 0.12f * bars);
    if (bar_h > 0) {
        fw_fill_rect(0, 0, w, bar_h, FW_BLACK);
        fw_fill_rect(0, hgt - bar_h, w, bar_h, FW_BLACK);
    }
    const char *text = fw_cutscene_text(h);
    if (!*text) return;
    float age = c->time - c->text_t0, left = c->text_t0 + c->text_dur - c->time;
    float alpha = fminf(1, fminf(age / 0.25f, left / 0.25f));
    int a = (int)(fmaxf(0, alpha) * 255);
    float tw = (float)fw_text_width(c->font, text), th = (float)fw_text_height(c->font);
    float x = floorf((w - tw) / 2);
    float y = bar_h > th ? floorf(hgt - bar_h + (bar_h - th) / 2) : floorf(hgt - th * 2.5f);
    fw_draw_text(c->font, text, x + 1, y + 1, fw_rgba(0, 0, 0, a));
    fw_draw_text(c->font, text, x, y, fw_rgba(235, 225, 210, a));
}
