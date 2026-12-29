/* fw_backend_null.c - Implementacion vacia de todos los contratos. */
#include "fw_backend_null.h"
#include "core/fw_internal.h"
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#else
#  include <time.h>
#endif

#define QUEUE_SIZE 256

typedef struct NullState {
    FwNullStats stats;
    uint8_t     voice_gen[16];
    FwEvent     queue[QUEUE_SIZE];
    int32_t     head, count;
} NullState;

typedef struct NullTexture { int32_t w, h; } NullTexture;

#define S ((NullState *)self)

/* ---- Plataforma ---------------------------------------------------------- */
static FwBool p_open(void *self, const char *title, int32_t w, int32_t h, uint32_t flags)
{
    (void)title; (void)flags;
    S->stats.width = w; S->stats.height = h;
    return FW_TRUE;
}
static void   p_close(void *self) { (void)self; }
static FwBool p_poll(void *self, FwEvent *out)
{
    if (S->count == 0) return FW_FALSE;
    *out = S->queue[S->head];
    S->head = (S->head + 1) % QUEUE_SIZE;
    S->count--;
    return FW_TRUE;
}
static void p_set_title(void *self, const char *t) { (void)self; (void)t; }
static void p_set_size(void *self, int32_t w, int32_t h) { S->stats.width = w; S->stats.height = h; }
static void p_get_size(void *self, int32_t *w, int32_t *h) { *w = S->stats.width; *h = S->stats.height; }
static void p_fullscreen(void *self, FwBool on) { (void)self; (void)on; }
static void p_cursor(void *self, FwBool on) { (void)self; (void)on; }
static void p_text_input(void *self, FwBool on) { (void)self; (void)on; }
static void p_rumble(void *self, int32_t pad, float s, int32_t ms) { (void)self; (void)pad; (void)s; (void)ms; }

static uint64_t p_ticks_ns(void *self)
{
    (void)self;
#ifdef _WIN32
    static LARGE_INTEGER freq;
    LARGE_INTEGER c;
    if (!freq.QuadPart) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&c);
    return (uint64_t)((double)c.QuadPart * 1e9 / (double)freq.QuadPart);
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
#endif
}

static void p_delay_ns(void *self, uint64_t ns)
{
#ifdef _WIN32
    /* Sleep() de Windows tiene saltos de ~15 ms: se usa un timer de alta
     * resolucion para casi todo el tramo y se espera activamente el resto. */
    const uint64_t spin_ns = 1000000ull;
    uint64_t end = p_ticks_ns(self) + ns;
    if (ns > spin_ns) {
        HANDLE t = CreateWaitableTimerExW(NULL, NULL, 0x00000002 /* HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
        if (t) {
            LARGE_INTEGER due;
            due.QuadPart = -(LONGLONG)((ns - spin_ns) / 100ull);   /* relativo, en 100 ns */
            if (SetWaitableTimer(t, &due, 0, NULL, NULL, FALSE))
                WaitForSingleObject(t, INFINITE);
            CloseHandle(t);
        }
    }
    while (p_ticks_ns(self) < end)
        YieldProcessor();
#else
    (void)self;
    struct timespec ts = { (time_t)(ns / 1000000000ull), (long)(ns % 1000000000ull) };
    nanosleep(&ts, NULL);
#endif
}

