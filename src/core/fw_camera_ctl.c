/* fw_camera_ctl.c - Controles de camara con el mouse (borde y arrastre).
 * Solo usa la API publica de camara, mouse y ventana. */
#include "fw_internal.h"

/* Hasta que el mouse no se mueve por primera vez, su posicion (0,0) no
 * significa nada: sin esto la camara arranca corriendo hacia la esquina. */
static bool g_mouse_seen;
static bool ctl_init(void) { g_mouse_seen = false; return true; }
static void ctl_after_events(void) { if (fw_mouse_dx() != 0 || fw_mouse_dy() != 0) g_mouse_seen = true; }

const FwSubsystem fw__camera_ctl_subsystem = {
    .name = "camera_ctl",
    .init = ctl_init,
    .after_events = ctl_after_events,
};

static void move_by(float dx, float dy)
{
    fw__cam_resume();
    fw_camera_set(fw_camera_x() + dx, fw_camera_y() + dy, fw_camera_zoom(), fw__cam_rotation());
}

FW_API void FW_CALL fw_camera_edge_scroll(float speed, float margin)
{
    FW_CHECK_INIT_VOID();
    fw__cam_resume();                    /* la ultima camara, aunque se haya apagado para la interfaz */
    if (!fw_window_has_focus() || !g_mouse_seen) return;
    float mx = fw_mouse_x(), my = fw_mouse_y(), w = (float)fw_screen_width(), h = (float)fw_screen_height();
    float d = speed * fw_delta_unscaled() / fw_camera_zoom(), dx = 0, dy = 0;
    if (mx < margin) dx -= d;
    if (mx > w - 1 - margin) dx += d;
    if (my < margin) dy -= d;
    if (my > h - 1 - margin) dy += d;
    if (dx != 0 || dy != 0) move_by(dx, dy);
}

FW_API void FW_CALL fw_camera_drag(int32_t button)
{
    FW_CHECK_INIT_VOID();
    fw__cam_resume();
    if (!fw_is_mouse_down(button) || fw_was_mouse_pressed(button)) return;
    float dx = fw_mouse_dx(), dy = fw_mouse_dy();
    if (dx != 0 || dy != 0) move_by(-dx / fw_camera_zoom(), -dy / fw_camera_zoom());
}
