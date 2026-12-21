/*
 * Ejemplo 12 - Tweens: animaciones con curvas suaves
 * A la izquierda, un menu que ENTRA animado: el titulo cae y rebota, los
 * botones se deslizan uno tras otro y el boton elegido "late".
 * A la derecha, todas las curvas (FW_EASE_*) lado a lado para compararlas.
 * Controles: Arriba/Abajo elegir, Espacio repetir la entrada.
 * Novedades: fw_tween_create / fw_tween_value / fw_tween_set_delay /
 * fw_tween_restart, repeticion ONCE / PINGPONG, fw_ease + fw_lerp.
 */
#include <fw/fw.h>
#include <stdio.h>

#define BOTONES 3

static const char *TEXTOS[BOTONES] = { "Jugar", "Opciones", "Salir" };
static const char *CURVAS[FW_EASE_COUNT] = {
    "LINEAR", "IN_QUAD", "OUT_QUAD", "IN_OUT_QUAD", "IN_CUBIC", "OUT_CUBIC",
    "IN_OUT_CUBIC", "IN_OUT_SINE", "OUT_BACK", "OUT_ELASTIC", "OUT_BOUNCE",
};

int main(void)
{
    if (!fw_init("12 - Tweens", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(22, 24, 44));

    FwFont titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 30);
    FwFont letra  = fw_font_load("assets/DejaVuSans.ttf", 14);
    if (!titulo || !letra) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    /* Entrada del menu: cada tween va de un valor a otro con su curva */
    FwTween caida = fw_tween_create(-50, 40, 1.2f, FW_EASE_OUT_BOUNCE, FW_TWEEN_ONCE);
    FwTween boton[BOTONES];
    for (int i = 0; i < BOTONES; i++) {
        boton[i] = fw_tween_create(-160, 40, 0.7f, FW_EASE_OUT_BACK, FW_TWEEN_ONCE);
        fw_tween_set_delay(boton[i], 0.5f + i * 0.15f);         /* uno detras del otro */
    }
    FwTween latido = fw_tween_create(0, 6, 0.5f, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);
    FwTween brillo = fw_tween_create(90, 255, 0.8f, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);

    /* Demo de curvas: un solo tween de 0 a 1 que va y vuelve;
       cada fila le aplica su curva con fw_ease */
    FwTween demo = fw_tween_create(0, 1, 1.6f, FW_EASE_LINEAR, FW_TWEEN_PINGPONG);

    int elegido = 0;

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_SPACE)) {
            fw_tween_restart(caida);
            for (int i = 0; i < BOTONES; i++) fw_tween_restart(boton[i]);   /* respeta la demora */
        }
        if (fw_was_key_pressed(FW_KEY_DOWN)) elegido = (elegido + 1) % BOTONES;
        if (fw_was_key_pressed(FW_KEY_UP)) elegido = (elegido + BOTONES - 1) % BOTONES;

        /* --- Menu animado --- */
        fw_draw_text(titulo, "TWEENS", 40, fw_tween_value(caida), FW_YELLOW);
        for (int i = 0; i < BOTONES; i++) {
            float x = fw_tween_value(boton[i]), y = 110 + i * 40.0f;
            float crece = i == elegido ? fw_tween_value(latido) : 0;
            FwColor fondo = i == elegido ? fw_rgba(70, 110, 220, (int)fw_tween_value(brillo)) : fw_rgba(60, 60, 90, 200);
            fw_fill_rect(x - crece, y - crece / 2, 140 + crece * 2, 28 + crece, fondo);
            fw_draw_text_aligned(letra, TEXTOS[i], x + 70, y + 6, FW_ALIGN_CENTER, FW_WHITE);
        }
        fw_draw_debug_text("Espacio: repetir", 40, 248, FW_GRAY);

        /* --- Todas las curvas --- */
        float t = fw_tween_value(demo);
        fw_draw_line(250, 20, 250, 258, fw_rgb(60, 60, 90));
        fw_draw_line(460, 20, 460, 258, fw_rgb(60, 60, 90));
        for (int e = 0; e < FW_EASE_COUNT; e++) {
            float y = 26 + e * 21.5f;
            fw_draw_debug_text(CURVAS[e], 254, y - 10, FW_GRAY);
            fw_draw_line(250, y + 4, 460, y + 4, fw_rgb(40, 40, 64));
            fw_fill_circle(fw_lerp(256, 454, fw_ease(e, t)), y + 4, 4, fw_hsv(e * 32.0f, 0.6f, 1, 1));
        }
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
