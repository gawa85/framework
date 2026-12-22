/* fw_quest.c - Misiones sobre un FwData compartido (fw_quest.h). */
#include "fw_internal.h"
#include "fw_handles.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ID_LEN      32
#define MAX_CHANGES 16

typedef struct {
    char    id[ID_LEN];
    char    title[96];
    char    description[256];
    int32_t goal;
    int32_t seen;               /* estado del frame anterior (para avisar cambios) */
} Quest;

typedef struct {
    FwData  data;
    bool    own;
    Quest  *list;
    int32_t n, cap;
    char    changes[MAX_CHANGES][ID_LEN];
    int32_t first, nchanges;
    char    out[ID_LEN];
} Quests;

static FwPool g_pool;
static const char *const STATE_NAME[] = { "", "active", "ready", "done", "failed" };

static void free_quests(void *p)
{
    Quests *q = p;
    if (q->own) fw_data_free(q->data);
    free(q->list);
    free(q);
}

static void path_of(char *out, size_t size, const char *id, const char *field)
{
    snprintf(out, size, "quests.%s.%s", id, field);
}

static int32_t read_state(const Quests *q, const char *id)
{
    char k[96];
    path_of(k, sizeof k, id, "state");
    const char *s = fw_data_get_text(q->data, k, "");
    for (int32_t i = 1; i <= FW_QUEST_FAILED; i++)
        if (strcmp(s, STATE_NAME[i]) == 0) return i;
    return FW_QUEST_NONE;
}

static void write_state(Quests *q, const char *id, int32_t state)
{
    char k[96];
    path_of(k, sizeof k, id, "state");
    if (state == FW_QUEST_NONE) fw_data_remove(q->data, k);
    else fw_data_set_text(q->data, k, STATE_NAME[state]);
}

static int32_t read_progress(const Quests *q, const char *id)
{
    char k[96];
    path_of(k, sizeof k, id, "progress");
    return (int32_t)fw_data_get_number(q->data, k, 0);
}

/* Contador lleno -> lista; y avisar lo que cambio desde el frame anterior */
static void tick(void *item, void *ud)
{
    (void)ud;
    Quests *q = item;
    for (int32_t i = 0; i < q->n; i++) {
        Quest *m = &q->list[i];
        int32_t state = read_state(q, m->id);
        if (state == FW_QUEST_ACTIVE && m->goal > 0 && read_progress(q, m->id) >= m->goal) {
            state = FW_QUEST_READY;
            write_state(q, m->id, state);
        }
        if (state == m->seen) continue;
        m->seen = state;
        if (q->nchanges == MAX_CHANGES) continue;
        snprintf(q->changes[(q->first + q->nchanges) % MAX_CHANGES], ID_LEN, "%s", m->id);
        q->nchanges++;
    }
}

