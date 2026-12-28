/* fw_link.c - Conexiones sobre datagramas (FwNetApi.udp_*): pares, mensajes
 * confiables y rapidos, ping, busqueda en la red local y red simulada.
 *
 * Paquete: 'F' 'L' tipo ...
 *   CONNECT ficha(4)          ACCEPT ficha(4) id(2)       REFUSE ficha(4)
 *   DATA confirmo(4) n(1) { banderas(1) canal(1) [num(4) si confiable] largo(2) bytes }
 *   PING marca(4)             PONG marca(4)               BYE
 *   ASK                       HERE nombre
 * Lo confiable lleva un numero por par; quien recibe confirma "llegaron
 * todos hasta N" en cada DATA y el que manda reenvia lo que no se confirmo.
 *
 * Hay dos conexiones a la vez (L apunta a una): asi las pruebas y una
 * partida con servidor y cliente en el mismo programa no necesitan otro
 * proceso. Los canales internos (replica, sala) se anotan con
 * fw__link_register y el juego no los ve. */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINKS        2
#define MAX_PEERS    32
#define MAX_EVENTS   512
#define PACKET       1200
#define WINDOW       256              /* confiables sin confirmar por par */
#define BUFFERED     64               /* confiables que llegan antes de tiempo */
#define TIMEOUT      5.0
#define CONNECT_TRY  0.25
#define KEEPALIVE    0.1
#define PING_EVERY   0.5
#define CHANNELS     4

enum { P_CONNECT = 1, P_ACCEPT, P_REFUSE, P_DATA, P_PING, P_PONG, P_BYE, P_ASK, P_HERE };

typedef struct { uint32_t num; uint8_t chan; uint16_t len; double sent; uint8_t *data; } Reliable;
typedef struct { uint8_t chan; uint16_t len; uint8_t *data; } Fast;

typedef struct {
    int32_t  id;
    char     addr[48];
    bool     connecting;
    uint32_t token;
    double   start, last_recv, last_send, last_try, last_ping;
    float    rtt;                                   /* segundos; 0 sin medir */
    uint32_t next_num;                              /* proximo confiable a mandar */
    uint32_t expect;                                /* proximo confiable que espero */
    bool     need_ack;
    Reliable out[WINDOW]; int32_t nout;
    Fast    *fast; int32_t nfast, cap_fast;
    struct { bool has; uint8_t chan; uint16_t len; uint8_t *data; } early[BUFFERED];
} Peer;

typedef struct { int32_t type, peer; char *text; char addr[48]; } Event;
typedef struct Delayed { struct Delayed *next; double at; char addr[48]; int32_t len; uint8_t data[]; } Delayed;

typedef struct {
    bool     active, host;
    int32_t  sock, max_peers, next_id, me;
    char     name[64];
    Peer    *peers[MAX_PEERS]; int32_t npeers;
    Event    ev[MAX_EVENTS]; int32_t ev_head, ev_n;
    Event    cur;
    int32_t  disc_sock;                             /* fw_link_discover sin conexion */
    float    lag, jitter, loss;
    uint32_t rng;
    Delayed *delayed;
} Link;

static Link g_links[LINKS];
static Link *L = &g_links[0];
static const FwLinkChannel *g_chan[CHANNELS];

static const FwNetApi *api(void) { return fw__ctx.backend ? fw__ctx.backend->net : NULL; }
#define SELF (fw__ctx.backend->self)

static double now(void) { return (double)fw__ctx.backend->platform->ticks_ns(SELF) / 1e9; }

static bool has_udp(void) { return api() && api()->udp_open; }

/* ---- bytes --------------------------------------------------------------- */
static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static void put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint32_t get16(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }

static uint32_t rnd(void)                         /* propio: no toca el azar del juego */
{
    uint32_t x = L->rng ? L->rng : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return L->rng = x;
}

