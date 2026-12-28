/* fw_jobs.c - Trabajos en segundo plano (caminos A*) sobre los hilos del backend.
 *
 * Una cola protegida por un candado y un semaforo que despierta a los hilos.
 * Cada trabajo lleva su copia del mapa y cada hilo su propia cola de
 * prioridad, asi fw__grid_astar no comparte nada. El pool de handles lo toca
 * solo el hilo principal; los hilos solo ven los Job. */
#include "fw_internal.h"
#include "fw_grid_shape.h"
#include "fw_handles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_THREADS 8
#define WALK_CAP    64

enum { J_PENDING, J_RUNNING, J_DONE };

/* Copia de las casillas de un mapa. Los pedidos seguidos sobre el mismo mapa
 * sin cambios (version igual) comparten la misma: 500 caminos = una copia.
 * refs se cuenta con el candado puesto (la sueltan tambien los hilos). */
typedef struct {
    int32_t *cells;
    int32_t  refs;
    FwGrid   grid;
    uint32_t version;
    const int32_t *source;
    int32_t  count;
} Snap;
#define SNAP_CACHE 4

typedef struct Job {
    uint32_t    handle;
    int32_t     state;                   /* con el candado */
    bool        orphan;                  /* lo liberaron mientras corria: lo borra el hilo */
    Grid        snap;                    /* el mapa del pedido; cells = las de shared */
    Snap       *shared;
    int32_t     fc, fr, tc, tr;
    bool        diag;
    char        walkable[WALK_CAP];
    int32_t    *path;
    int32_t     len, cost10;
    struct Job *next;                    /* cola */
} Job;

static struct {
    FwPool              pool;
    const FwThreadApi  *T;
    void               *lock, *signal;
    void               *thr[MAX_THREADS];
    int32_t             nthr, want;
    bool                quit;
    Job                *head, *tail;
    int32_t             pending;
    FwAstarHeap         heap;            /* la del hilo principal */
    Snap               *cache[SNAP_CACHE];
} J;

static void lock(void) { if (J.lock) J.T->lock(J.lock); }
static void unlock(void) { if (J.lock) J.T->unlock(J.lock); }

static void snap_release(Snap *s)        /* con el candado puesto */
{
    if (s && --s->refs == 0) { free(s->cells); free(s); }
}

static void job_destroy(Job *j)          /* con el candado puesto */
{
    snap_release(j->shared);
    free(j->path);
    free(j);
}

static Snap *snap_get(FwGrid grid, const Grid *g)
{
    int32_t count = g->cols * g->rows;
    lock();
    for (int32_t i = 0; i < SNAP_CACHE; i++) {
        Snap *s = J.cache[i];
        if (s && s->grid == grid && s->version == g->version && s->source == g->cells && s->count == count) {
            s->refs++;
            unlock();
            return s;
        }
    }
    unlock();
    Snap *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->cells = malloc((size_t)count * sizeof *s->cells);
    if (!s->cells) { free(s); return NULL; }
    memcpy(s->cells, g->cells, (size_t)count * sizeof *s->cells);
    s->grid = grid;
    s->version = g->version;
    s->source = g->cells;
    s->count = count;
    s->refs = 2;                         /* el pedido y la cache */
    lock();
    snap_release(J.cache[SNAP_CACHE - 1]);
    memmove(&J.cache[1], &J.cache[0], (SNAP_CACHE - 1) * sizeof J.cache[0]);
    J.cache[0] = s;
    unlock();
    return s;
}

static void job_run(Job *j, FwAstarHeap *h)
{
    j->len = fw__grid_astar(&j->snap, j->fc, j->fr, j->tc, j->tr, j->walkable, j->diag, h, &j->path, &j->cost10);
    if (j->len < 0) j->len = 0;          /* sin memoria: como si no hubiera camino */
}

/* saca el primero de la cola (con el candado puesto) */
static Job *take(void)
{
    Job *j = J.head;
    if (!j) return NULL;
    J.head = j->next;
    if (!J.head) J.tail = NULL;
    j->state = J_RUNNING;
    return j;
}

static void finish(Job *j)               /* con el candado puesto */
{
    j->state = J_DONE;
    J.pending--;
    if (j->orphan) job_destroy(j);
}

static int worker(void *data)
{
    (void)data;
    FwAstarHeap h = { 0 };
    for (;;) {
        J.T->signal_wait(J.signal, 100);
        lock();
        if (J.quit) { unlock(); break; }
        Job *j = take();
        unlock();
        if (!j) continue;
        job_run(j, &h);
        lock();
        finish(j);
        unlock();
    }
    free(h.v);
    return 0;
}

