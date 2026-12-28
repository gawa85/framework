/* fw_console.c - Consola de comandos y variables (fw_console.h).
 * Lee el teclado por su cuenta (on_event) y lo tapa para el juego con
 * fw__input_capture mientras esta abierta. Los comandos del juego quedan en
 * una cola que el juego lee despues de fw_frame. */
#include "fw_internal.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINES   200
#define LINE_LEN    160
#define INPUT_LEN   200
#define MAX_HISTORY 32
#define MAX_CMDS    64
#define MAX_CVARS   128
#define MAX_QUEUE   16
#define MAX_ARGS    16
#define ARG_LEN     128

#define COL_TEXT  0xD8DEE9FFu
#define COL_ECHO  0x8899AAFFu
#define COL_WARN  0xF4D35EFFu
#define COL_ERROR 0xFF6B6BFFu
#define COL_GOOD  0x9BE564FFu

typedef struct { char name[32], help[96]; } Command;
typedef struct {
    char  name[32], help[96];
    bool  is_text, changed;
    float value, initial, min, max;
    char  text[128], initial_text[128];
} Cvar;

static struct {
    bool     open, release_next, skip_text;
    int32_t  key;
    char     lines[MAX_LINES][LINE_LEN];
    FwColor  colors[MAX_LINES];
    int32_t  nlines, first, scroll;
    char     input[INPUT_LEN];
    int32_t  cursor;
    char     history[MAX_HISTORY][INPUT_LEN];
    int32_t  nhistory, browse;
    Command  cmds[MAX_CMDS];
    int32_t  ncmds;
    Cvar     cvars[MAX_CVARS];
    int32_t  ncvars;
    char     queue[MAX_QUEUE][INPUT_LEN];
    int32_t  nqueue, read;
    char     args[MAX_ARGS][ARG_LEN];
    int32_t  nargs;
    char     file[512];
    char    *loaded;                    /* el archivo de variables, tal cual */
    bool     dirty, printing;
} K;

/* ---- Lineas ------------------------------------------------------------------------ */
static void push_line(const char *text, FwColor color)
{
    int32_t at = (K.first + K.nlines) % MAX_LINES;
    if (K.nlines == MAX_LINES) K.first = (K.first + 1) % MAX_LINES;
    else K.nlines++;
    snprintf(K.lines[at], LINE_LEN, "%s", text);
    K.colors[at] = color;
}

static int32_t columns(void)
{
    int32_t w = fw__ctx.initialized ? fw_screen_width() : 320;
    int32_t c = (w - 12) / 8;
    if (c < 16) c = 16;
    return c < LINE_LEN - 1 ? c : LINE_LEN - 1;
}

static void print_color(const char *text, FwColor color)
{
    if (!text) return;
    int32_t cols = columns();
    const char *p = text;
    do {                                                   /* renglones y cortes por ancho */
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        do {
            size_t take = len > (size_t)cols ? (size_t)cols : len;
            char chunk[LINE_LEN];
            memcpy(chunk, p, take);
            chunk[take] = 0;
            push_line(chunk, color);
            p += take;
            len -= take;
        } while (len > 0);
        p = nl ? nl + 1 : NULL;
    } while (p && *p);
    K.scroll = 0;
}

static void printf_color(FwColor color, const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    print_color(buf, color);
}

/* fw_error.c: los mensajes del motor tambien van a la consola */
void fw__console_log(int32_t level, const char *line)
{
    if (K.printing || level < FW_LOG_WARN) return;
    K.printing = true;
    print_color(line, level >= FW_LOG_ERROR ? COL_ERROR : COL_WARN);
    K.printing = false;
}

/* ---- Variables --------------------------------------------------------------------- */
static Cvar *find_cvar(const char *name)
{
    if (!name) return NULL;
    for (int32_t i = 0; i < K.ncvars; i++)
        if (!strcmp(K.cvars[i].name, name)) return &K.cvars[i];
    return NULL;
}

static Command *find_cmd(const char *name)
{
    for (int32_t i = 0; i < K.ncmds; i++)
        if (!strcmp(K.cmds[i].name, name)) return &K.cmds[i];
    return NULL;
}