/* ---- eventos -------------------------------------------------------------- */
static void push_event(int32_t type, int32_t peer, const void *text, int32_t len, const char *addr)
{
    if (L->ev_n == MAX_EVENTS) return;
    Event *e = &L->ev[(L->ev_head + L->ev_n++) % MAX_EVENTS];
    e->type = type; e->peer = peer; e->text = NULL;
    snprintf(e->addr, sizeof e->addr, "%s", addr ? addr : "");
    if (text) {
        e->text = malloc((size_t)len + 1);
        if (e->text) { memcpy(e->text, text, (size_t)len); e->text[len] = '\0'; }
    }
}

static void free_events(void)
{
    while (L->ev_n) { free(L->ev[L->ev_head].text); L->ev_head = (L->ev_head + 1) % MAX_EVENTS; L->ev_n--; }
    free(L->cur.text); L->cur.text = NULL;
}

/* ---- salida (con la red simulada en el medio) ------------------------------ */
static void wire(const char *addr, const uint8_t *data, int32_t len)
{
    int32_t sock = L->sock ? L->sock : L->disc_sock;
    if (sock) api()->udp_send(SELF, sock, addr, data, len);
}

static void raw_send(const char *addr, const uint8_t *data, int32_t len)
{
    if (L->loss > 0 && (float)(rnd() % 10000) < L->loss * 100) return;        /* perdido a proposito */
    if (L->lag <= 0 && L->jitter <= 0) { wire(addr, data, len); return; }
    Delayed *d = malloc(sizeof *d + (size_t)len);
    if (!d) return;
    float j = L->jitter > 0 ? ((float)(rnd() % 2001) / 1000.0f - 1) * L->jitter : 0;
    float ms = L->lag + j;
    d->at = now() + (ms > 0 ? ms : 0) / 1000.0;
    snprintf(d->addr, sizeof d->addr, "%s", addr);
    d->len = len;
    memcpy(d->data, data, (size_t)len);
    Delayed **pp = &L->delayed;                                 /* en orden de salida (puede desordenar) */
    while (*pp && (*pp)->at <= d->at) pp = &(*pp)->next;
    d->next = *pp; *pp = d;
}

static void release_delayed(bool all)
{
    double t = now();
    while (L->delayed && (all || L->delayed->at <= t)) {
        Delayed *d = L->delayed;
        L->delayed = d->next;
        if (!all) wire(d->addr, d->data, d->len);
        free(d);
    }
}

static void send_small(const char *addr, uint8_t type, uint32_t a, int32_t has_a, uint32_t b, int32_t has_b)
{
    uint8_t p[16] = { 'F', 'L', type };
    int32_t n = 3;
    if (has_a) { put32(p + n, a); n += 4; }
    if (has_b) { put16(p + n, b); n += 2; }
    raw_send(addr, p, n);
}

/* ---- pares ---------------------------------------------------------------- */
static Peer *find_id(int32_t id) { for (int32_t i = 0; i < L->npeers; i++) if (L->peers[i]->id == id) return L->peers[i]; return NULL; }
static Peer *find_addr(const char *a) { for (int32_t i = 0; i < L->npeers; i++) if (!strcmp(L->peers[i]->addr, a)) return L->peers[i]; return NULL; }

static Peer *new_peer(int32_t id, const char *addr)
{
    if (L->npeers == MAX_PEERS) return NULL;
    Peer *p = calloc(1, sizeof *p);
    if (!p) return NULL;
    p->id = id;
    snprintf(p->addr, sizeof p->addr, "%s", addr);
    p->start = p->last_recv = p->last_try = now();
    p->next_num = p->expect = 1;
    L->peers[L->npeers++] = p;
    return p;
}

static int32_t slot(void) { return (int32_t)(L - g_links); }

static void free_peer(Peer *p)
{
    for (int32_t i = 0; i < p->nout; i++) free(p->out[i].data);
    for (int32_t i = 0; i < p->nfast; i++) free(p->fast[i].data);
    for (int32_t i = 0; i < BUFFERED; i++) free(p->early[i].data);
    free(p->fast);
    free(p);
}

