/* fw_options.c - Opciones guardadas y su menu (fw_options.h).
 * Los valores viven en un FwData; aplicar = pasarlos a audio, ventana,
 * idioma y acciones con la API publica de cada modulo. */
#include "fw_internal.h"
#include <stdio.h>
#include <string.h>

#define MAX_ACTIONS 32

typedef struct {
    char action[32];
    char label[48];
    char defaults[160];          /* como estaban al agregarla */
} Ctl;

static struct {
    FwData data;
    Ctl    ctl[MAX_ACTIONS];
    int    nctl;
    int    tab;
} OP;

static void defaults(void)
{
    if (OP.data) fw_data_free(OP.data);
    OP.data = fw_data_create();
    fw_data_set_number(OP.data, "volumen", 1);
    fw_data_set_number(OP.data, "musica", 1);
    fw_data_set_number(OP.data, "efectos", 1);
    fw_data_set_number(OP.data, "voces", 1);
    fw_data_set_number(OP.data, "pantalla_completa", 0);
    fw_data_set_number(OP.data, "ventana", 0);
    fw_data_set_number(OP.data, "resolucion", 0);
    fw_data_set_number(OP.data, "daltonismo", 0);
    fw_data_set_number(OP.data, "texto", 1);
    fw_data_set_number(OP.data, "subtitulos", 1);
    fw_data_set_number(OP.data, "carteles", 0);
    fw_data_set_number(OP.data, "temblor", 1);
    fw_data_set_number(OP.data, "destellos", 1);
    fw_data_set_number(OP.data, "voz", 0);
}

static bool op_init(void) { memset(&OP, 0, sizeof OP); return true; }
static void op_shutdown(void) { if (OP.data) fw_data_free(OP.data); memset(&OP, 0, sizeof OP); }

const FwSubsystem fw__options_subsystem = {
    .name = "options",
    .init = op_init,
    .shutdown = op_shutdown,
};

static FwData data(void)
{
    if (!OP.data) defaults();
    return OP.data;
}

static void path(char *out, size_t size) { snprintf(out, size, "%sopciones.json", fw__savegame_folder()); }

/* "ventana": la ventana mide k veces la resolucion logica (0: como arranco).
 * "resolucion": k pixeles de verdad por pixel logico (0: lo que pide el juego). */
static void apply_window(FwData d, bool full)
{
    int32_t lw, lh;
    bool pixel;
    if (!fw__logical_size(&lw, &lh, &pixel)) return;
    int32_t k = (int32_t)fw_data_get_number(d, "ventana", 0);
    if (k > 0 && !full && (fw_window_width() != lw * k || fw_window_height() != lh * k))
        fw_window_set_size(lw * k, lh * k);
    if (pixel) fw__set_user_detail((int32_t)fw_data_get_number(d, "resolucion", 0));
}

FW_API void FW_CALL fw_options_apply(void)
{
    FW_CHECK_INIT_VOID();
    FwData d = data();
    fw_audio_set_master_volume((float)fw_data_get_number(d, "volumen", 1));
    fw_audio_set_group_volume(FW_AUDIO_MUSIC, (float)fw_data_get_number(d, "musica", 1));
    fw_audio_set_group_volume(FW_AUDIO_SFX, (float)fw_data_get_number(d, "efectos", 1));
    fw_audio_set_group_volume(FW_AUDIO_VOICE, (float)fw_data_get_number(d, "voces", 1));
    bool full = fw_data_get_number(d, "pantalla_completa", 0) > 0.5;
    if (full != (fw_window_is_fullscreen() != 0)) fw_window_set_fullscreen(full);
    apply_window(d, full);
    fw_access_set_colorblind((int32_t)fw_data_get_number(d, "daltonismo", 0), 1);
    fw_access_set_text_scale((float)fw_data_get_number(d, "texto", 1));
    fw_subtitles_set_enabled(fw_data_get_number(d, "subtitulos", 1) > 0.5);
    fw_subtitles_set_captions(fw_data_get_number(d, "carteles", 0) > 0.5);
    fw_access_set_shake((float)fw_data_get_number(d, "temblor", 1));
    fw_access_set_flashes((float)fw_data_get_number(d, "destellos", 1));
    fw_speech_set_enabled(fw_data_get_number(d, "voz", 0) > 0.5);
    const char *lang = fw_data_get_text(d, "idioma", "");
    if (*lang && strcmp(lang, fw_lang_current()) != 0) fw_lang_set(lang);
    for (int i = 0; i < OP.nctl; i++) {
        char key[64];
        snprintf(key, sizeof key, "teclas.%s", OP.ctl[i].action);
        if (fw_data_has(d, key)) fw_action_set_bindings(OP.ctl[i].action, fw_data_get_text(d, key, ""));
    }
}

