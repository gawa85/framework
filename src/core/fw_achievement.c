/* fw_achievement.c - Logros y contadores (fw_achievement.h).
 * Contadores y logros en un FwData que se guarda en logros.json; cada logro
 * ganado avisa al backend (por si hay una plataforma) y deja un aviso. */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ACH    128
#define MAX_QUEUE  16
#define TOAST_TIME 3.5f

typedef struct {
    char   id[48];
    char   name[96];
    char   desc[160];
    char   counter[48];
    double goal;
    bool   hidden, unlocked;
} Ach;

static struct {
    Ach     ach[MAX_ACH];
    int32_t count;
    FwData  counters;
    int32_t queue[MAX_QUEUE];          /* recien ganados, para fw_achievement_just_unlocked */
    int32_t qhead, qcount;
    int32_t toast[MAX_QUEUE];          /* avisos en pantalla */
    float   toast_t[MAX_QUEUE];
    int32_t ntoast;
    float   scroll;
} AC;

static bool ac_init(void) { memset(&AC, 0, sizeof AC); return true; }
static void ac_shutdown(void) { if (AC.counters) fw_data_free(AC.counters); memset(&AC, 0, sizeof AC); }

static void ac_begin_frame(void)
{
    float dt = fw_delta_unscaled();
    int32_t w = 0;
    for (int32_t i = 0; i < AC.ntoast; i++) {
        AC.toast_t[i] += dt;
        if (AC.toast_t[i] < TOAST_TIME) { AC.toast[w] = AC.toast[i]; AC.toast_t[w] = AC.toast_t[i]; w++; }
    }
    AC.ntoast = w;
}

static void ac_debug_text(char *out, size_t size)
{
    snprintf(out, size, "logros: %d/%d", (int)fw_achievement_unlocked_count(), (int)AC.count);
}

const FwSubsystem fw__achievement_subsystem = {
    .name = "achievement",
    .init = ac_init,
    .shutdown = ac_shutdown,
    .begin_frame = ac_begin_frame,
    .debug_text = ac_debug_text,
};

static FwData counters(void)
{
    if (!AC.counters) AC.counters = fw_data_create();
    return AC.counters;
}

static Ach *find(const char *id)
{
    if (!id) return NULL;
    for (int32_t i = 0; i < AC.count; i++) if (!strcmp(AC.ach[i].id, id)) return &AC.ach[i];
    return NULL;
}

static Ach *need(const char *id, const char *fn)
{
    Ach *a = find(id);
    if (!a) fw__set_error("%s: no existe el logro '%s'", fn, id ? id : "");
    return a;
}

static const char *text(const char *s) { return s[0] == '@' ? fw_tr(s + 1) : s; }

static void path(char *out, size_t size) { snprintf(out, size, "%slogros.json", fw__savegame_folder()); }

static void win(Ach *a)
{
    if (a->unlocked) return;
    a->unlocked = true;
    if (AC.qcount < MAX_QUEUE) AC.queue[(AC.qhead + AC.qcount++) % MAX_QUEUE] = (int32_t)(a - AC.ach);
    if (AC.ntoast < MAX_QUEUE) { AC.toast[AC.ntoast] = (int32_t)(a - AC.ach); AC.toast_t[AC.ntoast++] = 0; }
    const FwPlatformApi *p = fw__ctx.backend->platform;
    if (p->achievement_unlock) p->achievement_unlock(fw__ctx.backend->self, a->id);
    fw_achievement_save();
}

/* Los logros atados a un contador se ganan solos al llegar a la meta */
static void check_counter(const char *name)
{
    double v = fw_counter_get(name);
    for (int32_t i = 0; i < AC.count; i++)
        if (!AC.ach[i].unlocked && !strcmp(AC.ach[i].counter, name) && v >= AC.ach[i].goal) win(&AC.ach[i]);
    const FwPlatformApi *p = fw__ctx.backend->platform;
    if (p->stat_store) p->stat_store(fw__ctx.backend->self, name, v);
}

static bool counter_name(const char *name, const char *fn)
{
    if (!name || !*name || strchr(name, '.')) { fw__set_error("%s: nombre de contador invalido '%s'", fn, name ? name : ""); return false; }
    return true;
}

FW_API void FW_CALL fw_counter_set(const char *name, double value)
{
    FW_CHECK_INIT_VOID();
    if (!counter_name(name, __func__)) return;
    fw_data_set_number(counters(), name, value);
    check_counter(name);
}

FW_API void FW_CALL fw_counter_add(const char *name, double amount)
{
    FW_CHECK_INIT_VOID();
    if (!counter_name(name, __func__)) return;
    fw_counter_set(name, fw_counter_get(name) + amount);
}

FW_API void FW_CALL fw_counter_max(const char *name, double value)
{
    FW_CHECK_INIT_VOID();
    if (!fw_counter_has(name) || value > fw_counter_get(name)) fw_counter_set(name, value);
}