static void drop_peer(int32_t i, bool notify, bool say_bye)
{
    Peer *p = L->peers[i];
    if (say_bye && !p->connecting) { uint8_t bye[3] = { 'F', 'L', P_BYE }; wire(p->addr, bye, 3); }
    bool was_connected = !p->connecting;
    int32_t id = p->id;
    memmove(&L->peers[i], &L->peers[i + 1], (size_t)(L->npeers - i - 1) * sizeof *L->peers);
    L->npeers--;
    free_peer(p);
    if (notify) push_event(FW_LINK_DISCONNECTED, id, NULL, 0, NULL);
    if (was_connected)
        for (int32_t c = 0; c < CHANNELS; c++) if (g_chan[c] && g_chan[c]->gone) g_chan[c]->gone(slot(), id);
    if (!L->host && L->npeers == 0) { L->active = false; L->me = 0; }
}

static void peer_joined(Peer *p)
{
    push_event(FW_LINK_CONNECTED, p->id, NULL, 0, NULL);
    for (int32_t c = 0; c < CHANNELS; c++) if (g_chan[c] && g_chan[c]->joined) g_chan[c]->joined(slot(), p->id);
}

/* ---- mensajes que llegan --------------------------------------------------- */
static void deliver(Peer *p, uint8_t chan, const uint8_t *data, int32_t len)
{
    if (chan == 0) { push_event(FW_LINK_MESSAGE, p->id, data, len, p->addr); return; }
    if (chan < CHANNELS && g_chan[chan] && g_chan[chan]->message) g_chan[chan]->message(slot(), p->id, data, len);
}

static void got_reliable(Peer *p, uint32_t num, uint8_t chan, const uint8_t *data, int32_t len)
{
    p->need_ack = true;
    if (num < p->expect || num >= p->expect + BUFFERED) return;            /* repetido o muy adelantado */
    if (num > p->expect) {                                                 /* lo guardo hasta que llegue el hueco */
        int32_t k = (int32_t)(num % BUFFERED);
        if (p->early[k].has) return;
        p->early[k].data = malloc((size_t)len + 1);
        if (!p->early[k].data) return;
        memcpy(p->early[k].data, data, (size_t)len);
        p->early[k].has = true; p->early[k].chan = chan; p->early[k].len = (uint16_t)len;
        return;
    }
    deliver(p, chan, data, len);
    p->expect++;
    for (;;) {
        int32_t k = (int32_t)(p->expect % BUFFERED);
        if (!p->early[k].has) break;
        deliver(p, p->early[k].chan, p->early[k].data, p->early[k].len);
        free(p->early[k].data);
        p->early[k].data = NULL; p->early[k].has = false;
        p->expect++;
    }
}

static void got_data(Peer *p, const uint8_t *d, int32_t n)
{
    if (n < 4 + 1) return;
    uint32_t ack = get32(d);
    int32_t keep = 0;                                                      /* fuera lo confirmado */
    for (int32_t i = 0; i < p->nout; i++) {
        if (p->out[i].num <= ack) free(p->out[i].data);
        else p->out[keep++] = p->out[i];
    }
    p->nout = keep;
    int32_t count = d[4], pos = 5;
    for (int32_t i = 0; i < count; i++) {
        if (pos + 2 > n) return;
        uint8_t flags = d[pos], chan = d[pos + 1];
        pos += 2;
        uint32_t num = 0;
        if (flags & 1) { if (pos + 4 > n) return; num = get32(d + pos); pos += 4; }
        if (pos + 2 > n) return;
        int32_t len = (int32_t)get16(d + pos);
        pos += 2;
        if (pos + len > n) return;
        if (flags & 1) got_reliable(p, num, chan, d + pos, len);
        else deliver(p, chan, d + pos, len);
        pos += len;
    }
}

static uint32_t stamp(void) { return (uint32_t)(now() * 1000.0); }

