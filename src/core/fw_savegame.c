/* fw_savegame.c - Partidas en ranuras (fw_savegame.h).
 * Archivo: { "ficha": { "nombre", "fecha", "segundos", "version", "orden" }, "datos": {...} }.
 * "orden" crece con cada guardado: dice cual es la mas nueva aunque el reloj
 * de la PC este mal. Las fichas se guardan en memoria para no leer el disco
 * en cada frame del menu.
 * Mientras se reproduce una partida grabada (fw_replay) las ranuras viven en
 * memoria y empiezan vacias: la repeticion sale igual aunque en el disco haya
 * partidas, y no las pisa. */
#include "fw_internal.h"
#include <stdio.h>
#include <string.h>

#define MAX_CACHE 32
#define FOLDER    512

typedef struct {
    bool    valid;          /* ya se miro el disco */
    bool    exists;
    char    label[96];
    char    date[24];
    float   playtime;
    int32_t version;
    double  order;
} Card;

static struct {
    char    folder[FOLDER];
    int32_t version;
    double  clock;
    bool    paused;
    Card    cards[MAX_CACHE];
    char    time_text[4][24];
    int32_t time_next;
    FwData  memory[MAX_CACHE];      /* las ranuras durante una repeticion */
    bool    was_replay;
} SV;

static bool sv_init(void)
{
    memset(&SV, 0, sizeof SV);
    SV.version = 1;
    return true;
}

static void sv_begin_frame(void)
{
    if (!SV.paused) SV.clock += fw_delta_unscaled();
}

static void sv_debug_text(char *out, size_t size)
{
    snprintf(out, size, "partida: %.0f s jugados%s", SV.clock, SV.paused ? " (en pausa)" : "");
}

static void free_memory(void)
{
    for (int i = 0; i < MAX_CACHE; i++) {
        if (SV.memory[i]) fw_data_free(SV.memory[i]);
        SV.memory[i] = FW_NONE;
    }
}

static void sv_shutdown(void) { free_memory(); }

const FwSubsystem fw__savegame_subsystem = {
    .name = "savegame",
    .init = sv_init,
    .shutdown = sv_shutdown,
    .begin_frame = sv_begin_frame,
    .debug_text = sv_debug_text,
};

static bool slot_path(int32_t slot, char *out, size_t size)
{
    if (slot < 0) { fw__set_error("fw_savegame: ranura negativa (%d)", (int)slot); return false; }
    return snprintf(out, size, "%spartida_%d.json", SV.folder, (int)slot) < (int)size;
}

static void forget(int32_t slot)
{
    if (slot >= 0 && slot < MAX_CACHE) SV.cards[slot].valid = false;
}

static void fill_card(Card *c, FwData doc)
{
    c->exists = fw_data_type(doc, "datos") == FW_DATA_OBJECT;   /* si no, no es una partida */
    snprintf(c->label, sizeof c->label, "%s", fw_data_get_text(doc, "ficha.nombre", ""));
    snprintf(c->date, sizeof c->date, "%s", fw_data_get_text(doc, "ficha.fecha", ""));
    c->playtime = (float)fw_data_get_number(doc, "ficha.segundos", 0);
    c->version = (int32_t)fw_data_get_number(doc, "ficha.version", 1);
    c->order = fw_data_get_number(doc, "ficha.orden", 0);
}

/* Repeticion: ranuras en memoria. Al entrar o salir de una, se olvida todo */
const char *fw__savegame_folder(void) { return SV.folder; }

static bool in_replay(void)
{
    bool now = fw_replay_is_active();
    if (now != SV.was_replay) {
        SV.was_replay = now;
        free_memory();
        for (int i = 0; i < MAX_CACHE; i++) SV.cards[i].valid = false;
    }
    return now;
}

/* El documento guardado (copia: fw_data_free), del disco o de la memoria */
static FwData load_doc(int32_t slot)
{
    if (in_replay()) {
        if (slot < 0 || slot >= MAX_CACHE || !SV.memory[slot]) return FW_NONE;
        FwData copy = fw_data_create();
        fw_data_copy(copy, "", SV.memory[slot], "");
        return copy;
    }
    char path[FOLDER + 32];
    if (!slot_path(slot, path, sizeof path) || !fw_file_exists(path)) return FW_NONE;
    return fw_data_load(path);
}