/* lo que quede en la cola lo hace el hilo principal */
static void drain_here(void)
{
    for (;;) {
        lock();
        Job *j = take();
        unlock();
        if (!j) return;
        job_run(j, &J.heap);
        lock();
        finish(j);
        unlock();
    }
}

static void stop_workers(void)
{
    if (!J.nthr) return;
    lock();
    J.quit = true;
    unlock();
    for (int32_t i = 0; i < J.nthr; i++) J.T->signal_post(J.signal);
    for (int32_t i = 0; i < J.nthr; i++) J.T->join(J.thr[i]);
    J.nthr = 0;
    J.quit = false;
    drain_here();
}

static int32_t wanted_threads(void)
{
    if (!J.T || J.want == 0) return 0;
    if (J.want > 0) return J.want > MAX_THREADS ? MAX_THREADS : J.want;
    int32_t n = J.T->cpu_count ? J.T->cpu_count() - 1 : 1;
    return n < 1 ? 1 : n > MAX_THREADS ? MAX_THREADS : n;
}

static bool start_workers(void)
{
    if (J.nthr) return true;
    int32_t n = wanted_threads();
    if (!n) return false;
    if (!J.lock) J.lock = J.T->mutex_create();
    if (!J.signal) J.signal = J.T->signal_create();
    if (!J.lock || !J.signal) return false;
    for (int32_t i = 0; i < n; i++) {
        void *t = J.T->start(worker, NULL, "fw_trabajo");
        if (!t) break;
        J.thr[J.nthr++] = t;
    }
    return J.nthr > 0;
}

/* En el momento: sin hilos o grabando/repitiendo (la partida no puede depender del reloj) */
static bool run_now(void)
{
    return wanted_threads() == 0 || fw_replay_is_active() || fw_record_is_active();
}

static Job *get(FwJob h, const char *who)
{
    Job *j = fw__pool_get(&J.pool, h);
    if (!j) fw__set_error("%s: trabajo invalido (%u)", who, (unsigned)h);
    return j;
}

static bool is_done(Job *j)
{
    lock();
    bool d = j->state == J_DONE;
    unlock();
    return d;
}

FW_API FwJob FW_CALL fw_path_request(FwGrid grid, int32_t fc, int32_t fr, int32_t tc, int32_t tr,
                                     const char *walkable, FwBool diagonal)
{
    FW_CHECK_INIT(0);
    Grid *g = fw__grid_peek(grid);
    if (!g) { fw__set_error("fw_path_request: mapa invalido (%u)", (unsigned)grid); return 0; }
    if (!walkable || strlen(walkable) >= WALK_CAP) { fw__set_error("fw_path_request: caracteres caminables invalidos"); return 0; }
    Job *j = calloc(1, sizeof *j);
    if (!j) return 0;
    j->shared = snap_get(grid, g);
    if (!j->shared) { free(j); fw__set_error("fw_path_request: sin memoria"); return 0; }
    j->snap = *g;
    j->snap.cells = j->shared->cells;
    j->snap.hpa = NULL;
    j->snap.outside = NULL;
    j->snap.outside_ctx = NULL;
    j->fc = fc; j->fr = fr; j->tc = tc; j->tr = tr;
    j->diag = diagonal != 0;
    strcpy(j->walkable, walkable);
    j->handle = fw__pool_add(&J.pool, j);
    if (!j->handle) { lock(); job_destroy(j); unlock(); return 0; }
    if (run_now() || !start_workers()) {
        job_run(j, &J.heap);
        j->state = J_DONE;
        return j->handle;
    }
    lock();
    j->state = J_PENDING;
    if (J.tail) J.tail->next = j; else J.head = j;
    J.tail = j;
    J.pending++;
    unlock();
    J.T->signal_post(J.signal);
    return j->handle;
}

FW_API FwBool FW_CALL fw_job_done(FwJob h)
{
    FW_CHECK_INIT(FW_FALSE);
    Job *j = get(h, "fw_job_done");
    return j && is_done(j);
}

FW_API void FW_CALL fw_job_wait(FwJob h)
{
    FW_CHECK_INIT_VOID();
    Job *j = get(h, "fw_job_wait");
    if (!j) return;
    while (!is_done(j)) {
        lock();
        bool mine = false;
        if (j->state == J_PENDING) {     /* todavia en la cola: lo hago aca */
            Job **p = &J.head, *prev = NULL;
            while (*p && *p != j) { prev = *p; p = &(*p)->next; }
            if (*p) {
                *p = j->next;
                if (J.tail == j) J.tail = prev;
                j->next = NULL;
                j->state = J_RUNNING;
                mine = true;
            }
        }
        unlock();
        if (mine) {
            job_run(j, &J.heap);
            lock();
            finish(j);
            unlock();
        } else {
            fw__ctx.backend->platform->delay_ns(fw__ctx.backend->self, 200000);
        }
    }
}