static void got_packet(const char *from, const uint8_t *d, int32_t n)
{
    if (n < 3 || d[0] != 'F' || d[1] != 'L') return;
    uint8_t type = d[2];
    d += 3; n -= 3;
    if (type == P_ASK) {
        if (L->host) { uint8_t p[3 + 64] = { 'F', 'L', P_HERE }; int32_t k = (int32_t)strlen(L->name); memcpy(p + 3, L->name, (size_t)k); raw_send(from, p, 3 + k); }
        return;
    }
    if (type == P_HERE) { push_event(FW_LINK_FOUND, 0, d, n, from); return; }
    Peer *p = find_addr(from);
    if (!p && !L->host && L->npeers == 1 && L->peers[0]->connecting && (type == P_ACCEPT || type == P_REFUSE))
        p = L->peers[0];                                     /* "localhost" contesta como "127.0.0.1" */
    if (type == P_CONNECT) {
        if (!L->host || n < 4) return;
        uint32_t token = get32(d);
        if (p && p->token == token) { send_small(from, P_ACCEPT, token, 1, (uint32_t)p->id, 1); return; }
        if (p) {                                                /* volvio a conectarse: el viejo se fue */
            for (int32_t i = 0; i < L->npeers; i++) if (L->peers[i] == p) { drop_peer(i, true, false); break; }
            p = NULL;
        }
        int32_t clients = L->npeers;
        if (clients >= L->max_peers) { send_small(from, P_REFUSE, token, 1, 0, 0); return; }
        p = new_peer(++L->next_id, from);
        if (!p) { send_small(from, P_REFUSE, token, 1, 0, 0); return; }
        p->token = token;
        send_small(from, P_ACCEPT, token, 1, (uint32_t)p->id, 1);
        peer_joined(p);
        return;
    }
    if (!p) return;
    p->last_recv = now();
    switch (type) {
    case P_ACCEPT:
        if (p->connecting && n >= 6 && get32(d) == p->token) {
            p->connecting = false;
            snprintf(p->addr, sizeof p->addr, "%s", from);
            L->me = (int32_t)get16(d + 4);
            peer_joined(p);
        }
        break;
    case P_REFUSE:
        if (p->connecting) { for (int32_t i = 0; i < L->npeers; i++) if (L->peers[i] == p) { drop_peer(i, true, false); break; } }
        break;
    case P_DATA: if (!p->connecting) got_data(p, d, n); break;
    case P_PING: if (n >= 4) send_small(from, P_PONG, get32(d), 1, 0, 0); break;
    case P_PONG:
        if (n >= 4) {
            float s = (float)(stamp() - get32(d)) / 1000.0f;
            if (s >= 0 && s < 10) p->rtt = p->rtt == 0 ? s : p->rtt * 0.8f + s * 0.2f;
        }
        break;
    case P_BYE:
        for (int32_t i = 0; i < L->npeers; i++) if (L->peers[i] == p) { drop_peer(i, true, false); break; }
        break;
    default: break;
    }
}

/* ---- salida por par: confiables vencidos + rapidos, en paquetes de 1200 --- */
static void flush_peer(Peer *p)
{
    double t = now();
    if (p->connecting) {
        if (t - p->last_try >= CONNECT_TRY) { p->last_try = t; send_small(p->addr, P_CONNECT, p->token, 1, 0, 0); }
        return;
    }
    if (t - p->last_ping >= PING_EVERY) { p->last_ping = t; send_small(p->addr, P_PING, stamp(), 1, 0, 0); }
    float resend = p->rtt > 0 ? p->rtt * 1.5f + 0.03f : 0.2f;
    if (resend < 0.05f) resend = 0.05f;
    int32_t ri = 0, fi = 0;
    bool any = false;
    for (;;) {
        uint8_t pkt[PACKET];
        pkt[0] = 'F'; pkt[1] = 'L'; pkt[2] = P_DATA;
        put32(pkt + 3, p->expect - 1);
        int32_t pos = 8, count = 0;
        while (ri < p->nout && count < 255) {
            Reliable *r = &p->out[ri];
            if (r->sent > 0 && t - r->sent < resend) { ri++; continue; }
            if (pos + 8 + r->len > PACKET) break;
            pkt[pos] = 1; pkt[pos + 1] = r->chan; put32(pkt + pos + 2, r->num); put16(pkt + pos + 6, r->len);
            memcpy(pkt + pos + 8, r->data, r->len);
            pos += 8 + r->len; count++; r->sent = t; ri++;
        }
        while (fi < p->nfast && count < 255) {
            Fast *f = &p->fast[fi];
            if (pos + 4 + f->len > PACKET) break;
            pkt[pos] = 0; pkt[pos + 1] = f->chan; put16(pkt + pos + 2, f->len);
            memcpy(pkt + pos + 4, f->data, f->len);
            pos += 4 + f->len; count++; fi++;
        }
        bool more = ri < p->nout || fi < p->nfast;
        if (count == 0 && (any || (!p->need_ack && t - p->last_send < KEEPALIVE))) break;
        pkt[7] = (uint8_t)count;
        raw_send(p->addr, pkt, pos);
        p->last_send = t; p->need_ack = false; any = true;
        if (!more || count == 0) break;
    }
    for (int32_t i = 0; i < p->nfast; i++) free(p->fast[i].data);
    p->nfast = 0;
}