static void cvar_text(const Cvar *v, char *out, size_t cap)
{
    if (v->is_text) snprintf(out, cap, "\"%s\"", v->text);
    else snprintf(out, cap, "%g", (double)v->value);
}

static void set_number(Cvar *v, float value)
{
    if (value < v->min) value = v->min;
    if (value > v->max) value = v->max;
    if (value == v->value) return;
    v->value = value;
    v->changed = true;
    K.dirty = true;
}

static void set_text(Cvar *v, const char *text)
{
    if (!strcmp(v->text, text ? text : "")) return;
    snprintf(v->text, sizeof v->text, "%s", text ? text : "");
    v->changed = true;
    K.dirty = true;
}

/* Del archivo: "nombre valor" por renglon (el texto puede tener espacios) */
static bool loaded_value(const char *name, char *out, size_t cap)
{
    if (!K.loaded) return false;
    size_t n = strlen(name);
    for (const char *p = K.loaded; p && *p; ) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        if (len > n && !strncmp(p, name, n) && p[n] == ' ') {
            size_t v = len - n - 1;
            if (v && p[n + 1 + v - 1] == '\r') v--;
            if (v >= cap) v = cap - 1;
            memcpy(out, p + n + 1, v);
            out[v] = 0;
            return true;
        }
        p = nl ? nl + 1 : NULL;
    }
    return false;
}

static void apply_loaded(Cvar *v)
{
    char val[128];
    if (!loaded_value(v->name, val, sizeof val)) return;
    if (v->is_text) snprintf(v->text, sizeof v->text, "%s", val);
    else {
        float f = (float)atof(val);
        v->value = f < v->min ? v->min : f > v->max ? v->max : f;
    }
}

static void save_file(void)
{
    K.dirty = false;
    if (!K.file[0] || fw_replay_is_active()) return;
    char *buf = malloc((size_t)K.ncvars * 200 + 1);
    if (!buf) return;
    size_t at = 0;
    for (int32_t i = 0; i < K.ncvars; i++) {
        const Cvar *v = &K.cvars[i];
        if (v->is_text) at += (size_t)sprintf(buf + at, "%s %s\n", v->name, v->text);
        else at += (size_t)sprintf(buf + at, "%s %.9g\n", v->name, (double)v->value);
    }
    const FwBackend *b = fw__ctx.backend;
    if (!b->platform->save_file(b->self, K.file, buf, at))
        fw__logf(FW_LOG_WARN, "fw_cvar: no se pudo guardar '%s'", K.file);
    free(buf);
}

/* ---- Ejecutar ---------------------------------------------------------------------- */
static int32_t split(const char *line, char args[][ARG_LEN], int32_t max)
{
    int32_t n = 0;
    const char *p = line;
    while (*p && n < max) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        size_t len = 0;
        if (*p == '"') {                                   /* "entre comillas" = un argumento */
            p++;
            while (*p && *p != '"') { if (len < ARG_LEN - 1) args[n][len++] = *p; p++; }
            if (*p == '"') p++;
        } else {
            while (*p && *p != ' ' && *p != '\t') { if (len < ARG_LEN - 1) args[n][len++] = *p; p++; }
        }
        args[n++][len] = 0;
    }
    return n;
}

static void help(void)
{
    print_color("Comandos del motor: ayuda, vars, limpiar, tiempo <escala>, depurar, eco <texto>, salir",
                COL_TEXT);
    for (int32_t i = 0; i < K.ncmds; i++) printf_color(COL_GOOD, "  %s  %s", K.cmds[i].name, K.cmds[i].help);
    if (K.ncvars) print_color("Variables (escribi el nombre para verla, o nombre valor):", COL_TEXT);
    for (int32_t i = 0; i < K.ncvars; i++) printf_color(COL_GOOD, "  %s  %s", K.cvars[i].name, K.cvars[i].help);
}

