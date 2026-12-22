/* fw_combat.c - Movimientos por fases y luchadores (fw_combat.h).
 * No sabe de dibujo ni de entrada: solo tiempos, recursos y resultados. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SECONDS 0.3f      /* un movimiento pedido antes de terminar el anterior */
#define MAX_HITS       16        /* a cuantos les puede pegar un mismo movimiento */

typedef struct {
    bool    set, low, unblockable;
    int8_t  kind, cost_res;
    float   len[3];              /* preparacion, activa, recuperacion */
    float   cost, damage, poise;
    float   cooldown;            /* segundos hasta poder repetirlo */
    float   knockback;           /* distancia que empuja al que recibe */
} Move;

#define PUSH_SECONDS 0.15f       /* lo que dura un empujon */

typedef struct { float value, max, regen, delay, wait; } Meter;

typedef struct {
    float     health, max_health;
    Meter     res[FW_RES_COUNT];
    float     x, y, facing;
    int32_t   phase, move, queued;
    float     t;                     /* segundos dentro de la fase */
    uint32_t  entered;               /* fases que empezaron desde el ultimo frame */
    bool      blocking;
    float     guard_arc, guard_keep;
    float     weak_angle, weak_arc, weak_mult;
    float     stagger_len, critical;
    FwFighter hits[MAX_HITS];
    int32_t   nhits;
    float     last_damage, last_mult;
    float     cooldown[FW_MOVE_MAX];    /* segundos que faltan para cada movimiento */
    float     push_vx, push_vy, push_t; /* empujon en curso */
    float     push_x, push_y;           /* lo que se movio en este frame */
    float     attack_mult, armor;
} Fighter;

static FwPool g_pool;
static Move   g_moves[FW_MOVE_MAX];

/* ---- Fases ---------------------------------------------------------------- */
static float phase_len(const Fighter *f)
{
    if (f->phase == FW_PHASE_STAGGER) return f->stagger_len;
    if (f->phase < FW_PHASE_WINDUP || f->phase > FW_PHASE_RECOVERY || f->move < 0) return 0;
    return g_moves[f->move].len[f->phase - FW_PHASE_WINDUP];
}

static void enter(Fighter *f, int32_t phase)
{
    f->phase = phase;
    f->t = 0;
    f->entered |= 1u << phase;
    if (phase == FW_PHASE_NONE || phase == FW_PHASE_STAGGER) f->move = -1;
    if (phase == FW_PHASE_ACTIVE) f->nhits = 0;          /* golpe nuevo: le puede pegar a todos */
}

static bool begin_move(Fighter *f, int32_t move)
{
    const Move *m = &g_moves[move];
    if (m->cost > 0) {
        Meter *r = &f->res[m->cost_res];
        if (r->value < m->cost) return false;
        r->value -= m->cost;
        r->wait = r->delay;
    }
    f->move = move;
    f->cooldown[move] = m->cooldown;
    f->blocking = false;
    enter(f, FW_PHASE_WINDUP);
    return true;
}

