/* fw_replica.c - Fotos del servidor, interpolacion y entradas para predecir.
 * Viaja por el canal FW__LINK_CHAN_REPLICA de fw_link:
 *   'S' tiempo(4) confirmada(4) n(1) { id(4) x(4) y(4) angulo(4) estado(4) }   rapido
 *   'R' id(4)                                                                  confiable
 *   'I' n(1) { numero(4) botones(4) x(4) y(4) }  (las ultimas 8: si una se pierde
 *                                                 viaja en el paquete siguiente)
 * Cada conexion de fw_link (hay dos, para pruebas) tiene su estado. */
#include "fw_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SLOTS      2
#define MAX_OBJ    1024
#define SAMPLES    16
#define PENDING    128
#define QUEUE      64
#define REDUNDANT  8
#define FORGET     3.0                  /* cliente: sin fotos de un objeto en 3 s, se borra */
#define PER_MSG    ((FW_LINK_MAX_MESSAGE - 10) / 20)

typedef struct { double t; float x, y, angle; int32_t state; } Sample;

typedef struct {
    int32_t id;
    Sample  s[SAMPLES]; int32_t ns, head;     /* cliente: las ultimas fotos (head = la mas nueva) */
    double  last_seen;
} Obj;

typedef struct { uint32_t seq; int32_t buttons; float x, y; } Input;

typedef struct {
    int32_t peer;
    uint32_t done;                           /* ultima entrada procesada */
    Input    q[QUEUE]; int32_t nq;           /* llegadas, ordenadas */
} PeerInputs;

typedef struct {
    Obj     *obj; int32_t nobj, cap;
    /* servidor */
    double   send_acc, start, last_frame;
    bool     started;
    PeerInputs pin[32]; int32_t npin;
    Input    cur;
    /* cliente */
    Input    pend[PENDING]; int32_t npend;   /* las que el servidor no confirmo */
    uint32_t next_seq, acked;
    double   newest, offset;                 /* tiempo del servidor - reloj local */
    bool     synced;
} State;

static State   RS[SLOTS];
static int32_t g_rate = 20;
static float   g_delay = 0.1f;

static State *S(void) { int32_t s = fw__link_slot(); return &RS[s >= 0 && s < SLOTS ? s : 0]; }
static double now(void) { return (double)fw__ctx.backend->platform->ticks_ns(fw__ctx.backend->self) / 1e9; }

static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void putf(uint8_t *p, float f) { uint32_t v; memcpy(&v, &f, 4); put32(p, v); }
static float getf(const uint8_t *p) { uint32_t v = get32(p); float f; memcpy(&f, &v, 4); return f; }

/* ---- objetos ---------------------------------------------------------------- */
static Obj *find(State *st, int32_t id)
{
    for (int32_t i = 0; i < st->nobj; i++) if (st->obj[i].id == id) return &st->obj[i];
    return NULL;
}

static Obj *get_or_add(State *st, int32_t id)
{
    Obj *o = find(st, id);
    if (o) return o;
    if (st->nobj == MAX_OBJ) return NULL;
    if (st->nobj == st->cap) {
        int32_t c = st->cap ? st->cap * 2 : 32;
        Obj *n = realloc(st->obj, (size_t)c * sizeof *n);
        if (!n) return NULL;
        st->obj = n; st->cap = c;
    }
    o = &st->obj[st->nobj++];
    memset(o, 0, sizeof *o);
    o->id = id;
    return o;
}

static void remove_at(State *st, int32_t i)
{
    memmove(&st->obj[i], &st->obj[i + 1], (size_t)(st->nobj - i - 1) * sizeof *st->obj);
    st->nobj--;
}

static Sample *newest(Obj *o) { return o->ns ? &o->s[o->head] : NULL; }

static void add_sample(Obj *o, Sample s)
{
    Sample *n = newest(o);
    if (n && s.t < n->t) {                                   /* foto vieja que llego tarde: en su lugar */
        if (o->ns < SAMPLES) {
            /* insertar ordenado: corre las mas nuevas */
            int32_t k = o->ns;
            Sample tmp[SAMPLES];
            for (int32_t i = 0; i < k; i++) tmp[i] = o->s[(o->head - k + 1 + i + SAMPLES) % SAMPLES];
            int32_t at = k;
            while (at > 0 && tmp[at - 1].t > s.t) at--;
            if (at > 0 && tmp[at - 1].t == s.t) return;
            memmove(&tmp[at + 1], &tmp[at], (size_t)(k - at) * sizeof *tmp);
            tmp[at] = s;
            k++;
            for (int32_t i = 0; i < k; i++) o->s[i] = tmp[i];
            o->head = k - 1; o->ns = k;
        }
        return;
    }
    if (n && s.t == n->t) { *n = s; return; }
    o->head = (o->head + 1) % SAMPLES;
    o->s[o->head] = s;
    if (o->ns < SAMPLES) o->ns++;
}

