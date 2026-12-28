/* fw_replay.c - Entrada simulada y partidas grabadas.
 *
 * Un solo punto de paso: fw_frame entrega cada evento de entrada por
 * fw__replay_live (los reales) y fw__replay_inject (los simulados y los de
 * una repeticion). Ahi se graban, se descartan o se agregan; el resto del
 * motor no sabe de donde vino cada evento.
 *
 * Archivo (texto, una linea por cosa):
 *   fw-partida 1
 *   azar <estado de fw_random>   reloj <fw_time al empezar>
 *   s <semilla>                  una por cada fw_random_randomize, en orden
 *   f <delta>                    empieza un frame
 *   e <tipo> <a> <b> <c> <fx> <fy> <texto en hex o ->   evento de ese frame */
#include "fw_internal.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SIM   256
#define MAX_PADS  8

typedef struct { FwEvent ev; int32_t delay; } Sim;
typedef struct { float dt; int32_t first, count; } RFrame;

static struct {
    Sim      sim[MAX_SIM];
    int32_t  nsim;
    uint32_t pads_adding;               /* pads con un "conectado" simulado en camino */
    /* grabando */
    bool     recording;
    char     path[512];
    char    *buf;
    size_t   len, cap;
    int64_t  rec_frames;
    /* repitiendo */
    bool     playing, finished, quit_at_end;
    RFrame  *frames;
    int32_t  nframes, capframes;
    FwEvent *events;
    int32_t  nevents, capevents;
    uint32_t *seeds;
    int32_t  nseeds, capseeds, next_seed;
    int64_t  frame;                     /* frame de la repeticion; -1 antes del primero */
    int32_t  live_key;                  /* tecla real apretada este frame (ignorada) */
    /* reloj del juego (mientras se graba o se repite, y despues) */
    bool     clock_on;
    double   clock;
} RP;

static bool is_input(const FwEvent *ev)
{
    return ev->type == FW_EV_KEY || ev->type == FW_EV_MOUSE_MOVE || ev->type == FW_EV_MOUSE_BUTTON ||
           ev->type == FW_EV_MOUSE_WHEEL || ev->type == FW_EV_TEXT || ev->type == FW_EV_PAD_ADDED ||
           ev->type == FW_EV_PAD_REMOVED || ev->type == FW_EV_PAD_BUTTON || ev->type == FW_EV_PAD_AXIS;
}

/* ---- Grabar ------------------------------------------------------------------------ */
static void put(const char *fmt, ...)
{
    char line[256];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    if (n >= (int)sizeof line) n = (int)sizeof line - 1;
    if (RP.len + (size_t)n + 1 > RP.cap) {
        size_t cap = RP.cap ? RP.cap * 2 : 64 * 1024;
        while (cap < RP.len + (size_t)n + 1) cap *= 2;
        char *p = realloc(RP.buf, cap);
        if (!p) { fw__set_error("fw_record: sin memoria"); return; }
        RP.buf = p;
        RP.cap = cap;
    }
    memcpy(RP.buf + RP.len, line, (size_t)n);
    RP.len += (size_t)n;
    RP.buf[RP.len] = '\0';
}

static void record_event(const FwEvent *ev)
{
    char hex[2 * sizeof ev->text + 1] = "-";
    size_t n = strnlen(ev->text, sizeof ev->text);
    for (size_t i = 0; i < n; i++) snprintf(hex + 2 * i, 3, "%02x", (unsigned char)ev->text[i]);
    put("e %d %d %d %d %.9g %.9g %s\n", (int)ev->type, (int)ev->a, (int)ev->b, (int)ev->c,
        (double)ev->fx, (double)ev->fy, hex);
}

FW_API FwBool FW_CALL fw_record_start(const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!path || !*path || strlen(path) >= sizeof RP.path) { fw__set_error("fw_record_start: ruta invalida"); return FW_FALSE; }
    if (RP.playing) { fw__set_error("fw_record_start: no se puede grabar mientras se repite una partida"); return FW_FALSE; }
    if (RP.recording) fw_record_stop();
    snprintf(RP.path, sizeof RP.path, "%s", path);
    RP.len = 0;
    RP.rec_frames = 0;
    if (!RP.clock_on) { RP.clock_on = true; RP.clock = 0; }
    put("fw-partida 1\nazar %u\nreloj %.17g\n", (unsigned)fw_random_state(), RP.clock);
    RP.recording = true;
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_record_stop(void)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!RP.recording) { fw__set_error("fw_record_stop: no se esta grabando"); return FW_FALSE; }
    RP.recording = false;
    const FwBackend *b = fw__ctx.backend;
    if (!b->platform->save_file(b->self, RP.path, RP.buf ? RP.buf : "", RP.len)) {
        fw__set_error("fw_record_stop: no se pudo guardar '%s'", RP.path);
        return FW_FALSE;
    }
    return FW_TRUE;
}