static bool qs_init(void) { fw__pool_init(&g_pool); return true; }
static void qs_shutdown(void) { fw__pool_clear(&g_pool, free_quests); }
static void qs_begin_frame(void) { fw__pool_each(&g_pool, tick, NULL); }
static void qs_debug_text(char *out, size_t size) { snprintf(out, size, "misiones: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__quest_subsystem = {
    .name = "quest",
    .init = qs_init,
    .shutdown = qs_shutdown,
    .begin_frame = qs_begin_frame,
    .debug_text = qs_debug_text,
};

static Quests *get(FwQuests h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Quests *q = fw__pool_get(&g_pool, h);
    if (!q) fw__set_error("%s: misiones invalidas (%u)", fn, (unsigned)h);
    return q;
}

static Quest *find(Quests *q, const char *id)
{
    if (!id) return NULL;
    for (int32_t i = 0; i < q->n; i++)
        if (strcmp(q->list[i].id, id) == 0) return &q->list[i];
    return NULL;
}

/* La mision (o error con el nombre de la funcion) */
static Quest *quest(FwQuests h, const char *id, const char *fn, Quests **out)
{
    Quests *q = get(h, fn);
    *out = q;
    if (!q) return NULL;
    Quest *m = find(q, id);
    if (!m) fw__set_error("%s: no hay una mision '%s'", fn, id ? id : "");
    return m;
}

FW_API FwQuests FW_CALL fw_quests_create(FwData state)
{
    FW_CHECK_INIT(FW_NONE);
    Quests *q = calloc(1, sizeof *q);
    if (!q) { fw__set_error("fw_quests_create: sin memoria"); return FW_NONE; }
    q->own = state == FW_NONE;
    q->data = q->own ? fw_data_create() : state;
    if (fw_data_type(q->data, "") == FW_DATA_NONE) { free_quests(q); fw__set_error("fw_quests_create: datos invalidos"); return FW_NONE; }
    FwQuests h = fw__pool_add(&g_pool, q);
    if (!h) { free_quests(q); fw__set_error("fw_quests_create: demasiadas"); }
    return h;
}

FW_API void FW_CALL fw_quests_free(FwQuests quests)
{
    if (!fw__ctx.initialized) return;
    Quests *q = fw__pool_remove(&g_pool, quests);
    if (q) free_quests(q);
}

FW_API FwData FW_CALL fw_quests_data(FwQuests quests)
{
    Quests *q = get(quests, "fw_quests_data");
    return q ? q->data : FW_NONE;
}

FW_API void FW_CALL fw_quest_define(FwQuests quests, const char *id, const char *title,
                                    const char *description, int32_t goal)
{
    Quests *q = get(quests, "fw_quest_define");
    if (!q) return;
    bool ok = id && *id && strlen(id) < ID_LEN;
    for (const char *c = id; ok && *c; c++) ok = isalnum((unsigned char)*c) || *c == '_';
    if (!ok) { fw__set_error("fw_quest_define: el id va con letras, numeros y _ (hasta %d)", ID_LEN - 1); return; }
    Quest *m = find(q, id);
    if (!m) {
        if (q->n == q->cap) {
            int32_t cap = q->cap ? q->cap * 2 : 8;
            Quest *bigger = realloc(q->list, (size_t)cap * sizeof *bigger);
            if (!bigger) { fw__set_error("fw_quest_define: sin memoria"); return; }
            q->list = bigger;
            q->cap = cap;
        }
        m = &q->list[q->n++];
        memset(m, 0, sizeof *m);
        snprintf(m->id, sizeof m->id, "%s", id);
        m->seen = read_state(q, id);        /* la partida cargada no avisa todo de nuevo */
    }
    snprintf(m->title, sizeof m->title, "%s", title ? title : "");
    snprintf(m->description, sizeof m->description, "%s", description ? description : "");
    m->goal = goal > 0 ? goal : 0;
}

FW_API FwBool FW_CALL fw_quest_start(FwQuests quests, const char *id)
{
    Quests *q;
    Quest *m = quest(quests, id, "fw_quest_start", &q);
    if (!m) return FW_FALSE;
    int32_t state = read_state(q, id);
    if (state != FW_QUEST_NONE && state != FW_QUEST_FAILED) return FW_FALSE;
    char k[96];
    path_of(k, sizeof k, id, "progress");
    fw_data_set_number(q->data, k, 0);
    write_state(q, id, FW_QUEST_ACTIVE);
    return FW_TRUE;
}

FW_API void FW_CALL fw_quest_advance(FwQuests quests, const char *id, int32_t amount)
{
    Quests *q;
    Quest *m = quest(quests, id, "fw_quest_advance", &q);
    if (!m || read_state(q, id) != FW_QUEST_ACTIVE) return;
    int32_t now = read_progress(q, id) + amount;
    if (now < 0) now = 0;
    if (m->goal > 0 && now > m->goal) now = m->goal;
    char k[96];
    path_of(k, sizeof k, id, "progress");
    fw_data_set_number(q->data, k, now);
}

FW_API FwBool FW_CALL fw_quest_complete(FwQuests quests, const char *id)
{
    Quests *q;
    Quest *m = quest(quests, id, "fw_quest_complete", &q);
    if (!m) return FW_FALSE;
    int32_t state = read_state(q, id);
    if (state != FW_QUEST_ACTIVE && state != FW_QUEST_READY) return FW_FALSE;
    write_state(q, id, FW_QUEST_DONE);
    return FW_TRUE;
}

FW_API void FW_CALL fw_quest_fail(FwQuests quests, const char *id)
{
    Quests *q;
    Quest *m = quest(quests, id, "fw_quest_fail", &q);
    int32_t state = m ? read_state(q, id) : FW_QUEST_NONE;
    if (state == FW_QUEST_ACTIVE || state == FW_QUEST_READY) write_state(q, id, FW_QUEST_FAILED);
}

FW_API int32_t FW_CALL fw_quest_state(FwQuests quests, const char *id)
{
    Quests *q;
    Quest *m = quest(quests, id, "fw_quest_state", &q);
    if (!m) return FW_QUEST_NONE;
    int32_t state = read_state(q, id);
    if (state == FW_QUEST_ACTIVE && m->goal > 0 && read_progress(q, id) >= m->goal) state = FW_QUEST_READY;
    return state;
}

FW_API int32_t FW_CALL fw_quest_progress(FwQuests quests, const char *id)
{
    Quests *q;
    return quest(quests, id, "fw_quest_progress", &q) ? read_progress(q, id) : 0;
}

FW_API int32_t FW_CALL fw_quest_goal(FwQuests quests, const char *id)
{
    Quests *q;
    Quest *m = quest(quests, id, "fw_quest_goal", &q);
    return m ? m->goal : 0;
}

FW_API const char *FW_CALL fw_quest_title(FwQuests quests, const char *id)
{
    Quests *q;
    Quest *m = quest(quests, id, "fw_quest_title", &q);
    return m ? m->title : "";
}

FW_API const char *FW_CALL fw_quest_description(FwQuests quests, const char *id)
{
    Quests *q;
    Quest *m = quest(quests, id, "fw_quest_description", &q);
    return m ? m->description : "";
}

FW_API int32_t FW_CALL fw_quest_count(FwQuests quests)
{
    Quests *q = get(quests, "fw_quest_count");
    return q ? q->n : 0;
}

FW_API const char *FW_CALL fw_quest_id(FwQuests quests, int32_t index)
{
    Quests *q = get(quests, "fw_quest_id");
    return q && index >= 0 && index < q->n ? q->list[index].id : "";
}

FW_API const char *FW_CALL fw_quests_next_change(FwQuests quests)
{
    Quests *q = get(quests, "fw_quests_next_change");
    if (!q || !q->nchanges) return "";
    snprintf(q->out, sizeof q->out, "%s", q->changes[q->first]);
    q->first = (q->first + 1) % MAX_CHANGES;
    q->nchanges--;
    return q->out;
}