/* ---- bomba ----------------------------------------------------------------- */
static void pump_link(void)
{
    if (!has_udp()) return;
    release_delayed(false);
    int32_t socks[2] = { L->sock, L->disc_sock };
    for (int32_t s = 0; s < 2; s++) {
        if (!socks[s]) continue;
        uint8_t buf[PACKET + 64];
        char from[64];
        int32_t n;
        while ((n = api()->udp_recv(SELF, socks[s], buf, sizeof buf, from, sizeof from)) > 0) got_packet(from, buf, n);
    }
    double t = now();
    for (int32_t i = 0; i < L->npeers; i++) {
        Peer *p = L->peers[i];
        if (t - p->last_recv > TIMEOUT) drop_peer(i--, true, false);
    }
}

static void flush_link(void)
{
    if (!has_udp()) return;
    for (int32_t i = 0; i < L->npeers; i++) flush_peer(L->peers[i]);
    release_delayed(false);
}

static void each_link(void (*fn)(void))
{
    Link *was = L;
    for (int32_t i = 0; i < LINKS; i++) { L = &g_links[i]; if (L->active || L->disc_sock || L->delayed) fn(); }
    L = was;
}

static void close_link(void)
{
    for (int32_t c = 0; c < CHANNELS; c++) if (g_chan[c] && g_chan[c]->reset) g_chan[c]->reset(slot());
    while (L->npeers) drop_peer(L->npeers - 1, false, true);
    release_delayed(false);                                     /* que salgan los BYE */
    release_delayed(true);
    if (L->sock && api()) api()->close(SELF, L->sock);
    L->sock = 0;
    L->active = L->host = false;
    L->me = 0;
}

/* ---- interno ----------------------------------------------------------------- */
void fw__link_register(int32_t chan, const FwLinkChannel *handler) { if (chan > 0 && chan < CHANNELS) g_chan[chan] = handler; }
int32_t fw__link_slot(void) { return slot(); }
void fw__link_use(int32_t s) { if (s >= 0 && s < LINKS) L = &g_links[s]; }
void fw__link_pump_all(void) { each_link(pump_link); }
void fw__link_flush_all(void) { each_link(flush_link); }

bool fw__link_send_raw(int32_t peer, int32_t chan, const void *data, int32_t len, bool reliable)
{
    Peer *p = find_id(peer);
    if (!p || p->connecting || len < 0 || len > FW_LINK_MAX_MESSAGE) return false;
    uint8_t *copy = malloc((size_t)len + 1);
    if (!copy) return false;
    memcpy(copy, data, (size_t)len);
    if (reliable) {
        if (p->nout == WINDOW) { free(copy); fw__set_error("fw_link: demasiados mensajes confiables sin confirmar"); return false; }
        Reliable *r = &p->out[p->nout++];
        r->num = p->next_num++; r->chan = (uint8_t)chan; r->len = (uint16_t)len; r->sent = 0; r->data = copy;
        return true;
    }
    if (p->nfast == p->cap_fast) {
        int32_t c = p->cap_fast ? p->cap_fast * 2 : 16;
        Fast *nf = realloc(p->fast, (size_t)c * sizeof *nf);
        if (!nf) { free(copy); return false; }
        p->fast = nf; p->cap_fast = c;
    }
    p->fast[p->nfast].chan = (uint8_t)chan; p->fast[p->nfast].len = (uint16_t)len; p->fast[p->nfast].data = copy;
    p->nfast++;
    return true;
}

