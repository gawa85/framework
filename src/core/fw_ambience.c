/* fw_ambience.c - Sonido de fondo por zonas (ver fw_ambience.h).
 *
 * Cada frame: se busca la zona del oyente, cada zona acerca su "nivel" a 1
 * (la activa) o a 0 (las demas) en fade segundos, y los loops suenan a
 * volumen * nivel. Los sueltos solo se disparan en la zona activa, en un
 * punto al azar de la zona cerca del oyente (se oyen de un lado o del otro).
 * El eco y el apagado son el promedio de las zonas, pesado por su nivel.  */
#include "fw_internal.h"
#include "fw_grid_shape.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define LOOPS   4
#define RANDOMS 4

typedef struct Loop   { FwSound sound; float volume; FwVoice voice; } Loop;
typedef struct Random { FwSound sound; float min, max, volume, wait; } Random;

typedef struct Zone {
    char    name[32];
    bool    cells;
    float   x, y, w, h;
    FwGrid  grid;
    char    chars[32];
    Loop    loops[LOOPS];
    Random  randoms[RANDOMS];
    int     nloops, nrandoms;
    float   reverb, room, muffle;
    bool    has_fx;
    float   level;
} Zone;

static struct {
    Zone  zones[FW_AMBIENCE_MAX_ZONES];
    int   count, fallback, current;     /* indices; -1 = ninguna */
    float fade, volume;
    bool  uses_fx;
} AM;

static void stop_all(void)
{
    for (int i = 0; i < AM.count; i++)
        for (int k = 0; k < AM.zones[i].nloops; k++) {
            if (AM.zones[i].loops[k].voice) fw_voice_stop(AM.zones[i].loops[k].voice);
            AM.zones[i].loops[k].voice = 0;
        }
}

static void reset(void)
{
    memset(&AM, 0, sizeof AM);
    AM.fallback = AM.current = -1;
    AM.fade = 1.5f;
    AM.volume = 1.0f;
}

static int find(const char *name)
{
    if (!name) return -1;
    for (int i = 0; i < AM.count; i++) if (strcmp(AM.zones[i].name, name) == 0) return i;
    return -1;
}

static Zone *zone_of(const char *name, const char *fn)
{
    int i = find(name);
    if (i < 0) { fw__set_error("%s: no hay zona '%s'", fn, name ? name : "(null)"); return NULL; }
    return &AM.zones[i];
}

static bool inside(const Zone *z, float x, float y)
{
    if (!z->cells) return x >= z->x && y >= z->y && x < z->x + z->w && y < z->y + z->h;
    if (!fw__grid_peek(z->grid)) return false;
    int32_t c = fw_grid_col_at(z->grid, x, y), r = fw_grid_row_at(z->grid, x, y);
    return fw_grid_inside(z->grid, c, r) && fw_grid_is(z->grid, c, r, z->chars);
}

/* Un lugar de la zona cerca del oyente para un sonido suelto. */
static bool pick_spot(const Zone *z, float lx, float ly, float *x, float *y)
{
    float reach = fw__audio_range() * 0.6f;
    for (int tries = 0; tries < 12; tries++) {
        float px = lx + fw__audio_random(-reach, reach), py = ly + fw__audio_random(-reach, reach);
        if (!z->cells) {
            px = px < z->x ? z->x : px >= z->x + z->w ? z->x + z->w - 1 : px;
            py = py < z->y ? z->y : py >= z->y + z->h ? z->y + z->h - 1 : py;
        }
        if (inside(z, px, py)) { *x = px; *y = py; return true; }
    }
    return false;
}

