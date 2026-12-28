/* fw_camera_ctl.c - Controles y efectos de camara: borde, arrastre y temblor.
 * Solo usa la API publica de camara, mouse y ventana (y el desplazamiento
 * de temblor, que no toca la posicion real de la camara). */
#include "fw_internal.h"

/* Hasta que el mouse no se mueve por primera vez, su posicion (0,0) no
 * significa nada: sin esto la camara arranca corriendo hacia la esquina. */
static bool g_mouse_seen;
static struct { float strength, left, total; } S;    /* temblor */

static bool ctl_init(void) { g_mouse_seen = false; S.strength = S.left = S.total = 0; return true; }
static void ctl_after_events(void)
{
    if (fw_mouse_dx() != 0 || fw_mouse_dy() != 0) g_mouse_seen = true;
    if (S.left <= 0) { fw__cam_set_shake(0, 0); return; }
    S.left -= fw_delta();
    float k = S.left > 0 ? S.left / S.total : 0;
    float a = S.strength * k * k;                    /* se apaga suave */
    fw__cam_set_shake(fw_random_float(-a, a), fw_random_float(-a, a));
}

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

FW_API void FW_CALL fw_camera_shake(float strength, float seconds)
{
    FW_CHECK_INIT_VOID();
    strength *= fw__access_shake();                       /* accesibilidad: menos temblor */
    if (seconds <= 0 || strength <= 0) return;
    /* un temblor nuevo no achica uno mas fuerte que ya estaba */
    float now = S.left > 0 ? S.strength * (S.left / S.total) * (S.left / S.total) : 0;
    if (strength < now) return;
    S.strength = strength; S.left = S.total = seconds;
}

FW_API FwBool FW_CALL fw_camera_is_shaking(void) { FW_CHECK_INIT(FW_FALSE); return S.left > 0; }
