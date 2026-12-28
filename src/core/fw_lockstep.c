/* fw_lockstep.c - Lockstep sobre fw_net (fw_lockstep.h).
 * Cada jugador, al terminar el paso T, manda su "turno" T+delay: las ordenes
 * que junto y el resumen del paso T. Un paso se simula cuando estan los
 * turnos de todos. En red es una estrella: los clientes le mandan su turno
 * al servidor y el servidor lo reparte. Formato (texto, primera linea):
 *   \1Ls yo jugadores ritmo demora semilla      arranque (servidor -> cliente)
 *   \1Lt paso hay_resumen resumen               turno de un cliente (-> servidor)
 *   \1Lp jugador paso hay_resumen resumen       turno repartido (servidor -> clientes)
 *   \1Lq jugador                                se fue
 * y despues de la primera linea, las ordenes, una por linea. */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MP        FW_LOCKSTEP_MAX_PLAYERS
#define RING      128
#define MAX_DELAY 32
#define MAX_CMDS  1024

typedef struct {
    int32_t  tick;
    uint32_t have, chk_set;
    uint32_t chk[MP];
    char    *cmds[MP];
} Turn;

static struct {
    bool     running, in_tick, waiting;
    int32_t  players, me, rate, delay, next, cur, waiting_for, desync;
    uint32_t seed, gone;
    int32_t  peer_of[MP];
    Turn     ring[RING];
    double   acc;
    char    *pending;
    size_t   plen, pcap;
    bool     has_chk;
    uint32_t chk;
    int32_t  ncmd;
    int32_t  cmd_player[MAX_CMDS];
    char    *cmd_text[MAX_CMDS];
    char    *cmd_buf;
} L;

static void clear_ring(void)
{
    for (int32_t i = 0; i < RING; i++) {
        for (int32_t p = 0; p < MP; p++) free(L.ring[i].cmds[p]);
        memset(&L.ring[i], 0, sizeof L.ring[i]);
        L.ring[i].tick = -1;
    }
}

static void reset(void)
{
    clear_ring();
    free(L.pending); free(L.cmd_buf);
    memset(&L, 0, sizeof L);
    for (int32_t i = 0; i < RING; i++) L.ring[i].tick = -1;
    L.cur = -1; L.desync = -1; L.waiting_for = -1;
}

static bool ls_init(void) { memset(&L, 0, sizeof L); reset(); return true; }
static void ls_shutdown(void) { reset(); }

static void ls_begin_frame(void)
{
    if (!L.running) return;
    L.acc += fw_delta();
    double most = 8.0 / L.rate;                       /* atrasado: no correr de mas */
    if (L.acc > most) L.acc = most;
}

static void ls_debug_text(char *out, size_t size)
{
    if (!L.running) snprintf(out, size, "lockstep: apagado");
    else snprintf(out, size, "lockstep: paso %d, %d jugadores%s", (int)L.next, (int)L.players,
                  L.waiting ? ", esperando" : "");
}

const FwSubsystem fw__lockstep_subsystem = {
    .name = "lockstep",
    .init = ls_init,
    .shutdown = ls_shutdown,
    .begin_frame = ls_begin_frame,
    .debug_text = ls_debug_text,
};

/* ---- Turnos ---------------------------------------------------------------- */

static Turn *slot(int32_t tick)
{
    Turn *s = &L.ring[tick % RING];
    if (s->tick != tick) {
        for (int32_t p = 0; p < MP; p++) free(s->cmds[p]);
        memset(s, 0, sizeof *s);
        s->tick = tick;
    }
    return s;
}

static void store(int32_t player, int32_t tick, bool has_chk, uint32_t chk, const char *cmds)
{
    if (player < 0 || player >= L.players || tick < L.next || tick >= L.next + RING - 1) return;
    Turn *s = slot(tick);
    if (s->have & (1u << player)) return;                       /* repetido */
    s->have |= 1u << player;
    if (has_chk) { s->chk_set |= 1u << player; s->chk[player] = chk; }
    if (cmds && *cmds) {
        size_t n = strlen(cmds) + 1;
        s->cmds[player] = malloc(n);
        if (s->cmds[player]) memcpy(s->cmds[player], cmds, n);
    }
}