static Job *done_job(FwJob h, const char *who)
{
    Job *j = get(h, who);
    return j && is_done(j) ? j : NULL;
}

FW_API int32_t FW_CALL fw_job_path_length(FwJob h)
{
    FW_CHECK_INIT(-1);
    Job *j = done_job(h, "fw_job_path_length");
    return j ? j->len : -1;
}

FW_API int32_t FW_CALL fw_job_path_col(FwJob h, int32_t step)
{
    FW_CHECK_INIT(-1);
    Job *j = done_job(h, "fw_job_path_col");
    return j && step >= 0 && step < j->len ? j->path[2 * step] : -1;
}

FW_API int32_t FW_CALL fw_job_path_row(FwJob h, int32_t step)
{
    FW_CHECK_INIT(-1);
    Job *j = done_job(h, "fw_job_path_row");
    return j && step >= 0 && step < j->len ? j->path[2 * step + 1] : -1;
}

FW_API float FW_CALL fw_job_path_cost(FwJob h)
{
    FW_CHECK_INIT(0);
    Job *j = done_job(h, "fw_job_path_cost");
    return j ? (float)j->cost10 / 10.0f : 0;
}

FW_API void FW_CALL fw_job_free(FwJob h)
{
    FW_CHECK_INIT_VOID();
    Job *j = fw__pool_remove(&J.pool, h);
    if (!j) return;
    lock();
    if (j->state == J_RUNNING) {
        j->orphan = true;                /* lo borra el hilo al terminar */
        unlock();
        return;
    }
    if (j->state == J_PENDING) {
        Job **p = &J.head, *prev = NULL;
        while (*p && *p != j) { prev = *p; p = &(*p)->next; }
        if (*p) { *p = j->next; if (J.tail == j) J.tail = prev; J.pending--; }
    }
    job_destroy(j);
    unlock();
}

FW_API int32_t FW_CALL fw_jobs_pending(void)
{
    FW_CHECK_INIT(0);
    lock();
    int32_t n = J.pending;
    unlock();
    return n;
}

FW_API void FW_CALL fw_jobs_wait_all(void)
{
    FW_CHECK_INIT_VOID();
    drain_here();
    while (fw_jobs_pending() > 0) fw__ctx.backend->platform->delay_ns(fw__ctx.backend->self, 200000);
}

FW_API void FW_CALL fw_jobs_set_threads(int32_t count)
{
    FW_CHECK_INIT_VOID();
    stop_workers();
    J.want = count < 0 ? -1 : count;
}

FW_API int32_t FW_CALL fw_jobs_threads(void)
{
    FW_CHECK_INIT(0);
    if (run_now()) return 0;
    return J.nthr ? J.nthr : wanted_threads();
}

/* Pruebas: usar otros hilos (o NULL = ninguno) en vez de los del backend */
void fw__jobs_use_threads(const FwThreadApi *api)
{
    stop_workers();
    if (J.lock) J.T->mutex_free(J.lock);
    if (J.signal) J.T->signal_free(J.signal);
    J.lock = J.signal = NULL;
    J.T = api;
}

static void free_job(void *it) { job_destroy(it); }   /* al apagar: ya no hay hilos */

static bool jobs_init(void)
{
    memset(&J, 0, sizeof J);
    fw__pool_init(&J.pool);
    J.T = fw__ctx.backend ? fw__ctx.backend->threads : NULL;
    J.want = -1;
    return true;
}

static void jobs_shutdown(void)
{
    stop_workers();
    fw__pool_clear(&J.pool, free_job);   /* los que quedaban ya terminaron */
    for (int32_t i = 0; i < SNAP_CACHE; i++) snap_release(J.cache[i]);
    if (J.lock) J.T->mutex_free(J.lock);
    if (J.signal) J.T->signal_free(J.signal);
    free(J.heap.v);
    memset(&J, 0, sizeof J);
}

static void jobs_debug_text(char *out, size_t size)
{
    snprintf(out, size, "trabajos: %d pendientes, %d hilos", (int)J.pending, (int)J.nthr);
}

const FwSubsystem fw__jobs_subsystem = {
    .name = "jobs", .init = jobs_init, .shutdown = jobs_shutdown, .debug_text = jobs_debug_text,
};