static void ambience_begin_frame(void)
{
    if (!AM.count) return;
    float lx, ly, dt = fw_delta_unscaled();
    fw__audio_listener(&lx, &ly);
    AM.current = AM.fallback;
    for (int i = AM.count - 1; i >= 0; i--)
        if (inside(&AM.zones[i], lx, ly)) { AM.current = i; break; }

    float step = AM.fade > 0 ? dt / AM.fade : 1.0f;
    float wsum = 0, reverb = 0, room = 0, muffle = 0;
    for (int i = 0; i < AM.count; i++) {
        Zone *z = &AM.zones[i];
        float target = i == AM.current ? 1.0f : 0.0f;
        z->level = z->level < target ? fminf(target, z->level + step) : fmaxf(target, z->level - step);
        for (int k = 0; k < z->nloops; k++) {
            Loop *l = &z->loops[k];
            float vol = l->volume * z->level * AM.volume;
            if (z->level <= 0) {
                if (l->voice) { fw_voice_stop(l->voice); l->voice = 0; }
            } else if (!l->voice || !fw_voice_is_playing(l->voice)) {
                l->voice = fw__sound_play_full(l->sound, vol, false, 0, 0, FW_TRUE);
            } else {
                fw_voice_set_volume(l->voice, vol);
            }
        }
        if (i == AM.current)
            for (int k = 0; k < z->nrandoms; k++) {
                Random *r = &z->randoms[k];
                r->wait -= dt;
                if (r->wait > 0) continue;
                r->wait = fw__audio_random(r->min, r->max);
                float x, y;
                if (pick_spot(z, lx, ly, &x, &y)) fw__sound_play_full(r->sound, r->volume * AM.volume, true, x, y, FW_FALSE);
            }
        if (z->level > 0) {
            wsum += z->level;
            if (z->has_fx) { reverb += z->reverb * z->level; room += z->room * z->level; muffle += z->muffle * z->level; }
        }
    }
    if (AM.uses_fx) {
        float n = wsum > 1 ? wsum : 1;           /* sin zona: se va apagando hacia 0 */
        fw_audio_set_reverb(reverb / n, wsum > 0 ? room / wsum : 0.5f);
        fw_audio_set_muffle(muffle / n);
    }
}

static bool ambience_init(void) { reset(); return true; }
static void ambience_shutdown(void) { reset(); }

static void ambience_debug_text(char *out, size_t size)
{
    snprintf(out, size, "ambiente: %d zonas, en '%s'", AM.count,
             AM.current >= 0 ? AM.zones[AM.current].name : "");
}

const FwSubsystem fw__ambience_subsystem = {
    .name = "ambience",
    .init = ambience_init,
    .shutdown = ambience_shutdown,
    .after_events = ambience_begin_frame,
    .debug_text = ambience_debug_text,
};

/* ==== API =================================================================== */
static Zone *new_zone(const char *name, const char *fn)
{
    if (!name || !*name || strlen(name) >= sizeof AM.zones[0].name) {
        fw__set_error("%s: nombre vacio o mas largo que 31", fn);
        return NULL;
    }
    int i = find(name);
    if (i >= 0) {                      /* redefinir: conserva lo que suena */
        Zone *z = &AM.zones[i];
        z->cells = false;
        return z;
    }
    if (AM.count == FW_AMBIENCE_MAX_ZONES) { fw__set_error("%s: mas de %d zonas", fn, FW_AMBIENCE_MAX_ZONES); return NULL; }
    Zone *z = &AM.zones[AM.count++];
    memset(z, 0, sizeof *z);
    strcpy(z->name, name);
    z->room = 0.5f;
    return z;
}