static int32_t missing(int32_t tick)
{
    if (tick < L.delay) return -1;                              /* los primeros van vacios */
    Turn *s = slot(tick);
    for (int32_t p = 0; p < L.players; p++)
        if (!(s->have & (1u << p)) && !(L.gone & (1u << p))) return p;
    return -1;
}

/* Arma "\1L<tipo> ...\n<ordenes>" (la cabecera ya escrita en head) */
static char *message(const char *head, const char *cmds)
{
    size_t a = strlen(head), b = cmds ? strlen(cmds) : 0;
    char *m = malloc(a + b + 2);
    if (!m) return NULL;
    memcpy(m, head, a);
    m[a] = '\n';
    if (b) memcpy(m + a + 1, cmds, b);
    m[a + 1 + b] = '\0';
    return m;
}

static void relay(int32_t player, int32_t tick, bool has_chk, uint32_t chk, const char *cmds, int32_t skip_peer)
{
    char head[96];
    snprintf(head, sizeof head, "\1Lp %d %d %d %u", (int)player, (int)tick, has_chk ? 1 : 0, (unsigned)chk);
    char *m = message(head, cmds);
    if (!m) return;
    for (int32_t p = 1; p < L.players; p++)
        if (L.peer_of[p] && L.peer_of[p] != skip_peer && !(L.gone & (1u << p))) fw_net_send(L.peer_of[p], m);
    free(m);
}

/* Termina el paso que se simulo: mi turno para dentro de 'delay' pasos */
static void finish_tick(void)
{
    int32_t tick = L.cur + L.delay;
    const char *cmds = L.pending ? L.pending : "";
    store(L.me, tick, L.has_chk, L.chk, cmds);
    if (fw_net_is_host() && L.players > 1) relay(L.me, tick, L.has_chk, L.chk, cmds, 0);
    else if (!fw_net_is_host() && fw_net_is_connected() && L.players > 1) {
        char head[80];
        snprintf(head, sizeof head, "\1Lt %d %d %u", (int)tick, L.has_chk ? 1 : 0, (unsigned)L.chk);
        char *m = message(head, cmds);
        if (m) { fw_net_send(FW_NET_SERVER, m); free(m); }
    }
    L.plen = 0;
    if (L.pending) L.pending[0] = '\0';
    L.has_chk = false;
    L.in_tick = false;
    L.next = L.cur + 1;
}

static void check_sums(const Turn *s)
{
    if (L.desync >= 0) return;
    bool first = true;
    uint32_t v = 0;
    for (int32_t p = 0; p < L.players; p++) {
        if (!(s->chk_set & (1u << p)) || (L.gone & (1u << p))) continue;
        if (first) { v = s->chk[p]; first = false; }
        else if (s->chk[p] != v) { L.desync = s->tick - L.delay; return; }
    }
}

static void load_commands(const Turn *s)
{
    free(L.cmd_buf);
    L.cmd_buf = NULL;
    L.ncmd = 0;
    size_t total = 0;
    for (int32_t p = 0; p < L.players; p++) total += s->cmds[p] ? strlen(s->cmds[p]) + 1 : 0;
    if (!total) return;
    L.cmd_buf = malloc(total);
    if (!L.cmd_buf) return;
    char *w = L.cmd_buf;
    for (int32_t p = 0; p < L.players; p++) {                    /* en orden de jugador: igual en todos */
        if (!s->cmds[p]) continue;
        size_t n = strlen(s->cmds[p]);
        memcpy(w, s->cmds[p], n + 1);
        char *line = w;
        while (line && L.ncmd < MAX_CMDS) {
            char *nl = strchr(line, '\n');
            if (nl) *nl = '\0';
            if (*line) { L.cmd_player[L.ncmd] = p; L.cmd_text[L.ncmd] = line; L.ncmd++; }
            line = nl ? nl + 1 : NULL;
        }
        w += n + 1;
    }
}

/* ---- Mensajes de la red (los llama fw_net.c) -------------------------------- */

static int32_t player_of_peer(int32_t peer)
{
    for (int32_t p = 1; p < L.players; p++) if (L.peer_of[p] == peer) return p;
    return -1;
}

