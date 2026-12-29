/* fw_stance.c - Posturas segun el terreno (ver fw_stance.h). */
#include "fw_internal.h"
#include "fw_handles.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t handle;
    int8_t   terrain[256];          /* letra -> postura (-1: ninguna) */
    bool     cover[256];
    float    ease[256];             /* letra -> facilidad (1 normal) */
    float    speed[FW_STANCE_COUNT];
    float    stamina[FW_STANCE_COUNT];
    int32_t  allowed[FW_STANCE_COUNT];
    float    max_load[FW_STANCE_COUNT];   /* 0: sin limite */
    float    strain[FW_STANCE_COUNT];     /* margen con esfuerzo: maximo * strain */
    float    slowdown[FW_STANCE_COUNT];   /* por unidad de carga */
    float    tiring[FW_STANCE_COUNT];     /* aguante por segundo por unidad de carga */
} Rules;

#define MIN_SPEED_LOADED 0.15f   /* de la velocidad de la postura */
#define MIN_EASE         0.05f

static FwPool g_pool;

static Rules *get(FwStance h, const char *who)
{
    Rules *r = fw__pool_get(&g_pool, h);
    if (!r) fw__set_error("%s: reglas de posturas invalidas (%u)", who, (unsigned)h);
    return r;
}

static bool valid(int32_t stance, const char *who)
{
    if (stance >= 0 && stance < FW_STANCE_COUNT) return true;
    fw__set_error("%s: postura invalida (%d)", who, (int)stance);
    return false;
}

FW_API FwStance FW_CALL fw_stance_create(void)
{
    FW_CHECK_INIT(0);
    Rules *r = calloc(1, sizeof *r);
    if (!r) return 0;
    memset(r->terrain, -1, sizeof r->terrain);
    for (int i = 0; i < 256; i++) r->ease[i] = 1;
    static const float speed[FW_STANCE_COUNT] = { 1.0f, 0.5f, 0.45f, 0.35f };
    static const float stamina[FW_STANCE_COUNT] = { 0, 0, 8, 6 };
    static const int32_t allowed[FW_STANCE_COUNT] = {
        FW_CAN_ALL,
        FW_CAN_ONE_HAND | FW_CAN_BOW | FW_CAN_CAST | FW_CAN_BLOCK,
        FW_CAN_ONE_HAND | FW_CAN_CAST,
        FW_CAN_ONE_HAND | FW_CAN_CAST,
    };
    memcpy(r->speed, speed, sizeof speed);
    memcpy(r->stamina, stamina, sizeof stamina);
    memcpy(r->allowed, allowed, sizeof allowed);
    static const float max_load[FW_STANCE_COUNT] = { 0, 0, 8, 20 };
    static const float slowdown[FW_STANCE_COUNT] = { 0.008f, 0.012f, 0.05f, 0.025f };
    static const float tiring[FW_STANCE_COUNT] = { 0, 0, 0.6f, 0.3f };
    memcpy(r->max_load, max_load, sizeof max_load);
    for (int i = 0; i < FW_STANCE_COUNT; i++) r->strain[i] = 1.6f;
    memcpy(r->slowdown, slowdown, sizeof slowdown);
    memcpy(r->tiring, tiring, sizeof tiring);
    r->handle = fw__pool_add(&g_pool, r);
    if (!r->handle) { free(r); return 0; }
    return r->handle;
}

FW_API void FW_CALL fw_stance_free(FwStance h)
{
    FW_CHECK_INIT_VOID();
    free(fw__pool_remove(&g_pool, h));
}

FW_API void FW_CALL fw_stance_set_terrain(FwStance h, const char *chars, int32_t stance)
{
    FW_CHECK_INIT_VOID();
    Rules *r = get(h, "fw_stance_set_terrain");
    if (!r || !chars || (stance != -1 && !valid(stance, "fw_stance_set_terrain"))) return;
    for (const unsigned char *c = (const unsigned char *)chars; *c; c++) r->terrain[*c] = (int8_t)stance;
}

FW_API int32_t FW_CALL fw_stance_terrain(FwStance h, int32_t cell)
{
    FW_CHECK_INIT(-1);
    Rules *r = get(h, "fw_stance_terrain");
    if (!r || cell < 0 || cell > 255) return -1;
    return r->terrain[cell];
}

FW_API void FW_CALL fw_stance_set_ease(FwStance h, const char *chars, float ease)
{
    FW_CHECK_INIT_VOID();
    Rules *r = get(h, "fw_stance_set_ease");
    if (!r || !chars) return;
    if (ease < MIN_EASE) ease = MIN_EASE;
    for (const unsigned char *ch = (const unsigned char *)chars; *ch; ch++) r->ease[*ch] = ease;
}