/* Avanza: puede pasar por varias fases en un frame (las de 0 segundos) */
static void advance(Fighter *f, float dt)
{
    for (int i = 0; i < FW_MOVE_MAX; i++)
        if (f->cooldown[i] > 0) f->cooldown[i] -= dt;
    f->push_x = f->push_y = 0;
    if (f->push_t > 0) {
        float step = fminf(dt, f->push_t);
        f->push_x = f->push_vx * step;
        f->push_y = f->push_vy * step;
        f->push_t -= step;
    }
    if (f->health <= 0) return;
    f->t += dt;
    for (int guard = 0; guard < 6 && f->phase != FW_PHASE_NONE; guard++) {
        float len = phase_len(f);
        if (f->t < len) break;
        float rest = f->t - len;
        int32_t next = f->phase == FW_PHASE_STAGGER || f->phase == FW_PHASE_RECOVERY ? FW_PHASE_NONE : f->phase + 1;
        if (next == FW_PHASE_NONE) {
            enter(f, FW_PHASE_NONE);
            if (f->queued >= 0) {
                int32_t q = f->queued;
                f->queued = -1;
                if (begin_move(f, q)) { f->t = rest; continue; }
            }
            break;
        }
        enter(f, next);
        f->t = rest;
    }
    /* recursos: no vuelven durante un movimiento; con la guardia, a la mitad */
    for (int i = 0; i < FW_RES_COUNT; i++) {
        Meter *r = &f->res[i];
        if (r->wait > 0) { r->wait -= dt; continue; }
        if (f->phase != FW_PHASE_NONE && i != FW_RES_POISE) continue;
        float rate = f->blocking && i == FW_RES_STAMINA ? r->regen * 0.5f : r->regen;
        r->value = fminf(r->max, r->value + rate * dt);
    }
}

static void each_advance(void *item, void *ud) { Fighter *f = item; f->entered = 0; advance(f, *(float *)ud); }

static bool cb_init(void) { fw__pool_init(&g_pool); memset(g_moves, 0, sizeof g_moves); return true; }
static void cb_shutdown(void) { fw__pool_clear(&g_pool, free); }
static void cb_begin_frame(void) { float dt = fw_delta(); fw__pool_each(&g_pool, each_advance, &dt); }
static void cb_debug_text(char *out, size_t size) { snprintf(out, size, "luchadores: %u", (unsigned)fw__pool_live_count(&g_pool)); }

const FwSubsystem fw__combat_subsystem = {
    .name = "combat",
    .init = cb_init,
    .shutdown = cb_shutdown,
    .begin_frame = cb_begin_frame,
    .debug_text = cb_debug_text,
};

static Fighter *get(FwFighter h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Fighter *f = fw__pool_get(&g_pool, h);
    if (!f) fw__set_error("%s: luchador invalido (%u)", fn, (unsigned)h);
    return f;
}

/* ---- Movimientos -------------------------------------------------------------- */
static Move *move_of(int32_t move, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    if (move < 0 || move >= FW_MOVE_MAX) { fw__set_error("%s: movimiento invalido (%d), va de 0 a %d", fn, (int)move, FW_MOVE_MAX - 1); return NULL; }
    return &g_moves[move];
}

FW_API void FW_CALL fw_move_set(int32_t move, int32_t kind, float windup, float active, float recovery)
{
    Move *m = move_of(move, "fw_move_set");
    if (!m) return;
    if (kind < FW_MOVE_ATTACK || kind > FW_MOVE_CAST) { fw__set_error("fw_move_set: tipo invalido (%d)", (int)kind); return; }
    if (windup < 0 || active < 0 || recovery < 0) { fw__set_error("fw_move_set: tiempos negativos"); return; }
    m->set = true;
    m->kind = (int8_t)kind;
    m->len[0] = windup; m->len[1] = active; m->len[2] = recovery;
}

FW_API void FW_CALL fw_move_set_cost(int32_t move, int32_t resource, float amount)
{
    Move *m = move_of(move, "fw_move_set_cost");
    if (!m) return;
    if (resource < 0 || resource >= FW_RES_COUNT) { fw__set_error("fw_move_set_cost: recurso invalido (%d)", (int)resource); return; }
    m->cost_res = (int8_t)resource;
    m->cost = amount > 0 ? amount : 0;
}

FW_API void FW_CALL fw_move_set_damage(int32_t move, float damage, float poise_damage)
{
    Move *m = move_of(move, "fw_move_set_damage");
    if (m) { m->damage = damage; m->poise = poise_damage; }
}

FW_API void FW_CALL fw_move_set_low(int32_t move, FwBool low)                 { Move *m = move_of(move, "fw_move_set_low"); if (m) m->low = low != 0; }
FW_API void FW_CALL fw_move_set_unblockable(int32_t move, FwBool unblockable) { Move *m = move_of(move, "fw_move_set_unblockable"); if (m) m->unblockable = unblockable != 0; }

