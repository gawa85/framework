/* fw_net.c - Mensajes sobre conexiones de flujo (FwNetApi del backend).
 * Responsabilidades: armar/desarmar mensajes (4 bytes de largo + texto),
 * llevar los pares y encolar eventos. Los bytes los mueve el backend. */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PEERS  64
#define MAX_EVENTS 1024

typedef struct {
    int32_t id, sock;
    bool    connecting;
    char   *in;  int32_t in_len, in_cap;      /* lo recibido sin armar */
    char   *out; int32_t out_len, out_cap;    /* lo que falta mandar */
} Peer;

typedef struct { int32_t type, peer; char *text; } Event;

static struct {
    bool    host, active;
    int32_t listener, max_peers, next_id;
    Peer    peers[MAX_PEERS];
    int32_t npeers;
    Event   ev[MAX_EVENTS];
    int32_t ev_head, ev_n;
    Event   cur;                              /* el ultimo devuelto por fw_net_poll */
} N;

static const FwNetApi *api(void) { return fw__ctx.backend ? fw__ctx.backend->net : NULL; }
#define SELF (fw__ctx.backend->self)

static void push_event(int32_t type, int32_t peer, const char *text, int32_t len)
{
    if (N.ev_n == MAX_EVENTS) return;                          /* nadie los lee: se pierden los nuevos */
    Event *e = &N.ev[(N.ev_head + N.ev_n++) % MAX_EVENTS];
    e->type = type; e->peer = peer; e->text = NULL;
    if (text) {
        e->text = malloc((size_t)len + 1);
        if (e->text) { memcpy(e->text, text, (size_t)len); e->text[len] = '\0'; }
    }
}

static bool grow(char **buf, int32_t *cap, int32_t need)
{
    if (need <= *cap) return true;
    int32_t c = need * 2 + 256;
    char *n = realloc(*buf, (size_t)c);
    if (!n) return false;
    *buf = n; *cap = c;
    return true;
}

static void drop_peer(int32_t i, bool notify)
{
    Peer *p = &N.peers[i];
    if (api()) api()->close(SELF, p->sock);
    if (notify) push_event(FW_NET_DISCONNECTED, p->id, NULL, 0);
    int32_t gone_id = p->id;
    free(p->in); free(p->out);
    memmove(&N.peers[i], &N.peers[i + 1], (size_t)(N.npeers - i - 1) * sizeof *N.peers);   /* mantiene el orden */
    N.npeers--;
    if (!N.host && N.npeers == 0) N.active = false;            /* cliente sin servidor */
    if (notify) { fw__lockstep_peer_gone(gone_id); fw__rollback_peer_gone(gone_id); }
}

static void flush(Peer *p)
{
    while (p->out_len > 0) {
        int32_t n = api()->send(SELF, p->sock, p->out, p->out_len);
        if (n <= 0) { if (n < 0) p->out_len = -1; return; }
        memmove(p->out, p->out + n, (size_t)(p->out_len - n));
        p->out_len -= n;
    }
}

/* Saca los mensajes completos del buffer de entrada */
static bool unpack(Peer *p)
{
    int32_t pos = 0;
    while (p->in_len - pos >= 4) {
        const uint8_t *h = (const uint8_t *)p->in + pos;
        uint32_t len = (uint32_t)h[0] | (uint32_t)h[1] << 8 | (uint32_t)h[2] << 16 | (uint32_t)h[3] << 24;
        if (len > FW_NET_MAX_MESSAGE) return false;            /* basura: cortar */
        if (p->in_len - pos - 4 < (int32_t)len) break;
        const char *m = p->in + pos + 4;
        if (len >= 3 && m[0] == '\1' && (m[1] == 'L' || m[1] == 'R')) {   /* lockstep o rollback: no es del juego */
            char *t = malloc((size_t)len + 1);
            if (t) {
                memcpy(t, m, len);
                t[len] = '\0';
                if (m[1] == 'L') fw__lockstep_message(p->id, t);
                else fw__rollback_message(p->id, t);
                free(t);
            }
        } else {
            push_event(FW_NET_MESSAGE, p->id, m, (int32_t)len);
        }
        pos += 4 + (int32_t)len;
    }
    memmove(p->in, p->in + pos, (size_t)(p->in_len - pos));
    p->in_len -= pos;
    return true;
}