void fw__lockstep_message(int32_t peer, const char *text)
{
    char type = text[2];
    const char *body = strchr(text, '\n');
    body = body ? body + 1 : "";
    if (type == 's') {
        int me = 0, players = 0, rate = 0, delay = 0;
        unsigned seed = 0;
        if (sscanf(text + 3, "%d %d %d %d %u", &me, &players, &rate, &delay, &seed) != 5) return;
        if (players < 1 || players > MP || me < 0 || me >= players || rate < 1 || delay < 1) return;
        reset();
        L.running = true;
        L.me = me; L.players = players; L.rate = rate; L.delay = delay; L.seed = seed;
        return;
    }
    if (!L.running) return;
    if (type == 't' && fw_net_is_host()) {
        int tick = 0, has = 0;
        unsigned chk = 0;
        int32_t p = player_of_peer(peer);
        if (p < 0 || sscanf(text + 3, "%d %d %u", &tick, &has, &chk) != 3) return;
        store(p, tick, has != 0, chk, body);
        relay(p, tick, has != 0, chk, body, peer);
        return;
    }
    if (type == 'p') {
        int p = 0, tick = 0, has = 0;
        unsigned chk = 0;
        if (sscanf(text + 3, "%d %d %d %u", &p, &tick, &has, &chk) != 4) return;
        store(p, tick, has != 0, chk, body);
        return;
    }
    if (type == 'q') {
        int p = -1;
        if (sscanf(text + 3, "%d", &p) == 1 && p >= 0 && p < MP) L.gone |= 1u << p;
    }
}

void fw__lockstep_peer_gone(int32_t peer)
{
    if (!L.running) return;
    if (fw_net_is_host()) {
        int32_t p = player_of_peer(peer);
        if (p < 0) return;
        L.gone |= 1u << p;
        char m[32];
        snprintf(m, sizeof m, "\1Lq %d", (int)p);
        for (int32_t q = 1; q < L.players; q++)
            if (q != p && L.peer_of[q] && !(L.gone & (1u << q))) fw_net_send(L.peer_of[q], m);
        return;
    }
    if (peer == FW_NET_SERVER)                                   /* sin servidor: se sigue solo */
        for (int32_t p = 0; p < L.players; p++) if (p != L.me) L.gone |= 1u << p;
}

/* ---- API --------------------------------------------------------------------- */

FW_API FwBool FW_CALL fw_lockstep_start(int32_t tick_rate, int32_t delay, uint32_t seed)
{
    FW_CHECK_INIT(FW_FALSE);
    if (tick_rate < 1 || tick_rate > 240 || delay < 1 || delay > MAX_DELAY) {
        fw__set_error("fw_lockstep_start: ritmo (1..240) o demora (1..%d) invalidos", MAX_DELAY);
        return FW_FALSE;
    }
    if (fw_net_is_connected() && !fw_net_is_host()) {
        fw__set_error("fw_lockstep_start: arranca el servidor; el cliente espera su aviso");
        return FW_FALSE;
    }
    int32_t peers = fw_net_is_host() ? fw_net_peer_count() : 0;
    if (peers + 1 > MP) { fw__set_error("fw_lockstep_start: maximo %d jugadores", MP); return FW_FALSE; }
    reset();
    L.running = true;
    L.players = peers + 1; L.me = 0; L.rate = tick_rate; L.delay = delay; L.seed = seed;
    for (int32_t i = 0; i < peers; i++) {
        L.peer_of[i + 1] = fw_net_peer(i);
        char m[96];
        snprintf(m, sizeof m, "\1Ls %d %d %d %d %u", (int)(i + 1), (int)L.players, (int)tick_rate,
                 (int)delay, (unsigned)seed);
        fw_net_send(L.peer_of[i + 1], m);
    }
    return FW_TRUE;
}