/* Caja negra: escribir lo grabado hasta ahora sin parar, o tirarlo */
bool fw__record_dump(const char *path)
{
    if (!RP.recording || !fw__ctx.backend) return false;
    const FwBackend *b = fw__ctx.backend;
    return b->platform->save_file(b->self, path && *path ? path : RP.path, RP.buf ? RP.buf : "", RP.len) != 0;
}
void fw__record_discard(void) { RP.recording = false; RP.len = 0; }
const char *fw__record_path(void) { return RP.recording ? RP.path : ""; }

FW_API FwBool  FW_CALL fw_record_is_active(void) { FW_CHECK_INIT(FW_FALSE); return RP.recording; }
FW_API int64_t FW_CALL fw_record_frames(void)    { FW_CHECK_INIT(0); return RP.rec_frames; }

/* ---- Repetir ----------------------------------------------------------------------- */
#define GROW(arr, n, cap) \
    ((n) < (cap) || ((cap) = (cap) ? (cap) * 2 : 256, ((arr) = realloc((arr), (size_t)(cap) * sizeof *(arr))) != NULL))

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static bool parse_line(const char *s, int line)
{
    if (s[0] == 'f' && s[1] == ' ') {
        if (!GROW(RP.frames, RP.nframes, RP.capframes)) return false;
        RFrame *f = &RP.frames[RP.nframes++];
        f->dt = (float)atof(s + 2);
        f->first = RP.nevents;
        f->count = 0;
        return true;
    }
    if (s[0] == 's' && s[1] == ' ') {
        if (!GROW(RP.seeds, RP.nseeds, RP.capseeds)) return false;
        RP.seeds[RP.nseeds++] = (uint32_t)strtoul(s + 2, NULL, 10);
        return true;
    }
    if (s[0] == 'e' && s[1] == ' ') {
        int type, a, b, c;
        float fx, fy;
        char hex[80];
        if (RP.nframes == 0 || sscanf(s + 2, "%d %d %d %d %f %f %79s", &type, &a, &b, &c, &fx, &fy, hex) != 7) {
            fw__set_error("fw_replay_start: linea %d mal escrita", line);
            return false;
        }
        if (!GROW(RP.events, RP.nevents, RP.capevents)) return false;
        FwEvent *ev = &RP.events[RP.nevents++];
        memset(ev, 0, sizeof *ev);
        ev->type = (FwEventType)type;
        ev->a = a; ev->b = b; ev->c = c; ev->fx = fx; ev->fy = fy;
        for (int i = 0; hex[0] != '-' && hex[2 * i] && hex[2 * i + 1] && i < (int)sizeof ev->text - 1; i++)
            ev->text[i] = (char)(hexval(hex[2 * i]) * 16 + hexval(hex[2 * i + 1]));
        RP.frames[RP.nframes - 1].count++;
        return true;
    }
    if (!strncmp(s, "azar ", 5)) { fw_random_seed((uint32_t)strtoul(s + 5, NULL, 10)); return true; }
    if (!strncmp(s, "reloj ", 6)) { RP.clock = atof(s + 6); RP.clock_on = true; return true; }
    if (!strncmp(s, "fw-partida", 10) || !s[0]) return true;
    fw__set_error("fw_replay_start: linea %d desconocida", line);
    return false;
}

FW_API FwBool FW_CALL fw_replay_start(const char *path)
{
    FW_CHECK_INIT(FW_FALSE);
    if (RP.recording) { fw__set_error("fw_replay_start: primero hay que terminar de grabar"); return FW_FALSE; }
    const FwBackend *b = fw__ctx.backend;
    size_t size = 0;
    char *data = path ? b->platform->load_file(b->self, path, &size) : NULL;
    if (!data) { fw__set_error("fw_replay_start: no se pudo leer '%s'", path ? path : ""); return FW_FALSE; }
    if (size < 10 || strncmp(data, "fw-partida", 10) != 0) {
        b->platform->free_file(b->self, data);
        fw__set_error("fw_replay_start: '%s' no es una partida grabada", path);
        return FW_FALSE;
    }
    RP.nframes = RP.nevents = RP.nseeds = RP.next_seed = 0;
    bool ok = true;
    int line = 1;
    for (size_t i = 0; i < size && ok; line++) {
        char row[256];
        size_t n = 0;
        while (i < size && data[i] != '\n') { if (n < sizeof row - 1 && data[i] != '\r') row[n++] = data[i]; i++; }
        i++;
        row[n] = '\0';
        ok = parse_line(row, line);
    }
    b->platform->free_file(b->self, data);
    if (!ok) { RP.nframes = 0; return FW_FALSE; }
    RP.playing = true;
    RP.finished = false;
    RP.frame = -1;
    RP.nsim = 0;                                   /* lo simulado antes no se mezcla */
    return FW_TRUE;
}