FW_API FwBool FW_CALL fw_ambience_zone(const char *name, float x, float y, float w, float h)
{
    FW_CHECK_INIT(FW_FALSE);
    if (w <= 0 || h <= 0) { fw__set_error("fw_ambience_zone: tamano invalido"); return FW_FALSE; }
    Zone *z = new_zone(name, "fw_ambience_zone");
    if (!z) return FW_FALSE;
    z->x = x; z->y = y; z->w = w; z->h = h;
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_ambience_zone_cells(const char *name, FwGrid grid, const char *chars)
{
    FW_CHECK_INIT(FW_FALSE);
    if (!fw__grid_peek(grid)) { fw__set_error("fw_ambience_zone_cells: mapa invalido (%u)", (unsigned)grid); return FW_FALSE; }
    if (!chars || !*chars || strlen(chars) >= sizeof AM.zones[0].chars) {
        fw__set_error("fw_ambience_zone_cells: letras vacias o demasiadas");
        return FW_FALSE;
    }
    Zone *z = new_zone(name, "fw_ambience_zone_cells");
    if (!z) return FW_FALSE;
    z->cells = true;
    z->grid = grid;
    strcpy(z->chars, chars);
    return FW_TRUE;
}

FW_API void FW_CALL fw_ambience_set_default(const char *name)
{
    FW_CHECK_INIT_VOID();
    if (!name || !*name) { AM.fallback = -1; return; }
    int i = find(name);
    if (i < 0) fw__set_error("fw_ambience_set_default: no hay zona '%s'", name);
    else AM.fallback = i;
}

FW_API void FW_CALL fw_ambience_clear(void)
{
    FW_CHECK_INIT_VOID();
    stop_all();
    bool had_fx = AM.uses_fx;
    reset();
    if (had_fx) { fw_audio_set_reverb(0, 0.5f); fw_audio_set_muffle(0); }
}

FW_API FwBool FW_CALL fw_ambience_loop(const char *zone, FwSound sound, float volume)
{
    FW_CHECK_INIT(FW_FALSE);
    Zone *z = zone_of(zone, "fw_ambience_loop");
    if (!z) return FW_FALSE;
    if (z->nloops == LOOPS) { fw__set_error("fw_ambience_loop: mas de %d en '%s'", LOOPS, zone); return FW_FALSE; }
    z->loops[z->nloops++] = (Loop){ sound, volume < 0 ? 0 : volume, 0 };
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_ambience_random(const char *zone, FwSound sound, float min_seconds,
                                         float max_seconds, float volume)
{
    FW_CHECK_INIT(FW_FALSE);
    Zone *z = zone_of(zone, "fw_ambience_random");
    if (!z) return FW_FALSE;
    if (z->nrandoms == RANDOMS) { fw__set_error("fw_ambience_random: mas de %d en '%s'", RANDOMS, zone); return FW_FALSE; }
    if (min_seconds < 0.05f) min_seconds = 0.05f;
    if (max_seconds < min_seconds) max_seconds = min_seconds;
    z->randoms[z->nrandoms++] = (Random){ sound, min_seconds, max_seconds, volume < 0 ? 0 : volume,
                                          fw__audio_random(min_seconds, max_seconds) };
    return FW_TRUE;
}

FW_API void FW_CALL fw_ambience_reverb(const char *zone, float amount, float room)
{
    FW_CHECK_INIT_VOID();
    Zone *z = zone_of(zone, "fw_ambience_reverb");
    if (!z) return;
    z->reverb = amount < 0 ? 0 : amount > 1 ? 1 : amount;
    z->room = room < 0 ? 0 : room > 1 ? 1 : room;
    z->has_fx = AM.uses_fx = true;
}

FW_API void FW_CALL fw_ambience_muffle(const char *zone, float amount)
{
    FW_CHECK_INIT_VOID();
    Zone *z = zone_of(zone, "fw_ambience_muffle");
    if (!z) return;
    z->muffle = amount < 0 ? 0 : amount > 1 ? 1 : amount;
    z->has_fx = AM.uses_fx = true;
}

FW_API void FW_CALL fw_ambience_set_fade(float seconds) { FW_CHECK_INIT_VOID(); AM.fade = seconds < 0 ? 0 : seconds; }

FW_API const char *FW_CALL fw_ambience_current(void)
{
    FW_CHECK_INIT("");
    return AM.current >= 0 ? AM.zones[AM.current].name : "";
}

FW_API float FW_CALL fw_ambience_level(const char *zone)
{
    FW_CHECK_INIT(0.0f);
    int i = find(zone);
    return i >= 0 ? AM.zones[i].level : 0.0f;
}

FW_API void FW_CALL fw_ambience_set_volume(float volume) { FW_CHECK_INIT_VOID(); AM.volume = volume < 0 ? 0 : volume; }