/* ---- Luchadores --------------------------------------------------------------- */
FW_API FwFighter FW_CALL fw_fighter_create(float health)
{
    FW_CHECK_INIT(FW_NONE);
    if (health <= 0) { fw__set_error("fw_fighter_create: la vida tiene que ser mayor que 0"); return FW_NONE; }
    Fighter *f = calloc(1, sizeof *f);
    if (!f) { fw__set_error("fw_fighter_create: sin memoria"); return FW_NONE; }
    f->health = f->max_health = health;
    f->move = f->queued = -1;
    f->guard_arc = 120; f->guard_keep = 0.2f;
    f->weak_mult = 1;
    f->stagger_len = 1.0f; f->critical = 2.5f;
    f->last_mult = 1;
    f->attack_mult = 1;
    FwFighter h = fw__pool_add(&g_pool, f);
    if (!h) { free(f); fw__set_error("fw_fighter_create: demasiados luchadores"); }
    return h;
}

FW_API void FW_CALL fw_fighter_free(FwFighter fighter)
{
    if (!fw__ctx.initialized) return;
    free(fw__pool_remove(&g_pool, fighter));
}

FW_API void  FW_CALL fw_fighter_set_position(FwFighter h, float x, float y) { Fighter *f = get(h, "fw_fighter_set_position"); if (f) { f->x = x; f->y = y; } }
FW_API void  FW_CALL fw_fighter_set_facing(FwFighter h, float degrees)     { Fighter *f = get(h, "fw_fighter_set_facing"); if (f) f->facing = degrees; }
FW_API float FW_CALL fw_fighter_facing(FwFighter h)                        { Fighter *f = get(h, "fw_fighter_facing"); return f ? f->facing : 0; }
FW_API float FW_CALL fw_fighter_health(FwFighter h)                        { Fighter *f = get(h, "fw_fighter_health"); return f ? f->health : 0; }
FW_API float FW_CALL fw_fighter_max_health(FwFighter h)                    { Fighter *f = get(h, "fw_fighter_max_health"); return f ? f->max_health : 0; }
FW_API FwBool FW_CALL fw_fighter_is_dead(FwFighter h)                      { Fighter *f = get(h, "fw_fighter_is_dead"); return !f || f->health <= 0; }

FW_API void FW_CALL fw_fighter_heal(FwFighter h, float amount)
{
    Fighter *f = get(h, "fw_fighter_heal");
    if (!f || f->health <= 0) return;
    f->health = fminf(f->max_health, f->health + amount);
}

static Meter *meter(FwFighter h, int32_t resource, const char *fn)
{
    Fighter *f = get(h, fn);
    if (!f) return NULL;
    if (resource < 0 || resource >= FW_RES_COUNT) { fw__set_error("%s: recurso invalido (%d)", fn, (int)resource); return NULL; }
    return &f->res[resource];
}

FW_API void FW_CALL fw_fighter_set_resource(FwFighter h, int32_t resource, float max, float regen, float delay)
{
    Meter *r = meter(h, resource, "fw_fighter_set_resource");
    if (!r) return;
    if (max < 0 || regen < 0 || delay < 0) { fw__set_error("fw_fighter_set_resource: valores negativos"); return; }
    r->max = r->value = max;
    r->regen = regen;
    r->delay = delay;
    r->wait = 0;
}

FW_API float FW_CALL fw_fighter_resource(FwFighter h, int32_t resource)     { Meter *r = meter(h, resource, "fw_fighter_resource"); return r ? r->value : 0; }
FW_API float FW_CALL fw_fighter_resource_max(FwFighter h, int32_t resource) { Meter *r = meter(h, resource, "fw_fighter_resource_max"); return r ? r->max : 0; }