FW_API float FW_CALL fw_stance_ease(FwStance h, int32_t cell)
{
    FW_CHECK_INIT(1);
    Rules *r = get(h, "fw_stance_ease");
    if (!r || cell < 0 || cell > 255) return 1;
    return r->ease[cell];
}

FW_API float FW_CALL fw_stance_ease_at(FwStance h, FwGrid grid, int32_t col, int32_t row)
{
    FW_CHECK_INIT(1);
    Rules *r = get(h, "fw_stance_ease_at");
    if (!r || !fw_grid_inside(grid, col, row)) return 1;
    int32_t cell = fw_grid_get(grid, col, row);
    return (cell >= 0 && cell <= 255) ? r->ease[cell] : 1;
}

FW_API void FW_CALL fw_stance_set_cover(FwStance h, const char *chars)
{
    FW_CHECK_INIT_VOID();
    Rules *r = get(h, "fw_stance_set_cover");
    if (!r || !chars) return;
    memset(r->cover, 0, sizeof r->cover);
    for (const unsigned char *c = (const unsigned char *)chars; *c; c++) r->cover[*c] = true;
}

FW_API void FW_CALL fw_stance_set_speed(FwStance h, int32_t stance, float multiplier)
{
    FW_CHECK_INIT_VOID();
    Rules *r = get(h, "fw_stance_set_speed");
    if (r && valid(stance, "fw_stance_set_speed")) r->speed[stance] = multiplier < 0 ? 0 : multiplier;
}

FW_API void FW_CALL fw_stance_set_stamina(FwStance h, int32_t stance, float per_second)
{
    FW_CHECK_INIT_VOID();
    Rules *r = get(h, "fw_stance_set_stamina");
    if (r && valid(stance, "fw_stance_set_stamina")) r->stamina[stance] = per_second;
}

FW_API void FW_CALL fw_stance_set_allowed(FwStance h, int32_t stance, int32_t can)
{
    FW_CHECK_INIT_VOID();
    Rules *r = get(h, "fw_stance_set_allowed");
    if (r && valid(stance, "fw_stance_set_allowed")) r->allowed[stance] = can;
}

FW_API float FW_CALL fw_stance_speed(FwStance h, int32_t stance)
{
    FW_CHECK_INIT(1);
    Rules *r = get(h, "fw_stance_speed");
    return (r && valid(stance, "fw_stance_speed")) ? r->speed[stance] : 1;
}

FW_API float FW_CALL fw_stance_stamina(FwStance h, int32_t stance)
{
    FW_CHECK_INIT(0);
    Rules *r = get(h, "fw_stance_stamina");
    return (r && valid(stance, "fw_stance_stamina")) ? r->stamina[stance] : 0;
}

FW_API int32_t FW_CALL fw_stance_allowed(FwStance h, int32_t stance)
{
    FW_CHECK_INIT(0);
    Rules *r = get(h, "fw_stance_allowed");
    return (r && valid(stance, "fw_stance_allowed")) ? r->allowed[stance] : 0;
}

FW_API FwBool FW_CALL fw_stance_allows(FwStance h, int32_t stance, int32_t can)
{
    return (fw_stance_allowed(h, stance) & can) == can;
}

FW_API void FW_CALL fw_stance_set_max_load(FwStance h, int32_t stance, float max_load, float strain)
{
    FW_CHECK_INIT_VOID();
    Rules *r = get(h, "fw_stance_set_max_load");
    if (!r || !valid(stance, "fw_stance_set_max_load")) return;
    r->max_load[stance] = max_load < 0 ? 0 : max_load;
    r->strain[stance] = strain < 1 ? 1 : strain;
}

FW_API float FW_CALL fw_stance_max_load(FwStance h, int32_t stance)
{
    FW_CHECK_INIT(0);
    Rules *r = get(h, "fw_stance_max_load");
    return (r && valid(stance, "fw_stance_max_load")) ? r->max_load[stance] : 0;
}

FW_API void FW_CALL fw_stance_set_load_effect(FwStance h, int32_t stance, float slowdown, float stamina)
{
    FW_CHECK_INIT_VOID();
    Rules *r = get(h, "fw_stance_set_load_effect");
    if (!r || !valid(stance, "fw_stance_set_load_effect")) return;
    r->slowdown[stance] = slowdown < 0 ? 0 : slowdown;
    r->tiring[stance] = stamina;
}

static float clamp_ease(float ease) { return ease < MIN_EASE ? MIN_EASE : ease; }
static float positive(float v) { return v > 0 ? v : 0; }

