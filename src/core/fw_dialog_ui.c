/* fw_dialog_ui.c - Caja de dialogo por defecto: entrada y dibujo (fw_dialog.h).
 * Usa solo lo publico de la conversacion; un juego puede reemplazarla entera. */
#include "fw_internal.h"
#include "fw_dialog_internal.h"
#include <stdio.h>
#include <string.h>

#define PAD 8

static struct { FwColor box, text, speaker, selected; } C;

void fw__dialog_ui_reset(void)
{
    C.box = fw_rgba(18, 16, 28, 235);
    C.text = fw_rgb(235, 230, 220);
    C.speaker = fw_rgb(240, 200, 110);
    C.selected = fw_rgb(255, 225, 120);
}

FW_API void FW_CALL fw_dialog_set_colors(FwColor box, FwColor text, FwColor speaker, FwColor selected)
{
    C.box = box;
    C.text = text;
    C.speaker = speaker;
    C.selected = selected;
}

FW_API int32_t FW_CALL fw_dialog_selected(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_selected");
    return d && d->current >= 0 && d->nvisible ? d->selected : -1;
}

static bool confirm_pressed(void)
{
    return fw_was_key_pressed(FW_KEY_ENTER) || fw_was_key_pressed(FW_KEY_SPACE) || fw_was_key_pressed(FW_KEY_E);
}

static int32_t choice_under_mouse(const Dialog *d)
{
    if (!d->drawn) return -1;
    float mx = fw_mouse_x(), my = fw_mouse_y();
    for (int32_t i = 0; i < d->nvisible; i++)
        if (fw_point_in_rect(mx, my, d->box_x, d->choice_y[i], d->box_w, d->choice_h[i])) return i;
    return -1;
}

FW_API FwBool FW_CALL fw_dialog_update(FwDialog dialog)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_update");
    if (!d || d->current < 0) return FW_FALSE;
    if (d->started_frame == fw_frame_count()) return FW_TRUE;   /* la tecla que la abrio no cuenta */
    bool typing = fw_dialog_is_typing(dialog);
    bool choices = !typing && d->nvisible > 0;
    if (choices) {
        int32_t before = d->selected;
        if (fw_was_key_pressed(FW_KEY_UP) || fw_was_key_pressed(FW_KEY_W))
            d->selected = (d->selected + d->nvisible - 1) % d->nvisible;
        if (fw_was_key_pressed(FW_KEY_DOWN) || fw_was_key_pressed(FW_KEY_S))
            d->selected = (d->selected + 1) % d->nvisible;
        if (d->selected != before) {                                 /* lectura en voz alta */
            char line[160];
            snprintf(line, sizeof line, "%d: %s", (int)(d->selected + 1),
                     fw_dialog_choice_text(dialog, d->selected));
            fw__speech_line(FW_SPEECH_DIALOG, "", line);
        }
        for (int32_t i = 0; i < d->nvisible && i < 9; i++) {
            if (!fw_was_key_pressed(FW_KEY_1 + i)) continue;
            fw_dialog_choose(dialog, i);
            return FW_TRUE;
        }
        int32_t over = choice_under_mouse(d);
        if (over >= 0 && (fw_mouse_dx() != 0 || fw_mouse_dy() != 0)) d->selected = over;
        if (over >= 0 && fw_was_mouse_pressed(FW_MOUSE_LEFT)) { fw_dialog_choose(dialog, over); return FW_TRUE; }
        if (confirm_pressed()) fw_dialog_choose(dialog, d->selected);
        return FW_TRUE;
    }
    if (confirm_pressed() || fw_was_mouse_pressed(FW_MOUSE_LEFT)) fw_dialog_advance(dialog);
    return FW_TRUE;
}

FW_API void FW_CALL fw_dialog_draw(FwDialog dialog, FwFont font, float x, float y, float width, float height)
{
    Dialog *d = fw__dialog_get(dialog, "fw_dialog_draw");
    if (!d) return;
    d->drawn = false;
    if (d->current < 0) return;
    const Node *n = &d->nodes[d->current];
    float line = (float)fw_text_line_height(font);
    fw_fill_rect(x, y, width, height, C.box);
    fw_draw_rect(x, y, width, height, C.speaker);
    float tx = x + PAD, ty = y + PAD, tw = width - 2 * PAD;
    if (*n->speaker) {
        fw_draw_text(font, n->speaker, tx, ty, C.speaker);
        ty += line + 4;
    }
    fw_draw_text_wrapped(font, fw_dialog_visible_text(dialog), tx, ty, tw, FW_ALIGN_LEFT, C.text);
    bool typing = fw_dialog_is_typing(dialog);
    /* las opciones van abajo, debajo del texto completo (asi no saltan) */
    if (!typing && d->nvisible > 0) {
        float cy = ty + (float)fw_text_wrap_height(font, fw_dialog_text(dialog), tw) + 6;
        char label[560];
        d->box_x = x;
        d->box_w = width;
        for (int32_t i = 0; i < d->nvisible; i++) {
            bool on = i == d->selected;
            snprintf(label, sizeof label, "%s%d. %s", on ? "> " : "  ", (int)i + 1, fw_dialog_choice_text(dialog, i));
            float h = (float)fw_text_wrap_height(font, label, tw);
            d->choice_y[i] = cy - 1;
            d->choice_h[i] = h + 2;
            fw_draw_text_wrapped(font, label, tx, cy, tw, FW_ALIGN_LEFT, on ? C.selected : C.text);
            cy += h + 2;
        }
        d->drawn = true;
    } else if (!typing && (fw_frame_count() / 30) % 2 == 0) {
        fw_draw_text(font, "v", x + width - PAD - 8, y + height - PAD - line, C.speaker);   /* seguir */
    }
}
