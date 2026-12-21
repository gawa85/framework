/* fw_profile.c - Tiempos por subsistema, por seccion propia y del juego.
 * Una sola pila de mediciones: lo anidado se descuenta del padre (tiempo
 * propio), asi nada se cuenta dos veces. El nucleo llama fw__prof_push/pop
 * alrededor de cada gancho; el juego, fw_profile_begin/end. */
#include "fw_internal.h"
#include <stdio.h>
#include <string.h>

#define MAX_SUBS   64
#define MAX_SECT   32
#define SLOT_SECT  MAX_SUBS
#define SLOT_PRES  (MAX_SUBS + MAX_SECT)
#define SLOT_GAME  (SLOT_PRES + 1)
#define SLOT_FRAME (SLOT_PRES + 2)
#define SLOTS      (SLOT_PRES + 3)
#define DEPTH      24

typedef struct {
    char     name[24];
    uint64_t acc;                       /* ns de este frame */
    float    avg, peak, hold;           /* ms: promedio, pico del ultimo segundo, pico en curso */
} Slot;

static struct {
    Slot     slot[SLOTS];
    int32_t  nsect;
    struct { int32_t slot; uint64_t start, child; } st[DEPTH];
    int32_t  sp;
    uint64_t game_start, frame_start;
    int32_t  frames;                    /* para renovar el pico cada segundo */
    float    hold_time;
} P;

static uint64_t now(void) { return fw__ctx.backend ? fw__ctx.backend->platform->ticks_ns(fw__ctx.backend->self) : 0; }

void fw__prof_push(int32_t slot)
{
    if (P.sp == DEPTH) return;
    P.st[P.sp].slot = slot; P.st[P.sp].start = now(); P.st[P.sp].child = 0;
    P.sp++;
}

void fw__prof_pop(void)
{
    if (P.sp == 0) return;
    P.sp--;
    uint64_t dt = now() - P.st[P.sp].start;
    P.slot[P.st[P.sp].slot].acc += dt - (P.st[P.sp].child < dt ? P.st[P.sp].child : dt);
    if (P.sp > 0) P.st[P.sp - 1].child += dt;
}

void fw__prof_present_push(void) { fw__prof_push(SLOT_PRES); }

/* Entra a fw_frame: lo que paso desde la salida anterior es del juego */
void fw__prof_frame_enter(void)
{
    if (P.game_start) P.slot[SLOT_GAME].acc += now() - P.game_start;
}

/* Termino un frame completo (despues de present) */
void fw__prof_frame_done(void)
{
    uint64_t t = now();
    if (P.frame_start) P.slot[SLOT_FRAME].acc += t - P.frame_start;
    P.frame_start = t;
    P.hold_time += fw_delta();
    bool renew = P.hold_time >= 1.0f;
    if (renew) P.hold_time = 0;
    for (int32_t i = 0; i < SLOTS; i++) {
        Slot *s = &P.slot[i];
        float ms = (float)s->acc / 1e6f;
        s->avg = s->avg * 0.9f + ms * 0.1f;
        if (ms > s->hold) s->hold = ms;
        if (renew) { s->peak = s->hold; s->hold = 0; }
        s->acc = 0;
    }
}

void fw__prof_frame_leave(void) { P.game_start = now(); }

static int32_t find(const char *name)
{
    if (!name || !*name) return -1;
    int n;
    const FwSubsystem *const *subs = fw__subsystems(&n);
    for (int32_t i = 0; i < n && i < MAX_SUBS; i++) if (strcmp(subs[i]->name, name) == 0) return i;
    if (!strcmp(name, "espera")) return 0;                     /* "time": el limite de FPS duerme ahi */
    if (!strcmp(name, "present")) return SLOT_PRES;
    if (!strcmp(name, "juego")) return SLOT_GAME;
    if (!strcmp(name, "frame")) return SLOT_FRAME;
    for (int32_t i = 0; i < P.nsect; i++) if (strcmp(P.slot[SLOT_SECT + i].name, name) == 0) return SLOT_SECT + i;
    return -1;
}

static bool prof_init(void) { memset(&P, 0, sizeof P); return true; }

static void add(char *out, size_t size, const char *fmt, const char *name, float ms)
{
    size_t len = strlen(out);
    if (len + 1 < size) snprintf(out + len, size - len, fmt, name, ms);
}

static void prof_debug_text(char *out, size_t size)
{
    int n;
    const FwSubsystem *const *subs = fw__subsystems(&n);
    float motor = 0;
    for (int32_t i = 1; i < n && i < MAX_SUBS; i++) motor += P.slot[i].avg;   /* sin "time" (espera) */
    snprintf(out, size, "ms: juego %.1f  motor %.1f  present %.1f  espera %.1f",
             P.slot[SLOT_GAME].avg, motor, P.slot[SLOT_PRES].avg, P.slot[0].avg);
    /* los 4 subsistemas que mas tardan */
    bool used[MAX_SUBS] = { false };
    strncat(out, "\nmotor:", size - strlen(out) - 1);
    for (int k = 0; k < 4; k++) {
        int32_t best = -1;
        for (int32_t i = 1; i < n && i < MAX_SUBS; i++)
            if (!used[i] && (best < 0 || P.slot[i].avg > P.slot[best].avg)) best = i;
        if (best < 0 || P.slot[best].avg < 0.01f) break;
        used[best] = true;
        add(out, size, " %s %.2f", subs[best]->name, P.slot[best].avg);
    }
    if (P.nsect) {
        strncat(out, "\ntuyo:", size - strlen(out) - 1);
        for (int32_t i = 0; i < P.nsect; i++) {
            add(out, size, " %s %.2f", P.slot[SLOT_SECT + i].name, P.slot[SLOT_SECT + i].avg);
            add(out, size, "%s(max %.1f)", "", P.slot[SLOT_SECT + i].peak);
        }
    }
}

const FwSubsystem fw__profile_subsystem = {
    .name = "profile",
    .init = prof_init,
    .debug_text = prof_debug_text,
};

FW_API void FW_CALL fw_profile_begin(const char *name)
{
    FW_CHECK_INIT_VOID();
    int32_t s = find(name);
    if (s < SLOT_SECT || s >= SLOT_PRES) {                     /* nombre nuevo (o del motor: aparte) */
        s = -1;
        for (int32_t i = 0; i < P.nsect; i++) if (name && strcmp(P.slot[SLOT_SECT + i].name, name) == 0) s = SLOT_SECT + i;
        if (s < 0) {
            if (P.nsect == MAX_SECT || !name || !*name) { fw__set_error("fw_profile_begin: maximo %d nombres", MAX_SECT); fw__prof_push(SLOT_GAME); return; }
            s = SLOT_SECT + P.nsect++;
            snprintf(P.slot[s].name, sizeof P.slot[s].name, "%s", name);
        }
    }
    fw__prof_push(s);
}

FW_API void FW_CALL fw_profile_end(void)
{
    FW_CHECK_INIT_VOID();
    if (P.sp == 0) { fw__set_error("fw_profile_end: no hay ningun fw_profile_begin abierto"); return; }
    fw__prof_pop();
}

FW_API float FW_CALL fw_profile_ms(const char *name)
{
    FW_CHECK_INIT(0);
    int32_t s = find(name);
    return s < 0 ? 0 : P.slot[s].avg;
}

FW_API float FW_CALL fw_profile_max_ms(const char *name)
{
    FW_CHECK_INIT(0);
    int32_t s = find(name);
    return s < 0 ? 0 : (P.slot[s].peak > P.slot[s].hold ? P.slot[s].peak : P.slot[s].hold);
}