static int32_t level(const Rules *r, int32_t stance, float load, float ease)
{
    if (r->max_load[stance] <= 0) return FW_LOAD_EASY;
    float limit = r->max_load[stance] * clamp_ease(ease);
    if (load <= limit) return FW_LOAD_EASY;
    if (load <= limit * r->strain[stance]) return FW_LOAD_STRAIN;
    return FW_LOAD_TOO_MUCH;
}

FW_API int32_t FW_CALL fw_stance_load_level(FwStance h, int32_t stance, float load, float ease)
{
    FW_CHECK_INIT(FW_LOAD_EASY);
    Rules *r = get(h, "fw_stance_load_level");
    if (!r || !valid(stance, "fw_stance_load_level")) return FW_LOAD_EASY;
    return level(r, stance, load, ease);
}

FW_API FwBool FW_CALL fw_stance_can_carry(FwStance h, int32_t stance, float load, float ease)
{
    return fw_stance_load_level(h, stance, load, ease) != FW_LOAD_TOO_MUCH;
}

FW_API float FW_CALL fw_stance_speed_loaded(FwStance h, int32_t stance, float load, float ease)
{
    FW_CHECK_INIT(1);
    Rules *r = get(h, "fw_stance_speed_loaded");
    if (!r || !valid(stance, "fw_stance_speed_loaded")) return 1;
    ease = clamp_ease(ease);
    float k = (ease < 1 ? ease : 1) * (1 - positive(load) * r->slowdown[stance] / ease);
    if (level(r, stance, load, ease) == FW_LOAD_STRAIN) k *= 0.5f;
    if (k < MIN_SPEED_LOADED) k = MIN_SPEED_LOADED;
    return r->speed[stance] * k;
}

FW_API float FW_CALL fw_stance_stamina_loaded(FwStance h, int32_t stance, float load, float ease)
{
    FW_CHECK_INIT(0);
    Rules *r = get(h, "fw_stance_stamina_loaded");
    if (!r || !valid(stance, "fw_stance_stamina_loaded")) return 0;
    ease = clamp_ease(ease);
    float gasto = (r->stamina[stance] + positive(load) * r->tiring[stance]) / ease;
    if (level(r, stance, load, ease) == FW_LOAD_STRAIN) gasto *= 2;
    return gasto;
}

FW_API int32_t FW_CALL fw_stance_at(FwStance h, FwGrid grid, int32_t col, int32_t row, FwBool crouching)
{
    FW_CHECK_INIT(FW_STANCE_STAND);
    Rules *r = get(h, "fw_stance_at");
    if (!r) return FW_STANCE_STAND;
    if (fw_grid_inside(grid, col, row)) {
        int32_t cell = fw_grid_get(grid, col, row);
        if (cell >= 0 && cell <= 255 && r->terrain[cell] >= 0) return r->terrain[cell];
    }
    return crouching ? FW_STANCE_CROUCH : FW_STANCE_STAND;
}

static bool cover_at(Rules *r, FwGrid grid, int32_t col, int32_t row)
{
    if (!fw_grid_inside(grid, col, row)) return false;
    int32_t cell = fw_grid_get(grid, col, row);
    return cell >= 0 && cell <= 255 && r->cover[cell];
}

static int32_t sign(int32_t v) { return (v > 0) - (v < 0); }

FW_API FwBool FW_CALL fw_stance_covered(FwStance h, FwGrid grid, int32_t col, int32_t row,
                                        int32_t from_col, int32_t from_row, FwBool crouching)
{
    FW_CHECK_INIT(FW_FALSE);
    Rules *r = get(h, "fw_stance_covered");
    if (!r || fw_stance_at(h, grid, col, row, crouching) != FW_STANCE_CROUCH) return FW_FALSE;
    int32_t dc = sign(from_col - col), dr = sign(from_row - row);
    if (dc == 0 && dr == 0) return FW_FALSE;             /* pegado: no hay nada en el medio */
    /* la casilla de ese lado; en diagonal, cualquiera de las tres que dan hacia alla */
    if (cover_at(r, grid, col + dc, row + dr)) return FW_TRUE;
    if (dc && dr && (cover_at(r, grid, col + dc, row) || cover_at(r, grid, col, row + dr)))
        return FW_TRUE;
    return FW_FALSE;
}

static void free_all(void *p) { free(p); }
static bool stance_init(void) { fw__pool_init(&g_pool); return true; }
static void stance_shutdown(void) { fw__pool_clear(&g_pool, free_all); }

const FwSubsystem fw__stance_subsystem = { .name = "stance", .init = stance_init, .shutdown = stance_shutdown };