bool fw__link_is_host(void) { return L->active && L->host; }
int32_t fw__link_me(void) { return L->me; }
int32_t fw__link_peer_count(void) { int32_t n = 0; for (int32_t i = 0; i < L->npeers; i++) n += !L->peers[i]->connecting; return n; }
int32_t fw__link_peer(int32_t index)
{
    for (int32_t i = 0, k = 0; i < L->npeers; i++) if (!L->peers[i]->connecting && k++ == index) return L->peers[i]->id;
    return 0;
}
float fw__link_rtt(int32_t peer) { Peer *p = find_id(peer); return p ? p->rtt : 0; }

/* ---- subsistema ------------------------------------------------------------ */
static bool link_init(void) { memset(g_links, 0, sizeof g_links); L = &g_links[0]; return true; }
static void link_shutdown(void)
{
    for (int32_t i = 0; i < LINKS; i++) {
        L = &g_links[i];
        close_link();
        if (L->disc_sock && api()) api()->close(SELF, L->disc_sock);
        free_events();
    }
    memset(g_links, 0, sizeof g_links);
    L = &g_links[0];
}
static void link_debug_text(char *out, size_t size)
{
    if (!L->active) { snprintf(out, size, "link: apagado"); return; }
    snprintf(out, size, "link: %s, %d pares", L->host ? "servidor" : "cliente", (int)fw__link_peer_count());
}

const FwSubsystem fw__link_subsystem = {
    .name = "link",
    .init = link_init,
    .shutdown = link_shutdown,
    .begin_frame = fw__link_pump_all,
    .end_frame = fw__link_flush_all,
    .debug_text = link_debug_text,
};

/* ---- API ------------------------------------------------------------------- */
static bool need_udp(const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return false; }
    if (!has_udp()) { fw__set_error("%s: este backend no tiene UDP", fn); return false; }
    return true;
}

