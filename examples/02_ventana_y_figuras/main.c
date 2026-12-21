/*
 * Ejemplo 02 - Ventana y figuras
 *
 * Abre una ventana real y dibuja cada figura que sabe dibujar el motor.
 *
 *   Cerrar la ventana   salir
 *
 * Novedades: ventana SDL3, fw_fill_rect, fw_draw_rect, circulos, lineas,
 * triangulos, pixeles, colores (constantes, fw_rgb, fw_hsv) y texto de debug.
 */
#include <fw/fw.h>

int main(void)
{
    if (!fw_init("02 - Ventana y figuras", 800, 600, FW_INIT_RESIZABLE))
        return 1;
    /* el color con que se borra la pantalla al empezar cada frame */
    fw_set_clear_color(fw_rgb(20, 24, 40));

    while (fw_frame()) {
        /* rectangulos: relleno y solo el borde */
        fw_fill_rect(40, 60, 160, 100, FW_RED);
        fw_draw_rect(40, 180, 160, 100, FW_WHITE);

        /* circulos: centro y radio */
        fw_fill_circle(320, 110, 50, FW_YELLOW);
        fw_draw_circle(320, 230, 50, FW_ORANGE);

        /* triangulo: sus tres puntas */
        fw_fill_triangle(460, 160, 540, 60, 620, 160, FW_GREEN);

        /* abanico de lineas, una de cada color (fw_hsv: el tono va de 0 a 360) */
        for (int i = 0; i <= 12; i++) {
            float punta_x = 440 + i * 16.0f;
            FwColor color = fw_hsv(i * 30.0f, 1, 1, 1);
            fw_draw_line(540, 280, punta_x, 190, color);
        }

        /* pixeles sueltos: multiplicar por 37 y 53 los desparrama sin azar */
        for (int i = 0; i < 200; i++) {
            float x = 40 + (i * 37) % 720;
            float y = 320 + (i * 53) % 60;
            fw_draw_pixel(x, y, FW_WHITE);
        }

        /* paleta: 36 tonos, de 10 en 10 */
        for (int i = 0; i < 36; i++) {
            float x = 40 + i * 20.0f;
            FwColor color = fw_hsv(i * 10.0f, 0.8f, 0.9f, 1);
            fw_fill_rect(x, 420, 18, 40, color);
        }

        fw_draw_debug_text("fw - ejemplo 02: ventana y figuras", 40, 20, FW_WHITE);
        fw_draw_debug_text("Cerra la ventana para salir", 40, 500, FW_GRAY);
    }

    fw_shutdown();
    return 0;
}