FW_API FwBool FW_CALL fw_fighter_spend(FwFighter h, int32_t resource, float amount)
{
    Meter *r = meter(h, resource, "fw_fighter_spend");
    if (!r || amount < 0 || r->value < amount) return FW_FALSE;
    r->value -= amount;
    r->wait = r->delay;
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_fighter_start(FwFighter h, int32_t move)
{
    Fighter *f = get(h, "fw_fighter_start");
    Move *m = move_of(move, "fw_fighter_start");
    if (!f || !m || f->health <= 0) return FW_FALSE;
    if (!m->set) { fw__set_error("fw_fighter_start: el movimiento %d no esta definido (fw_move_set)", (int)move); return FW_FALSE; }
    if (f->cooldown[move] > 0) return FW_FALSE;                  /* todavia se esta recargando */
    if (f->phase == FW_PHASE_NONE) return begin_move(f, move);
    float rest = phase_len(f) - f->t;
    if (f->phase == FW_PHASE_RECOVERY && rest <= BUFFER_SECONDS) {
        if (m->cost > 0 && f->res[m->cost_res].value < m->cost) return FW_FALSE;   /* no alcanza */
        f->queued = move;
        return FW_TRUE;
    }
    return FW_FALSE;
}

FW_API int32_t FW_CALL fw_fighter_phase(FwFighter h) { Fighter *f = get(h, "fw_fighter_phase"); return f ? f->phase : FW_PHASE_NONE; }
FW_API int32_t FW_CALL fw_fighter_move(FwFighter h)  { Fighter *f = get(h, "fw_fighter_move"); return f ? f->move : -1; }
FW_API FwBool  FW_CALL fw_fighter_is_free(FwFighter h) { Fighter *f = get(h, "fw_fighter_is_free"); return f && f->health > 0 && f->phase == FW_PHASE_NONE; }

FW_API float FW_CALL fw_fighter_phase_progress(FwFighter h)
{
    Fighter *f = get(h, "fw_fighter_phase_progress");
    if (!f) return 0;
    float len = phase_len(f);
    return len > 0 ? fminf(1, f->t / len) : 1;
}

FW_API FwBool FW_CALL fw_fighter_entered(FwFighter h, int32_t phase)
{
    Fighter *f = get(h, "fw_fighter_entered");
    return f && phase >= 0 && phase <= FW_PHASE_STAGGER && (f->entered >> phase) & 1u;
}

FW_API void FW_CALL fw_fighter_set_blocking(FwFighter h, FwBool blocking)
{
    Fighter *f = get(h, "fw_fighter_set_blocking");
    if (f) f->blocking = blocking && f->phase == FW_PHASE_NONE && f->health > 0;
}

FW_API FwBool FW_CALL fw_fighter_is_blocking(FwFighter h) { Fighter *f = get(h, "fw_fighter_is_blocking"); return f && f->blocking && f->phase == FW_PHASE_NONE; }

FW_API void FW_CALL fw_fighter_set_guard(FwFighter h, float arc, float keep)
{
    Fighter *f = get(h, "fw_fighter_set_guard");
    if (!f) return;
    f->guard_arc = fminf(360, fmaxf(0, arc));
    f->guard_keep = fminf(1, fmaxf(0, keep));
}

FW_API void FW_CALL fw_fighter_set_weak_spot(FwFighter h, float angle, float arc, float multiplier)
{
    Fighter *f = get(h, "fw_fighter_set_weak_spot");
    if (!f) return;
    f->weak_angle = angle;
    f->weak_arc = fminf(360, fmaxf(0, arc));
    f->weak_mult = multiplier > 0 ? multiplier : 1;
}

FW_API void FW_CALL fw_fighter_set_stagger(FwFighter h, float seconds, float critical)
{
    Fighter *f = get(h, "fw_fighter_set_stagger");
    if (!f) return;
    f->stagger_len = seconds > 0 ? seconds : 0;
    f->critical = critical > 0 ? critical : 1;
}

FW_API void FW_CALL fw_fighter_stagger(FwFighter h)
{
    Fighter *f = get(h, "fw_fighter_stagger");
    if (!f || f->health <= 0) return;
    f->queued = -1;
    f->blocking = false;
    enter(f, FW_PHASE_STAGGER);
}

/* ---- Golpes ------------------------------------------------------------------ */
static float angle_diff(float a, float b) { return fw_angle_difference(b, a); }   /* a - b, -180..180 */

static bool in_active(const Fighter *f, int kind)
{
    return f->phase == FW_PHASE_ACTIVE && f->move >= 0 && g_moves[f->move].kind == kind;
}

static void push(Fighter *t, float dx, float dy, float distance)
{
    float len = sqrtf(dx * dx + dy * dy);
    if (len <= 0 || distance <= 0) return;
    t->push_vx = dx / len * distance / PUSH_SECONDS;
    t->push_vy = dy / len * distance / PUSH_SECONDS;
    t->push_t = PUSH_SECONDS;
}

static int32_t resolve(Fighter *t, float fx, float fy, float damage, float poise, bool low, bool unblockable)
{
    if (t->health <= 0) return FW_HIT_NONE;
    t->last_damage = 0;
    t->last_mult = 1;
    if (in_active(t, FW_MOVE_DODGE)) return FW_HIT_DODGED;
    if (low && in_active(t, FW_MOVE_JUMP)) return FW_HIT_DODGED;
    /* de que lado llega, segun hacia donde mira */
    float from = (fx == t->x && fy == t->y) ? t->facing : atan2f(fy - t->y, fx - t->x) * 57.29578f;
    float rel = angle_diff(from, t->facing);
    bool de_frente = fabsf(rel) <= t->guard_arc * 0.5f;
    if (de_frente && !unblockable && in_active(t, FW_MOVE_PARRY)) return FW_HIT_PARRIED;

    float mult = 1;
    if (t->phase == FW_PHASE_STAGGER) mult = t->critical;
    else if (t->weak_arc > 0 && fabsf(angle_diff(rel, t->weak_angle)) <= t->weak_arc * 0.5f) mult = t->weak_mult;
    float dano = damage * mult * (1 - t->armor);
    t->last_mult = mult;

    if (de_frente && !unblockable && t->blocking && t->phase == FW_PHASE_NONE) {
        Meter *st = &t->res[FW_RES_STAMINA];
        st->wait = st->delay;
        if (st->value >= dano) {
            st->value -= dano;
            t->last_damage = dano * t->guard_keep;
            t->health -= t->last_damage;
            if (t->health <= 0) { t->health = 0; return FW_HIT_KILLED; }
            return FW_HIT_BLOCKED;
        }
        st->value = 0;                                 /* guardia rota */
        t->last_damage = dano * t->guard_keep;
        t->health -= t->last_damage;
        if (t->health <= 0) { t->health = 0; return FW_HIT_KILLED; }
        t->blocking = false;
        t->queued = -1;
        enter(t, FW_PHASE_STAGGER);
        return FW_HIT_STAGGERED;
    }

    t->last_damage = dano;
    t->health -= dano;
    if (t->health <= 0) {
        t->health = 0;
        t->queued = -1;
        enter(t, FW_PHASE_NONE);
        return FW_HIT_KILLED;
    }
    Meter *eq = &t->res[FW_RES_POISE];
    if (eq->max > 0 && poise > 0 && t->phase != FW_PHASE_STAGGER) {
        eq->value -= poise;
        eq->wait = eq->delay;
        if (eq->value <= 0) {
            eq->value = eq->max;                       /* se levanta con el equilibrio entero */
            t->blocking = false;
            t->queued = -1;
            enter(t, FW_PHASE_STAGGER);
            return FW_HIT_STAGGERED;
        }
    }
    return FW_HIT_TAKEN;
}

FW_API int32_t FW_CALL fw_fighter_damage(FwFighter target, float from_x, float from_y, float damage,
                                         float poise_damage, FwBool low)
{
    Fighter *t = get(target, "fw_fighter_damage");
    return t ? resolve(t, from_x, from_y, damage, poise_damage, low != 0, false) : FW_HIT_NONE;
}

FW_API int32_t FW_CALL fw_fighter_hit(FwFighter attacker, FwFighter target)
{
    Fighter *a = get(attacker, "fw_fighter_hit"), *t = get(target, "fw_fighter_hit");
    if (!a || !t || a == t || a->health <= 0 || !in_active(a, FW_MOVE_ATTACK)) return FW_HIT_NONE;
    for (int32_t i = 0; i < a->nhits; i++) if (a->hits[i] == target) return FW_HIT_NONE;
    if (a->nhits < MAX_HITS) a->hits[a->nhits++] = target;
    const Move *m = &g_moves[a->move];
    int32_t r = resolve(t, a->x, a->y, m->damage * a->attack_mult, m->poise, m->low, m->unblockable);
    if (r == FW_HIT_PARRIED) {
        a->queued = -1;
        enter(a, FW_PHASE_STAGGER);
    }
    if (m->knockback > 0 && r >= FW_HIT_BLOCKED) {
        float distancia = r == FW_HIT_BLOCKED ? m->knockback * 0.5f : m->knockback;   /* la guardia frena */
        push(t, t->x - a->x, t->y - a->y, distancia);
    }
    return r;
}

FW_API float FW_CALL fw_fighter_last_damage(FwFighter h)     { Fighter *f = get(h, "fw_fighter_last_damage"); return f ? f->last_damage : 0; }
FW_API float FW_CALL fw_fighter_last_multiplier(FwFighter h) { Fighter *f = get(h, "fw_fighter_last_multiplier"); return f ? f->last_mult : 1; }

/* ---- Recarga, empujones, ataque y armadura -------------------------------------- */
FW_API void FW_CALL fw_move_set_cooldown(int32_t move, float seconds)
{
    Move *m = move_of(move, "fw_move_set_cooldown");
    if (m) m->cooldown = seconds > 0 ? seconds : 0;
}

FW_API void FW_CALL fw_move_set_knockback(int32_t move, float distance)
{
    Move *m = move_of(move, "fw_move_set_knockback");
    if (m) m->knockback = distance > 0 ? distance : 0;
}

FW_API float FW_CALL fw_fighter_cooldown(FwFighter h, int32_t move)
{
    Fighter *f = get(h, "fw_fighter_cooldown");
    if (!f || !move_of(move, "fw_fighter_cooldown")) return 0;
    return f->cooldown[move] > 0 ? f->cooldown[move] : 0;
}

FW_API void FW_CALL fw_fighter_push(FwFighter h, float dir_x, float dir_y, float distance)
{
    Fighter *f = get(h, "fw_fighter_push");
    if (f && f->health > 0) push(f, dir_x, dir_y, distance);
}

FW_API float FW_CALL fw_fighter_push_x(FwFighter h) { Fighter *f = get(h, "fw_fighter_push_x"); return f ? f->push_x : 0; }
FW_API float FW_CALL fw_fighter_push_y(FwFighter h) { Fighter *f = get(h, "fw_fighter_push_y"); return f ? f->push_y : 0; }

FW_API void FW_CALL fw_fighter_set_attack_multiplier(FwFighter h, float multiplier)
{
    Fighter *f = get(h, "fw_fighter_set_attack_multiplier");
    if (f) f->attack_mult = multiplier > 0 ? multiplier : 0;
}

FW_API void FW_CALL fw_fighter_set_armor(FwFighter h, float reduction)
{
    Fighter *f = get(h, "fw_fighter_set_armor");
    if (f) f->armor = fminf(0.95f, fmaxf(0, reduction));
}