/* La ficha (de memoria o del disco); para ranuras grandes, una temporal */
static const Card *card(int32_t slot)
{
    static Card scratch;
    in_replay();
    Card *c = slot >= 0 && slot < MAX_CACHE ? &SV.cards[slot] : &scratch;
    if (c == &scratch || !c->valid) {
        memset(c, 0, sizeof *c);
        c->valid = true;
        FwData doc = load_doc(slot);
        if (doc) { fill_card(c, doc); fw_data_free(doc); }
    }
    return c;
}

FW_API void FW_CALL fw_savegame_set_folder(const char *folder)
{
    FW_CHECK_INIT_VOID();
    snprintf(SV.folder, sizeof SV.folder, "%s", folder ? folder : "");
    size_t n = strlen(SV.folder);
    if (n && SV.folder[n - 1] != '/' && SV.folder[n - 1] != '\\' && n + 1 < sizeof SV.folder)
        strcat(SV.folder, "/");
    for (int i = 0; i < MAX_CACHE; i++) SV.cards[i].valid = false;
}

FW_API void FW_CALL fw_savegame_set_version(int32_t version)
{
    FW_CHECK_INIT_VOID();
    SV.version = version;
}

static void now_text(char *out, size_t size)
{
    int32_t t[6] = { 0 };
    const FwPlatformApi *p = fw__ctx.backend->platform;
    if (p->wall_clock && p->wall_clock(fw__ctx.backend->self, t))
        snprintf(out, size, "%04d-%02d-%02d %02d:%02d", (int)t[0], (int)t[1], (int)t[2], (int)t[3], (int)t[4]);
    else
        snprintf(out, size, "?");
}

static double next_order(void)
{
    double best = 0;
    for (int32_t i = 0; i < MAX_CACHE; i++) {
        const Card *c = card(i);
        if (c->exists && c->order > best) best = c->order;
    }
    return best + 1;
}

FW_API FwBool FW_CALL fw_savegame_write(int32_t slot, FwData data, const char *label)
{
    FW_CHECK_INIT(FW_FALSE);
    char path[FOLDER + 32];
    if (!slot_path(slot, path, sizeof path)) return FW_FALSE;
    FwData doc = fw_data_create();
    char date[24];
    now_text(date, sizeof date);
    fw_data_set_text(doc, "ficha.nombre", label ? label : "");
    fw_data_set_text(doc, "ficha.fecha", date);
    fw_data_set_number(doc, "ficha.segundos", SV.clock);
    fw_data_set_number(doc, "ficha.version", SV.version);
    fw_data_set_number(doc, "ficha.orden", next_order());
    if (data) fw_data_copy(doc, "datos", data, "");
    else fw_data_set_object(doc, "datos");
    FwBool ok;
    if (in_replay()) {
        ok = slot < MAX_CACHE;
        if (ok) {
            if (SV.memory[slot]) fw_data_free(SV.memory[slot]);
            SV.memory[slot] = fw_data_create();
            fw_data_copy(SV.memory[slot], "", doc, "");
        } else {
            fw__set_error("fw_savegame_write: en una repeticion, ranuras de 0 a %d", MAX_CACHE - 1);
        }
    } else {
        ok = fw_data_save(doc, path);
    }
    if (ok && slot < MAX_CACHE) {
        Card *c = &SV.cards[slot];
        memset(c, 0, sizeof *c);
        c->valid = true;
        fill_card(c, doc);
    } else {
        forget(slot);
    }
    fw_data_free(doc);
    return ok;
}