FW_API void     FW_CALL fw_lockstep_stop(void)        { FW_CHECK_INIT_VOID(); reset(); }
FW_API FwBool   FW_CALL fw_lockstep_running(void)     { FW_CHECK_INIT(FW_FALSE); return L.running; }
FW_API int32_t  FW_CALL fw_lockstep_players(void)     { FW_CHECK_INIT(0); return L.players; }
FW_API int32_t  FW_CALL fw_lockstep_me(void)          { FW_CHECK_INIT(0); return L.me; }
FW_API uint32_t FW_CALL fw_lockstep_seed(void)        { FW_CHECK_INIT(0); return L.seed; }
FW_API int32_t  FW_CALL fw_lockstep_tick(void)        { FW_CHECK_INIT(0); return L.cur < 0 ? 0 : L.cur; }
FW_API float    FW_CALL fw_lockstep_tick_seconds(void){ FW_CHECK_INIT(0); return L.rate ? 1.0f / (float)L.rate : 0; }
FW_API int32_t  FW_CALL fw_lockstep_desync_tick(void) { FW_CHECK_INIT(-1); return L.desync; }
FW_API FwBool   FW_CALL fw_lockstep_waiting(void)     { FW_CHECK_INIT(FW_FALSE); return L.waiting; }
FW_API int32_t  FW_CALL fw_lockstep_waiting_for(void) { FW_CHECK_INIT(-1); return L.waiting ? L.waiting_for : -1; }

FW_API FwBool FW_CALL fw_lockstep_player_left(int32_t player)
{
    FW_CHECK_INIT(FW_FALSE);
    return player >= 0 && player < MP && (L.gone & (1u << player)) != 0;
}

FW_API void FW_CALL fw_lockstep_send(const char *command)
{
    FW_CHECK_INIT_VOID();
    if (!command || !*command) return;
    size_t n = strlen(command);
    if (L.plen + n + 2 > L.pcap) {
        size_t cap = (L.plen + n + 2) * 2 + 64;
        char *p = realloc(L.pending, cap);
        if (!p) { fw__set_error("fw_lockstep_send: sin memoria"); return; }
        L.pending = p; L.pcap = cap;
    }
    if (L.plen) L.pending[L.plen++] = '\n';
    for (size_t i = 0; i < n; i++)                               /* una orden, una linea */
        L.pending[L.plen++] = command[i] == '\n' || command[i] == '\r' ? ' ' : command[i];
    L.pending[L.plen] = '\0';
}

FW_API FwBool FW_CALL fw_lockstep_next_tick(void)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!L.running) return FW_FALSE;
    if (L.in_tick) finish_tick();
    fw__net_pump();                                              /* lo que llego recien */
    L.ncmd = 0;
    double len = 1.0 / L.rate;
    if (L.acc + 1e-9 < len) { L.waiting = false; return FW_FALSE; }
    int32_t m = missing(L.next);
    if (m >= 0) { L.waiting = true; L.waiting_for = m; return FW_FALSE; }
    L.waiting = false;
    L.acc -= len;
    L.cur = L.next;
    L.in_tick = true;
    Turn *s = slot(L.cur);
    if (L.cur >= L.delay) check_sums(s);
    load_commands(s);
    return FW_TRUE;
}

FW_API int32_t FW_CALL fw_lockstep_command_count(void) { FW_CHECK_INIT(0); return L.in_tick ? L.ncmd : 0; }

FW_API int32_t FW_CALL fw_lockstep_command_player(int32_t index)
{
    FW_CHECK_INIT(-1);
    return L.in_tick && index >= 0 && index < L.ncmd ? L.cmd_player[index] : -1;
}

FW_API const char *FW_CALL fw_lockstep_command_text(int32_t index)
{
    FW_CHECK_INIT("");
    return L.in_tick && index >= 0 && index < L.ncmd ? L.cmd_text[index] : "";
}

FW_API void FW_CALL fw_lockstep_checksum(uint32_t value)
{
    FW_CHECK_INIT_VOID();
    if (!L.in_tick) { fw__set_error("fw_lockstep_checksum: va adentro de un paso (fw_lockstep_next_tick)"); return; }
    L.has_chk = true;
    L.chk = value;
}

FW_API uint32_t FW_CALL fw_lockstep_mix(uint32_t hash, int32_t value)
{
    if (!hash) hash = 2166136261u;                               /* FNV-1a */
    uint32_t v = (uint32_t)value;
    for (int i = 0; i < 4; i++) { hash ^= (v >> (8 * i)) & 0xFFu; hash *= 16777619u; }
    return hash;
}

FW_API float FW_CALL fw_lockstep_alpha(void)
{
    FW_CHECK_INIT(0);
    if (!L.running || L.waiting) return L.running ? 1.0f : 0;
    float a = (float)(L.acc * L.rate);
    return a < 0 ? 0 : a > 1 ? 1 : a;
}