FW_API FwBool FW_CALL fw_options_load(void)
{
    FW_CHECK_INIT(FW_FALSE);
    defaults();
    if (fw_replay_is_active()) { fw_options_apply(); return FW_FALSE; }   /* la repeticion no lee */
    char p[600];
    path(p, sizeof p);
    FwBool ok = FW_FALSE;
    if (fw_file_exists(p)) {
        FwData got = fw_data_load(p);
        if (got) {
            for (int32_t i = 0; i < fw_data_count(got, ""); i++) {
                const char *k = fw_data_key(got, "", i);
                fw_data_copy(OP.data, k, got, k);
            }
            fw_data_free(got);
            ok = FW_TRUE;
        }
    }
    fw_options_apply();
    return ok;
}

FW_API FwBool FW_CALL fw_options_save(void)
{
    FW_CHECK_INIT(FW_FALSE);
    if (fw_replay_is_active()) return FW_TRUE;
    char p[600];
    path(p, sizeof p);
    return fw_data_save(data(), p);
}

FW_API void FW_CALL fw_options_reset(void)
{
    FW_CHECK_INIT_VOID();
    defaults();
    for (int i = 0; i < OP.nctl; i++) fw_action_set_bindings(OP.ctl[i].action, OP.ctl[i].defaults);
    fw_options_apply();
}

FW_API void FW_CALL fw_options_set(const char *name, float value)
{
    FW_CHECK_INIT_VOID();
    if (!name || !*name) { fw__set_error("fw_options_set: sin nombre"); return; }
    fw_data_set_number(data(), name, value);
    fw_options_apply();
}

FW_API float FW_CALL fw_options_get(const char *name)
{
    FW_CHECK_INIT(0);
    return name ? (float)fw_data_get_number(data(), name, 0) : 0;
}

FW_API void FW_CALL fw_options_set_text(const char *name, const char *value)
{
    FW_CHECK_INIT_VOID();
    if (!name || !*name) { fw__set_error("fw_options_set_text: sin nombre"); return; }
    fw_data_set_text(data(), name, value ? value : "");
    fw_options_apply();
}

FW_API const char *FW_CALL fw_options_get_text(const char *name)
{
    FW_CHECK_INIT("");
    return name ? fw_data_get_text(data(), name, "") : "";
}

FW_API void FW_CALL fw_options_add_action(const char *action, const char *label)
{
    FW_CHECK_INIT_VOID();
    if (!action || !*action) { fw__set_error("fw_options_add_action: sin accion"); return; }
    for (int i = 0; i < OP.nctl; i++) if (!strcmp(OP.ctl[i].action, action)) return;
    if (OP.nctl == MAX_ACTIONS) { fw__set_error("fw_options_add_action: maximo %d", MAX_ACTIONS); return; }
    Ctl *c = &OP.ctl[OP.nctl++];
    snprintf(c->action, sizeof c->action, "%s", action);
    snprintf(c->label, sizeof c->label, "%s", label && *label ? label : action);
    snprintf(c->defaults, sizeof c->defaults, "%s", fw_action_get_bindings(action));
}

/* ---- El menu ---- */
static const char *tr(const char *key, const char *otherwise) { return fw_tr_has(key) ? fw_tr(key) : otherwise; }

static void store_binding(const Ctl *c)
{
    char key[64];
    snprintf(key, sizeof key, "teclas.%s", c->action);
    fw_data_set_text(data(), key, fw_action_get_bindings(c->action));
}

static void slider(const char *key, const char *label)
{
    float before = (float)fw_data_get_number(data(), key, 1);
    float v = fw_ui_slider(label, before, 0, 1);
    if (v != before) fw_options_set(key, v);
}

static void tab_sound(void)
{
    slider("volumen", tr("opciones.volumen", "Volumen general"));
    slider("musica", tr("opciones.musica", "Musica"));
    slider("efectos", tr("opciones.efectos", "Efectos"));
    slider("voces", tr("opciones.voces", "Voces"));
}