static float lerp_angle(float a, float b, float t)
{
    float d = fmodf(b - a + 540.0f, 360.0f) - 180.0f;
    return a + d * t;
}

/* Cliente: el objeto como estaba en el tiempo del servidor 't' */
static Sample sample_at(Obj *o, double t)
{
    Sample out = { 0 };
    if (!o->ns) return out;
    Sample *nw = newest(o);
    if (t >= nw->t) return *nw;
    for (int32_t k = 1; k < o->ns; k++) {
        Sample *b = &o->s[(o->head - k + 1 + SAMPLES) % SAMPLES];
        Sample *a = &o->s[(o->head - k + SAMPLES) % SAMPLES];
        if (t >= a->t) {
            float f = b->t > a->t ? (float)((t - a->t) / (b->t - a->t)) : 1;
            out.t = t;
            out.x = a->x + (b->x - a->x) * f;
            out.y = a->y + (b->y - a->y) * f;
            out.angle = lerp_angle(a->angle, b->angle, f);
            out.state = f < 0.5f ? a->state : b->state;
            return out;
        }
    }
    return o->s[(o->head - o->ns + 1 + SAMPLES) % SAMPLES];       /* mas viejo que todo: la primera */
}

/* ---- servidor ------------------------------------------------------------------ */
static PeerInputs *pin(State *st, int32_t peer, bool add)
{
    for (int32_t i = 0; i < st->npin; i++) if (st->pin[i].peer == peer) return &st->pin[i];
    if (!add || st->npin == 32) return NULL;
    PeerInputs *p = &st->pin[st->npin++];
    memset(p, 0, sizeof *p);
    p->peer = peer;
    return p;
}

static void got_inputs(State *st, int32_t peer, const uint8_t *d, int32_t n)
{
    PeerInputs *p = pin(st, peer, true);
    if (!p || n < 1) return;
    int32_t count = d[0];
    if (1 + count * 16 > n) return;
    for (int32_t i = 0; i < count; i++) {
        const uint8_t *e = d + 1 + i * 16;
        Input in = { get32(e), (int32_t)get32(e + 4), getf(e + 8), getf(e + 12) };
        if (in.seq <= p->done) continue;
        int32_t at = p->nq;
        bool dup = false;
        for (int32_t k = 0; k < p->nq; k++) {
            if (p->q[k].seq == in.seq) { dup = true; break; }
            if (p->q[k].seq > in.seq) { at = k; break; }
        }
        if (dup || p->nq == QUEUE) continue;
        memmove(&p->q[at + 1], &p->q[at], (size_t)(p->nq - at) * sizeof *p->q);
        p->q[at] = in;
        p->nq++;
    }
}

static void send_snapshots(State *st)
{
    uint32_t t = (uint32_t)((now() - st->start) * 1000.0);
    for (int32_t k = 0; k < fw__link_peer_count(); k++) {
        int32_t peer = fw__link_peer(k);
        PeerInputs *p = pin(st, peer, false);
        uint32_t ack = p ? p->done : 0;
        int32_t i = 0;
        do {
            uint8_t m[FW_LINK_MAX_MESSAGE];
            m[0] = 'S'; put32(m + 1, t); put32(m + 5, ack);
            int32_t count = 0, pos = 10;
            while (i < st->nobj && count < PER_MSG) {
                Obj *o = &st->obj[i++];
                Sample *s = newest(o);
                if (!s) continue;
                put32(m + pos, (uint32_t)o->id); putf(m + pos + 4, s->x); putf(m + pos + 8, s->y);
                putf(m + pos + 12, s->angle); put32(m + pos + 16, (uint32_t)s->state);
                pos += 20; count++;
            }
            m[9] = (uint8_t)count;
            fw__link_send_raw(peer, FW__LINK_CHAN_REPLICA, m, pos, false);
        } while (i < st->nobj);
    }
}

/* ---- cliente -------------------------------------------------------------------- */
static void got_snapshot(State *st, const uint8_t *d, int32_t n)
{
    if (n < 9) return;
    double t = get32(d) / 1000.0;
    uint32_t ack = get32(d + 4);
    int32_t count = d[8];
    if (9 + count * 20 > n) return;
    double est = t - now();                                     /* reloj del servidor - el mio */
    if (!st->synced || est > st->offset) st->offset = est;      /* lo mas rapido que llego */
    else st->offset += (est - st->offset) * 0.02;
    st->synced = true;
    if (t >= st->newest) {
        st->newest = t;
        if (ack > st->acked) st->acked = ack;
        int32_t keep = 0;
        for (int32_t i = 0; i < st->npend; i++) if (st->pend[i].seq > st->acked) st->pend[keep++] = st->pend[i];
        st->npend = keep;
    }
    double seen = now();
    for (int32_t i = 0; i < count; i++) {
        const uint8_t *e = d + 9 + i * 20;
        Obj *o = get_or_add(st, (int32_t)get32(e));
        if (!o) continue;
        Sample s = { t, getf(e + 4), getf(e + 8), getf(e + 12), (int32_t)get32(e + 16) };
        add_sample(o, s);
        o->last_seen = seen;
    }
}

