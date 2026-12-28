/* fw_rich.c - Texto con etiquetas: se arma en tramos (palabra, espacio,
 * icono, salto) con su estilo, se reparte en renglones y se dibuja con
 * fw_draw_text / fw_draw_texture_ex (sigue a la camara como ellos). */
#include "fw_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_RUNS   1024
#define MAX_LINES  128
#define MAX_ICONS  64
#define MAX_COLORS 32
#define NAME       24

enum { R_TEXT, R_SPACE, R_ICON, R_BREAK };
enum { E_NONE, E_WAVE, E_SHAKE };

typedef struct {
    uint8_t type, bold, effect;
    int16_t icon;
    const char *s; int32_t len;    /* R_TEXT / R_SPACE */
    FwColor color;
    float   w;
    int32_t chars;                 /* letras visibles */
} Run;

typedef struct { int32_t first, last; float w; } Line;     /* [first, last) */

typedef struct { char name[NAME]; FwTexture tex; float sx, sy, sw, sh; } Icon;
static Icon g_icon[MAX_ICONS];
static int32_t g_nicons;
static struct { char name[NAME]; FwColor color; } g_color[MAX_COLORS];
static int32_t g_ncolors;

static Run  g_runs[MAX_RUNS];
static int32_t g_nruns;
static Line g_lines[MAX_LINES];
static int32_t g_nlines;

static int32_t utf8_count(const char *s, int32_t len)
{
    int32_t n = 0;
    for (int32_t i = 0; i < len; i++) n += ((unsigned char)s[i] & 0xC0) != 0x80;
    return n;
}

static int32_t utf8_prefix(const char *s, int32_t len, int32_t chars)   /* bytes de las primeras 'chars' */
{
    int32_t i = 0, n = 0;
    while (i < len) {
        if (((unsigned char)s[i] & 0xC0) != 0x80) { if (n == chars) break; n++; }
        i++;
    }
    return i;
}

static float text_w(FwFont font, const char *s, int32_t len)
{
    char buf[256];
    if (len <= 0) return 0;
    if (len >= (int32_t)sizeof buf) len = (int32_t)sizeof buf - 1;
    memcpy(buf, s, (size_t)len);
    buf[len] = '\0';
    return (float)fw_text_width(font, buf);
}

static float line_h(FwFont font) { int32_t h = fw_text_line_height(font); return (float)(h > 0 ? h : 8); }

static int32_t find_icon(const char *name, int32_t len)
{
    for (int32_t i = 0; i < g_nicons; i++)
        if ((int32_t)strlen(g_icon[i].name) == len && !strncmp(g_icon[i].name, name, (size_t)len)) return i;
    return -1;
}

static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

static bool parse_color(const char *v, int32_t len, FwColor *out)
{
    if (len > 0 && v[0] == '#' && (len == 7 || len == 9)) {
        uint32_t c = 0;
        for (int32_t i = 1; i < len; i++) { int h = hexv(v[i]); if (h < 0) return false; c = c << 4 | (uint32_t)h; }
        *out = len == 7 ? (c << 8 | 0xFF) : c;
        return true;
    }
    for (int32_t i = 0; i < g_ncolors; i++)
        if ((int32_t)strlen(g_color[i].name) == len && !strncmp(g_color[i].name, v, (size_t)len)) { *out = g_color[i].color; return true; }
    return false;
}

static Run *add_run(uint8_t type)
{
    if (g_nruns == MAX_RUNS) return NULL;
    Run *r = &g_runs[g_nruns++];
    memset(r, 0, sizeof *r);
    r->type = type;
    r->icon = -1;
    return r;
}

