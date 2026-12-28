/* fw_rollback.c - Red con rollback (fw_rollback.h).
 *
 * F es el proximo frame nuevo. Los botones van en un anillo por jugador
 * (sabido o no, y lo que se uso al simular). Al empezar cada frame se guarda
 * una copia del estado; si llega un boton distinto del adivinado para un
 * frame t < F, en el proximo fw_rollback_next_frame se vuelve a la copia de
 * t y se simula t..F de corrido. Mensajes por fw_net (texto, estrella como
 * fw_lockstep: el servidor reparte):
 *   \1Rs yo jugadores demora tamano       arranque (servidor -> cliente)
 *   \1Ri jugador frame botones            botones de un frame
 *   \1Rc jugador frame resumen            resumen del estado al empezar ese frame */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MP     FW_ROLLBACK_MAX_PLAYERS
#define AHEAD  FW_ROLLBACK_MAX_AHEAD
#define RING   128
#define SAVES  (AHEAD + 4)
#define MAX_STATE (1 << 16)
#define MAX_DELAY 16
#define MAX_LAG   120
#define CHECK_EVERY 15

typedef struct { int32_t frame, value, used; bool known, guessed; } Input;
typedef struct { int32_t release, frame, value; } Late;

static struct {
    bool     running, in_frame, waiting, resim;
    int32_t  players, me, delay, size, rate;
    int32_t  next;            /* F: proximo frame nuevo */
    int32_t  cur, target;     /* simulando cur; termina en target */
    int32_t  redo_from;       /* frame mas viejo a corregir (INT32_MAX = nada) */
    int32_t  real;            /* cuantos frames nuevos van (para la demora simulada) */
    double   acc;
    int32_t  local[MP];       /* lo ultimo que dijo set_input */
    Input    in[MP][RING];
    int32_t  last_known[MP];  /* ultimo frame sabido seguido desde 0 */
    int32_t  lag[MP];
    Late     late[MP][MAX_LAG + MAX_DELAY + 4];
    int32_t  nlate[MP];
    int32_t *state, *saves;
    int32_t  save_frame[SAVES];
    uint32_t rnd;
    int32_t  rollbacks, depth, desync, checked;
    uint32_t chk_frame[RING];
    uint32_t chk[RING][MP];
    uint32_t chk_have[RING];
    int32_t  chk_tag[RING];
    uint32_t gone;
    int32_t  peer_of[MP];
} RB;

static void reset(void)
{
    free(RB.state);
    free(RB.saves);
    memset(&RB, 0, sizeof RB);
    RB.desync = -1;
    RB.rate = 60;
}

static bool rb_init(void) { memset(&RB, 0, sizeof RB); reset(); return true; }
static void rb_shutdown(void) { reset(); }

static void rb_begin_frame(void)
{
    if (!RB.running) return;
    RB.acc += fw_delta();
    if (RB.rate > 0 && RB.acc > 4.0 / RB.rate) RB.acc = 4.0 / RB.rate;   /* atrasado: no correr de mas */
}

static void rb_debug_text(char *out, size_t size)
{
    if (!RB.running) snprintf(out, size, "rollback: apagado");
    else snprintf(out, size, "rollback: frame %d, confirmado %d, %d correcciones%s", (int)RB.next,
                  (int)fw_rollback_confirmed_frame(), (int)RB.rollbacks, RB.waiting ? ", esperando" : "");
}

const FwSubsystem fw__rollback_subsystem = {
    .name = "rollback",
    .init = rb_init,
    .shutdown = rb_shutdown,
    .begin_frame = rb_begin_frame,
    .debug_text = rb_debug_text,
};

/* ---- Botones ---------------------------------------------------------------- */
static Input *slot(int32_t p, int32_t frame)
{
    Input *s = &RB.in[p][frame % RING];
    if (s->frame != frame) memset(s, 0, sizeof *s), s->frame = frame;
    return s;
}

static void advance_known(int32_t p)
{
    while (true) {
        int32_t f = RB.last_known[p] + 1;
        Input *s = &RB.in[p][f % RING];
        if (s->frame != f || !s->known) break;
        RB.last_known[p] = f;
    }
}

static void learn(int32_t p, int32_t frame, int32_t value)
{
    if (p < 0 || p >= RB.players || frame < RB.delay) return;
    if (frame <= RB.next - RING + AHEAD + 2) return;                /* muy viejo */
    Input *s = slot(p, frame);
    if (s->known) return;
    s->known = true;
    s->value = value;
    if (frame < RB.next && s->guessed && s->used != value && frame < RB.redo_from)
        RB.redo_from = frame;                                       /* se adivino mal: corregir */
    advance_known(p);
}

