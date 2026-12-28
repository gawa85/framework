/* fw_drag.c - Un arrastre a la vez. Estados: nada -> apretado sobre una
 * fuente -> arrastrando (se movio 4 px) -> soltado (un frame para que los
 * destinos lo tomen) -> nada. Si nadie lo tomo, fw_drag_missed el frame
 * siguiente. */
#include "fw_internal.h"
#include <string.h>

#define THRESHOLD 4.0f

enum { D_IDLE, D_PRESSED, D_DRAGGING, D_RELEASED };

static struct {
    int32_t state, kind, value;
    float   press_x, press_y;          /* donde se apreto */
    float   grab_x, grab_y;            /* del mouse a la esquina de la fuente */
    float   from_x, from_y;
    bool    taken, missed, missed_next;
    int64_t press_frame;
} D;

static bool inside(float x, float y, float w, float h)
{
    float mx = fw_mouse_x(), my = fw_mouse_y();
    return mx >= x && my >= y && mx < x + w && my < y + h;
}

static bool drag_init(void) { memset(&D, 0, sizeof D); return true; }

static void drag_after_events(void)
{
    D.missed = D.missed_next;
    D.missed_next = false;
    if (D.state == D_RELEASED) {                      /* el frame del soltar ya paso */
        if (!D.taken) D.missed = true;
        D.state = D_IDLE;
    }
    bool down = fw_is_mouse_down(FW_MOUSE_LEFT);
    if (D.state == D_PRESSED) {
        if (!down) { D.state = D_IDLE; return; }
        float dx = fw_mouse_x() - D.press_x, dy = fw_mouse_y() - D.press_y;
        if (dx * dx + dy * dy >= THRESHOLD * THRESHOLD) { D.state = D_DRAGGING; D.press_frame = 0; }
    } else if (D.state == D_DRAGGING && !down) {
        D.state = D_RELEASED;
        D.taken = false;
    }
}

const FwSubsystem fw__drag_subsystem = { .name = "drag", .init = drag_init, .after_events = drag_after_events };

FW_API FwBool FW_CALL fw_drag_source(float x, float y, float w, float h, int32_t kind, int32_t value)
{
    FW_CHECK_INIT(FW_FALSE);
    if (D.state == D_IDLE && fw_was_mouse_pressed(FW_MOUSE_LEFT) && inside(x, y, w, h)) {
        D.state = D_PRESSED;
        D.kind = kind; D.value = value;
        D.press_x = fw_mouse_x(); D.press_y = fw_mouse_y();
        D.grab_x = D.press_x - x; D.grab_y = D.press_y - y;
        D.from_x = x; D.from_y = y;
        D.press_frame = fw_frame_count();
        return FW_FALSE;
    }
    /* click: se solto sin moverse, sobre la misma fuente */
    if (D.state == D_IDLE && fw_was_mouse_released(FW_MOUSE_LEFT) && inside(x, y, w, h) &&
        D.from_x == x && D.from_y == y && D.kind == kind && D.value == value && D.press_frame != 0) {
        D.press_frame = 0;
        return FW_TRUE;
    }
    return FW_FALSE;
}

FW_API FwBool FW_CALL fw_drag_over(float x, float y, float w, float h)
{
    FW_CHECK_INIT(FW_FALSE);
    return (D.state == D_DRAGGING || D.state == D_RELEASED) && !D.taken && inside(x, y, w, h);
}

FW_API FwBool FW_CALL fw_drag_drop(float x, float y, float w, float h)
{
    FW_CHECK_INIT(FW_FALSE);
    if (D.state != D_RELEASED || D.taken || !inside(x, y, w, h)) return FW_FALSE;
    D.taken = true;
    return FW_TRUE;
}

FW_API FwBool  FW_CALL fw_drag_missed(void) { FW_CHECK_INIT(FW_FALSE); return D.missed; }
FW_API FwBool  FW_CALL fw_drag_active(void) { FW_CHECK_INIT(FW_FALSE); return D.state == D_DRAGGING; }
FW_API int32_t FW_CALL fw_drag_kind(void) { FW_CHECK_INIT(0); return D.kind; }
FW_API int32_t FW_CALL fw_drag_value(void) { FW_CHECK_INIT(0); return D.value; }
FW_API float   FW_CALL fw_drag_x(void) { FW_CHECK_INIT(0); return fw_mouse_x() - D.grab_x; }
FW_API float   FW_CALL fw_drag_y(void) { FW_CHECK_INIT(0); return fw_mouse_y() - D.grab_y; }
FW_API float   FW_CALL fw_drag_from_x(void) { FW_CHECK_INIT(0); return D.from_x; }
FW_API float   FW_CALL fw_drag_from_y(void) { FW_CHECK_INIT(0); return D.from_y; }
FW_API void    FW_CALL fw_drag_cancel(void) { FW_CHECK_INIT_VOID(); D.state = D_IDLE; D.missed = false; }
