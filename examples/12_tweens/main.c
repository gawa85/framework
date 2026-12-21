/*
 * Ejemplo 12 - Tweens: animaciones con curvas suaves
 *
 * A la izquierda, un menu que ENTRA animado: el titulo cae y rebota, los
 * botones se deslizan uno tras otro y el boton elegido "late".
 * A la derecha, todas las curvas (FW_EASE_*) lado a lado para compararlas.
 *
 *   Arriba / Abajo   elegir boton
 *   Espacio          repetir la entrada
 *
 * Un tween es un numero que va de un valor a otro en un tiempo, siguiendo
 * una curva: se crea una vez y cada frame se le pide su valor.
 *
 * Novedades: fw_tween_create / fw_tween_value / fw_tween_set_delay /
 * fw_tween_restart, repeticion ONCE / PINGPONG, fw_ease + fw_lerp.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define BOTONES      3
#define BOTON_ANCHO  140
#define BOTON_ALTO   28

static const char *TEXTOS[BOTONES] = { "Jugar", "Opciones", "Salir" };
static const char *CURVAS[FW_EASE_COUNT] = {
    "LINEAR", "IN_QUAD", "OUT_QUAD", "IN_OUT_QUAD", "IN_CUBIC", "OUT_CUBIC",
    "IN_OUT_CUBIC", "IN_OUT_SINE", "OUT_BACK", "OUT_ELASTIC", "OUT_BOUNCE",
};

static FwFont  titulo;
static FwFont  letra;

static FwTween caida;               /* altura del titulo */
static FwTween boton[BOTONES];      /* x de cada boton */
static FwTween latido;              /* cuanto crece el boton elegido */
static FwTween brillo;              /* opacidad del boton elegido */
static FwTween demo;                /* de 0 a 1 y vuelta, para las curvas */
static int     elegido;             /* boton elegido */

static bool cargar_letras(void)
{
    titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 30);
    letra  = fw_font_load("assets/DejaVuSans.ttf", 14);
    return titulo && letra;
}

static void crear_tweens(void)
{
    /* entrada del menu: cada tween va de un valor a otro con su curva */
    caida = fw_tween_create(-50, 40, 1.2f, FW_EASE_OUT_BOUNCE, FW_TWEEN_ONCE);
    for (int i = 0; i < BOTONES; i++) {
        boton[i] = fw_tween_create(-160, 40, 0.7f, FW_EASE_OUT_BACK, FW_TWEEN_ONCE);
        fw_tween_set_delay(boton[i], 0.5f + i * 0.15f);    /* uno detras del otro */
    }
    latido = fw_tween_create(0, 6, 0.5f, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);
    brillo = fw_tween_create(90, 255, 0.8f, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);

    /* demo de curvas: un solo tween lineal de 0 a 1 que va y vuelve;
       cada fila le aplica su curva con fw_ease */
    demo = fw_tween_create(0, 1, 1.6f, FW_EASE_LINEAR, FW_TWEEN_PINGPONG);
}

static void repetir_entrada(void)
{
    fw_tween_restart(caida);
    for (int i = 0; i < BOTONES; i++)
        fw_tween_restart(boton[i]);     /* respeta la demora */
}

static void dibujar_menu(void)
{
    fw_draw_text(titulo, "TWEENS", 40, fw_tween_value(caida), FW_YELLOW);

    for (int i = 0; i < BOTONES; i++) {
        float x = fw_tween_value(boton[i]);
        float y = 110 + i * 40.0f;
        float crece = 0;
        FwColor fondo = fw_rgba(60, 60, 90, 200);
        if (i == elegido) {
            crece = fw_tween_value(latido);
            fondo = fw_rgba(70, 110, 220, (int)fw_tween_value(brillo));
        }
        /* crece hacia los cuatro lados, sin moverse de lugar */
        float ancho = BOTON_ANCHO + crece * 2;
        float alto = BOTON_ALTO + crece;
        fw_fill_rect(x - crece, y - crece / 2, ancho, alto, fondo);
        float centro_x = x + BOTON_ANCHO / 2;
        fw_draw_text_aligned(letra, TEXTOS[i], centro_x, y + 6, FW_ALIGN_CENTER, FW_WHITE);
    }
    fw_draw_debug_text("Espacio: repetir", 40, 248, FW_GRAY);
}

/* Una fila por curva: la bolita va de izquierda a derecha con esa curva. */
static void dibujar_curvas(void)
{
    float t = fw_tween_value(demo);
    fw_draw_line(250, 20, 250, 258, fw_rgb(60, 60, 90));
    fw_draw_line(460, 20, 460, 258, fw_rgb(60, 60, 90));
    for (int curva = 0; curva < FW_EASE_COUNT; curva++) {
        float y = 26 + curva * 21.5f;
        float x = fw_lerp(256, 454, fw_ease(curva, t));
        fw_draw_debug_text(CURVAS[curva], 254, y - 10, FW_GRAY);
        fw_draw_line(250, y + 4, 460, y + 4, fw_rgb(40, 40, 64));
        fw_fill_circle(x, y + 4, 4, fw_hsv(curva * 32.0f, 0.6f, 1, 1));
    }
}

int main(void)
{
    if (!fw_init("12 - Tweens", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(22, 24, 44));

    if (!cargar_letras()) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    crear_tweens();

    while (fw_frame()) {
        /* entrada */
        if (fw_was_key_pressed(FW_KEY_SPACE)) repetir_entrada();
        if (fw_was_key_pressed(FW_KEY_DOWN))  elegido = (elegido + 1) % BOTONES;
        if (fw_was_key_pressed(FW_KEY_UP))    elegido = (elegido + BOTONES - 1) % BOTONES;

        /* dibujo */
        dibujar_menu();
        dibujar_curvas();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