FW_API void FW_CALL fw_replay_stop(void)
{
    FW_CHECK_INIT_VOID();
    RP.playing = false;
}

FW_API FwBool  FW_CALL fw_replay_is_active(void) { FW_CHECK_INIT(FW_FALSE); return RP.playing; }
FW_API FwBool  FW_CALL fw_replay_finished(void)  { FW_CHECK_INIT(FW_FALSE); return RP.finished; }
FW_API int64_t FW_CALL fw_replay_frame(void)     { FW_CHECK_INIT(0); return RP.frame < 0 ? 0 : RP.frame; }
FW_API int64_t FW_CALL fw_replay_length(void)    { FW_CHECK_INIT(0); return RP.nframes; }
FW_API int32_t FW_CALL fw_replay_live_key(void)  { FW_CHECK_INIT(FW_KEY_UNKNOWN); return RP.playing ? RP.live_key : FW_KEY_UNKNOWN; }

/* ---- Ganchos del nucleo ------------------------------------------------------------ */

/* Una vez por frame, desde el reloj: el delta grabado o el que se graba */
float fw__replay_delta(float raw)
{
    RP.live_key = FW_KEY_UNKNOWN;
    if (RP.playing) {
        RP.frame++;
        if (RP.frame >= RP.nframes) {
            RP.playing = false;
            RP.finished = true;
            if (RP.quit_at_end) fw__ctx.max_frames = 1;   /* termina este frame, captura y sale */
        } else {
            raw = RP.frames[RP.frame].dt;
        }
    }
    if (RP.recording) {
        put("f %.9g\n", (double)raw);
        RP.rec_frames++;
    }
    if (RP.clock_on) RP.clock += raw;
    return raw;
}

bool fw__replay_clock(double *t)
{
    if (!RP.clock_on) return false;
    *t = RP.clock;
    return true;
}

/* fw_random_randomize: la semilla grabada o la que se graba */
uint32_t fw__replay_seed(uint32_t seed)
{
    if (RP.playing && RP.next_seed < RP.nseeds) return RP.seeds[RP.next_seed++];
    if (RP.recording) put("s %u\n", (unsigned)seed);
    return seed;
}

/* Un evento real: se graba, o se descarta si se esta repitiendo */
bool fw__replay_live(const FwEvent *ev)
{
    if (!is_input(ev)) return true;                /* ventana, salir: siempre */
    if (RP.playing) {
        if (ev->type == FW_EV_KEY && ev->b) RP.live_key = ev->a;   /* para poder cortar la repeticion */
        return false;
    }
    if (RP.recording) record_event(ev);
    return true;
}

void fw__replay_inject(void (*dispatch)(const FwEvent *))
{
    if (RP.playing && RP.frame >= 0 && RP.frame < RP.nframes) {
        const RFrame *f = &RP.frames[RP.frame];
        for (int32_t i = 0; i < f->count; i++) dispatch(&RP.events[f->first + i]);
    }
    if (RP.playing) return;
    int32_t keep = 0;
    for (int32_t i = 0; i < RP.nsim; i++) {
        Sim s = RP.sim[i];
        if (s.delay > 0) { s.delay--; RP.sim[keep++] = s; continue; }
        if (s.ev.type == FW_EV_PAD_ADDED && s.ev.a >= 0 && s.ev.a < MAX_PADS) RP.pads_adding &= ~(1u << s.ev.a);
        if (RP.recording) record_event(&s.ev);
        dispatch(&s.ev);
    }
    RP.nsim = keep;
}

/* ---- Simular ----------------------------------------------------------------------- */
static void queue(FwEventType type, int32_t a, int32_t b, int32_t c, float fx, float fy, int32_t delay)
{
    if (!fw__ctx.initialized) { fw__set_error("fw_input_simulate: fw no esta iniciado"); return; }
    if (RP.nsim == MAX_SIM) { fw__set_error("fw_input_simulate: mas de %d eventos sin entregar", MAX_SIM); return; }
    Sim *s = &RP.sim[RP.nsim++];
    memset(s, 0, sizeof *s);
    s->ev.type = type;
    s->ev.a = a; s->ev.b = b; s->ev.c = c; s->ev.fx = fx; s->ev.fy = fy;
    s->delay = delay;
}

static bool check_key(int32_t key, const char *fn)
{
    if (key > 0 && key < FW_KEY_COUNT) return true;
    fw__set_error("%s: tecla invalida (%d)", fn, (int)key);
    return false;
}

FW_API void FW_CALL fw_input_simulate_key(int32_t key, FwBool down)
{
    if (check_key(key, "fw_input_simulate_key")) queue(FW_EV_KEY, key, down != 0, 0, 0, 0, 0);
}

