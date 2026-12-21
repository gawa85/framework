/*
 * Ejemplo 04 - Mover con teclado, mouse y gamepad
 * Flechas / WASD / stick izquierdo mueven el cuadrado.
 * Shift = correr, Espacio o boton A = cambiar color,
 * click izquierdo = teletransportar al mouse, Escape = salir.
 * Novedades: fw_axis_x/y, fw_is_key_down, fw_was_key_pressed,
 * mouse (posicion y botones) y gamepad.
 */
#include <fw/fw.h>
#include <stdio.h>

int main(void)
{
    if (!fw_init("04 - Mover con teclado", 800, 600, FW_INIT_RESIZABLE))
        return 1;

    fw_set_logical_size(400, 300, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(20, 24, 40));

    float x = 188, y = 138, lado = 24;
    float tono = 200;               /* color del jugador (0..360) */
    char  info[64];

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();

        /* Movimiento: un solo calculo sirve para teclado y gamepad */
        float velocidad = 120;
        if (fw_is_key_down(FW_KEY_LSHIFT) || fw_is_key_down(FW_KEY_RSHIFT))
            velocidad = 240;
        x += fw_axis_x() * velocidad * fw_delta();
        y += fw_axis_y() * velocidad * fw_delta();

        /* Cambiar color: una vez por pulsacion (pressed), no mientras se mantiene */
        if (fw_was_key_pressed(FW_KEY_SPACE) || fw_was_pad_pressed(0, FW_PAD_A))
            tono += 60;

        /* Click: el cuadrado salta a donde esta el mouse */
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
            x = fw_mouse_x() - lado / 2;
            y = fw_mouse_y() - lado / 2;
        }

        /* No salir de la pantalla */
        if (x < 0) x = 0;
        if (y < 0) y = 0;
        if (x > fw_screen_width() - lado)  x = fw_screen_width() - lado;
        if (y > fw_screen_height() - lado) y = fw_screen_height() - lado;

        fw_fill_rect(x, y, lado, lado, fw_hsv(tono, 0.7f, 1, 1));
        fw_draw_circle(fw_mouse_x(), fw_mouse_y(), 4, FW_WHITE);

        fw_draw_debug_text("Flechas/WASD: mover  Shift: correr", 6, 6, FW_WHITE);
        fw_draw_debug_text("Espacio: color  Click: saltar  Esc: salir", 6, 18, FW_WHITE);
        snprintf(info, sizeof info, "Gamepad: %s",
                 fw_pad_is_connected(0) ? "conectado" : "no conectado");
        fw_draw_debug_text(info, 6, 286, FW_GRAY);
    }

    fw_shutdown();
    return 0;
}