static int32_t value_for(int32_t p, int32_t frame, bool *guessed)
{
    *guessed = false;
    if (frame < RB.delay) return 0;
    Input *s = &RB.in[p][frame % RING];
    if (s->frame == frame && s->known) return s->value;
    *guessed = true;
    int32_t k = RB.last_known[p];                                   /* lo ultimo sabido */
    if (k < RB.delay) return 0;
    Input *last = &RB.in[p][k % RING];
    return last->frame == k ? last->value : 0;
}

static void send_text(const char *m, int32_t skip_peer)
{
    if (!fw_net_is_connected()) return;
    if (!fw_net_is_host()) { if (RB.me != 0) fw_net_broadcast(m); return; }
    for (int32_t p = 1; p < RB.players; p++)
        if (RB.peer_of[p] && RB.peer_of[p] != skip_peer && !(RB.gone & (1u << p))) fw_net_send(RB.peer_of[p], m);
}

static bool online(void) { return fw_net_is_connected() && RB.players > 1 && (fw_net_is_host() ? fw_net_peer_count() > 0 : true); }

static void publish(int32_t p, int32_t frame, int32_t value)
{
    if (RB.lag[p] > 0 && !online()) {                               /* sin red: llega tarde */
        if (RB.nlate[p] < (int32_t)(sizeof RB.late[p] / sizeof RB.late[p][0]))
            RB.late[p][RB.nlate[p]++] = (Late){ RB.real + RB.lag[p], frame, value };
        if (p != RB.me) return;
    }
    learn(p, frame, value);
    if (online() && p == RB.me) {
        char m[64];
        snprintf(m, sizeof m, "\1Ri %d %d %d", (int)p, (int)frame, (int)value);
        send_text(m, 0);
    }
}

static void release_late(void)
{
    for (int32_t p = 0; p < RB.players; p++) {
        int32_t k = 0;
        for (int32_t i = 0; i < RB.nlate[p]; i++) {
            Late l = RB.late[p][i];
            if (l.release <= RB.real) learn(p, l.frame, l.value);
            else RB.late[p][k++] = l;
        }
        RB.nlate[p] = k;
    }
}

/* ---- Estado --------------------------------------------------------------- */
static uint32_t hash_state(const int32_t *s)
{
    uint32_t h = 2166136261u;
    for (int32_t i = 0; i < RB.size; i++) {
        uint32_t v = (uint32_t)s[i];
        for (int k = 0; k < 4; k++) { h ^= (v >> (8 * k)) & 0xFFu; h *= 16777619u; }
    }
    return h;
}

static void note_checksum(int32_t p, int32_t frame, uint32_t value)
{
    int32_t i = frame % RING;
    if (RB.chk_tag[i] != frame) { RB.chk_tag[i] = frame; RB.chk_have[i] = 0; }
    RB.chk[i][p] = value;
    RB.chk_have[i] |= 1u << p;
    uint32_t mine = 1u << RB.me;
    if ((RB.chk_have[i] & mine) && RB.chk[i][p] != RB.chk[i][RB.me] && RB.desync < 0) RB.desync = frame;
}

static int32_t confirmed(void)
{
    int32_t c = RB.next;
    for (int32_t p = 0; p < RB.players; p++) {
        if (RB.gone & (1u << p)) continue;
        if (RB.last_known[p] + 1 < c) c = RB.last_known[p] + 1;
    }
    return c < RB.delay ? (RB.next < RB.delay ? RB.next : RB.delay) : c;
}

/* Frames ya sin nada adivinado: su estado inicial es definitivo; se compara */
static void send_checksums(void)
{
    int32_t c = confirmed();
    if (RB.redo_from < c) c = RB.redo_from;
    if (c > RB.next) c = RB.next;
    for (int32_t f = RB.checked + 1; f < c; f++) {
        if (f % CHECK_EVERY) continue;
        int32_t k = f % SAVES;
        if (RB.save_frame[k] != f) continue;
        uint32_t h = hash_state(RB.saves + (size_t)k * RB.size);
        note_checksum(RB.me, f, h);
        if (online()) {
            char m[64];
            snprintf(m, sizeof m, "\1Rc %d %d %u", (int)RB.me, (int)f, (unsigned)h);
            send_text(m, 0);
        }
    }
    if (c - 1 > RB.checked) RB.checked = c - 1;
}

static void begin_sim_frame(int32_t f)
{
    int32_t k = f % SAVES;
    memcpy(RB.saves + (size_t)k * RB.size, RB.state, (size_t)RB.size * sizeof *RB.state);
    RB.save_frame[k] = f;
    RB.cur = f;
    RB.resim = f < RB.target;
    RB.rnd = (uint32_t)f * 2654435761u ^ 0x5bd1e995u;
    for (int32_t p = 0; p < RB.players; p++) {
        bool g;
        int32_t v = value_for(p, f, &g);
        Input *s = slot(p, f);
        s->used = v;
        s->guessed = g;
    }
    RB.in_frame = true;
}