FW_API void FW_CALL fw_input_simulate_key_tap(int32_t key)
{
    if (!check_key(key, "fw_input_simulate_key_tap")) return;
    queue(FW_EV_KEY, key, 1, 0, 0, 0, 0);
    queue(FW_EV_KEY, key, 0, 0, 0, 0, 1);
}

FW_API void FW_CALL fw_input_simulate_mouse_move(float x, float y) { queue(FW_EV_MOUSE_MOVE, 0, 0, 0, x, y, 0); }

FW_API void FW_CALL fw_input_simulate_mouse_button(int32_t button, FwBool down)
{
    queue(FW_EV_MOUSE_BUTTON, button, down != 0, 0, 0, 0, 0);
}

FW_API void FW_CALL fw_input_simulate_click(float x, float y, int32_t button)
{
    queue(FW_EV_MOUSE_MOVE, 0, 0, 0, x, y, 0);
    queue(FW_EV_MOUSE_BUTTON, button, 1, 0, 0, 0, 0);
    queue(FW_EV_MOUSE_BUTTON, button, 0, 0, 0, 0, 1);
}

FW_API void FW_CALL fw_input_simulate_wheel(float amount) { queue(FW_EV_MOUSE_WHEEL, 0, 0, 0, 0, amount, 0); }

FW_API void FW_CALL fw_input_simulate_text(const char *text)
{
    if (!text || !*text) return;
    queue(FW_EV_TEXT, 0, 0, 0, 0, 0, 0);
    if (RP.nsim > 0 && RP.sim[RP.nsim - 1].ev.type == FW_EV_TEXT)
        snprintf(RP.sim[RP.nsim - 1].ev.text, sizeof RP.sim[0].ev.text, "%s", text);
}

/* Un joystick que no esta conectado se conecta solo antes */
static bool pad_ready(int32_t pad, const char *fn)
{
    if (pad < 0 || pad >= MAX_PADS) { fw__set_error("%s: joystick invalido (%d)", fn, (int)pad); return false; }
    if (!fw_pad_is_connected(pad) && !(RP.pads_adding & (1u << pad))) {
        queue(FW_EV_PAD_ADDED, pad, 0, 0, 0, 0, 0);
        RP.pads_adding |= 1u << pad;
    }
    return true;
}

FW_API void FW_CALL fw_input_simulate_pad_button(int32_t pad, int32_t button, FwBool down)
{
    if (pad_ready(pad, "fw_input_simulate_pad_button")) queue(FW_EV_PAD_BUTTON, pad, button, down != 0, 0, 0, 0);
}

FW_API void FW_CALL fw_input_simulate_pad_axis(int32_t pad, int32_t axis, float value)
{
    if (pad_ready(pad, "fw_input_simulate_pad_axis")) queue(FW_EV_PAD_AXIS, pad, axis, 0, value, 0, 0);
}

FW_API int32_t FW_CALL fw_input_simulate_pending(void) { FW_CHECK_INIT(0); return RP.nsim; }

/* ---- Subsistema -------------------------------------------------------------------- */
static bool rp_init(void)
{
    char *buf = RP.buf;
    size_t cap = RP.cap;
    free(RP.frames); free(RP.events); free(RP.seeds);
    memset(&RP, 0, sizeof RP);
    RP.buf = buf;                                  /* el buffer se reusa entre fw_init */
    RP.cap = cap;
    const char *rec = getenv("FW_RECORD");
    const char *play = getenv("FW_REPLAY");
    if (play && *play) {
        if (fw_replay_start(play)) RP.quit_at_end = true;
        else fw__logf(FW_LOG_ERROR, "FW_REPLAY: %s", fw_last_error());
    } else if (rec && *rec && !fw_record_start(rec)) {
        fw__logf(FW_LOG_ERROR, "FW_RECORD: %s", fw_last_error());
    }
    return true;
}

static void rp_shutdown(void)
{
    if (RP.recording && !fw_record_stop()) fw__logf(FW_LOG_ERROR, "%s", fw_last_error());
    free(RP.buf); free(RP.frames); free(RP.events); free(RP.seeds);
    memset(&RP, 0, sizeof RP);
}

static void rp_debug_text(char *out, size_t size)
{
    if (RP.playing) snprintf(out, size, "repitiendo: frame %lld de %d", (long long)RP.frame, (int)RP.nframes);
    else if (RP.recording) snprintf(out, size, "grabando: %lld frames", (long long)RP.rec_frames);
    else snprintf(out, size, "entrada simulada pendiente: %d", (int)RP.nsim);
}

const FwSubsystem fw__replay_subsystem = {
    .name = "replay",
    .init = rp_init,
    .shutdown = rp_shutdown,
    .debug_text = rp_debug_text,
};
