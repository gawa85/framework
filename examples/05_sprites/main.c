/*
 * Ejemplo 05 - Sprites: imagenes, animacion y rotacion
 * Un slime animado junta monedas que giran sobre un piso de baldosas.
 * Las imagenes estan en assets/ (generadas por assets/generar_assets.py).
 * Novedades: fw_texture_load, fw_draw_texture (baldosas), fw_draw_frame
 * (animacion desde una tira de cuadros), fw_draw_texture_ex (rotacion,
 * escala y tinte), volteo horizontal e icono de ventana.
 * Se ejecuta desde la carpeta del ejemplo (make run EJ=05 lo hace solo).
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define MONEDAS 6

int main(void)
{
    if (!fw_init("05 - Sprites", 960, 540, FW_INIT_RESIZABLE))
        return 1;

    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_window_set_icon("assets/moneda.png");

    FwTexture slime  = fw_texture_load("assets/slime.png");    /* 4 cuadros de 16x16 */
    FwTexture moneda = fw_texture_load("assets/moneda.png");
    FwTexture piso   = fw_texture_load("assets/piso.png");
    if (!slime || !moneda || !piso) {
        printf("Faltan imagenes: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    float mx[MONEDAS] = { 40, 120, 200, 280, 80, 240 };
    float my[MONEDAS] = { 40, 30, 50, 40, 140, 130 };
    int   visible[MONEDAS] = { 1, 1, 1, 1, 1, 1 };
    float x = 152, y = 90;
    int   flip = FW_FLIP_NONE, juntadas = 0;
    char  hud[48];

    while (fw_frame()) {
        /* Mover y mirar hacia donde camina */
        float ax = fw_axis_x();
        x += ax * 90 * fw_delta();
        y += fw_axis_y() * 90 * fw_delta();
        if (ax < 0) flip = FW_FLIP_H;
        if (ax > 0) flip = FW_FLIP_NONE;

        /* Piso: la misma imagen repetida en grilla */
        for (int ty = 0; ty < fw_screen_height(); ty += 16)
            for (int tx = 0; tx < fw_screen_width(); tx += 16)
                fw_draw_texture(piso, (float)tx, (float)ty);

        /* Monedas: giran (rotacion) y laten (escala + tinte) */
        float t = (float)fw_time();
        for (int i = 0; i < MONEDAS; i++) {
            if (!visible[i]) continue;
            if (fw_circles_overlap(x + 8, y + 8, 7, mx[i] + 8, my[i] + 8, 6)) {
                visible[i] = 0;
                juntadas++;
                continue;
            }
            float escala = 1.0f + 0.15f * sinf(t * 4 + i);
            float tam = 16 * escala;
            fw_draw_texture_ex(moneda, 0, 0, 0, 0,                   /* imagen entera */
                               mx[i] + 8 - tam / 2, my[i] + 8 - tam / 2, tam, tam,
                               tam / 2, tam / 2, t * 90 + i * 30,      /* rotar sobre su centro */
                               FW_FLIP_NONE, fw_color_lerp(FW_WHITE, FW_ORANGE, 0.5f + 0.5f * sinf(t * 3 + i)));
        }

        /* Todas juntadas: vuelven a aparecer */
        int quedan = 0;
        for (int i = 0; i < MONEDAS; i++) quedan += visible[i];
        if (!quedan)
            for (int i = 0; i < MONEDAS; i++) visible[i] = 1;

        /* Slime: cuadro de animacion segun el tiempo (8 cuadros por segundo) */
        fw_draw_frame(slime, 16, 16, (int)(t * 8), x, y, flip);

        snprintf(hud, sizeof hud, "Monedas: %d", juntadas);
        fw_draw_debug_text(hud, 4, 4, FW_WHITE);
    }

    fw_shutdown();       /* libera tambien las texturas */
    return 0;
}