/* ---- canal ------------------------------------------------------------------------ */
static void on_message(int32_t slot, int32_t peer, const uint8_t *d, int32_t n)
{
    State *st = &RS[slot];
    if (n < 1) return;
    if (d[0] == 'I' && fw__link_is_host()) got_inputs(st, peer, d + 1, n - 1);
    else if (d[0] == 'S' && !fw__link_is_host()) got_snapshot(st, d + 1, n - 1);
    else if (d[0] == 'R' && n >= 5) {
        Obj *o = find(st, (int32_t)get32(d + 1));
        if (o) remove_at(st, (int32_t)(o - st->obj));
    }
}

static void on_reset(int32_t slot);

static void on_gone(int32_t slot, int32_t peer)
{
    State *st = &RS[slot];
    if (!fw__link_is_host() && peer == FW_LINK_SERVER) { on_reset(slot); return; }
    for (int32_t i = 0; i < st->npin; i++)
        if (st->pin[i].peer == peer) { st->pin[i] = st->pin[--st->npin]; return; }
}

static void on_reset(int32_t slot)
{
    State *st = &RS[slot];
    free(st->obj);
    memset(st, 0, sizeof *st);
}

static const FwLinkChannel k_channel = { on_message, NULL, on_gone, on_reset };

/* ---- subsistema ------------------------------------------------------------------- */
static bool rep_init(void)
{
    memset(RS, 0, sizeof RS);
    g_rate = 20; g_delay = 0.1f;
    fw__link_register(FW__LINK_CHAN_REPLICA, &k_channel);
    return true;
}
static void rep_shutdown(void) { for (int32_t i = 0; i < SLOTS; i++) on_reset(i); }

static void rep_end_frame(void)
{
    for (int32_t s = 0; s < SLOTS; s++) {
        int32_t was = fw__link_slot();
        fw__link_use(s);
        State *st = &RS[s];
        if (fw__link_is_host()) {
            double t = now();
            if (!st->started) { st->started = true; st->start = t; st->last_frame = t; st->send_acc = 1; }
            st->send_acc += t - st->last_frame;
            st->last_frame = t;
            double every = 1.0 / g_rate;
            if (st->send_acc >= every) {
                st->send_acc = fmod(st->send_acc, every);
                if (st->send_acc > every) st->send_acc = 0;
                send_snapshots(st);
            }
        } else if (st->nobj) {
            double t = now();
            for (int32_t i = 0; i < st->nobj; i++)
                if (t - st->obj[i].last_seen > FORGET) remove_at(st, i--);
        }
        fw__link_use(was);
    }
}

const FwSubsystem fw__replica_subsystem = {
    .name = "replica",
    .init = rep_init,
    .shutdown = rep_shutdown,
    .end_frame = rep_end_frame,
};

/* ---- API ---------------------------------------------------------------------------- */
FW_API void FW_CALL fw_replica_set_rate(int32_t per_second)
{
    FW_CHECK_INIT_VOID();
    g_rate = per_second < 1 ? 1 : per_second > 120 ? 120 : per_second;
}
FW_API void FW_CALL fw_replica_set_delay(float ms) { FW_CHECK_INIT_VOID(); g_delay = ms < 0 ? 0 : ms / 1000.0f; }

FW_API void FW_CALL fw_replica_set(int32_t id, float x, float y, float angle, int32_t state)
{
    FW_CHECK_INIT_VOID();
    Obj *o = get_or_add(S(), id);
    if (!o) { fw__set_error("fw_replica_set: demasiados objetos (%d)", MAX_OBJ); return; }
    Sample s = { 0, x, y, angle, state };
    o->s[0] = s; o->head = 0; o->ns = 1;
}

FW_API void FW_CALL fw_replica_remove(int32_t id)
{
    FW_CHECK_INIT_VOID();
    State *st = S();
    Obj *o = find(st, id);
    if (!o) return;
    remove_at(st, (int32_t)(o - st->obj));
    if (fw__link_is_host()) {
        uint8_t m[5] = { 'R' };
        put32(m + 1, (uint32_t)id);
        for (int32_t k = 0; k < fw__link_peer_count(); k++) fw__link_send_raw(fw__link_peer(k), FW__LINK_CHAN_REPLICA, m, 5, true);
    }
}