FW_API void FW_CALL fw_counter_min(const char *name, double value)
{
    FW_CHECK_INIT_VOID();
    if (!fw_counter_has(name) || value < fw_counter_get(name)) fw_counter_set(name, value);
}

FW_API double FW_CALL fw_counter_get(const char *name)
{
    FW_CHECK_INIT(0);
    return name && *name ? fw_data_get_number(counters(), name, 0) : 0;
}

FW_API FwBool FW_CALL fw_counter_has(const char *name)
{
    FW_CHECK_INIT(FW_FALSE);
    return name && *name && fw_data_has(counters(), name);
}

FW_API void FW_CALL fw_achievement_add(const char *id, const char *name, const char *description,
                                       double goal, FwBool hidden)
{
    FW_CHECK_INIT_VOID();
    if (!id || !*id || strlen(id) >= sizeof AC.ach[0].id) { fw__set_error("fw_achievement_add: id invalido"); return; }
    Ach *a = find(id);
    if (!a) {
        if (AC.count == MAX_ACH) { fw__set_error("fw_achievement_add: maximo %d logros", MAX_ACH); return; }
        a = &AC.ach[AC.count++];
        memset(a, 0, sizeof *a);
        snprintf(a->id, sizeof a->id, "%s", id);
    }
    snprintf(a->name, sizeof a->name, "%s", name && *name ? name : id);
    snprintf(a->desc, sizeof a->desc, "%s", description ? description : "");
    a->goal = goal > 0 ? goal : 1;
    a->hidden = hidden != 0;
}

FW_API void FW_CALL fw_achievement_bind_counter(const char *id, const char *counter)
{
    FW_CHECK_INIT_VOID();
    Ach *a = need(id, __func__);
    if (!a || !counter_name(counter, __func__)) return;
    snprintf(a->counter, sizeof a->counter, "%s", counter);
    if (fw_counter_get(counter) >= a->goal) win(a);
}

FW_API FwBool FW_CALL fw_achievement_unlock(const char *id)
{
    FW_CHECK_INIT(FW_FALSE);
    Ach *a = need(id, __func__);
    if (!a || a->unlocked) return FW_FALSE;
    win(a);
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_achievement_unlocked(const char *id) { FW_CHECK_INIT(FW_FALSE); Ach *a = find(id); return a && a->unlocked; }

FW_API float FW_CALL fw_achievement_progress(const char *id)
{
    FW_CHECK_INIT(0);
    Ach *a = find(id);
    if (!a) return 0;
    if (a->unlocked) return 1;
    if (!a->counter[0]) return 0;
    double p = fw_counter_get(a->counter) / a->goal;
    return p < 0 ? 0 : p > 1 ? 1 : (float)p;
}

FW_API int32_t FW_CALL fw_achievement_count(void) { FW_CHECK_INIT(0); return AC.count; }

FW_API int32_t FW_CALL fw_achievement_unlocked_count(void)
{
    FW_CHECK_INIT(0);
    int32_t n = 0;
    for (int32_t i = 0; i < AC.count; i++) n += AC.ach[i].unlocked;
    return n;
}

FW_API const char *FW_CALL fw_achievement_id(int32_t i) { FW_CHECK_INIT(""); return i >= 0 && i < AC.count ? AC.ach[i].id : ""; }

FW_API const char *FW_CALL fw_achievement_name(const char *id)
{
    FW_CHECK_INIT("");
    Ach *a = find(id);
    if (!a) return "";
    return a->hidden && !a->unlocked ? "???" : text(a->name);
}

FW_API const char *FW_CALL fw_achievement_description(const char *id)
{
    FW_CHECK_INIT("");
    Ach *a = find(id);
    if (!a) return "";
    return a->hidden && !a->unlocked ? "" : text(a->desc);
}

FW_API const char *FW_CALL fw_achievement_just_unlocked(void)
{
    FW_CHECK_INIT("");
    if (!AC.qcount) return "";
    int32_t i = AC.queue[AC.qhead];
    AC.qhead = (AC.qhead + 1) % MAX_QUEUE;
    AC.qcount--;
    return AC.ach[i].id;
}

FW_API void FW_CALL fw_achievement_reset(void)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; i < AC.count; i++) AC.ach[i].unlocked = false;
    if (AC.counters) fw_data_free(AC.counters);
    AC.counters = FW_NONE;
    AC.qcount = AC.ntoast = 0;
    fw_achievement_save();
}