/* ---- Red ------------------------------------------------------------------- */
void fw__rollback_message(int32_t peer, const char *text)
{
    int a = 0, b = 0, c = 0, d = 0;
    unsigned u = 0;
    if (text[2] == 's' && sscanf(text + 3, "%d %d %d %d", &a, &b, &c, &d) == 4) {
        if (fw_net_is_host()) return;
        if (!fw_rollback_start(b, c, d)) return;
        RB.me = a;
        return;
    }
    if (!RB.running) return;
    if (text[2] == 'i' && sscanf(text + 3, "%d %d %d", &a, &b, &c) == 3) {
        if (fw_net_is_host() && (a <= 0 || a >= RB.players || RB.peer_of[a] != peer)) return;
        learn(a, b, c);
        if (fw_net_is_host()) send_text(text, peer);                /* repartir */
    } else if (text[2] == 'c' && sscanf(text + 3, "%d %d %u", &a, &b, &u) == 3) {
        if (a < 0 || a >= RB.players || a == RB.me) return;
        note_checksum(a, b, u);
        if (fw_net_is_host()) send_text(text, peer);
    }
}

void fw__rollback_peer_gone(int32_t peer)
{
    if (!RB.running) return;
    for (int32_t p = 0; p < RB.players; p++)
        if (RB.peer_of[p] == peer && p != RB.me) RB.gone |= 1u << p;
    if (!fw_net_is_host()) RB.gone |= 1u;                          /* sin servidor no llega nada */
}

/* ---- API ------------------------------------------------------------------- */
FW_API FwBool FW_CALL fw_rollback_start(int32_t players, int32_t delay, int32_t size)
{
    FW_CHECK_INIT(FW_FALSE);
    bool host = fw_net_is_connected() && fw_net_is_host();
    if (host) players = fw_net_peer_count() + 1;
    if (players < 1 || players > MP) { fw__set_error("fw_rollback_start: de 1 a %d jugadores", MP); return FW_FALSE; }
    if (delay < 0 || delay > MAX_DELAY) { fw__set_error("fw_rollback_start: demora de 0 a %d frames", MAX_DELAY); return FW_FALSE; }
    if (size < 1 || size > MAX_STATE) { fw__set_error("fw_rollback_start: estado de 1 a %d enteros", MAX_STATE); return FW_FALSE; }
    reset();
    RB.state = calloc((size_t)size, sizeof *RB.state);
    RB.saves = calloc((size_t)size * SAVES, sizeof *RB.saves);
    if (!RB.state || !RB.saves) { reset(); fw__set_error("fw_rollback_start: sin memoria"); return FW_FALSE; }
    RB.running = true;
    RB.players = players;
    RB.delay = delay;
    RB.size = size;
    RB.redo_from = INT32_MAX;
    RB.checked = -1;
    for (int32_t p = 0; p < MP; p++) RB.last_known[p] = delay - 1;
    for (int32_t i = 0; i < SAVES; i++) RB.save_frame[i] = -1;
    for (int32_t i = 0; i < RING; i++) RB.chk_tag[i] = -1;
    if (host) {
        for (int32_t i = 1; i < players; i++) {
            RB.peer_of[i] = fw_net_peer(i - 1);
            char m[64];
            snprintf(m, sizeof m, "\1Rs %d %d %d %d", (int)i, (int)players, (int)delay, (int)size);
            fw_net_send(RB.peer_of[i], m);
        }
    }
    return FW_TRUE;
}

FW_API void    FW_CALL fw_rollback_stop(void)     { FW_CHECK_INIT_VOID(); reset(); }
FW_API FwBool  FW_CALL fw_rollback_running(void)  { FW_CHECK_INIT(FW_FALSE); return RB.running; }
FW_API int32_t FW_CALL fw_rollback_players(void)  { FW_CHECK_INIT(0); return RB.players; }
FW_API int32_t FW_CALL fw_rollback_me(void)       { FW_CHECK_INIT(0); return RB.me; }
FW_API void    FW_CALL fw_rollback_set_rate(int32_t fps) { FW_CHECK_INIT_VOID(); RB.rate = fps < 0 ? 0 : fps; }

FW_API void FW_CALL fw_rollback_set_lag(int32_t player, int32_t frames)
{
    FW_CHECK_INIT_VOID();
    if (player < 0 || player >= MP) return;
    RB.lag[player] = frames < 0 ? 0 : frames > MAX_LAG ? MAX_LAG : frames;
}