static bool builtin(char args[][ARG_LEN], int32_t n)
{
    const char *c = args[0];
    if (!strcmp(c, "ayuda") || !strcmp(c, "help")) { help(); return true; }
    if (!strcmp(c, "limpiar") || !strcmp(c, "clear")) { K.nlines = K.first = K.scroll = 0; return true; }
    if (!strcmp(c, "vars")) {
        if (!K.ncvars) print_color("(no hay variables)", COL_TEXT);
        for (int32_t i = 0; i < K.ncvars; i++) {
            char val[160];
            cvar_text(&K.cvars[i], val, sizeof val);
            printf_color(COL_TEXT, "  %s = %s", K.cvars[i].name, val);
        }
        return true;
    }
    if (!strcmp(c, "tiempo")) {
        if (n > 1) fw_set_time_scale((float)atof(args[1]));
        printf_color(COL_TEXT, "tiempo = %g", (double)fw_time_scale());
        return true;
    }
    if (!strcmp(c, "depurar")) { fw_debug_set_enabled(!fw_debug_is_enabled()); return true; }
    if (!strcmp(c, "eco")) {
        char out[INPUT_LEN] = "";
        for (int32_t i = 1; i < n; i++) {
            strncat(out, args[i], sizeof out - strlen(out) - 1);
            if (i + 1 < n) strncat(out, " ", sizeof out - strlen(out) - 1);
        }
        print_color(out, COL_TEXT);
        return true;
    }
    if (!strcmp(c, "salir") || !strcmp(c, "quit")) { fw_quit(); return true; }
    return false;
}

static void run(const char *line)
{
    static char args[MAX_ARGS][ARG_LEN];
    int32_t n = split(line, args, MAX_ARGS);
    if (!n) return;
    printf_color(COL_ECHO, "> %s", line);
    if (find_cmd(args[0])) {                                    /* del juego: a la cola */
        if (K.nqueue == MAX_QUEUE) { print_color("demasiados comandos en este frame", COL_ERROR); return; }
        snprintf(K.queue[K.nqueue++], INPUT_LEN, "%s", line);
        return;
    }
    Cvar *v = find_cvar(args[0]);
    if (v) {
        if (n > 1) {
            if (v->is_text) {
                char joined[128] = "";
                for (int32_t i = 1; i < n; i++) {
                    strncat(joined, args[i], sizeof joined - strlen(joined) - 1);
                    if (i + 1 < n) strncat(joined, " ", sizeof joined - strlen(joined) - 1);
                }
                set_text(v, joined);
            } else {
                char *end;
                float f = strtof(args[1], &end);
                if (end == args[1]) { printf_color(COL_ERROR, "%s: hace falta un numero", v->name); return; }
                set_number(v, f);
            }
        }
        char val[160];
        cvar_text(v, val, sizeof val);
        if (v->is_text) printf_color(COL_TEXT, "%s = %s  (%s)", v->name, val, v->help);
        else printf_color(COL_TEXT, "%s = %s  (%g a %g; %s)", v->name, val, (double)v->min, (double)v->max, v->help);
        return;
    }
    if (builtin(args, n)) return;
    printf_color(COL_ERROR, "no existe '%s' (ayuda: la lista)", args[0]);
}

/* ---- Edicion ----------------------------------------------------------------------- */
static void complete(void)
{
    char word[INPUT_LEN];
    snprintf(word, sizeof word, "%s", K.input);
    if (strchr(word, ' ')) return;                              /* solo el primer nombre */
    static const char *const builtins[] = { "ayuda", "vars", "limpiar", "tiempo", "depurar", "eco", "salir" };
    const char *names[MAX_CMDS + MAX_CVARS + 8];
    int32_t n = 0;
    size_t len = strlen(word);
    for (int32_t i = 0; i < K.ncmds; i++) if (!strncmp(K.cmds[i].name, word, len)) names[n++] = K.cmds[i].name;
    for (int32_t i = 0; i < K.ncvars; i++) if (!strncmp(K.cvars[i].name, word, len)) names[n++] = K.cvars[i].name;
    for (int32_t i = 0; i < 7; i++) if (!strncmp(builtins[i], word, len)) names[n++] = builtins[i];
    if (!n) return;
    size_t common = strlen(names[0]);                           /* lo que tienen todos en comun */
    for (int32_t i = 1; i < n; i++) {
        size_t k = 0;
        while (k < common && names[i][k] == names[0][k]) k++;
        common = k;
    }
    if (n == 1) snprintf(K.input, sizeof K.input, "%s ", names[0]);
    else {
        if (common > len) { memcpy(K.input, names[0], common); K.input[common] = 0; }
        char list[512] = "";
        for (int32_t i = 0; i < n; i++) {
            strncat(list, names[i], sizeof list - strlen(list) - 1);
            strncat(list, "  ", sizeof list - strlen(list) - 1);
        }
        print_color(list, COL_ECHO);
    }
    K.cursor = (int32_t)strlen(K.input);
}