/* Arma los tramos. Devuelve la cantidad de letras visibles. */
static int32_t parse(FwFont font, const char *t, FwColor base)
{
    FwColor colors[16]; int32_t ncol = 0;
    int32_t bold = 0, effects[16], neff = 0, total = 0;
    float lh = line_h(font);
    g_nruns = 0;
    if (!t) return 0;
    colors[0] = base;
    const char *p = t;
    while (*p) {
        FwColor col = ncol ? colors[ncol - 1] : base;
        uint8_t eff = (uint8_t)(neff ? effects[neff - 1] : E_NONE);
        if (*p == '\n') { add_run(R_BREAK); p++; continue; }
        if (*p == ' ') {
            const char *s = p;
            while (*p == ' ') p++;
            Run *r = add_run(R_SPACE);
            if (r) { r->s = s; r->len = (int32_t)(p - s); r->w = text_w(font, s, r->len); r->color = col; r->chars = r->len; total += r->len; }
            continue;
        }
        if (*p == '[') {
            if (p[1] == '[') {                                     /* [[ = un [ */
                Run *r = add_run(R_TEXT);
                if (r) { r->s = p + 1; r->len = 1; r->color = col; r->bold = bold > 0; r->effect = eff; r->w = text_w(font, "[", 1) + (bold > 0); r->chars = 1; total++; }
                p += 2;
                continue;
            }
            const char *end = strchr(p, ']');
            if (end && end - p <= 40) {
                const char *tag = p + 1;
                int32_t tl = (int32_t)(end - tag);
                const char *eq = memchr(tag, '=', (size_t)tl);
                int32_t nl = eq ? (int32_t)(eq - tag) : tl;
                const char *val = eq ? eq + 1 : NULL;
                int32_t vl = eq ? (int32_t)(end - val) : 0;
                bool known = true;
                FwColor c;
                if (nl == 1 && tag[0] == 'c' && val && parse_color(val, vl, &c)) { if (ncol < 16) colors[ncol++] = c; }
                else if (tl == 2 && !strncmp(tag, "/c", 2)) { if (ncol) ncol--; }
                else if (tl == 1 && tag[0] == 'b') bold++;
                else if (tl == 2 && !strncmp(tag, "/b", 2)) { if (bold) bold--; }
                else if (tl == 4 && !strncmp(tag, "wave", 4)) { if (neff < 16) effects[neff++] = E_WAVE; }
                else if (tl == 5 && !strncmp(tag, "shake", 5)) { if (neff < 16) effects[neff++] = E_SHAKE; }
                else if ((tl == 5 && !strncmp(tag, "/wave", 5)) || (tl == 6 && !strncmp(tag, "/shake", 6))) { if (neff) neff--; }
                else if (nl == 1 && tag[0] == 'i' && val) {
                    int32_t k = find_icon(val, vl);
                    if (k >= 0) {
                        Run *r = add_run(R_ICON);
                        if (r) { r->icon = (int16_t)k; r->color = col; r->w = g_icon[k].sw * lh / (g_icon[k].sh > 0 ? g_icon[k].sh : 1); r->chars = 1; total++; }
                    }
                }
                else known = false;
                if (known) { p = end + 1; continue; }
            }
        }
        /* palabra: hasta espacio, salto o etiqueta */
        const char *s = p;
        p++;
        while (*p && *p != ' ' && *p != '\n' && *p != '[') p++;
        Run *r = add_run(R_TEXT);
        if (r) {
            r->s = s; r->len = (int32_t)(p - s); r->color = col; r->bold = bold > 0; r->effect = eff;
            r->w = text_w(font, s, r->len) + (bold > 0);
            r->chars = utf8_count(s, r->len);
            total += r->chars;
        }
    }
    return total;
}

/* Renglones: se corta en los espacios; lo pegado (palabra con dos colores) no
 * se separa. Los espacios del principio de un renglon no cuentan. */
static void layout(float max_width)
{
    g_nlines = 0;
    int32_t i = 0;
    do {
        if (g_nlines == MAX_LINES) break;
        Line *ln = &g_lines[g_nlines++];
        ln->first = i; ln->w = 0;
        float space = 0;
        bool has_word = false;
        for (;;) {
            if (i >= g_nruns) { ln->last = i; break; }
            Run *r = &g_runs[i];
            if (r->type == R_BREAK) { ln->last = i++; break; }
            if (r->type == R_SPACE) { space += r->w; i++; continue; }
            int32_t j = i;
            float gw = 0;
            while (j < g_nruns && (g_runs[j].type == R_TEXT || g_runs[j].type == R_ICON)) gw += g_runs[j++].w;
            if (max_width > 0 && has_word && ln->w + space + gw > max_width) { ln->last = i; break; }
            ln->w += (has_word ? space : 0) + gw;
            has_word = true;
            space = 0;
            i = j;
        }
    } while (i < g_nruns);
}

static uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }

static void draw_glyphs(FwFont font, const char *s, int32_t len, float x, float y, Run *r, int32_t index0)
{
    char buf[256];
    if (r->effect == E_NONE) {
        if (len >= (int32_t)sizeof buf) len = (int32_t)sizeof buf - 1;
        memcpy(buf, s, (size_t)len); buf[len] = '\0';
        fw_draw_text(font, buf, x, y, r->color);
        if (r->bold) fw_draw_text(font, buf, x + 1, y, r->color);
        return;
    }
    double t = fw_time();
    int32_t i = 0, k = index0;
    while (i < len) {
        int32_t n = 1;
        while (i + n < len && ((unsigned char)s[i + n] & 0xC0) == 0x80) n++;
        memcpy(buf, s + i, (size_t)n); buf[n] = '\0';
        float dx = 0, dy = 0;
        if (r->effect == E_WAVE) dy = (float)sin(t * 6.0 + k * 0.6) * 2.0f;
        else {
            uint32_t h = hash32((uint32_t)(t * 30.0) * 131u + (uint32_t)k);
            dx = (float)((int32_t)(h % 3) - 1); dy = (float)((int32_t)((h >> 8) % 3) - 1);
        }
        fw_draw_text(font, buf, x + dx, y + dy, r->color);
        if (r->bold) fw_draw_text(font, buf, x + dx + 1, y + dy, r->color);
        x += text_w(font, buf, n);
        i += n; k++;
    }
}