/* Una eleccion de tamanos k * (w x h), k = 1..max; la primera es "como esta" (0) */
static void size_choice(const char *key, const char *label, const char *first, int32_t w, int32_t h,
                        int32_t max)
{
    char list[256];
    snprintf(list, sizeof list, "%s", first);
    for (int32_t k = 1; k <= max; k++) {
        char one[32];
        snprintf(one, sizeof one, "|%dx%d", (int)(w * k), (int)(h * k));
        strncat(list, one, sizeof list - strlen(list) - 1);
    }
    int32_t before = (int32_t)fw_data_get_number(data(), key, 0);
    if (before > max) before = 0;
    int32_t now = fw_ui_choice(label, before, list);
    if (now != before) fw_options_set(key, (float)now);
}

static void tab_screen(void)
{
    bool full = fw_data_get_number(data(), "pantalla_completa", 0) > 0.5;
    bool now = fw_ui_checkbox(tr("opciones.pantalla_completa", "Pantalla completa"), full) != 0;
    if (now != full) fw_options_set("pantalla_completa", now ? 1.0f : 0.0f);
    int32_t lw, lh;
    bool pixel;
    if (fw__logical_size(&lw, &lh, &pixel)) {
        int32_t dw = fw_window_display_width(), dh = fw_window_display_height();
        int32_t fits = 1;                                      /* las ventanas que entran */
        while (fits < 8 && dw > 0 && lw * (fits + 1) <= dw && lh * (fits + 1) <= dh) fits++;
        if (dw <= 0) fits = 4;
        if (!full)
            size_choice("ventana", tr("opciones.ventana", "Ventana"),
                        tr("opciones.como_arranca", "Como arranca"), lw, lh, fits);
        if (pixel)
            size_choice("resolucion", tr("opciones.resolucion", "Resolucion"),
                        tr("opciones.del_juego", "La del juego"), lw, lh, 4);
    }
    int32_t n = fw_lang_count();
    if (n < 2) return;
    char list[512] = "";
    int32_t current = 0;
    for (int32_t i = 0; i < n; i++) {
        if (i) strncat(list, "|", sizeof list - strlen(list) - 1);
        strncat(list, fw_lang_name(i), sizeof list - strlen(list) - 1);
        if (!strcmp(fw_lang_code(i), fw_lang_current())) current = i;
    }
    int32_t chosen = fw_ui_choice(tr("opciones.idioma", "Idioma"), current, list);
    if (chosen != current) fw_options_set_text("idioma", fw_lang_code(chosen));
}

static void checkbox(const char *key, const char *label)
{
    bool before = fw_data_get_number(data(), key, 0) > 0.5;
    bool now = fw_ui_checkbox(label, before) != 0;
    if (now != before) fw_options_set(key, now ? 1.0f : 0.0f);
}

static void tab_access(void)
{
    char list[256];
    snprintf(list, sizeof list, "%s|%s|%s|%s", tr("opciones.daltonismo_no", "No"),
             tr("opciones.protan", "Rojo (protanopia)"), tr("opciones.deutan", "Verde (deuteranopia)"),
             tr("opciones.tritan", "Azul (tritanopia)"));
    int32_t type = (int32_t)fw_data_get_number(data(), "daltonismo", 0);
    int32_t chosen = fw_ui_choice(tr("opciones.daltonismo", "Daltonismo"), type, list);
    if (chosen != type) fw_options_set("daltonismo", (float)chosen);
    static const float SIZES[] = { 1.0f, 1.25f, 1.5f, 2.0f };
    float size = (float)fw_data_get_number(data(), "texto", 1);
    int32_t at = 0;
    for (int32_t i = 0; i < 4; i++) if (size >= SIZES[i] - 0.01f) at = i;
    int32_t pick = fw_ui_choice(tr("opciones.texto", "Letra"), at, "100%|125%|150%|200%");
    if (pick != at) fw_options_set("texto", SIZES[pick]);
    checkbox("subtitulos", tr("opciones.subtitulos", "Subtitulos"));
    checkbox("carteles", tr("opciones.carteles", "Carteles de sonidos"));
    slider("temblor", tr("opciones.temblor", "Temblor de pantalla"));
    slider("destellos", tr("opciones.destellos", "Destellos"));
    checkbox("voz", tr("opciones.voz", "Leer en voz alta"));
}

