/* fw_turns.c - Turnos, jugadores y puntos de movimiento (ver fw_turns.h).
 * SOLID: no sabe de mapas, entidades ni dibujo; solo de quien juega y que
 * piezas pueden actuar. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN 32

typedef struct { char name[NAME_LEN]; bool active; } Player;
typedef struct {
    int32_t id, owner;
    float   moves, max_moves;
    bool    sleeping;
    int32_t order;          /* para la fila: menor primero; esperar la manda al final */
} Unit;

typedef struct {
    Player *players;
    int32_t nplayers, capplayers;
    Unit   *units;
    int32_t nunits, capunits;
    int32_t next_id, next_order;
    int32_t current, round;
    bool    pending, started;
} Turns;

static FwPool g_pool;

static void free_turns(void *p)
{
    Turns *t = p;
    free(t->players);
    free(t->units);
    free(t);
}

/* "started" dura el frame que sigue a un cambio de turno */
static void tick_one(void *p, void *ud)
{
    (void)ud;
    Turns *t = p;
    t->started = t->pending;
    t->pending = false;
}

static bool tu_init(void) { fw__pool_init(&g_pool); return true; }
static void tu_shutdown(void) { fw__pool_clear(&g_pool, free_turns); }
static void tu_begin_frame(void) { fw__pool_each(&g_pool, tick_one, NULL); }
static void tu_debug_text(char *out, size_t size) { snprintf(out, size, "turnos: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__turns_subsystem = {
    .name = "turns",
    .init = tu_init,
    .shutdown = tu_shutdown,
    .begin_frame = tu_begin_frame,
    .debug_text = tu_debug_text,
};

static Turns *get(FwTurns h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Turns *t = fw__pool_get(&g_pool, h);
    if (!t) fw__set_error("%s: turnos invalidos (%u)", fn, (unsigned)h);
    return t;
}

static bool grow(void **arr, int32_t *cap, int32_t need, size_t size)
{
    if (need <= *cap) return true;
    int32_t c = *cap ? *cap * 2 : 8;
    while (c < need) c *= 2;
    void *p = realloc(*arr, (size_t)c * size);
    if (!p) return false;
    *arr = p;
    *cap = c;
    return true;
}

static Unit *find_unit(Turns *t, int32_t id)
{
    for (int32_t i = 0; i < t->nunits; i++) if (t->units[i].id == id) return &t->units[i];
    return NULL;
}

static Unit *unit_or_error(FwTurns h, int32_t id, const char *fn)
{
    Turns *t = get(h, fn);
    if (!t) return NULL;
    Unit *u = find_unit(t, id);
    if (!u) fw__set_error("%s: no hay una pieza %d", fn, (int)id);
    return u;
}

static bool valid_player(const Turns *t, int32_t p) { return p >= 0 && p < t->nplayers; }

FW_API FwTurns FW_CALL fw_turns_create(void)
{
    FW_CHECK_INIT(FW_NONE);
    Turns *t = calloc(1, sizeof *t);
    if (!t) { fw__set_error("fw_turns_create: sin memoria"); return FW_NONE; }
    t->current = -1;
    t->round = 1;
    t->next_id = 1;
    t->pending = true;
    FwTurns h = fw__pool_add(&g_pool, t);
    if (!h) { free_turns(t); fw__set_error("fw_turns_create: sin memoria"); }
    return h;
}

FW_API void FW_CALL fw_turns_free(FwTurns h)
{
    FW_CHECK_INIT_VOID();
    Turns *t = fw__pool_remove(&g_pool, h);
    if (t) free_turns(t);
}

/* ---- Jugadores ------------------------------------------------------------------------ */
FW_API int32_t FW_CALL fw_turns_add_player(FwTurns h, const char *name)
{
    Turns *t = get(h, "fw_turns_add_player");
    if (!t) return -1;
    if (!grow((void **)&t->players, &t->capplayers, t->nplayers + 1, sizeof *t->players)) {
        fw__set_error("fw_turns_add_player: sin memoria");
        return -1;
    }
    Player *p = &t->players[t->nplayers];
    snprintf(p->name, sizeof p->name, "%s", name ? name : "");
    p->active = true;
    if (t->current < 0) t->current = t->nplayers;        /* el primero empieza */
    return t->nplayers++;
}

FW_API int32_t FW_CALL fw_turns_player_count(FwTurns h) { Turns *t = get(h, "fw_turns_player_count"); return t ? t->nplayers : 0; }

FW_API const char *FW_CALL fw_turns_player_name(FwTurns h, int32_t player)
{
    Turns *t = get(h, "fw_turns_player_name");
    return t && valid_player(t, player) ? t->players[player].name : "";
}

static void refresh_units(Turns *t, int32_t player)
{
    for (int32_t i = 0; i < t->nunits; i++)
        if (t->units[i].owner == player) t->units[i].moves = t->units[i].max_moves;
}

/* El siguiente activo despues de "from" (puede dar la vuelta); -1 si no hay */
static int32_t next_active(const Turns *t, int32_t from, bool *wrapped)
{
    *wrapped = false;
    for (int32_t k = 1; k <= t->nplayers; k++) {
        int32_t p = from + k;
        if (p >= t->nplayers) { p -= t->nplayers; *wrapped = true; }
        if (t->players[p].active) return p;
    }
    return -1;
}

static void begin_turn(Turns *t, int32_t player)
{
    t->current = player;
    t->pending = true;
    if (player >= 0) refresh_units(t, player);
}

FW_API void FW_CALL fw_turns_set_player_active(FwTurns h, int32_t player, FwBool active)
{
    Turns *t = get(h, "fw_turns_set_player_active");
    if (!t || !valid_player(t, player)) return;
    t->players[player].active = active != 0;
    if (!active && t->current == player) {                   /* lo eliminaron en su turno */
        bool wrapped;
        int32_t next = next_active(t, player, &wrapped);
        if (wrapped && next >= 0) t->round++;
        begin_turn(t, next);
    }
    if (active && t->current < 0) begin_turn(t, player);
}

FW_API FwBool FW_CALL fw_turns_player_active(FwTurns h, int32_t player)
{
    Turns *t = get(h, "fw_turns_player_active");
    return t && valid_player(t, player) && t->players[player].active;
}

FW_API int32_t FW_CALL fw_turns_active_count(FwTurns h)
{
    Turns *t = get(h, "fw_turns_active_count");
    int32_t n = 0;
    for (int32_t i = 0; t && i < t->nplayers; i++) n += t->players[i].active;
    return n;
}

/* ---- El turno ----------------------------------------------------------------------------- */
FW_API int32_t FW_CALL fw_turns_current(FwTurns h) { Turns *t = get(h, "fw_turns_current"); return t ? t->current : -1; }
FW_API int32_t FW_CALL fw_turns_round(FwTurns h) { Turns *t = get(h, "fw_turns_round"); return t ? t->round : 0; }
FW_API FwBool  FW_CALL fw_turns_started(FwTurns h) { Turns *t = get(h, "fw_turns_started"); return t && t->started; }

FW_API void FW_CALL fw_turns_end_turn(FwTurns h)
{
    Turns *t = get(h, "fw_turns_end_turn");
    if (!t || t->current < 0) return;
    bool wrapped;
    int32_t next = next_active(t, t->current, &wrapped);
    if (wrapped || next == t->current) t->round++;
    begin_turn(t, next);
}

/* ---- Piezas -------------------------------------------------------------------------------- */
FW_API int32_t FW_CALL fw_turns_add_unit(FwTurns h, int32_t player, float moves)
{
    Turns *t = get(h, "fw_turns_add_unit");
    if (!t) return 0;
    if (!valid_player(t, player)) { fw__set_error("fw_turns_add_unit: no hay un jugador %d", (int)player); return 0; }
    if (!grow((void **)&t->units, &t->capunits, t->nunits + 1, sizeof *t->units)) {
        fw__set_error("fw_turns_add_unit: sin memoria");
        return 0;
    }
    Unit *u = &t->units[t->nunits++];
    memset(u, 0, sizeof *u);
    u->id = t->next_id++;
    u->owner = player;
    u->moves = u->max_moves = moves < 0 ? 0 : moves;
    u->order = t->next_order++;
    return u->id;
}

FW_API void FW_CALL fw_turns_remove_unit(FwTurns h, int32_t unit)
{
    Turns *t = get(h, "fw_turns_remove_unit");
    if (!t) return;
    for (int32_t i = 0; i < t->nunits; i++)
        if (t->units[i].id == unit) {
            memmove(&t->units[i], &t->units[i + 1], (size_t)(t->nunits - i - 1) * sizeof *t->units);
            t->nunits--;
            return;
        }
}

FW_API FwBool FW_CALL fw_turns_unit_exists(FwTurns h, int32_t unit)
{
    Turns *t = get(h, "fw_turns_unit_exists");
    return t && find_unit(t, unit) != NULL;
}

FW_API int32_t FW_CALL fw_turns_unit_owner(FwTurns h, int32_t unit)
{
    Turns *t = get(h, "fw_turns_unit_owner");
    Unit *u = t ? find_unit(t, unit) : NULL;
    return u ? u->owner : -1;
}

FW_API void FW_CALL fw_turns_set_unit_owner(FwTurns h, int32_t unit, int32_t player)
{
    Unit *u = unit_or_error(h, unit, "fw_turns_set_unit_owner");
    Turns *t = fw__pool_get(&g_pool, h);
    if (!u) return;
    if (!valid_player(t, player)) { fw__set_error("fw_turns_set_unit_owner: no hay un jugador %d", (int)player); return; }
    u->owner = player;
}

FW_API int32_t FW_CALL fw_turns_unit_count(FwTurns h, int32_t player)
{
    Turns *t = get(h, "fw_turns_unit_count");
    int32_t n = 0;
    for (int32_t i = 0; t && i < t->nunits; i++) n += player < 0 || t->units[i].owner == player;
    return n;
}

FW_API int32_t FW_CALL fw_turns_unit(FwTurns h, int32_t player, int32_t index)
{
    Turns *t = get(h, "fw_turns_unit");
    for (int32_t i = 0; t && i < t->nunits; i++)
        if (player < 0 || t->units[i].owner == player) {
            if (index == 0) return t->units[i].id;
            index--;
        }
    return 0;
}

/* ---- Puntos -------------------------------------------------------------------------------- */
FW_API float FW_CALL fw_turns_moves(FwTurns h, int32_t unit)
{
    Turns *t = get(h, "fw_turns_moves");
    Unit *u = t ? find_unit(t, unit) : NULL;
    return u ? u->moves : 0;
}

FW_API float FW_CALL fw_turns_max_moves(FwTurns h, int32_t unit)
{
    Turns *t = get(h, "fw_turns_max_moves");
    Unit *u = t ? find_unit(t, unit) : NULL;
    return u ? u->max_moves : 0;
}

FW_API void FW_CALL fw_turns_set_moves(FwTurns h, int32_t unit, float moves)
{
    Unit *u = unit_or_error(h, unit, "fw_turns_set_moves");
    if (u) u->moves = moves < 0 ? 0 : moves;
}

FW_API void FW_CALL fw_turns_set_max_moves(FwTurns h, int32_t unit, float moves)
{
    Unit *u = unit_or_error(h, unit, "fw_turns_set_max_moves");
    if (u) u->max_moves = moves < 0 ? 0 : moves;
}

FW_API FwBool FW_CALL fw_turns_spend(FwTurns h, int32_t unit, float amount)
{
    Unit *u = unit_or_error(h, unit, "fw_turns_spend");
    if (!u || amount < 0 || u->moves + 1e-4f < amount) return FW_FALSE;
    u->moves -= amount;
    if (u->moves < 1e-4f) u->moves = 0;
    return FW_TRUE;
}

FW_API void FW_CALL fw_turns_finish(FwTurns h, int32_t unit)
{
    Unit *u = unit_or_error(h, unit, "fw_turns_finish");
    if (u) u->moves = 0;
}

/* ---- La fila -------------------------------------------------------------------------------- */
static bool ready(const Turns *t, const Unit *u) { return u->owner == t->current && u->moves > 0 && !u->sleeping; }

FW_API int32_t FW_CALL fw_turns_next_unit(FwTurns h)
{
    Turns *t = get(h, "fw_turns_next_unit");
    const Unit *best = NULL;
    for (int32_t i = 0; t && i < t->nunits; i++)
        if (ready(t, &t->units[i]) && (!best || t->units[i].order < best->order)) best = &t->units[i];
    return best ? best->id : 0;
}

FW_API int32_t FW_CALL fw_turns_ready_count(FwTurns h)
{
    Turns *t = get(h, "fw_turns_ready_count");
    int32_t n = 0;
    for (int32_t i = 0; t && i < t->nunits; i++) n += ready(t, &t->units[i]);
    return n;
}

FW_API FwBool FW_CALL fw_turns_all_done(FwTurns h) { return fw_turns_ready_count(h) == 0; }

FW_API void FW_CALL fw_turns_wait(FwTurns h, int32_t unit)
{
    Unit *u = unit_or_error(h, unit, "fw_turns_wait");
    Turns *t = fw__pool_get(&g_pool, h);
    if (u) u->order = t->next_order++;
}

FW_API void FW_CALL fw_turns_set_sleeping(FwTurns h, int32_t unit, FwBool sleeping)
{
    Unit *u = unit_or_error(h, unit, "fw_turns_set_sleeping");
    if (u) u->sleeping = sleeping != 0;
}

FW_API FwBool FW_CALL fw_turns_sleeping(FwTurns h, int32_t unit)
{
    Turns *t = get(h, "fw_turns_sleeping");
    Unit *u = t ? find_unit(t, unit) : NULL;
    return u && u->sleeping;
}

/* ---- Partidas --------------------------------------------------------------------------------- *
 * { "current": 1, "round": 4, "next_id": 9, "players": [{"name": "Rojo", "active": true}],
 *   "units": [{"id": 3, "owner": 0, "moves": 1, "max": 2, "sleeping": false}] }  (en orden de fila) */
FW_API FwBool FW_CALL fw_turns_to_data(FwTurns h, FwData data, const char *path)
{
    Turns *t = get(h, "fw_turns_to_data");
    if (!t) return FW_FALSE;
    char root[200], k[300];
    snprintf(root, sizeof root, "%s%s", path ? path : "", path && *path ? "." : "");
    snprintf(k, sizeof k, "%scurrent", root);
    fw_data_set_number(data, k, t->current);
    snprintf(k, sizeof k, "%sround", root);
    fw_data_set_number(data, k, t->round);
    snprintf(k, sizeof k, "%snext_id", root);
    fw_data_set_number(data, k, t->next_id);
    snprintf(k, sizeof k, "%splayers", root);
    fw_data_set_list(data, k);
    for (int32_t i = 0; i < t->nplayers; i++) {
        snprintf(k, sizeof k, "%splayers[%d].name", root, (int)i);
        fw_data_set_text(data, k, t->players[i].name);
        snprintf(k, sizeof k, "%splayers[%d].active", root, (int)i);
        fw_data_set_bool(data, k, t->players[i].active);
    }
    snprintf(k, sizeof k, "%sunits", root);
    fw_data_set_list(data, k);
    /* en orden de fila, asi al leer el orden sale solo */
    int32_t written = 0, last = -1;
    while (written < t->nunits) {
        const Unit *u = NULL;
        for (int32_t i = 0; i < t->nunits; i++)
            if (t->units[i].order > last && (!u || t->units[i].order < u->order)) u = &t->units[i];
        last = u->order;
        snprintf(k, sizeof k, "%sunits[%d].id", root, (int)written);
        fw_data_set_number(data, k, u->id);
        snprintf(k, sizeof k, "%sunits[%d].owner", root, (int)written);
        fw_data_set_number(data, k, u->owner);
        snprintf(k, sizeof k, "%sunits[%d].moves", root, (int)written);
        fw_data_set_number(data, k, u->moves);
        snprintf(k, sizeof k, "%sunits[%d].max", root, (int)written);
        fw_data_set_number(data, k, u->max_moves);
        snprintf(k, sizeof k, "%sunits[%d].sleeping", root, (int)written);
        fw_data_set_bool(data, k, u->sleeping);
        written++;
    }
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_turns_from_data(FwTurns h, FwData data, const char *path)
{
    Turns *t = get(h, "fw_turns_from_data");
    if (!t) return FW_FALSE;
    char root[200], k[300];
    snprintf(root, sizeof root, "%s%s", path ? path : "", path && *path ? "." : "");
    snprintf(k, sizeof k, "%splayers", root);
    if (!fw_data_has(data, k)) { fw__set_error("fw_turns_from_data: no hay turnos en '%s'", path ? path : ""); return FW_FALSE; }
    int32_t np = fw_data_count(data, k);
    snprintf(k, sizeof k, "%sunits", root);
    int32_t nu = fw_data_count(data, k);
    if (!grow((void **)&t->players, &t->capplayers, np, sizeof *t->players) ||
        !grow((void **)&t->units, &t->capunits, nu, sizeof *t->units)) {
        fw__set_error("fw_turns_from_data: sin memoria");
        return FW_FALSE;
    }
    t->nplayers = np;
    for (int32_t i = 0; i < np; i++) {
        snprintf(k, sizeof k, "%splayers[%d].name", root, (int)i);
        snprintf(t->players[i].name, NAME_LEN, "%s", fw_data_get_text(data, k, ""));
        snprintf(k, sizeof k, "%splayers[%d].active", root, (int)i);
        t->players[i].active = fw_data_get_bool(data, k, FW_TRUE);
    }
    t->nunits = nu;
    t->next_order = 0;
    for (int32_t i = 0; i < nu; i++) {
        Unit *u = &t->units[i];
        memset(u, 0, sizeof *u);
        snprintf(k, sizeof k, "%sunits[%d].id", root, (int)i);
        u->id = (int32_t)fw_data_get_number(data, k, 0);
        snprintf(k, sizeof k, "%sunits[%d].owner", root, (int)i);
        u->owner = (int32_t)fw_data_get_number(data, k, 0);
        snprintf(k, sizeof k, "%sunits[%d].moves", root, (int)i);
        u->moves = (float)fw_data_get_number(data, k, 0);
        snprintf(k, sizeof k, "%sunits[%d].max", root, (int)i);
        u->max_moves = (float)fw_data_get_number(data, k, 0);
        snprintf(k, sizeof k, "%sunits[%d].sleeping", root, (int)i);
        u->sleeping = fw_data_get_bool(data, k, FW_FALSE);
        u->order = t->next_order++;
    }
    snprintf(k, sizeof k, "%scurrent", root);
    t->current = (int32_t)fw_data_get_number(data, k, np > 0 ? 0 : -1);
    snprintf(k, sizeof k, "%sround", root);
    t->round = (int32_t)fw_data_get_number(data, k, 1);
    snprintf(k, sizeof k, "%snext_id", root);
    t->next_id = (int32_t)fw_data_get_number(data, k, nu + 1);
    t->pending = true;                                        /* el juego ve "empezo un turno" */
    return FW_TRUE;
}