static int32_t draw_all(FwFont font, const char *text, float x, float y, float max_width, int32_t align,
                        FwColor color, int32_t visible)
{
    parse(font, text, color);
    layout(max_width);
    float lh = line_h(font);
    float box = max_width > 0 ? max_width : 0;
    if (box == 0) for (int32_t l = 0; l < g_nlines; l++) if (g_lines[l].w > box) box = g_lines[l].w;
    int32_t shown = 0;
    for (int32_t l = 0; l < g_nlines; l++) {
        Line *ln = &g_lines[l];
        float cx = x, cy = y + l * lh;
        if (align == FW_ALIGN_CENTER) cx += (box - ln->w) * 0.5f;
        else if (align == FW_ALIGN_RIGHT || align == FW_ALIGN_END) cx += box - ln->w;
        bool leading = true;
        for (int32_t i = ln->first; i < ln->last; i++) {
            Run *r = &g_runs[i];
            if (visible >= 0 && shown >= visible) return (int32_t)(g_nlines * lh);
            if (r->type == R_SPACE) { if (!leading) cx += r->w; shown += r->chars; continue; }
            leading = false;
            if (r->type == R_ICON) {
                const Icon *ic = &g_icon[r->icon];
                fw_draw_texture_ex(ic->tex, ic->sx, ic->sy, ic->sw, ic->sh, cx, cy, r->w, lh, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
                cx += r->w; shown++;
                continue;
            }
            if (r->type != R_TEXT) continue;
            int32_t len = r->len;
            if (visible >= 0 && shown + r->chars > visible) len = utf8_prefix(r->s, r->len, visible - shown);
            draw_glyphs(font, r->s, len, cx, cy, r, shown);
            cx += r->w;
            shown += r->chars;
        }
    }
    return (int32_t)(g_nlines * lh);
}

/* ---- para fw_ui (carteles) ---------------------------------------------------- */
bool fw__rich_has_tags(const char *t)
{
    if (!t) return false;
    for (const char *p = strchr(t, '['); p; p = strchr(p + 1, '[')) {
        static const char *k[] = { "[[", "[c=", "[/c]", "[b]", "[/b]", "[i=", "[wave]", "[/wave]", "[shake]", "[/shake]" };
        for (size_t i = 0; i < sizeof k / sizeof *k; i++) if (!strncmp(p, k[i], strlen(k[i]))) return true;
    }
    return false;
}

/* ---- subsistema ------------------------------------------------------------- */
static bool rich_init(void)
{
    g_nicons = 0;
    g_ncolors = 0;
    static const struct { const char *n; uint32_t c; } k[] = {
        { "blanco", 0xFFFFFFFF }, { "gris", 0x9A9AA6FF }, { "rojo", 0xE8484AFF }, { "verde", 0x5CC85CFF },
        { "azul", 0x5A9CF0FF }, { "amarillo", 0xF0D850FF }, { "oro", 0xE8B040FF }, { "violeta", 0xB070E8FF },
    };
    for (size_t i = 0; i < sizeof k / sizeof *k; i++) {
        snprintf(g_color[g_ncolors].name, NAME, "%s", k[i].n);
        g_color[g_ncolors++].color = k[i].c;
    }
    return true;
}

const FwSubsystem fw__rich_subsystem = { .name = "rich", .init = rich_init };

/* ---- API --------------------------------------------------------------------- */
FW_API void FW_CALL fw_rich_set_icon(const char *name, FwTexture tex, float sx, float sy, float sw, float sh)
{
    FW_CHECK_INIT_VOID();
    if (!name || !*name || strlen(name) >= NAME) { fw__set_error("fw_rich_set_icon: nombre invalido"); return; }
    int32_t k = find_icon(name, (int32_t)strlen(name));
    if (k < 0) {
        if (g_nicons == MAX_ICONS) { fw__set_error("fw_rich_set_icon: demasiados iconos (%d)", MAX_ICONS); return; }
        k = g_nicons++;
        snprintf(g_icon[k].name, NAME, "%s", name);
    }
    g_icon[k].tex = tex; g_icon[k].sx = sx; g_icon[k].sy = sy; g_icon[k].sw = sw; g_icon[k].sh = sh;
}

FW_API void FW_CALL fw_rich_set_color(const char *name, FwColor color)
{
    FW_CHECK_INIT_VOID();
    if (!name || !*name || strlen(name) >= NAME || name[0] == '#') { fw__set_error("fw_rich_set_color: nombre invalido"); return; }
    for (int32_t i = 0; i < g_ncolors; i++) if (!strcmp(g_color[i].name, name)) { g_color[i].color = color; return; }
    if (g_ncolors == MAX_COLORS) { fw__set_error("fw_rich_set_color: demasiados colores (%d)", MAX_COLORS); return; }
    snprintf(g_color[g_ncolors].name, NAME, "%s", name);
    g_color[g_ncolors++].color = color;
}

FW_API int32_t FW_CALL fw_rich_draw(FwFont font, const char *text, float x, float y, float max_width,
                                    int32_t align, FwColor color)
{
    FW_CHECK_INIT(0);
    FW_BEFORE_DRAW();
    return draw_all(font, text, x, y, max_width, align, color, -1);
}

FW_API int32_t FW_CALL fw_rich_draw_partial(FwFont font, const char *text, float x, float y, float max_width,
                                            int32_t align, FwColor color, int32_t visible)
{
    FW_CHECK_INIT(0);
    FW_BEFORE_DRAW();
    return draw_all(font, text, x, y, max_width, align, color, visible < 0 ? 0 : visible);
}

FW_API int32_t FW_CALL fw_rich_width(FwFont font, const char *text, float max_width)
{
    FW_CHECK_INIT(0);
    parse(font, text, FW_WHITE);
    layout(max_width);
    float w = 0;
    for (int32_t l = 0; l < g_nlines; l++) if (g_lines[l].w > w) w = g_lines[l].w;
    return (int32_t)ceilf(w);
}

FW_API int32_t FW_CALL fw_rich_height(FwFont font, const char *text, float max_width)
{
    FW_CHECK_INIT(0);
    parse(font, text, FW_WHITE);
    layout(max_width);
    return (int32_t)(g_nlines * line_h(font));
}

FW_API int32_t FW_CALL fw_rich_length(const char *text)
{
    FW_CHECK_INIT(0);
    return parse(0, text, FW_WHITE);
}

FW_API const char *FW_CALL fw_rich_plain(const char *text)
{
    static char *buf;
    static size_t cap;
    FW_CHECK_INIT("");
    parse(0, text, FW_WHITE);
    size_t need = 1;
    for (int32_t i = 0; i < g_nruns; i++) need += g_runs[i].type == R_TEXT || g_runs[i].type == R_SPACE ? (size_t)g_runs[i].len : 1;
    if (need > cap) { char *n = realloc(buf, need); if (!n) return ""; buf = n; cap = need; }
    size_t o = 0;
    for (int32_t i = 0; i < g_nruns; i++) {
        Run *r = &g_runs[i];
        if (r->type == R_TEXT || r->type == R_SPACE) { memcpy(buf + o, r->s, (size_t)r->len); o += (size_t)r->len; }
        else if (r->type == R_BREAK) buf[o++] = '\n';
    }
    buf[o] = '\0';
    return buf;
}