/* Si las acciones no entran en la pantalla, van en una zona con scroll (rueda o barra) */
static void tab_controls(float top, bool just_caught)
{
    const char *listening = fw_action_listening();
    char text[128];
    float row = fw_ui_row_height();
    float room = (float)fw_screen_height() - top - row * 5 - 24;   /* titulo, pestanas, botones */
    bool scroll = (float)OP.nctl * (row + 4) > room && room > row * 3;
    if (scroll) fw_ui_scroll_begin(room);
    for (int i = 0; i < OP.nctl; i++) {
        Ctl *c = &OP.ctl[i];
        if (!strcmp(listening, c->action)) {
            snprintf(text, sizeof text, "%s", tr("opciones.esperando", "Apreta una tecla... (Esc cancela)"));
        } else {
            text[0] = 0;
            int32_t nb = fw_action_binding_count(c->action);
            for (int32_t k = 0; k < nb && k < 3; k++) {
                if (k) strncat(text, ", ", sizeof text - strlen(text) - 1);
                strncat(text, fw_action_binding_name(c->action, k), sizeof text - strlen(text) - 1);
            }
            if (!nb) snprintf(text, sizeof text, "-");
        }
        fw_ui_columns(2);
        fw_ui_label(c->label);
        if (fw_ui_button(text) && !*listening && !just_caught) fw_action_listen(c->action);
    }
    if (scroll) fw_ui_scroll_end();
}

static void restore_controls(void)
{
    for (int i = 0; i < OP.nctl; i++) {
        fw_action_set_bindings(OP.ctl[i].action, OP.ctl[i].defaults);
        store_binding(&OP.ctl[i]);
    }
}

FW_API void FW_CALL fw_options_menu_reset(void) { FW_CHECK_INIT_VOID(); OP.tab = 0; fw_action_listen_cancel(); }

FW_API FwBool FW_CALL fw_options_menu(const char *title)
{
    FW_CHECK_INIT(FW_FALSE);
    /* una tecla recien asignada: se anota */
    static char was_listening[32];
    const char *listening = fw_action_listening();
    /* el click que se acaba de asignar no aprieta ningun boton hasta que se suelte
     * (los botones responden al soltar) */
    static bool swallow;
    if (was_listening[0] && !listening[0]) swallow = true;
    bool just_caught = swallow;
    bool mouse_down = false;
    for (int32_t m = FW_MOUSE_LEFT; m <= FW_MOUSE_X2; m++) if (fw_is_mouse_down(m)) mouse_down = true;
    if (!mouse_down && !(was_listening[0] && !listening[0])) swallow = false;
    if (was_listening[0] && strcmp(listening, was_listening) != 0)
        for (int i = 0; i < OP.nctl; i++)
            if (!strcmp(OP.ctl[i].action, was_listening)) store_binding(&OP.ctl[i]);
    snprintf(was_listening, sizeof was_listening, "%s", listening);

    float width = (float)fw_screen_width() * 0.6f;
    if (width < 320) width = 320;
    /* arriba fija: al cambiar de pestana cambia el alto y no tiene que saltar */
    float top = fw_screen_height() < 300 ? 4.0f : (float)fw_screen_height() * 0.12f;
    fw_ui_begin(title ? title : tr("opciones.titulo", "Opciones"), -1, top, width);
    char tabs[160];
    snprintf(tabs, sizeof tabs, "%s|%s|%s", tr("opciones.sonido", "Sonido"), tr("opciones.pantalla", "Pantalla"),
             tr("opciones.accesibilidad", "Accesibilidad"));
    if (OP.nctl) {
        strncat(tabs, "|", sizeof tabs - strlen(tabs) - 1);
        strncat(tabs, tr("opciones.controles", "Controles"), sizeof tabs - strlen(tabs) - 1);
    }
    int ntabs = OP.nctl ? 4 : 3;
    if (OP.tab >= ntabs) OP.tab = 0;
    int before = OP.tab;
    OP.tab = fw_ui_choice("", OP.tab, tabs);
    if (OP.tab != before) fw_action_listen_cancel();
    fw_ui_separator();
    if (OP.tab == 0) tab_sound();
    else if (OP.tab == 1) tab_screen();
    else if (OP.tab == 2) tab_access();
    else tab_controls(top, just_caught);
    fw_ui_separator();
    if (OP.tab == 3) {                           /* en la misma fila: entra en pantallas chicas */
        fw_ui_columns(2);
        if (fw_ui_button(tr("opciones.restaurar", "Restaurar controles")) && !just_caught) restore_controls();
    }
    bool close = fw_ui_button(tr("opciones.volver", "Volver")) && !just_caught;
    fw_ui_end();
    if (!*listening && fw_was_key_pressed(FW_KEY_ESCAPE) && !was_listening[0]) close = true;
    if (close) {
        fw_action_listen_cancel();
        fw_options_save();
    }
    return close;
}
