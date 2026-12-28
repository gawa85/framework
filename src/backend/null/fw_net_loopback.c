/* fw_net_loopback.c - FwNetApi en memoria para el backend null (tests).
 * connect(host, puerto) se engancha con el listen(puerto) del mismo proceso,
 * sin importar el host. Cumple el mismo contrato que los sockets (Liskov). */
#include "backend/fw_backend.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LS 64
typedef struct Dgram { struct Dgram *next; int32_t len, from_port; char data[]; } Dgram;

typedef struct {
    bool  used, listener, failed, udp;
    Dgram *q_head, *q_tail;          /* udp: datagramas por leer */
    int32_t port, peer;              /* listener: puerto; stream: el otro extremo */
    int32_t pending[16], npending;   /* listener: conexiones por aceptar */
    char *in; int32_t len, cap;      /* stream: lo que llego */
} LSock;

static LSock g_ls[MAX_LS];

static int32_t alloc_ls(void)
{
    for (int32_t i = 0; i < MAX_LS; i++)
        if (!g_ls[i].used) { memset(&g_ls[i], 0, sizeof g_ls[i]); g_ls[i].used = true; return i + 1; }
    return 0;
}
static LSock *ls(int32_t id) { return id > 0 && id <= MAX_LS && g_ls[id - 1].used ? &g_ls[id - 1] : NULL; }

static int32_t l_listen(void *self, int32_t port)
{
    (void)self;
    for (int32_t i = 0; i < MAX_LS; i++) if (g_ls[i].used && g_ls[i].listener && g_ls[i].port == port) return 0;   /* ocupado */
    int32_t id = alloc_ls();
    if (id) { ls(id)->listener = true; ls(id)->port = port; }
    return id;
}

static int32_t l_accept(void *self, int32_t lid)
{
    (void)self;
    LSock *l = ls(lid);
    if (!l || !l->listener || !l->npending) return 0;
    int32_t s = l->pending[0];
    memmove(l->pending, l->pending + 1, (size_t)(--l->npending) * sizeof *l->pending);
    return s;
}

static int32_t l_connect(void *self, const char *host, int32_t port)
{
    (void)self; (void)host;
    int32_t a = alloc_ls();
    if (!a) return 0;
    LSock *l = NULL;
    for (int32_t i = 0; i < MAX_LS; i++) if (g_ls[i].used && g_ls[i].listener && g_ls[i].port == port) l = &g_ls[i];
    if (!l || l->npending == 16) { ls(a)->failed = true; return a; }
    int32_t b = alloc_ls();
    if (!b) { ls(a)->failed = true; return a; }
    ls(a)->peer = b; ls(b)->peer = a;
    l->pending[l->npending++] = b;
    return a;
}

static int32_t l_status(void *self, int32_t id) { (void)self; LSock *s = ls(id); return !s || s->failed ? -1 : 1; }

static int32_t l_send(void *self, int32_t id, const void *data, int32_t len)
{
    (void)self;
    LSock *s = ls(id), *p = s ? ls(s->peer) : NULL;
    if (!s || !p) return -1;
    if (p->len + len > p->cap) {
        int32_t cap = (p->len + len) * 2 + 256;
        char *n = realloc(p->in, (size_t)cap);
        if (!n) return 0;
        p->in = n; p->cap = cap;
    }
    memcpy(p->in + p->len, data, (size_t)len);
    p->len += len;
    return len;
}

static int32_t l_recv(void *self, int32_t id, void *buf, int32_t cap)
{
    (void)self;
    LSock *s = ls(id);
    if (!s) return -1;
    if (!s->len) return ls(s->peer) ? 0 : -1;                  /* vacio: el otro sigue o se fue */
    int32_t n = s->len < cap ? s->len : cap;
    memcpy(buf, s->in, (size_t)n);
    memmove(s->in, s->in + n, (size_t)(s->len - n));
    s->len -= n;
    return n;
}

static void l_close(void *self, int32_t id)
{
    (void)self;
    LSock *s = ls(id);
    if (!s) return;
    free(s->in);
    while (s->q_head) { Dgram *d = s->q_head; s->q_head = d->next; free(d); }
    if (s->listener) for (int32_t i = 0; i < s->npending; i++) { LSock *p = ls(s->pending[i]); if (p) { free(p->in); p->used = false; } }
    memset(s, 0, sizeof *s);
}

/* ---- UDP en memoria: "cualquier_host:puerto" llega al udp_open(puerto) ---- */
static int32_t g_next_port = 50000;

static LSock *udp_on(int32_t port)
{
    for (int32_t i = 0; i < MAX_LS; i++) if (g_ls[i].used && g_ls[i].udp && g_ls[i].port == port) return &g_ls[i];
    return NULL;
}

static int32_t l_udp_open(void *self, int32_t port)
{
    (void)self;
    if (port == 0) while (udp_on(++g_next_port)) {}
    if (port == 0) port = g_next_port;
    if (udp_on(port)) return 0;                                  /* ocupado */
    int32_t id = alloc_ls();
    if (id) { ls(id)->udp = true; ls(id)->port = port; }
    return id;
}

static void deliver(LSock *to, int32_t from_port, const void *data, int32_t len)
{
    Dgram *d = malloc(sizeof *d + (size_t)len);
    if (!d) return;
    d->next = NULL; d->len = len; d->from_port = from_port;
    memcpy(d->data, data, (size_t)len);
    if (to->q_tail) to->q_tail->next = d; else to->q_head = d;
    to->q_tail = d;
}

static int32_t l_udp_send(void *self, int32_t id, const char *addr, const void *data, int32_t len)
{
    (void)self;
    LSock *s = ls(id);
    const char *colon = addr ? strrchr(addr, ':') : NULL;
    if (!s || !s->udp || !colon) return -1;
    int32_t port = atoi(colon + 1);
    if (colon - addr == 1 && addr[0] == '*') {                   /* broadcast: a todos en ese puerto */
        for (int32_t i = 0; i < MAX_LS; i++)
            if (g_ls[i].used && g_ls[i].udp && g_ls[i].port == port) deliver(&g_ls[i], s->port, data, len);
        return len;
    }
    LSock *to = udp_on(port);
    if (to) deliver(to, s->port, data, len);                    /* si no hay nadie, se pierde (como UDP) */
    return len;
}

static int32_t l_udp_recv(void *self, int32_t id, void *buf, int32_t cap, char *from, int32_t from_cap)
{
    (void)self;
    LSock *s = ls(id);
    if (!s || !s->udp) return -1;
    Dgram *d = s->q_head;
    if (!d) return 0;
    s->q_head = d->next;
    if (!s->q_head) s->q_tail = NULL;
    int32_t n = d->len < cap ? d->len : cap;
    memcpy(buf, d->data, (size_t)n);
    if (from && from_cap > 0) {
        char t[32];
        int32_t k = 0, p = d->from_port;
        const char *ip = "127.0.0.1:";
        while (*ip && k < 31) t[k++] = *ip++;
        char digits[12]; int32_t nd = 0;
        do { digits[nd++] = (char)('0' + p % 10); p /= 10; } while (p && nd < 11);
        while (nd && k < 31) t[k++] = digits[--nd];
        t[k] = '\0';
        int32_t i = 0;
        for (; i < from_cap - 1 && t[i]; i++) from[i] = t[i];
        from[i] = '\0';
    }
    free(d);
    return n;
}

const FwNetApi fw__net_loopback = { l_listen, l_accept, l_connect, l_status, l_send, l_recv, l_close,
                                    l_udp_open, l_udp_send, l_udp_recv };