static void *p_load_file(void *self, const char *path, size_t *size)
{
    (void)self;
    FILE *f = fopen(path, "rb");
    if (!f) { fw__set_error("No se pudo abrir '%s'", path); return NULL; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    void *data = n > 0 ? malloc((size_t)n) : NULL;
    if (!data || fread(data, 1, (size_t)n, f) != (size_t)n) {
        free(data);
        fclose(f);
        fw__set_error("No se pudo leer '%s'", path);
        return NULL;
    }
    fclose(f);
    *size = (size_t)n;
    return data;
}
static void   p_free_file(void *self, void *data) { (void)self; free(data); }
static FwBool p_set_icon(void *self, const void *img, int32_t size) { (void)self; (void)img; (void)size; return FW_TRUE; }

static FwBool p_save_file(void *self, const char *path, const void *data, size_t size)
{
    (void)self;
    char tmp[1024];                                   /* .tmp + renombrar, como el de SDL */
    if (snprintf(tmp, sizeof tmp, "%s.tmp", path) >= (int)sizeof tmp) { fw__set_error("Ruta muy larga: '%s'", path); return FW_FALSE; }
    FILE *f = fopen(tmp, "wb");
    if (!f) { fw__set_error("No se pudo escribir '%s'", path); return FW_FALSE; }
    bool ok = fwrite(data, 1, size, f) == size;
    ok = (fclose(f) == 0) && ok;
    if (ok) { remove(path); ok = rename(tmp, path) == 0; }    /* (en Windows rename no pisa) */
    if (!ok) { remove(tmp); fw__set_error("No se pudo escribir '%s'", path); }
    return ok;
}

static FwBool p_file_exists(void *self, const char *path)
{
    (void)self;
    FILE *f = fopen(path, "rb");
    if (f) fclose(f);
    return f != NULL;
}

/* El backend null usa la carpeta actual para todo (tests reproducibles). */
static FwBool p_base_path(void *self, char *out, size_t cap) { (void)self; snprintf(out, cap, "./"); return FW_TRUE; }
static FwBool p_pref_path(void *self, const char *org, const char *app, char *out, size_t cap)
{
    (void)self; (void)org; (void)app;
    snprintf(out, cap, "./");
    return FW_TRUE;
}

static FwBool p_remove_file(void *self, const char *path)
{
    (void)self;
    if (remove(path) == 0) return FW_TRUE;
    fw__set_error("No se pudo borrar '%s'", path);
    return FW_FALSE;
}

/* Siempre la misma fecha: los tests no dependen del reloj */
static FwBool p_wall_clock(void *self, int32_t out[6])
{
    (void)self;
    const int32_t fija[6] = { 2026, 1, 2, 3, 4, 5 };
    memcpy(out, fija, sizeof fija);
    return FW_TRUE;
}

static FwBool p_read_range(void *self, const char *path, uint64_t offset, void *out, size_t size)
{
    (void)self;
    FILE *f = fopen(path, "rb");
    if (!f) { fw__set_error("No se pudo abrir '%s'", path); return FW_FALSE; }
#ifdef _WIN32
    bool ok = _fseeki64(f, (long long)offset, SEEK_SET) == 0;
#else
    bool ok = fseeko(f, (off_t)offset, SEEK_SET) == 0;
#endif
    ok = ok && fread(out, 1, size, f) == size;
    fclose(f);
    if (!ok) fw__set_error("No se pudo leer '%s'", path);
    return ok;
}

static FwBool p_list_dir(void *self, const char *dir,
                         void (*cb)(void *ud, const char *name, FwBool is_dir), void *ud)
{
    (void)self;
    DIR *d = opendir(dir);
    if (!d) { fw__set_error("No se pudo leer la carpeta '%s'", dir); return FW_FALSE; }
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char full[1024];
        snprintf(full, sizeof full, "%s/%s", dir, e->d_name);
        struct stat st;
        cb(ud, e->d_name, stat(full, &st) == 0 && S_ISDIR(st.st_mode));
    }
    closedir(d);
    return FW_TRUE;
}

/* Una plataforma de mentira: anota lo que le avisan */
static void p_achievement(void *self, const char *id)
{
    snprintf(S->stats.last_achievement, sizeof S->stats.last_achievement, "%s", id);
    S->stats.achievements++;
}
static void p_stat_store(void *self, const char *name, double value) { (void)name; S->stats.last_stat = value; S->stats.stat_stores++; }