static void pump(void)
{
    const FwNetApi *n = api();
    if (!N.active || !n) return;
    if (N.host) {                                              /* nuevos clientes */
        int32_t s;
        while ((s = n->accept(SELF, N.listener)) != 0) {
            if (N.npeers >= N.max_peers) { n->close(SELF, s); continue; }
            Peer *p = &N.peers[N.npeers++];
            memset(p, 0, sizeof *p);
            p->id = ++N.next_id; p->sock = s;
            push_event(FW_NET_CONNECTED, p->id, NULL, 0);
        }
    }
    for (int32_t i = 0; i < N.npeers; i++) {               /* en orden de llegada */
        Peer *p = &N.peers[i];
        if (p->connecting) {
            int32_t st = n->connect_status(SELF, p->sock);
            if (st == 0) continue;
            if (st < 0) { drop_peer(i--, true); continue; }
            p->connecting = false;
            push_event(FW_NET_CONNECTED, p->id, NULL, 0);
        }
        flush(p);
        bool dead = p->out_len < 0;
        char buf[4096];
        int32_t got;
        while (!dead && (got = n->recv(SELF, p->sock, buf, sizeof buf)) != 0) {
            if (got < 0 || !grow(&p->in, &p->in_cap, p->in_len + got)) { dead = true; break; }
            memcpy(p->in + p->in_len, buf, (size_t)got);
            p->in_len += got;
            if (!unpack(p)) dead = true;
        }
        if (dead) drop_peer(i--, true);
    }
}

void fw__net_pump(void) { pump(); }

static void free_cur(void) { free(N.cur.text); N.cur.text = NULL; }

static void close_all(void)
{
    while (N.npeers) drop_peer(N.npeers - 1, false);
    if (N.listener && api()) api()->close(SELF, N.listener);
    N.listener = 0;
    N.active = N.host = false;
}

static bool net_init(void) { memset(&N, 0, sizeof N); return true; }
static void net_shutdown(void)
{
    close_all();
    while (N.ev_n) { free(N.ev[N.ev_head].text); N.ev_head = (N.ev_head + 1) % MAX_EVENTS; N.ev_n--; }
    free_cur();
    memset(&N, 0, sizeof N);
}
static void net_begin_frame(void) { pump(); }
static void net_debug_text(char *out, size_t size)
{
    if (!N.active) snprintf(out, size, "red: apagada");
    else snprintf(out, size, "red: %s, %d pares", N.host ? "servidor" : "cliente", (int)N.npeers);
}

const FwSubsystem fw__net_subsystem = {
    .name = "net",
    .init = net_init,
    .shutdown = net_shutdown,
    .begin_frame = net_begin_frame,
    .debug_text = net_debug_text,
};

static bool need_api(const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return false; }
    if (!api()) { fw__set_error("%s: este backend no tiene red", fn); return false; }
    return true;
}