FW_API FwBool FW_CALL fw_replica_next_input(int32_t peer)
{
    FW_CHECK_INIT(FW_FALSE);
    State *st = S();
    PeerInputs *p = pin(st, peer, false);
    if (!p || !p->nq) return FW_FALSE;
    st->cur = p->q[0];
    p->done = p->q[0].seq;                                     /* si falto alguna, se salta */
    memmove(&p->q[0], &p->q[1], (size_t)(--p->nq) * sizeof *p->q);
    return FW_TRUE;
}
FW_API int32_t FW_CALL fw_replica_input_buttons(void) { FW_CHECK_INIT(0); return S()->cur.buttons; }
FW_API float   FW_CALL fw_replica_input_x(void) { FW_CHECK_INIT(0); return S()->cur.x; }
FW_API float   FW_CALL fw_replica_input_y(void) { FW_CHECK_INIT(0); return S()->cur.y; }

FW_API void FW_CALL fw_replica_send_input(int32_t buttons, float x, float y)
{
    FW_CHECK_INIT_VOID();
    State *st = S();
    if (fw__link_is_host() || !fw__link_me()) return;
    if (st->npend == PENDING) memmove(&st->pend[0], &st->pend[1], (size_t)(--st->npend) * sizeof *st->pend);
    Input in = { ++st->next_seq, buttons, x, y };
    st->pend[st->npend++] = in;
    int32_t n = st->npend < REDUNDANT ? st->npend : REDUNDANT;
    uint8_t m[2 + REDUNDANT * 16] = { 'I', (uint8_t)n };
    for (int32_t i = 0; i < n; i++) {
        Input *e = &st->pend[st->npend - n + i];
        uint8_t *o = m + 2 + i * 16;
        put32(o, e->seq); put32(o + 4, (uint32_t)e->buttons); putf(o + 8, e->x); putf(o + 12, e->y);
    }
    fw__link_send_raw(FW_LINK_SERVER, FW__LINK_CHAN_REPLICA, m, 2 + n * 16, false);
}

FW_API int32_t FW_CALL fw_replica_pending_count(void) { FW_CHECK_INIT(0); return S()->npend; }
static Input *pending(int32_t i) { State *st = S(); return i >= 0 && i < st->npend ? &st->pend[i] : NULL; }
FW_API int32_t FW_CALL fw_replica_pending_buttons(int32_t i) { FW_CHECK_INIT(0); Input *p = pending(i); return p ? p->buttons : 0; }
FW_API float   FW_CALL fw_replica_pending_x(int32_t i) { FW_CHECK_INIT(0); Input *p = pending(i); return p ? p->x : 0; }
FW_API float   FW_CALL fw_replica_pending_y(int32_t i) { FW_CHECK_INIT(0); Input *p = pending(i); return p ? p->y : 0; }

FW_API int32_t FW_CALL fw_replica_count(void) { FW_CHECK_INIT(0); return S()->nobj; }
FW_API int32_t FW_CALL fw_replica_id(int32_t index)
{
    FW_CHECK_INIT(0);
    State *st = S();
    return index >= 0 && index < st->nobj ? st->obj[index].id : 0;
}
FW_API FwBool FW_CALL fw_replica_exists(int32_t id) { FW_CHECK_INIT(FW_FALSE); return find(S(), id) != NULL; }

static Sample shown(int32_t id)
{
    State *st = S();
    Obj *o = find(st, id);
    Sample none = { 0 };
    if (!o || !o->ns) return none;
    if (fw__link_is_host() || !st->synced) return *newest(o);
    return sample_at(o, now() + st->offset - g_delay);
}
static Sample latest(int32_t id)
{
    Obj *o = find(S(), id);
    Sample none = { 0 };
    return o && o->ns ? *newest(o) : none;
}
FW_API float   FW_CALL fw_replica_x(int32_t id) { FW_CHECK_INIT(0); return shown(id).x; }
FW_API float   FW_CALL fw_replica_y(int32_t id) { FW_CHECK_INIT(0); return shown(id).y; }
FW_API float   FW_CALL fw_replica_angle(int32_t id) { FW_CHECK_INIT(0); return shown(id).angle; }
FW_API int32_t FW_CALL fw_replica_state(int32_t id) { FW_CHECK_INIT(0); return shown(id).state; }
FW_API float   FW_CALL fw_replica_latest_x(int32_t id) { FW_CHECK_INIT(0); return latest(id).x; }
FW_API float   FW_CALL fw_replica_latest_y(int32_t id) { FW_CHECK_INIT(0); return latest(id).y; }
FW_API float   FW_CALL fw_replica_latest_angle(int32_t id) { FW_CHECK_INIT(0); return latest(id).angle; }