static FwBool p_dir_exists(void *self, const char *path)
{
    (void)self;
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

/* Voz de mentira: guarda lo ultimo que se dijo; hay dos voces */
static FwBool v_open(void *self) { (void)self; return FW_TRUE; }
static void v_close(void *self) { (void)self; }
static FwBool v_say(void *self, const char *text, FwBool interrupt)
{
    S->stats.speech_count++;
    S->stats.speech_interrupted = interrupt != 0;
    snprintf(S->stats.speech_last, sizeof S->stats.speech_last, "%s", text ? text : "");
    return FW_TRUE;
}
static void v_stop(void *self) { S->stats.speech_last[0] = 0; }
static FwBool v_speaking(void *self) { return S->stats.speech_last[0] != 0; }
static void v_rate(void *self, int32_t r) { S->stats.speech_rate = r; }
static void v_volume(void *self, int32_t v) { S->stats.speech_volume = v; }
static int32_t v_count(void *self) { (void)self; return 2; }
static const char *v_name(void *self, int32_t i) { (void)self; return i == 0 ? "Voz de prueba (ingles)" : i == 1 ? "Voz de prueba (castellano)" : ""; }
static const char *v_lang(void *self, int32_t i) { (void)self; return i == 0 ? "en" : i == 1 ? "es" : ""; }
static FwBool v_set_voice(void *self, int32_t i) { if (i < 0 || i > 1) return FW_FALSE; S->stats.speech_voice = i; return FW_TRUE; }
static const FwSpeechApi k_speech = {
    v_open, v_close, v_say, v_stop, v_speaking, v_rate, v_volume, v_count, v_name, v_lang, v_set_voice
};

#ifdef _WIN32
#include <direct.h>
#define MAKE_ONE(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MAKE_ONE(p) mkdir(p, 0755)
#endif
static FwBool p_make_dir(void *self, const char *path)
{
    (void)self;
    char buf[1024];
    snprintf(buf, sizeof buf, "%s", path);
    for (char *p = buf + 1; *p; p++) {                 /* las de arriba primero */
        if (*p != '/' && *p != '\\') continue;
        char c = *p;
        *p = 0;
        MAKE_ONE(buf);
        *p = c;
    }
    MAKE_ONE(buf);
    return FW_TRUE;
}

static int32_t g_pad_type;
void fw_backend_null_set_pad_type(int32_t type) { g_pad_type = type; }
static int32_t p_pad_type(void *self, int32_t pad) { (void)self; (void)pad; return g_pad_type; }

static const FwPlatformApi k_platform = {
    p_open, p_close, p_poll, p_set_title, p_set_size, p_get_size,
    p_fullscreen, p_cursor, p_text_input, p_rumble, p_ticks_ns, p_delay_ns,
    p_load_file, p_free_file, p_set_icon, p_save_file, p_file_exists, p_base_path, p_pref_path,
    NULL,   /* sin idioma del sistema */
    p_remove_file, p_wall_clock, p_read_range, p_list_dir,
    p_achievement, p_stat_store, p_dir_exists, p_pad_type, p_make_dir,
    NULL
};

/* ---- Render -------------------------------------------------------------- */
static FwBool r_begin(void *self)   { S->stats.frames_begun++; S->stats.text_runs[0] = '\0'; return FW_TRUE; }
static void   r_present(void *self) { S->stats.frames_presented++; }
static void   r_clear(void *self, FwColor c) { S->stats.clears++; S->stats.last_clear = c; }
static void   r_logical(void *self, int32_t w, int32_t h, int32_t m) { (void)self; (void)w; (void)h; (void)m; }
static void   r_blend(void *self, int32_t m) { (void)self; (void)m; }
static void   r_clip(void *self, int32_t x, int32_t y, int32_t w, int32_t h, FwBool on) { (void)self; (void)x; (void)y; (void)w; (void)h; (void)on; }
static void   r_lines(void *self, const float *xy, int32_t n, FwColor c) { (void)xy; (void)n; (void)c; S->stats.draw_calls++; }
static void   r_points(void *self, const float *xy, int32_t n, FwColor c) { (void)xy; (void)n; (void)c; S->stats.draw_calls++; }
static void   r_fill_rect(void *self, float x, float y, float w, float h, FwColor c) { (void)x; (void)y; (void)w; (void)h; (void)c; S->stats.draw_calls++; }
static void   r_triangles(void *self, const float *xy, int32_t n, FwColor c) { (void)xy; (void)n; (void)c; S->stats.draw_calls++; }

/* Sin decodificar: si es PNG lee el tamano real del encabezado (util en tests). */
static void *r_tex_load(void *self, const void *data, int32_t size, int32_t *w, int32_t *h)
{
    (void)self;
    const unsigned char *p = data;
    NullTexture *t = malloc(sizeof *t);
    if (!t) return NULL;
    t->w = t->h = 1;
    if (size >= 24 && memcmp(p, "\x89PNG", 4) == 0) {
        t->w = (p[16] << 24) | (p[17] << 16) | (p[18] << 8) | p[19];
        t->h = (p[20] << 24) | (p[21] << 16) | (p[22] << 8) | p[23];
    }
    *w = t->w; *h = t->h;
    return t;
}
static void *r_tex_create(void *self, int32_t w, int32_t h)
{
    (void)self;
    NullTexture *t = malloc(sizeof *t);
    if (t) { t->w = w; t->h = h; }
    return t;
}
static void r_tex_free(void *self, void *tex) { (void)self; free(tex); }
static void r_tex_filter(void *self, void *tex, int32_t f) { (void)self; (void)tex; (void)f; }
static void r_tex_draw(void *self, void *tex, const float src[4], const float dst[4],
                       float ox, float oy, float a, int32_t flip, FwColor tint)
{
    (void)ox; (void)oy; (void)a;
    S->stats.draw_calls++;
    S->stats.last_tint = tint;
    for (int i = 0; i < 4; i++) { S->stats.last_src[i] = src[i]; S->stats.last_dst[i] = dst[i]; }
    S->stats.last_flip = flip;
    if (S->stats.tex_log_n < 64) S->stats.tex_log[S->stats.tex_log_n++] = ((NullTexture *)tex)->w;
}
static void r_target(void *self, void *tex) { S->stats.last_target = tex; S->stats.target_switches++; }
static void r_debug_text(void *self, const char *t, float x, float y, FwColor c) { (void)t; (void)x; (void)y; (void)c; S->stats.draw_calls++; }

static void   r_output_size(void *self, int32_t *w, int32_t *h) { *w = S->stats.width; *h = S->stats.height; }
static FwBool r_screenshot(void *self, const char *path) { (void)self; (void)path; return FW_FALSE; }

static void *r_tex_pixels(void *self, int32_t w, int32_t h, const uint32_t *rgba)
{
    (void)rgba;
    return r_tex_create(self, w, h);
}
static void r_tex_blend(void *self, void *tex, int32_t mode) { (void)tex; S->stats.last_tex_blend = mode; }
/* Sin GPU: la "pantalla" es toda del color del ultimo clear. Las imagenes
 * van en un formato crudo propio ("FWRAWIMG", u32 ancho, u32 alto, pixeles). */
static uint32_t *r_read_pixels(void *self, int32_t *w, int32_t *h)
{
    *w = S->stats.width > 0 ? S->stats.width : 1;
    *h = S->stats.height > 0 ? S->stats.height : 1;
    uint32_t *out = malloc((size_t)*w * (size_t)*h * 4);
    if (out) for (int32_t i = 0; i < *w * *h; i++) out[i] = S->stats.last_clear;
    return out;
}

static uint32_t *r_image_decode(void *self, const void *data, int32_t size, int32_t *w, int32_t *h)
{
    (void)self;
    const uint8_t *p = data;
    if (size < 16 || memcmp(p, "FWRAWIMG", 8) != 0) { fw__set_error("null: solo imagenes crudas"); return NULL; }
    memcpy(w, p + 8, 4);
    memcpy(h, p + 12, 4);
    if (*w <= 0 || *h <= 0 || (int64_t)*w * *h * 4 + 16 > size) { fw__set_error("null: imagen rota"); return NULL; }
    uint32_t *out = malloc((size_t)*w * (size_t)*h * 4);
    if (out) memcpy(out, p + 16, (size_t)*w * (size_t)*h * 4);
    return out;
}

static FwBool r_image_save(void *self, const char *path, const uint32_t *rgba, int32_t w, int32_t h)
{
    (void)self;
    FILE *f = fopen(path, "wb");
    if (!f) { fw__set_error("null: no se pudo escribir '%s'", path); return FW_FALSE; }
    fwrite("FWRAWIMG", 1, 8, f);
    fwrite(&w, 4, 1, f);
    fwrite(&h, 4, 1, f);
    fwrite(rgba, 4, (size_t)w * (size_t)h, f);
    fclose(f);
    return FW_TRUE;
}

static void r_tex_update(void *self, void *tex, int32_t w, int32_t h, const uint32_t *rgba)
{
    (void)tex; (void)w; (void)h;
    S->stats.texture_updates++;
    S->stats.last_update_pixel = rgba[0];
}

static int32_t r_shader_formats(void *self) { (void)self; return FW_SHADER_FORMAT_SPIRV | FW_SHADER_FORMAT_DXIL; }
static void *r_shader_create(void *self, const void *code, size_t size, int32_t format)
{
    (void)code;
    if (size == 0) { fw__set_error("shader vacio"); return NULL; }
    S->stats.shaders_live++;
    S->stats.last_shader_format = format;
    return malloc(1);
}
static void r_shader_free(void *self, void *shader) { S->stats.shaders_live--; free(shader); }
static FwBool r_shader_use(void *self, void *shader, const float params[16])
{
    S->stats.shader = shader;
    S->stats.shader_switches++;
    if (params) memcpy(S->stats.shader_params, params, sizeof S->stats.shader_params);
    return FW_TRUE;
}

static const FwRenderApi k_render = {
    r_begin, r_present, r_clear, r_logical, r_blend, r_clip, r_lines, r_points,
    r_fill_rect, r_triangles, r_tex_load, r_tex_create, r_tex_free, r_tex_filter,
    r_tex_draw, r_target, r_debug_text, r_output_size, r_screenshot,
    r_tex_pixels, r_tex_blend,
    r_shader_formats, r_shader_create, r_shader_free, r_shader_use,
    r_tex_update, r_read_pixels, r_image_decode, r_image_save,
    NULL, NULL
};

/* ---- Fuentes falsas: medidas predecibles para los tests ----------------- *
 * Cada caracter mide size/2 de ancho y size de alto.                       */
typedef struct NullFont { int32_t size; } NullFont;

static void *f_load(void *self, const char *path, float size)
{
    (void)self; (void)path;
    NullFont *f = malloc(sizeof *f);
    if (f) f->size = (int32_t)size;
    return f;
}
static void f_free(void *self, void *font) { (void)self; free(font); }
static void *f_load_memory(void *self, void *data, size_t size, float px)
{
    (void)size;
    free(data);
    return f_load(self, "", px);
}
static void f_draw(void *self, void *font, const char *t, float x, float y, FwColor c)
{
    (void)font; (void)t; (void)x; (void)y; (void)c;
    S->stats.draw_calls++;
}
static void f_measure(void *self, void *font, const char *t, int32_t *w, int32_t *h)
{
    (void)self;
    const NullFont *f = font;
    *w = (int32_t)strlen(t) * f->size / 2;
    *h = f->size;
}
static int32_t f_height(void *self, void *font) { (void)self; return ((NullFont *)font)->size; }

static void f_draw_run(void *self, void *font, const char *t, float x, float y, FwColor c, FwBool rtl,
                       uint32_t script)
{
    (void)font; (void)x; (void)y; (void)c; (void)script;
    S->stats.draw_calls++;
    size_t used = strlen(S->stats.text_runs);
    snprintf(S->stats.text_runs + used, sizeof S->stats.text_runs - used, "%s:%s|", rtl ? "R" : "L", t);
}
static void f_measure_run(void *self, void *font, const char *t, FwBool rtl, uint32_t script, int32_t *w, int32_t *h)
{
    (void)rtl; (void)script;
    f_measure(self, font, t, w, h);
}
static FwBool f_add_fallback(void *self, void *font, void *fallback)
{
    (void)font; (void)fallback;
    S->stats.fallbacks++;
    return FW_TRUE;
}
static void f_remove_fallback(void *self, void *font, void *fallback)
{
    (void)font; (void)fallback;
    S->stats.fallbacks--;
}

static void f_set_size(void *self, void *font, float size) { (void)self; ((NullFont *)font)->size = (int32_t)size; }

static const FwFontApi k_font = { f_load, f_free, f_draw, f_measure, f_height, f_load_memory,
                                  f_draw_run, f_measure_run, f_add_fallback, f_remove_fallback,
                                  f_set_size };

/* ---- Audio de mentira ------------------------------------------------------
 * Por defecto el backend null NO tiene audio (el nucleo debe tolerar NULL:
 * Liskov + Segregacion). Los tests pueden pedir este, que solo anota. */
static bool g_fake_audio;
void fw_backend_null_set_audio(FwBool enabled) { g_fake_audio = enabled != 0; }

static char k_fake_data;
static FwBool a_open(void *self) { S->stats.master = 1; return FW_TRUE; }
static void   a_close(void *self) { (void)self; }
static void  *a_load(void *self, const char *path) { (void)self; (void)path; return &k_fake_data; }
static void   a_free(void *self, void *p) { (void)self; (void)p; }
static void  *a_load_memory(void *self, void *data, size_t size, FwBool stream)
{
    (void)self; (void)size; (void)stream;
    free(data);
    return &k_fake_data;
}
static int    v_slot(void *self, int32_t v)
{
    int s = (v & 0xFF) - 1;
    return s >= 0 && s < 16 && S->voice_gen[s] == (uint8_t)(v >> 8) ? s : -1;
}
static int32_t a_play(void *self, void *snd, float vol, float pan, float pitch, FwBool loop)
{
    (void)loop;
    int s = 0;
    while (s < 16 && S->stats.voice_on[s]) s++;
    if (s == 16) s = 0;
    S->stats.sound_plays++;
    S->stats.last_volume = vol; S->stats.last_pan = pan; S->stats.last_pitch = pitch;
    S->stats.voice_on[s] = true; S->stats.voice_volume[s] = vol; S->stats.voice_pan[s] = pan;
    S->stats.voice_sound[s] = snd;
    S->stats.voice_filter[s] = NULL;
    S->stats.voice_data[s] = NULL;
    S->voice_gen[s]++;
    return ((int32_t)S->voice_gen[s] << 8) | (s + 1);
}
static void   a_vstop(void *self, int32_t v)         { int s = v_slot(self, v); if (s >= 0) S->stats.voice_on[s] = false; }
static void   a_vvol(void *self, int32_t v, float g) { int s = v_slot(self, v); if (s >= 0) S->stats.voice_volume[s] = g; }
static void   a_vpan(void *self, int32_t v, float p) { int s = v_slot(self, v); if (s >= 0) S->stats.voice_pan[s] = p; }
static FwBool a_vplaying(void *self, int32_t v)      { int s = v_slot(self, v); return s >= 0 && S->stats.voice_on[s]; }
static void   a_stop_all(void *self) { for (int i = 0; i < 16; i++) S->stats.voice_on[i] = false; }
static bool   ch_ok(int32_t c) { return c >= 0 && c < 2; }
static void   a_mplay(void *self, int32_t c, void *m, FwBool loop) { (void)loop; if (ch_ok(c)) { S->stats.music_on[c] = true; S->stats.music_paused[c] = false; S->stats.music_track[c] = m; } }
static void   a_mstop(void *self, int32_t c) { if (ch_ok(c)) { S->stats.music_on[c] = false; S->stats.music_track[c] = NULL; } }
static void   a_mpause(void *self, int32_t c, FwBool p) { if (ch_ok(c)) S->stats.music_paused[c] = p != 0; }
static void   a_mvol(void *self, int32_t c, float g) { if (ch_ok(c)) S->stats.music_volume[c] = g; }
static FwBool a_mplaying(void *self, int32_t c) { return ch_ok(c) && S->stats.music_on[c]; }
static void   a_master(void *self, float g) { S->stats.master = g; }
static void  *a_from_pcm_channels(void *self, const float *pcm, int32_t frames, int32_t rate, int32_t channels)
{
    (void)pcm; (void)rate;
    S->stats.pcm_sounds++;
    S->stats.last_pcm_frames = frames;
    S->stats.last_pcm_channels = channels;
    return &k_fake_data;
}

static void  *a_from_pcm(void *self, const float *pcm, int32_t frames, int32_t rate)
{
    (void)pcm; (void)rate;
    S->stats.pcm_sounds++;
    S->stats.last_pcm_frames = frames;
    return &k_fake_data;
}
static void   a_filter(void *self, FwAudioFilter f, void *ud) { S->stats.filter = f; S->stats.filter_data = ud; }

static void a_mfilter(void *self, FwAudioFilter f, void *ud) { S->stats.master_filter = f; S->stats.master_data = ud; }
static void a_vfilter(void *self, int32_t v, FwAudioFilter f, void *ud)
{
    int s = v_slot(self, v);
    if (s >= 0) { S->stats.voice_filter[s] = f; S->stats.voice_data[s] = ud; }
}
static void a_speed(void *self, float r) { S->stats.speed = r; }

static FwBool a_lplay(void *self, void *const *audio, int32_t count, FwBool loop)
{
    (void)audio; (void)loop;
    S->stats.layers = count;
    S->stats.layers_paused = false;
    for (int i = 0; i < 6; i++) S->stats.layer_volume[i] = 0;
    return FW_TRUE;
}
static void a_lstop(void *self) { S->stats.layers = 0; }
static void a_lpause(void *self, FwBool p) { S->stats.layers_paused = p != 0; }
static void a_lvol(void *self, int32_t i, float g) { if (i >= 0 && i < 6) S->stats.layer_volume[i] = g; }
static double a_lpos(void *self) { (void)self; return -1; }

static const FwAudioApi k_audio = {
    .open = a_open, .close = a_close, .sound_load = a_load, .sound_free = a_free, .sound_play = a_play,
    .voice_stop = a_vstop, .voice_volume = a_vvol, .voice_pan = a_vpan, .voice_playing = a_vplaying,
    .stop_all_sounds = a_stop_all, .music_load = a_load, .music_free = a_free, .music_play = a_mplay,
    .music_stop = a_mstop, .music_pause = a_mpause, .music_volume = a_mvol, .music_playing = a_mplaying,
    .master_volume = a_master, .sound_from_pcm = a_from_pcm, .set_sfx_filter = a_filter,
    .sound_from_pcm_channels = a_from_pcm_channels,
    .load_memory = a_load_memory,
    .layers_play = a_lplay, .layers_stop = a_lstop, .layers_pause = a_lpause,
    .layer_volume = a_lvol, .layers_position = a_lpos,
    .set_master_filter = a_mfilter, .voice_filter = a_vfilter, .set_speed = a_speed,
};

void fw_backend_null_end_music(FwBackend *backend, int32_t c)
{
    NullState *s = backend->self;
    if (ch_ok(c)) s->stats.music_on[c] = false;
}

/* ---- Fabrica ------------------------------------------------------------- */
static void null_destroy(FwBackend *b)
{
    if (!b) return;
    free(b->self);
    free(b);
}

FwBackend *fw_backend_null_create(void)
{
    FwBackend *b = calloc(1, sizeof *b);
    NullState *s = calloc(1, sizeof *s);
    if (!b || !s) {
        free(b); free(s);
        fw__set_error("backend null: sin memoria");
        return NULL;
    }
    b->name = "null";
    b->destroy = null_destroy;
    b->self = s;
    b->platform = &k_platform;
    b->render = &k_render;
    b->audio = g_fake_audio ? &k_audio : NULL;
    b->font = &k_font;
    b->net = &fw__net_loopback;
    b->speech = &k_speech;
    return b;
}

FwBool fw_backend_null_push_event(FwBackend *backend, const FwEvent *ev)
{
    NullState *s = backend->self;
    if (s->count == QUEUE_SIZE) return FW_FALSE;
    s->queue[(s->head + s->count) % QUEUE_SIZE] = *ev;
    s->count++;
    return FW_TRUE;
}

const FwNullStats *fw_backend_null_stats(const FwBackend *backend)
{
    return &((const NullState *)backend->self)->stats;
}