FW_API FwBool FW_CALL fw_link_host(int32_t port, int32_t max_peers, const char *name)
{
    if (!need_udp("fw_link_host")) return FW_FALSE;
    close_link();
    if (port <= 0 || port > 65535) { fw__set_error("fw_link_host: puerto invalido (%d)", (int)port); return FW_FALSE; }
    L->sock = api()->udp_open(SELF, port);
    if (!L->sock) { fw__set_error("fw_link_host: el puerto %d esta ocupado", (int)port); return FW_FALSE; }
    L->host = L->active = true;
    L->me = FW_LINK_SERVER;
    L->next_id = FW_LINK_SERVER;
    L->max_peers = max_peers < 1 ? 1 : max_peers > MAX_PEERS ? MAX_PEERS : max_peers;
    snprintf(L->name, sizeof L->name, "%s", name && *name ? name : "partida");
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_link_connect(const char *host, int32_t port)
{
    if (!need_udp("fw_link_connect")) return FW_FALSE;
    close_link();
    char addr[64];
    if (!host || !*host) { fw__set_error("fw_link_connect: falta la direccion"); return FW_FALSE; }
    if (port > 0) snprintf(addr, sizeof addr, "%s:%d", host, (int)port);
    else snprintf(addr, sizeof addr, "%s", host);
    if (!strchr(addr, ':')) { fw__set_error("fw_link_connect: falta el puerto en '%s'", host); return FW_FALSE; }
    L->sock = api()->udp_open(SELF, 0);
    if (!L->sock) { fw__set_error("fw_link_connect: no se pudo abrir un puerto"); return FW_FALSE; }
    Peer *p = new_peer(FW_LINK_SERVER, addr);
    if (!p) { close_link(); return FW_FALSE; }
    p->connecting = true;
    p->token = rnd() ^ (uint32_t)fw__ctx.backend->platform->ticks_ns(SELF);
    p->last_try = 0;
    L->active = true;
    L->host = false;
    flush_peer(p);
    return FW_TRUE;
}

FW_API void   FW_CALL fw_link_close(void) { FW_CHECK_INIT_VOID(); close_link(); }
FW_API FwBool FW_CALL fw_link_is_host(void) { FW_CHECK_INIT(FW_FALSE); return L->active && L->host; }
FW_API FwBool FW_CALL fw_link_is_connected(void)
{
    FW_CHECK_INIT(FW_FALSE);
    return L->active && (L->host || (L->npeers == 1 && !L->peers[0]->connecting));
}
FW_API int32_t FW_CALL fw_link_me(void) { FW_CHECK_INIT(0); return L->me; }

FW_API int32_t FW_CALL fw_link_poll(void)
{
    FW_CHECK_INIT(FW_LINK_NONE);
    free(L->cur.text); L->cur.text = NULL;
    if (!L->ev_n) { memset(&L->cur, 0, sizeof L->cur); return FW_LINK_NONE; }
    L->cur = L->ev[L->ev_head];
    L->ev_head = (L->ev_head + 1) % MAX_EVENTS;
    L->ev_n--;
    return L->cur.type;
}
FW_API int32_t     FW_CALL fw_link_event_peer(void) { FW_CHECK_INIT(0); return L->cur.peer; }
FW_API const char *FW_CALL fw_link_event_text(void) { FW_CHECK_INIT(""); return L->cur.text ? L->cur.text : ""; }
FW_API const char *FW_CALL fw_link_event_address(void) { FW_CHECK_INIT(""); return L->cur.addr; }

FW_API FwBool FW_CALL fw_link_send(int32_t peer, const char *text, int32_t mode)
{
    FW_CHECK_INIT(FW_FALSE);
    size_t len = text ? strlen(text) : 0;
    if (len > FW_LINK_MAX_MESSAGE) { fw__set_error("fw_link_send: mensaje de %u bytes (maximo %d)", (unsigned)len, FW_LINK_MAX_MESSAGE); return FW_FALSE; }
    if (!find_id(peer)) { fw__set_error("fw_link_send: no hay par %d", (int)peer); return FW_FALSE; }
    return fw__link_send_raw(peer, 0, text ? text : "", (int32_t)len, mode == FW_LINK_RELIABLE);
}

FW_API void FW_CALL fw_link_broadcast(const char *text, int32_t mode)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; i < L->npeers; i++)
        if (!L->peers[i]->connecting) fw_link_send(L->peers[i]->id, text, mode);
}

FW_API void FW_CALL fw_link_kick(int32_t peer)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; i < L->npeers; i++)
        if (L->peers[i]->id == peer) { flush_peer(L->peers[i]); drop_peer(i, true, true); return; }
}

FW_API int32_t FW_CALL fw_link_peer_count(void) { FW_CHECK_INIT(0); return fw__link_peer_count(); }
FW_API int32_t FW_CALL fw_link_peer(int32_t index) { FW_CHECK_INIT(0); return fw__link_peer(index); }
FW_API float   FW_CALL fw_link_ping(int32_t peer) { FW_CHECK_INIT(0); return fw__link_rtt(peer) * 1000.0f; }

FW_API FwBool FW_CALL fw_link_discover(int32_t port)
{
    if (!need_udp("fw_link_discover")) return FW_FALSE;
    if (!L->sock && !L->disc_sock) L->disc_sock = api()->udp_open(SELF, 0);
    if (!L->sock && !L->disc_sock) { fw__set_error("fw_link_discover: no se pudo abrir un puerto"); return FW_FALSE; }
    char addr[32];
    snprintf(addr, sizeof addr, "*:%d", (int)port);
    uint8_t p[3] = { 'F', 'L', P_ASK };
    wire(addr, p, 3);                                           /* sin red simulada: es local */
    return FW_TRUE;
}

FW_API void FW_CALL fw_link_simulate(float lag_ms, float jitter_ms, float loss_percent)
{
    FW_CHECK_INIT_VOID();
    L->lag = lag_ms > 0 ? lag_ms : 0;
    L->jitter = jitter_ms > 0 ? jitter_ms : 0;
    L->loss = loss_percent < 0 ? 0 : loss_percent > 100 ? 100 : loss_percent;
}