static void insert_text(const char *text)
{
    size_t len = strlen(K.input), add = strlen(text);
    if (len + add >= INPUT_LEN) return;
    memmove(K.input + K.cursor + add, K.input + K.cursor, len - (size_t)K.cursor + 1);
    memcpy(K.input + K.cursor, text, add);
    K.cursor += (int32_t)add;
}

static int32_t prev_char(int32_t at)                          /* UTF-8: el comienzo del anterior */
{
    if (at <= 0) return 0;
    at--;
    while (at > 0 && ((unsigned char)K.input[at] & 0xC0) == 0x80) at--;
    return at;
}

static int32_t next_char(int32_t at)
{
    int32_t len = (int32_t)strlen(K.input);
    if (at >= len) return len;
    at++;
    while (at < len && ((unsigned char)K.input[at] & 0xC0) == 0x80) at++;
    return at;
}

static void erase(int32_t from, int32_t to)
{
    if (to <= from) return;
    memmove(K.input + from, K.input + to, strlen(K.input + to) + 1);
    K.cursor = from;
}

static void set_open(bool open)
{
    if (open == K.open) return;
    K.open = open;
    const FwBackend *b = fw__ctx.backend;
    if (open) {
        fw__input_capture(true);
        K.release_next = false;
        if (!fw__input_game_text()) b->platform->text_input(b->self, FW_TRUE);
    } else {
        K.release_next = true;                                  /* el juego no ve el Esc de cerrar */
        if (!fw__input_game_text()) b->platform->text_input(b->self, FW_FALSE);
    }
}

static void history_show(int32_t browse)
{
    K.browse = browse;
    if (browse >= K.nhistory) K.input[0] = 0;
    else snprintf(K.input, sizeof K.input, "%s", K.history[browse]);
    K.cursor = (int32_t)strlen(K.input);
}

static void on_key(int32_t key)
{
    int32_t page = 6;
    switch (key) {
    case FW_KEY_ESCAPE: set_open(false); break;
    case FW_KEY_ENTER: case 88: {                              /* 88: Enter del teclado numerico */
        char line[INPUT_LEN];
        snprintf(line, sizeof line, "%s", K.input);
        K.input[0] = 0;
        K.cursor = 0;
        if (line[0] && (!K.nhistory || strcmp(K.history[K.nhistory - 1], line))) {
            if (K.nhistory == MAX_HISTORY) {
                memmove(K.history[0], K.history[1], sizeof K.history[0] * (MAX_HISTORY - 1));
                K.nhistory--;
            }
            snprintf(K.history[K.nhistory++], INPUT_LEN, "%s", line);
        }
        K.browse = K.nhistory;
        run(line);
        break;
    }
    case FW_KEY_BACKSPACE: erase(prev_char(K.cursor), K.cursor); break;
    case FW_KEY_DELETE:    erase(K.cursor, next_char(K.cursor)); break;
    case FW_KEY_LEFT:      K.cursor = prev_char(K.cursor); break;
    case FW_KEY_RIGHT:     K.cursor = next_char(K.cursor); break;
    case FW_KEY_HOME:      K.cursor = 0; break;
    case FW_KEY_END:       K.cursor = (int32_t)strlen(K.input); break;
    case FW_KEY_UP:        if (K.browse > 0) history_show(K.browse - 1); break;
    case FW_KEY_DOWN:      if (K.browse < K.nhistory) history_show(K.browse + 1); break;
    case FW_KEY_PAGEUP:    K.scroll += page; break;
    case FW_KEY_PAGEDOWN:  K.scroll -= page; break;
    case FW_KEY_TAB:       complete(); break;
    default: break;
    }
    if (K.scroll > K.nlines - 1) K.scroll = K.nlines - 1;
    if (K.scroll < 0) K.scroll = 0;
}

