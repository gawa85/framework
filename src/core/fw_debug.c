/* fw_debug.c - Panel de depuracion.
 * SOLID: no conoce a ningun subsistema; recorre la tabla y usa los ganchos
 * opcionales debug_draw / debug_text que cada uno decida implementar
 * (abierto/cerrado: un subsistema nuevo aparece en el panel sin tocar esto). */
#include "fw_internal.h"
#include <stdio.h>
#include <string.h>

static struct { bool on; int32_t key; } D;

static bool dbg_init(void) { D.on = false; D.key = FW_KEY_F1; return true; }

static void dbg_after_events(void)
{
    if (D.key && fw_was_key_pressed(D.key)) D.on = !D.on;
}

static void dbg_end_frame(void)
{
    if (!D.on) return;
    int n;
    const FwSubsystem *const *subs = fw__subsystems(&n);
    int32_t old_blend = fw__blend_mode();
    fw_set_blend_mode(FW_BLEND_ALPHA);
    /* 1) lo que cada uno dibuja en el mundo, con la camara del mundo */
    bool was = fw__cam_resume();
    for (int i = 0; i < n; i++) if (subs[i]->debug_draw) subs[i]->debug_draw();
    fw__cam_set_active(false);
    /* 2) panel de texto en pantalla */
    char text[24][100], line[100];
    int lines = 0;
    size_t widest = 0;
    snprintf(text[lines++], sizeof text[0], "FPS %d  frame %lld", (int)fw_fps(), (long long)fw_frame_count());
    for (int i = 0; i < n && lines < 24; i++) {
        if (!subs[i]->debug_text) continue;
        char buf[400];
        buf[0] = '\0';
        subs[i]->debug_text(buf, sizeof buf);
        for (char *p = buf, *nl; p && lines < 24; p = nl ? nl + 1 : NULL) {   /* '\n' = otra linea */
            nl = strchr(p, '\n');
            if (nl) *nl = '\0';
            snprintf(text[lines++], sizeof text[0], "%.99s", p);
        }
    }
    for (int i = 0; i < lines; i++) if (strlen(text[i]) > widest) widest = strlen(text[i]);
    fw_fill_rect(2, 2, (float)widest * 8 + 6, (float)lines * 10 + 4, 0x000000B4u);   /* fuente de 8 px */
    float y = 4;
    snprintf(line, sizeof line, "%s", text[0]);
    fw_draw_debug_text(line, 5, y + 1, 0x80FF80FFu);
    for (int i = 1; i < lines; i++) {
        y += 10;
        fw_draw_debug_text(text[i], 5, y + 1, FW_WHITE);
    }
    fw__cam_set_active(was);
    fw_set_blend_mode(old_blend);
}

const FwSubsystem fw__debug_subsystem = {
    .name = "debug",
    .init = dbg_init,
    .after_events = dbg_after_events,
    .end_frame = dbg_end_frame,
};

FW_API void   FW_CALL fw_debug_set_enabled(FwBool enabled) { D.on = enabled != 0; }
FW_API FwBool FW_CALL fw_debug_is_enabled(void) { return D.on; }
FW_API void   FW_CALL fw_debug_set_key(int32_t key) { D.key = key; }
