/*
 * Ejemplo 04 - Mover con teclado, mouse y gamepad
 *
 * Un cuadrado que se mueve por la pantalla sin salirse de ella.
 *
 *   Flechas / WASD / stick   mover el cuadrado
 *   Shift                    correr
 *   Espacio / boton A        cambiar de color
 *   Click izquierdo          el cuadrado salta al mouse
 *   Escape                   salir
 *
 * Novedades: fw_axis_x/y, fw_is_key_down, fw_was_key_pressed,
 * mouse (posicion y botones) y gamepad.
 */
#include <fw/fw.h>
#include <stdio.h>

#define LADO              24     /* del cuadrado, en pixeles logicos */
#define VELOCIDAD         120    /* pixeles por segundo */
#define VELOCIDAD_CORRER  240
#define SALTO_DE_TONO     60     /* cuanto cambia el color con cada pulsacion */

int main(void)
{
    if (!fw_init("04 - Mover con teclado", 800, 600, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(400, 300, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(20, 24, 40));

    float x = 188, y = 138;      /* esquina de arriba a la izquierda del cuadrado */
    float tono = 200;            /* color del cuadrado (0 a 360) */

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();

        /* mover: fw_axis_x/y juntan flechas, WASD y stick en un numero de -1 a 1 */
        float velocidad_actual = VELOCIDAD;
        if (fw_is_key_down(FW_KEY_LSHIFT) || fw_is_key_down(FW_KEY_RSHIFT))
            velocidad_actual = VELOCIDAD_CORRER;
        x += fw_axis_x() * velocidad_actual * fw_delta();
        y += fw_axis_y() * velocidad_actual * fw_delta();

        /* cambiar de color: "pressed" cuenta una vez por pulsacion, no mientras se mantiene */
        if (fw_was_key_pressed(FW_KEY_SPACE) || fw_was_pad_pressed(0, FW_PAD_A))
            tono += SALTO_DE_TONO;

        /* click: el cuadrado salta a donde esta el mouse (centrado) */
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
            x = fw_mouse_x() - LADO / 2;
            y = fw_mouse_y() - LADO / 2;
        }

        /* no salir de la pantalla */
        if (x < 0)
            x = 0;
        if (y < 0)
            y = 0;
        if (x > fw_screen_width() - LADO)
            x = fw_screen_width() - LADO;
        if (y > fw_screen_height() - LADO)
            y = fw_screen_height() - LADO;

        /* dibujo: el cuadrado y un circulito donde esta el mouse */
        fw_fill_rect(x, y, LADO, LADO, fw_hsv(tono, 0.7f, 1, 1));
        fw_draw_circle(fw_mouse_x(), fw_mouse_y(), 4, FW_WHITE);

        /* interfaz */
        fw_draw_debug_text("Flechas/WASD: mover  Shift: correr", 6, 6, FW_WHITE);
        fw_draw_debug_text("Espacio: color  Click: saltar  Esc: salir", 6, 18, FW_WHITE);
        const char *estado_gamepad = fw_pad_is_connected(0) ? "conectado" : "no conectado";
        char texto[64];
        snprintf(texto, sizeof texto, "Gamepad: %s", estado_gamepad);
        fw_draw_debug_text(texto, 6, 286, FW_GRAY);
    }

    fw_shutdown();
    return 0;
}