/* ---- Subsistema -------------------------------------------------------------------- */
static bool con_init(void)
{
    free(K.loaded);
    memset(&K, 0, sizeof K);
    K.key = FW_KEY_GRAVE;
    return true;
}

static void con_shutdown(void)
{
    if (K.dirty) save_file();
    free(K.loaded);
    memset(&K, 0, sizeof K);
}

static void con_begin_frame(void)
{
    if (K.release_next) { fw__input_capture(false); K.release_next = false; }
    K.skip_text = false;
    K.nqueue = 0;
    K.read = 0;
    K.nargs = 0;
    for (int32_t i = 0; i < K.ncvars; i++) K.cvars[i].changed = false;
}

static void con_on_event(const FwEvent *ev)
{
    if (ev->type == FW_EV_KEY && ev->b) {
        if (K.key && ev->a == K.key) {
            set_open(!K.open);
            K.skip_text = true;                                 /* la º de la tecla no se escribe */
            return;
        }
        if (K.open) on_key(ev->a);
    } else if (ev->type == FW_EV_TEXT && K.open && !K.skip_text) {
        insert_text(ev->text);
    } else if (ev->type == FW_EV_MOUSE_WHEEL && K.open) {
        K.scroll += ev->fy > 0 ? 3 : -3;
        if (K.scroll > K.nlines - 1) K.scroll = K.nlines - 1;
        if (K.scroll < 0) K.scroll = 0;
    }
}

static void con_end_frame(void)
{
    if (K.dirty) save_file();
    if (!K.open) return;
    bool was = fw__cam_active();
    fw__cam_set_active(false);
    int32_t old_blend = fw__blend_mode();
    fw_set_blend_mode(FW_BLEND_ALPHA);
    float w = (float)fw_screen_width();
    int32_t rows = (fw_screen_height() / 2 - 16) / 10;
    if (rows < 3) rows = 3;
    float h = (float)rows * 10 + 18;
    fw_fill_rect(0, 0, w, h, 0x0E1218E8u);
    fw_fill_rect(0, h, w, 1, 0x5A6A80FFu);
    int32_t last = K.nlines - 1 - K.scroll;                    /* la de mas abajo que se ve */
    for (int32_t r = 0; r < rows; r++) {
        int32_t i = last - (rows - 1 - r);
        if (i < 0) continue;
        int32_t at = (K.first + i) % MAX_LINES;
        fw_draw_debug_text(K.lines[at], 6, 4 + (float)r * 10, K.colors[at]);
    }
    if (K.scroll > 0) fw_draw_debug_text("^", w - 12, 4, COL_ECHO);
    char line[INPUT_LEN + 4];
    snprintf(line, sizeof line, "> %s", K.input);
    float y = h - 12;
    fw_draw_debug_text(line, 6, y, FW_WHITE);
    int32_t chars = 0;                                          /* el cursor, contando letras UTF-8 */
    for (int32_t i = 0; i < K.cursor; i++) if (((unsigned char)K.input[i] & 0xC0) != 0x80) chars++;
    fw_fill_rect(6 + (float)(chars + 2) * 8, y + 8, 7, 1, FW_WHITE);
    fw_set_blend_mode(old_blend);
    fw__cam_set_active(was);
}

static void con_debug_text(char *out, size_t size)
{
    snprintf(out, size, "consola: %s, %d comandos, %d variables", K.open ? "abierta" : "cerrada",
             (int)K.ncmds, (int)K.ncvars);
}

const FwSubsystem fw__console_subsystem = {
    .name = "console",
    .init = con_init,
    .shutdown = con_shutdown,
    .begin_frame = con_begin_frame,
    .on_event = con_on_event,
    .end_frame = con_end_frame,
    .debug_text = con_debug_text,
};

