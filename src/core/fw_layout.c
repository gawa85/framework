/* fw_layout.c - Area actual + ultimo resultado; anclas y recortes. */
#include "fw_internal.h"

#define STACK 16

typedef struct { float x, y, w, h; } Box;

static Box g_area, g_result;
static Box g_stack[STACK];
static int32_t g_depth;

static float pos(float v) { return v < 0 ? 0 : v; }

FW_API void FW_CALL fw_layout_screen(void)
{
    FW_CHECK_INIT_VOID();
    g_area.x = 0; g_area.y = 0;
    g_area.w = (float)fw_screen_width();
    g_area.h = (float)fw_screen_height();
    g_result = g_area;
}

FW_API void FW_CALL fw_layout_set(float x, float y, float w, float h)
{
    FW_CHECK_INIT_VOID();
    g_area.x = x; g_area.y = y; g_area.w = pos(w); g_area.h = pos(h);
    g_result = g_area;
}

FW_API void FW_CALL fw_layout_anchor(int32_t anchor, float w, float h, float margin)
{
    FW_CHECK_INIT_VOID();
    if (anchor < 0 || anchor > 8) { fw__set_error("fw_layout_anchor: ancla invalida (%d)", (int)anchor); return; }
    int32_t col = anchor % 3, row = anchor / 3;
    Box b = { 0, 0, w, h };
    b.x = col == 0 ? g_area.x + margin : col == 1 ? g_area.x + (g_area.w - w) * 0.5f : g_area.x + g_area.w - w - margin;
    b.y = row == 0 ? g_area.y + margin : row == 1 ? g_area.y + (g_area.h - h) * 0.5f : g_area.y + g_area.h - h - margin;
    g_result = b;
}

FW_API void FW_CALL fw_layout_cut_top(float h)
{
    FW_CHECK_INIT_VOID();
    if (h > g_area.h) h = g_area.h;
    h = pos(h);
    g_result = (Box){ g_area.x, g_area.y, g_area.w, h };
    g_area.y += h; g_area.h -= h;
}

FW_API void FW_CALL fw_layout_cut_bottom(float h)
{
    FW_CHECK_INIT_VOID();
    if (h > g_area.h) h = g_area.h;
    h = pos(h);
    g_result = (Box){ g_area.x, g_area.y + g_area.h - h, g_area.w, h };
    g_area.h -= h;
}

FW_API void FW_CALL fw_layout_cut_left(float w)
{
    FW_CHECK_INIT_VOID();
    if (w > g_area.w) w = g_area.w;
    w = pos(w);
    g_result = (Box){ g_area.x, g_area.y, w, g_area.h };
    g_area.x += w; g_area.w -= w;
}

FW_API void FW_CALL fw_layout_cut_right(float w)
{
    FW_CHECK_INIT_VOID();
    if (w > g_area.w) w = g_area.w;
    w = pos(w);
    g_result = (Box){ g_area.x + g_area.w - w, g_area.y, w, g_area.h };
    g_area.w -= w;
}

FW_API void FW_CALL fw_layout_inset(float p)
{
    FW_CHECK_INIT_VOID();
    g_area.x += p; g_area.y += p;
    g_area.w = pos(g_area.w - 2 * p); g_area.h = pos(g_area.h - 2 * p);
}

FW_API void FW_CALL fw_layout_rest(void) { FW_CHECK_INIT_VOID(); g_result = g_area; }

FW_API void FW_CALL fw_layout_grid(int32_t cols, int32_t rows, int32_t index)
{
    FW_CHECK_INIT_VOID();
    if (cols < 1 || rows < 1 || index < 0 || index >= cols * rows) {
        fw__set_error("fw_layout_grid: casilla %d fuera de %dx%d", (int)index, (int)cols, (int)rows);
        return;
    }
    float cw = g_area.w / cols, ch = g_area.h / rows;
    g_result = (Box){ g_area.x + (index % cols) * cw, g_area.y + (index / cols) * ch, cw, ch };
}

FW_API void FW_CALL fw_layout_use(void) { FW_CHECK_INIT_VOID(); g_area = g_result; }

FW_API void FW_CALL fw_layout_push(void)
{
    FW_CHECK_INIT_VOID();
    if (g_depth == STACK) { fw__set_error("fw_layout_push: demasiados niveles (%d)", STACK); return; }
    g_stack[g_depth++] = g_area;
}

FW_API void FW_CALL fw_layout_pop(void)
{
    FW_CHECK_INIT_VOID();
    if (!g_depth) { fw__set_error("fw_layout_pop: no hay nada guardado"); return; }
    g_area = g_stack[--g_depth];
}

FW_API float FW_CALL fw_layout_x(void) { FW_CHECK_INIT(0); return g_result.x; }
FW_API float FW_CALL fw_layout_y(void) { FW_CHECK_INIT(0); return g_result.y; }
FW_API float FW_CALL fw_layout_w(void) { FW_CHECK_INIT(0); return g_result.w; }
FW_API float FW_CALL fw_layout_h(void) { FW_CHECK_INIT(0); return g_result.h; }

FW_API FwBool FW_CALL fw_layout_hovered(void)
{
    FW_CHECK_INIT(FW_FALSE);
    float mx = fw_mouse_x(), my = fw_mouse_y();
    return mx >= g_result.x && my >= g_result.y && mx < g_result.x + g_result.w && my < g_result.y + g_result.h;
}

static bool layout_init(void) { g_depth = 0; g_area = g_result = (Box){ 0, 0, 0, 0 }; return true; }
static void layout_begin_frame(void) { g_depth = 0; }

const FwSubsystem fw__layout_subsystem = { .name = "layout", .init = layout_init, .begin_frame = layout_begin_frame };