FW_API void FW_CALL fw_rollback_set_input(int32_t player, int32_t buttons)
{
    FW_CHECK_INIT_VOID();
    if (!RB.running || player < 0 || player >= RB.players) return;
    if (online() && player != RB.me) return;                       /* en red solo los mios */
    RB.local[player] = buttons;
}

FW_API FwBool FW_CALL fw_rollback_next_frame(void)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!RB.running) return FW_FALSE;
    if (RB.in_frame) {                                              /* termino el que se simulaba */
        RB.in_frame = false;
        if (RB.cur < RB.target) { begin_sim_frame(RB.cur + 1); return FW_TRUE; }
        RB.next = RB.target + 1;
        RB.resim = false;
        send_checksums();
        return FW_FALSE;
    }
    fw__net_pump();
    if (RB.rate > 0) {
        double len = 1.0 / RB.rate;
        if (RB.acc + 1e-9 < len) { RB.waiting = false; return FW_FALSE; }
        if (RB.next - confirmed() >= AHEAD) { RB.waiting = true; return FW_FALSE; }
        RB.acc -= len;
    } else if (RB.next - confirmed() >= AHEAD) {
        RB.waiting = true;
        RB.real++;
        release_late();
        return FW_FALSE;
    }
    RB.waiting = false;
    RB.real++;
    bool on = online();
    for (int32_t p = 0; p < RB.players; p++)                        /* los mios, para dentro de 'demora' */
        if (on ? p == RB.me : true) publish(p, RB.next + RB.delay, RB.local[p]);
    release_late();
    RB.target = RB.next;
    int32_t from = RB.next;
    if (RB.redo_from < RB.next && RB.save_frame[RB.redo_from % SAVES] == RB.redo_from) {
        from = RB.redo_from;                                        /* volver y rehacer */
        memcpy(RB.state, RB.saves + (size_t)(from % SAVES) * RB.size, (size_t)RB.size * sizeof *RB.state);
        RB.rollbacks++;
        RB.depth = RB.next - from;
    }
    RB.redo_from = INT32_MAX;
    begin_sim_frame(from);
    return FW_TRUE;
}

FW_API int32_t FW_CALL fw_rollback_frame(void) { FW_CHECK_INIT(0); return RB.cur; }

FW_API int32_t FW_CALL fw_rollback_input(int32_t player)
{
    FW_CHECK_INIT(0);
    if (!RB.in_frame || player < 0 || player >= RB.players) return 0;
    return RB.in[player][RB.cur % RING].used;
}

FW_API FwBool FW_CALL fw_rollback_input_guessed(int32_t player)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!RB.in_frame || player < 0 || player >= RB.players) return FW_FALSE;
    return RB.in[player][RB.cur % RING].guessed;
}

FW_API FwBool FW_CALL fw_rollback_resimulating(void) { FW_CHECK_INIT(FW_FALSE); return RB.in_frame && RB.resim; }

FW_API void FW_CALL fw_rollback_set(int32_t index, int32_t value)
{
    FW_CHECK_INIT_VOID();
    if (!RB.running || index < 0 || index >= RB.size) { fw__set_error("fw_rollback_set: indice %d fuera del estado", (int)index); return; }
    RB.state[index] = value;
}

FW_API int32_t FW_CALL fw_rollback_get(int32_t index)
{
    FW_CHECK_INIT(0);
    if (!RB.running || index < 0 || index >= RB.size) return 0;
    return RB.state[index];
}

FW_API int32_t FW_CALL fw_rollback_random(int32_t max)
{
    FW_CHECK_INIT(0);
    if (max <= 0) return 0;
    uint32_t x = RB.rnd ? RB.rnd : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    RB.rnd = x;
    return (int32_t)(x % (uint32_t)max);
}

FW_API int32_t FW_CALL fw_rollback_rollbacks(void)       { FW_CHECK_INIT(0); return RB.rollbacks; }
FW_API int32_t FW_CALL fw_rollback_last_depth(void)      { FW_CHECK_INIT(0); return RB.depth; }
FW_API int32_t FW_CALL fw_rollback_confirmed_frame(void) { FW_CHECK_INIT(0); return RB.running ? confirmed() : 0; }
FW_API FwBool  FW_CALL fw_rollback_waiting(void)         { FW_CHECK_INIT(FW_FALSE); return RB.waiting; }
FW_API int32_t FW_CALL fw_rollback_desync_frame(void)    { FW_CHECK_INIT(-1); return RB.desync; }

FW_API FwBool FW_CALL fw_rollback_player_left(int32_t player)
{
    FW_CHECK_INIT(FW_FALSE);
    return player >= 0 && player < MP && (RB.gone & (1u << player)) != 0;
}
