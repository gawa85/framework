/*
 * Ejemplo 03 - Objeto en movimiento
 * Una pelota rebota contra los bordes. La velocidad se multiplica por
 * fw_delta() (segundos del frame), asi se mueve igual a 30, 60 o 144 FPS.
 * Novedades: movimiento con delta, fw_screen_width/height, resolucion logica.
 */
#include <fw/fw.h>
#include <stdio.h>

int main(void)
{
    if (!fw_init("03 - Objeto en movimiento", 800, 600, FW_INIT_RESIZABLE))
        return 1;

    /* El juego "piensa" en 400x300: fw lo escala a la ventana (proba agrandarla). */
    fw_set_logical_size(400, 300, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(20, 24, 40));

    float x = 200, y = 150;       /* posicion  (pixeles logicos)   */
    float vx = 140, vy = 100;     /* velocidad (pixeles / segundo) */
    float radio = 12;
    char  info[64];

    while (fw_frame()) {
        float dt = fw_delta();
        x += vx * dt;
        y += vy * dt;

        /* Rebote: invertir la velocidad al tocar un borde */
        if (x - radio < 0)                 { x = radio;                     vx = -vx; }
        if (x + radio > fw_screen_width()) { x = fw_screen_width() - radio;  vx = -vx; }
        if (y - radio < 0)                 { y = radio;                     vy = -vy; }
        if (y + radio > fw_screen_height()){ y = fw_screen_height() - radio; vy = -vy; }

        fw_draw_rect(0, 0, fw_screen_width(), fw_screen_height(), FW_GRAY);
        fw_fill_circle(x, y, radio, fw_hsv((float)fw_time() * 60, 0.7f, 1, 1));

        snprintf(info, sizeof info, "FPS %d  x %.0f  y %.0f", fw_fps(), x, y);
        fw_draw_debug_text(info, 6, 6, FW_WHITE);
    }

    fw_shutdown();
    return 0;
}
