/* fw_select.c - Seleccion con recuadro, click, Shift y grupos con numeros.
 * SOLID (inversion de dependencias): solo usa la API publica de entidades,
 * entrada, camara y minimapa; no conoce sus estructuras. */
#include "fw_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define GROUPS 10
#define GROUP_MAX 512
#define DRAG_PIXELS 4.0f

static struct {
    char     tag[64];
    bool     dragging, keys;
    float    sx, sy;                  /* inicio en pantalla */
    float    wx0, wy0, wx1, wy1;      /* recuadro en el mundo */
    FwEntity group[GROUPS][GROUP_MAX];
    int32_t  group_n[GROUPS];
} S;

static bool sel_init(void) { memset(&S, 0, sizeof S); strcpy(S.tag, "seleccionada"); S.keys = true; return true; }

const FwSubsystem fw__select_subsystem = {
    .name = "select",
    .init = sel_init,
};

static float wx(void) { return fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y()); }
static float wy(void) { return fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y()); }
static bool shift(void) { return fw_is_key_down(FW_KEY_LSHIFT) || fw_is_key_down(FW_KEY_RSHIFT); }
static bool ctrl(void)  { return fw_is_key_down(FW_KEY_LCTRL) || fw_is_key_down(FW_KEY_RCTRL); }

FW_API void FW_CALL fw_select_clear(void)
{
    FW_CHECK_INIT_VOID();
    FwEntity e = fw_entity_next(0, S.tag);
    while (e) { FwEntity n = fw_entity_next(e, S.tag); fw_entity_remove_tag(e, S.tag); e = n; }
}

FW_API void    FW_CALL fw_select_add(FwEntity e) { FW_CHECK_INIT_VOID(); fw_entity_add_tag(e, S.tag); }
FW_API int32_t FW_CALL fw_select_count(void) { FW_CHECK_INIT(0); return fw_entity_count(S.tag); }
FW_API FwBool  FW_CALL fw_select_is_dragging(void) { FW_CHECK_INIT(FW_FALSE); return S.dragging && (fabsf(fw_mouse_x() - S.sx) > DRAG_PIXELS || fabsf(fw_mouse_y() - S.sy) > DRAG_PIXELS); }
FW_API void    FW_CALL fw_select_set_group_keys(FwBool on) { FW_CHECK_INIT_VOID(); S.keys = on != 0; }

FW_API void FW_CALL fw_select_set_tag(const char *tag)
{
    FW_CHECK_INIT_VOID();
    if (!tag || !*tag) { fw__set_error("fw_select_set_tag: etiqueta vacia"); return; }
    snprintf(S.tag, sizeof S.tag, "%s", tag);
}

FW_API void FW_CALL fw_select_group_save(int32_t g)
{
    FW_CHECK_INIT_VOID();
    if (g < 1 || g > 9) { fw__set_error("fw_select_group_save: grupo invalido (%d), va de 1 a 9", (int)g); return; }
    int32_t n = 0;
    for (FwEntity e = fw_entity_next(0, S.tag); e && n < GROUP_MAX; e = fw_entity_next(e, S.tag)) S.group[g][n++] = e;
    S.group_n[g] = n;
}

FW_API int32_t FW_CALL fw_select_group_load(int32_t g)
{
    FW_CHECK_INIT(0);
    if (g < 1 || g > 9) { fw__set_error("fw_select_group_load: grupo invalido (%d), va de 1 a 9", (int)g); return 0; }
    fw_select_clear();
    int32_t n = 0;
    for (int32_t i = 0; i < S.group_n[g]; i++)
        if (fw_entity_exists(S.group[g][i])) { fw_entity_add_tag(S.group[g][i], S.tag); n++; }
    return n;
}

/* La unidad bajo el mouse: la de centro mas cercano entre las que lo tocan. */
static FwEntity pick(float x, float y, const char *tag)
{
    int32_t n = fw_entity_query_rect(x - 2, y - 2, 4, 4, tag);
    FwEntity best = 0;
    float bd = 1e30f;
    for (int32_t i = 0; i < n; i++) {
        FwEntity e = fw_entity_query_result(i);
        float cx = fw_entity_x(e) + fw_entity_w(e) / 2, cy = fw_entity_y(e) + fw_entity_h(e) / 2;
        float d = (cx - x) * (cx - x) + (cy - y) * (cy - y);
        if (d < bd) { bd = d; best = e; }
    }
    return best;
}

FW_API FwBool FW_CALL fw_select_update(const char *selectable)
{
    FW_CHECK_INIT(FW_FALSE);
    bool changed = false;
    if (S.keys) {
        for (int32_t g = 1; g <= 9; g++) {
            if (!fw_was_key_pressed(FW_KEY_1 + g - 1)) continue;
            if (ctrl()) fw_select_group_save(g);
            else { fw_select_group_load(g); changed = true; }
        }
    }
    if (fw_was_mouse_pressed(FW_MOUSE_LEFT) && !fw_minimap_is_hovered()) {
        S.dragging = true;
        S.sx = fw_mouse_x(); S.sy = fw_mouse_y();
        S.wx0 = S.wx1 = wx(); S.wy0 = S.wy1 = wy();
    }
    if (!S.dragging) return changed;
    S.wx1 = wx(); S.wy1 = wy();
    if (!fw_was_mouse_released(FW_MOUSE_LEFT) && fw_is_mouse_down(FW_MOUSE_LEFT)) return changed;

    bool box = fw_select_is_dragging();
    S.dragging = false;
    if (box) {
        if (!shift()) fw_select_clear();
        int32_t n = fw_entity_query_rect(S.wx0, S.wy0, S.wx1 - S.wx0, S.wy1 - S.wy0, selectable);
        for (int32_t i = 0; i < n; i++) fw_entity_add_tag(fw_entity_query_result(i), S.tag);
    } else {
        FwEntity e = pick(S.wx1, S.wy1, selectable);
        if (shift()) {
            if (e && fw_entity_has_tag(e, S.tag)) fw_entity_remove_tag(e, S.tag);
            else if (e) fw_entity_add_tag(e, S.tag);
        } else {
            fw_select_clear();
            if (e) fw_entity_add_tag(e, S.tag);
        }
    }
    return FW_TRUE;
}

FW_API void FW_CALL fw_select_draw(FwColor color)
{
    FW_CHECK_INIT_VOID();
    if (!fw_select_is_dragging()) return;
    float x = fminf(S.wx0, S.wx1), y = fminf(S.wy0, S.wy1);
    float w = fabsf(S.wx1 - S.wx0), h = fabsf(S.wy1 - S.wy0);
    fw_fill_rect(x, y, w, h, (color & 0xFFFFFF00u) | ((color & 0xFF) / 5));
    fw_draw_rect(x, y, w, h, color);
}

static int32_t side(int32_t count) { int32_t s = (int32_t)ceilf(sqrtf((float)(count > 0 ? count : 1))); return s; }
FW_API float FW_CALL fw_formation_x(int32_t i, int32_t count, float x, float spacing)
{
    int32_t s = side(count);
    return x + ((float)(i % s) - (float)(s - 1) / 2) * spacing;
}
FW_API float FW_CALL fw_formation_y(int32_t i, int32_t count, float y, float spacing)
{
    int32_t s = side(count), rows = (count + s - 1) / s;
    return y + ((float)(i / s) - (float)(rows - 1) / 2) * spacing;
}
