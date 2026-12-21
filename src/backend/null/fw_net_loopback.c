/* fw_net_loopback.c - FwNetApi en memoria para el backend null (tests).
 * connect(host, puerto) se engancha con el listen(puerto) del mismo proceso,
 * sin importar el host. Cumple el mismo contrato que los sockets (Liskov). */
#include "backend/fw_backend.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LS 64
typedef struct {
    bool  used, listener, failed;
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
    if (s->listener) for (int32_t i = 0; i < s->npending; i++) { LSock *p = ls(s->pending[i]); if (p) { free(p->in); p->used = false; } }
    memset(s, 0, sizeof *s);
}

const FwNetApi fw__net_loopback = { l_listen, l_accept, l_connect, l_status, l_send, l_recv, l_close };