/* ---- API: consola ------------------------------------------------------------------ */
FW_API void   FW_CALL fw_console_set_key(int32_t key) { FW_CHECK_INIT_VOID(); K.key = key; }
FW_API void   FW_CALL fw_console_set_open(FwBool open) { FW_CHECK_INIT_VOID(); set_open(open != 0); }
FW_API FwBool FW_CALL fw_console_is_open(void) { FW_CHECK_INIT(FW_FALSE); return K.open; }
FW_API void   FW_CALL fw_console_print(const char *text) { FW_CHECK_INIT_VOID(); print_color(text, COL_TEXT); }
FW_API void   FW_CALL fw_console_clear(void) { FW_CHECK_INIT_VOID(); K.nlines = K.first = K.scroll = 0; }
FW_API int32_t FW_CALL fw_console_line_count(void) { FW_CHECK_INIT(0); return K.nlines; }

FW_API const char *FW_CALL fw_console_line(int32_t index)
{
    FW_CHECK_INIT("");
    if (index < 0 || index >= K.nlines) return "";
    return K.lines[(K.first + index) % MAX_LINES];
}

FW_API void FW_CALL fw_console_run(const char *line)
{
    FW_CHECK_INIT_VOID();
    if (line) run(line);
}

/* ---- API: comandos ----------------------------------------------------------------- */
FW_API FwBool FW_CALL fw_console_add_command(const char *name, const char *help_text)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!name || !*name || strchr(name, ' ') || strlen(name) >= sizeof K.cmds[0].name) {
        fw__set_error("fw_console_add_command: nombre invalido");
        return FW_FALSE;
    }
    Command *c = find_cmd(name);
    if (!c) {
        if (K.ncmds == MAX_CMDS) { fw__set_error("fw_console_add_command: hasta %d comandos", MAX_CMDS); return FW_FALSE; }
        c = &K.cmds[K.ncmds++];
    }
    snprintf(c->name, sizeof c->name, "%s", name);
    snprintf(c->help, sizeof c->help, "%s", help_text ? help_text : "");
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_console_next(void)
{
    FW_CHECK_INIT(FW_FALSE);
    if (K.read >= K.nqueue) { K.nargs = 0; return FW_FALSE; }
    K.nargs = split(K.queue[K.read++], K.args, MAX_ARGS);
    return FW_TRUE;
}

FW_API const char *FW_CALL fw_console_command(void) { FW_CHECK_INIT(""); return K.nargs ? K.args[0] : ""; }
FW_API int32_t     FW_CALL fw_console_arg_count(void) { FW_CHECK_INIT(0); return K.nargs; }

FW_API const char *FW_CALL fw_console_arg(int32_t index)
{
    FW_CHECK_INIT("");
    return index >= 0 && index < K.nargs ? K.args[index] : "";
}

FW_API float FW_CALL fw_console_arg_number(int32_t index, float fallback)
{
    FW_CHECK_INIT(fallback);
    if (index < 0 || index >= K.nargs) return fallback;
    char *end;
    float f = strtof(K.args[index], &end);
    return end == K.args[index] ? fallback : f;
}

/* ---- API: variables ---------------------------------------------------------------- */
static Cvar *new_cvar(const char *name, const char *fn)
{
    if (!name || !*name || strchr(name, ' ') || strlen(name) >= sizeof K.cvars[0].name) {
        fw__set_error("%s: nombre invalido", fn);
        return NULL;
    }
    if (find_cmd(name)) { fw__set_error("%s: '%s' ya es un comando", fn, name); return NULL; }
    Cvar *v = find_cvar(name);
    if (v) return v;
    if (K.ncvars == MAX_CVARS) { fw__set_error("%s: hasta %d variables", fn, MAX_CVARS); return NULL; }
    v = &K.cvars[K.ncvars++];
    memset(v, 0, sizeof *v);
    snprintf(v->name, sizeof v->name, "%s", name);
    return v;
}