FW_API FwData FW_CALL fw_savegame_read(int32_t slot)
{
    FW_CHECK_INIT(FW_NONE);
    if (slot < 0) { fw__set_error("fw_savegame_read: ranura negativa (%d)", (int)slot); return FW_NONE; }
    if (!card(slot)->exists && !in_replay()) {
        char path[FOLDER + 32];
        if (slot_path(slot, path, sizeof path) && fw_file_exists(path)) {
            FwData roto = fw_data_load(path);           /* para que fw_last_error diga la linea */
            if (roto) fw_data_free(roto);
            if (roto) fw__set_error("fw_savegame_read: la ranura %d no es una partida", (int)slot);
            return FW_NONE;
        }
    }
    FwData doc = load_doc(slot);
    if (!doc) { fw__set_error("fw_savegame_read: no hay partida en la ranura %d", (int)slot); return FW_NONE; }
    if (fw_data_type(doc, "datos") != FW_DATA_OBJECT) {
        fw_data_free(doc);
        fw__set_error("fw_savegame_read: la ranura %d no es una partida", (int)slot);
        return FW_NONE;
    }
    FwData out = fw_data_create();
    fw_data_copy(out, "", doc, "datos");
    SV.clock = fw_data_get_number(doc, "ficha.segundos", 0);   /* el reloj sigue desde ahi */
    fw_data_free(doc);
    return out;
}

FW_API FwBool FW_CALL fw_savegame_exists(int32_t slot) { FW_CHECK_INIT(FW_FALSE); return card(slot)->exists; }

FW_API FwBool FW_CALL fw_savegame_delete(int32_t slot)
{
    FW_CHECK_INIT(FW_FALSE);
    char path[FOLDER + 32];
    if (!slot_path(slot, path, sizeof path)) return FW_FALSE;
    forget(slot);
    if (in_replay()) {
        if (slot < MAX_CACHE && SV.memory[slot]) { fw_data_free(SV.memory[slot]); SV.memory[slot] = FW_NONE; }
        return FW_TRUE;
    }
    if (!fw_file_exists(path)) return FW_TRUE;
    const FwPlatformApi *p = fw__ctx.backend->platform;
    if (!p->remove_file) { fw__set_error("fw_savegame_delete: el backend no borra archivos"); return FW_FALSE; }
    return p->remove_file(fw__ctx.backend->self, path);
}

FW_API int32_t FW_CALL fw_savegame_latest(int32_t max_slot)
{
    FW_CHECK_INIT(-1);
    int32_t best = -1;
    double order = -1;
    for (int32_t i = 0; i <= max_slot; i++) {
        const Card *c = card(i);
        if (c->exists && c->order > order) { order = c->order; best = i; }
    }
    return best;
}

FW_API const char *FW_CALL fw_savegame_label(int32_t slot) { FW_CHECK_INIT(""); return card(slot)->label; }
FW_API const char *FW_CALL fw_savegame_date(int32_t slot) { FW_CHECK_INIT(""); return card(slot)->date; }
FW_API float FW_CALL fw_savegame_playtime(int32_t slot) { FW_CHECK_INIT(0); return card(slot)->playtime; }
FW_API int32_t FW_CALL fw_savegame_version(int32_t slot)
{
    FW_CHECK_INIT(0);
    const Card *c = card(slot);
    return c->exists ? c->version : 0;
}

FW_API float FW_CALL fw_savegame_clock(void) { FW_CHECK_INIT(0); return (float)SV.clock; }
FW_API void FW_CALL fw_savegame_set_clock(float seconds) { FW_CHECK_INIT_VOID(); SV.clock = seconds < 0 ? 0 : seconds; }
FW_API void FW_CALL fw_savegame_pause(FwBool paused) { FW_CHECK_INIT_VOID(); SV.paused = paused; }

FW_API const char *FW_CALL fw_format_time(float seconds)
{
    char *out = SV.time_text[SV.time_next];
    SV.time_next = (SV.time_next + 1) % 4;
    int total = seconds > 0 ? (int)seconds : 0;
    int h = total / 3600, m = total / 60 % 60, s = total % 60;
    if (h > 0) snprintf(out, 24, "%d:%02d:%02d", h, m, s);
    else snprintf(out, 24, "%d:%02d", m, s);
    return out;
}