FW_API FwBool FW_CALL fw_achievement_load(void)
{
    FW_CHECK_INIT(FW_FALSE);
    if (fw_replay_is_active()) return FW_FALSE;
    char p[600];
    path(p, sizeof p);
    if (!fw_file_exists(p)) return FW_FALSE;
    FwData d = fw_data_load(p);
    if (!d) return FW_FALSE;
    if (AC.counters) fw_data_free(AC.counters);
    AC.counters = fw_data_create();
    fw_data_copy(AC.counters, "", d, "contadores");
    for (int32_t i = 0; i < AC.count; i++) {
        char k[80];
        snprintf(k, sizeof k, "ganados.%s", AC.ach[i].id);
        AC.ach[i].unlocked = fw_data_get_bool(d, k, FW_FALSE) != 0;
    }
    fw_data_free(d);
    for (int32_t i = 0; i < AC.count; i++)          /* una meta que bajo: ya ganado */
        if (!AC.ach[i].unlocked && AC.ach[i].counter[0] && fw_counter_get(AC.ach[i].counter) >= AC.ach[i].goal)
            AC.ach[i].unlocked = true;
    return FW_TRUE;
}

FW_API FwBool FW_CALL fw_achievement_save(void)
{
    FW_CHECK_INIT(FW_FALSE);
    if (fw_replay_is_active()) return FW_TRUE;
    FwData d = fw_data_create();
    fw_data_copy(d, "contadores", counters(), "");
    fw_data_set_object(d, "ganados");
    for (int32_t i = 0; i < AC.count; i++) {
        char k[80];
        snprintf(k, sizeof k, "ganados.%s", AC.ach[i].id);
        if (AC.ach[i].unlocked) fw_data_set_bool(d, k, FW_TRUE);
    }
    char p[600];
    path(p, sizeof p);
    FwBool ok = fw_data_save(d, p);
    fw_data_free(d);
    return ok;
}

/* ---- En pantalla ---- */
static float twidth(FwFont f, const char *s) { return f ? (float)fw_text_width(f, s) : 8.0f * (float)strlen(s); }
static float theight(FwFont f) { return f ? (float)fw_text_height(f) : 8.0f; }
static void tdraw(FwFont f, const char *s, float x, float y, FwColor c)
{
    if (f) fw_draw_text(f, s, x, y, c);
    else fw_draw_debug_text(s, x, y, c);
}

FW_API void FW_CALL fw_achievement_draw_toasts(FwFont font)
{
    FW_CHECK_INIT_VOID();
    if (!AC.ntoast) return;
    bool cam = fw__cam_active();
    fw__cam_set_active(false);
    float sw = (float)fw_screen_width();
    float lh = theight(font);
    float y = 8;
    const char *head = fw_tr_has("logros.ganado") ? fw_tr("logros.ganado") : "Logro ganado";
    for (int32_t i = 0; i < AC.ntoast; i++) {
        const Ach *a = &AC.ach[AC.toast[i]];
        const char *name = text(a->name);
        float w = twidth(font, name);
        if (twidth(font, head) > w) w = twidth(font, head);
        w += 16;
        float t = AC.toast_t[i];
        float in = t < 0.3f ? t / 0.3f : t > TOAST_TIME - 0.4f ? (TOAST_TIME - t) / 0.4f : 1.0f;
        float x = sw - (w + 8) * in;
        float h = lh * 2 + 12;
        fw_fill_rect(x, y, w, h, fw_rgba(16, 14, 12, 230));
        fw_draw_rect(x, y, w, h, fw_rgb(200, 160, 80));
        tdraw(font, head, x + 8, y + 4, fw_rgb(200, 160, 80));
        tdraw(font, name, x + 8, y + 8 + lh, fw_rgb(240, 230, 210));
        y += h + 6;
    }
    fw__cam_set_active(cam);
}

FW_API FwBool FW_CALL fw_achievement_menu(const char *title)
{
    FW_CHECK_INIT(FW_FALSE);
    float width = (float)fw_screen_width() * 0.7f;
    if (width < 300) width = 300;
    float top = fw_screen_height() < 300 ? 4.0f : (float)fw_screen_height() * 0.08f;
    char head[96];
    snprintf(head, sizeof head, "%s  %d/%d", title ? title : "Logros", (int)fw_achievement_unlocked_count(), (int)AC.count);
    fw_ui_begin(head, -1, top, width);
    fw_ui_scroll_begin((float)fw_screen_height() * 0.62f);
    for (int32_t i = 0; i < AC.count; i++) {
        const Ach *a = &AC.ach[i];
        char line[300];
        snprintf(line, sizeof line, "%s %s", a->unlocked ? "[x]" : "[ ]", fw_achievement_name(a->id));
        fw_ui_label(line);
        const char *d = fw_achievement_description(a->id);
        if (*d) fw_ui_paragraph(d);
        if (!a->unlocked && a->counter[0] && !a->hidden) fw_ui_progress(fw_achievement_progress(a->id));
    }
    fw_ui_scroll_end();
    bool close = fw_ui_button(fw_tr_has("opciones.volver") ? fw_tr("opciones.volver") : "Volver") != 0;
    fw_ui_end();
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) close = true;
    return close;
}