FW_API FwBool FW_CALL fw_net_host(int32_t port, int32_t max_peers)
{
    if (!need_api("fw_net_host")) return FW_FALSE;
    close_all();
    if (port <= 0 || port > 65535) { fw__set_error("fw_net_host: puerto invalido (%d)", (int)port); return FW_FALSE; }
    N.listener = api()->listen(SELF, port);
    if (!N.listener) { fw__set_error("fw_net_host: no se pudo escuchar en el puerto %d (ocupado?)", (int)port); return FW_FALSE; }
    N.host = N.active = true;
    N.max_peers = max_peers < 1 ? 1 : max_peers > MAX_PEERS ? MAX_PEERS : max_peers;
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_net_connect(const char *host, int32_t port)
{
    if (!need_api("fw_net_connect")) return FW_FALSE;
    close_all();
    int32_t s = host && *host ? api()->connect(SELF, host, port) : 0;
    if (!s) { fw__set_error("fw_net_connect: no se encontro '%s'", host ? host : ""); return FW_FALSE; }
    Peer *p = &N.peers[N.npeers++];
    memset(p, 0, sizeof *p);
    p->id = FW_NET_SERVER; p->sock = s; p->connecting = true;
    N.active = true; N.host = false;
    return FW_TRUE;
}

FW_API void   FW_CALL fw_net_close(void) { FW_CHECK_INIT_VOID(); close_all(); }
FW_API FwBool FW_CALL fw_net_is_host(void) { FW_CHECK_INIT(FW_FALSE); return N.active && N.host; }
FW_API FwBool FW_CALL fw_net_is_connected(void)
{
    FW_CHECK_INIT(FW_FALSE);
    return N.active && (N.host || (N.npeers == 1 && !N.peers[0].connecting));
}

FW_API int32_t FW_CALL fw_net_poll(void)
{
    FW_CHECK_INIT(FW_NET_NONE);
    free_cur();
    if (!N.ev_n) { N.cur.type = FW_NET_NONE; N.cur.peer = 0; return FW_NET_NONE; }
    N.cur = N.ev[N.ev_head];
    N.ev_head = (N.ev_head + 1) % MAX_EVENTS;
    N.ev_n--;
    return N.cur.type;
}

FW_API int32_t     FW_CALL fw_net_event_peer(void) { FW_CHECK_INIT(0); return N.cur.peer; }
FW_API const char *FW_CALL fw_net_event_text(void) { FW_CHECK_INIT(""); return N.cur.text ? N.cur.text : ""; }

static Peer *find(int32_t id)
{
    for (int32_t i = 0; i < N.npeers; i++) if (N.peers[i].id == id) return &N.peers[i];
    return NULL;
}

static bool enqueue(Peer *p, const char *text)
{
    size_t len = text ? strlen(text) : 0;
    if (len > FW_NET_MAX_MESSAGE) { fw__set_error("fw_net_send: mensaje demasiado largo (%u bytes)", (unsigned)len); return false; }
    if (p->out_len < 0 || !grow(&p->out, &p->out_cap, p->out_len + 4 + (int32_t)len)) return false;
    uint8_t *h = (uint8_t *)p->out + p->out_len;
    h[0] = (uint8_t)len; h[1] = (uint8_t)(len >> 8); h[2] = (uint8_t)(len >> 16); h[3] = (uint8_t)(len >> 24);
    memcpy(p->out + p->out_len + 4, text ? text : "", len);
    p->out_len += 4 + (int32_t)len;
    if (!p->connecting) flush(p);
    return true;
}

FW_API FwBool FW_CALL fw_net_send(int32_t peer, const char *text)
{
    FW_CHECK_INIT(FW_FALSE);
    Peer *p = find(peer);
    if (!p) { fw__set_error("fw_net_send: no hay par %d", (int)peer); return FW_FALSE; }
    return enqueue(p, text);
}

FW_API void FW_CALL fw_net_broadcast(const char *text)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; i < N.npeers; i++) enqueue(&N.peers[i], text);
}

FW_API void FW_CALL fw_net_kick(int32_t peer)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; i < N.npeers; i++) if (N.peers[i].id == peer) { flush(&N.peers[i]); drop_peer(i, true); return; }
}

FW_API int32_t FW_CALL fw_net_peer_count(void) { FW_CHECK_INIT(0); int32_t n = 0; for (int32_t i = 0; i < N.npeers; i++) n += !N.peers[i].connecting; return n; }
FW_API int32_t FW_CALL fw_net_peer(int32_t index)
{
    FW_CHECK_INIT(0);
    for (int32_t i = 0, k = 0; i < N.npeers; i++)
        if (!N.peers[i].connecting && k++ == index) return N.peers[i].id;
    return 0;
}