FW_API FwBool FW_CALL fw_cvar_add(const char *name, float value, float min, float max, const char *help_text)
{
    FW_CHECK_INIT(FW_FALSE);
    Cvar *v = new_cvar(name, "fw_cvar_add");
    if (!v) return FW_FALSE;
    if (max < min) { float t = min; min = max; max = t; }
    v->is_text = false;
    v->min = min;
    v->max = max;
    v->value = v->initial = value < min ? min : value > max ? max : value;
    snprintf(v->help, sizeof v->help, "%s", help_text ? help_text : "");
    apply_loaded(v);
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_cvar_add_text(const char *name, const char *value, const char *help_text)
{
    FW_CHECK_INIT(FW_FALSE);
    Cvar *v = new_cvar(name, "fw_cvar_add_text");
    if (!v) return FW_FALSE;
    v->is_text = true;
    snprintf(v->text, sizeof v->text, "%s", value ? value : "");
    snprintf(v->initial_text, sizeof v->initial_text, "%s", v->text);
    snprintf(v->help, sizeof v->help, "%s", help_text ? help_text : "");
    apply_loaded(v);
    return FW_TRUE;
}

FW_API float FW_CALL fw_cvar_get(const char *name)
{
    FW_CHECK_INIT(0);
    Cvar *v = find_cvar(name);
    if (!v) { fw__set_error("fw_cvar_get: no existe '%s'", name ? name : ""); return 0; }
    return v->is_text ? (float)atof(v->text) : v->value;
}

FW_API const char *FW_CALL fw_cvar_get_text(const char *name)
{
    FW_CHECK_INIT("");
    Cvar *v = find_cvar(name);
    if (!v) { fw__set_error("fw_cvar_get_text: no existe '%s'", name ? name : ""); return ""; }
    if (v->is_text) return v->text;
    static char num[32];
    snprintf(num, sizeof num, "%g", (double)v->value);
    return num;
}

FW_API void FW_CALL fw_cvar_set(const char *name, float value)
{
    FW_CHECK_INIT_VOID();
    Cvar *v = find_cvar(name);
    if (!v) { fw__set_error("fw_cvar_set: no existe '%s'", name ? name : ""); return; }
    if (v->is_text) { char t[32]; snprintf(t, sizeof t, "%g", (double)value); set_text(v, t); }
    else set_number(v, value);
}

FW_API void FW_CALL fw_cvar_set_text(const char *name, const char *value)
{
    FW_CHECK_INIT_VOID();
    Cvar *v = find_cvar(name);
    if (!v) { fw__set_error("fw_cvar_set_text: no existe '%s'", name ? name : ""); return; }
    if (v->is_text) set_text(v, value);
    else set_number(v, (float)atof(value ? value : "0"));
}

FW_API FwBool FW_CALL fw_cvar_changed(const char *name)
{
    FW_CHECK_INIT(FW_FALSE);
    Cvar *v = find_cvar(name);
    return v && v->changed;
}

FW_API void FW_CALL fw_cvar_reset(const char *name)
{
    FW_CHECK_INIT_VOID();
    Cvar *v = find_cvar(name);
    if (!v) { fw__set_error("fw_cvar_reset: no existe '%s'", name ? name : ""); return; }
    if (v->is_text) set_text(v, v->initial_text);
    else set_number(v, v->initial);
}

FW_API FwBool FW_CALL fw_cvar_set_file(const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    free(K.loaded);
    K.loaded = NULL;
    K.file[0] = 0;
    if (!path || !*path) return FW_TRUE;
    if (strlen(path) >= sizeof K.file) { fw__set_error("fw_cvar_set_file: ruta muy larga"); return FW_FALSE; }
    snprintf(K.file, sizeof K.file, "%s", path);
    if (fw_replay_is_active()) return FW_TRUE;                 /* la repeticion no depende del archivo */
    const FwBackend *b = fw__ctx.backend;
    if (!b->platform->file_exists(b->self, path)) return FW_TRUE;
    size_t size = 0;
    void *data = b->platform->load_file(b->self, path, &size);
    if (!data) return FW_FALSE;
    K.loaded = malloc(size + 1);
    if (K.loaded) { memcpy(K.loaded, data, size); K.loaded[size] = 0; }
    b->platform->free_file(b->self, data);
    for (int32_t i = 0; i < K.ncvars; i++) apply_loaded(&K.cvars[i]);
    return FW_TRUE;
}
