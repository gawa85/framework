/*
 * Ejemplo 05 - Sprites: imagenes, animacion y rotacion
 *
 * Un slime animado junta monedas que giran sobre un piso de baldosas.
 * Cuando junta todas, vuelven a aparecer.
 *
 *   Flechas / WASD / stick   mover al slime
 *
 * Las imagenes estan en assets/ (generadas por assets/generar_assets.py).
 * Se ejecuta desde la carpeta del ejemplo (make run EJ=05 lo hace solo).
 *
 * Novedades: fw_texture_load, fw_draw_texture (baldosas), fw_draw_frame
 * (animacion desde una tira de cuadros), fw_draw_texture_ex (rotacion,
 * escala y tinte), volteo horizontal e icono de ventana.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define MONEDAS        6
#define TAM            16     /* lado de cada imagen, en pixeles */
#define MEDIO          8      /* mitad de TAM: del borde al centro */
#define VELOCIDAD      90     /* del slime, en pixeles por segundo */
#define RADIO_SLIME    7      /* para ver si toca una moneda */
#define RADIO_MONEDA   6
#define CUADROS_POR_SEGUNDO 8 /* de la animacion del slime */

/* donde esta cada moneda (su esquina de arriba a la izquierda) */
static const float MONEDA_X[MONEDAS] = { 40, 120, 200, 280, 80, 240 };
static const float MONEDA_Y[MONEDAS] = { 40, 30, 50, 40, 140, 130 };

static FwTexture imagen_slime;          /* tira de 4 cuadros de 16x16 */
static FwTexture imagen_moneda;
static FwTexture imagen_piso;
static float     x = 152, y = 90;       /* posicion del slime */
static int       volteo = FW_FLIP_NONE; /* FW_FLIP_H cuando mira a la izquierda */
static bool      visible[MONEDAS] = { true, true, true, true, true, true };
static int       juntadas;              /* monedas juntadas en total */

static bool cargar_imagenes(void)
{
    imagen_slime  = fw_texture_load("assets/slime.png");
    imagen_moneda = fw_texture_load("assets/moneda.png");
    imagen_piso   = fw_texture_load("assets/piso.png");
    return imagen_slime && imagen_moneda && imagen_piso;
}

/* La imagen del slime mira a la derecha: para ir a la izquierda se voltea. */
static void mover_slime(void)
{
    float direccion_x = fw_axis_x();
    x += direccion_x * VELOCIDAD * fw_delta();
    y += fw_axis_y() * VELOCIDAD * fw_delta();
    if (direccion_x < 0)
        volteo = FW_FLIP_H;
    if (direccion_x > 0)
        volteo = FW_FLIP_NONE;
}

/* Las que toca el slime desaparecen (se comparan circulos en los centros). */
static void juntar_monedas(void)
{
    for (int i = 0; i < MONEDAS; i++) {
        if (!visible[i])
            continue;
        float centro_x = MONEDA_X[i] + MEDIO;
        float centro_y = MONEDA_Y[i] + MEDIO;
        if (fw_circles_overlap(x + MEDIO, y + MEDIO, RADIO_SLIME,
                               centro_x, centro_y, RADIO_MONEDA)) {
            visible[i] = false;
            juntadas++;
        }
    }
}

/* Cuando no queda ninguna, vuelven a aparecer todas. */
static void reponer_monedas(void)
{
    int quedan = 0;
    for (int i = 0; i < MONEDAS; i++) {
        if (visible[i])
            quedan++;
    }
    if (quedan > 0)
        return;
    for (int i = 0; i < MONEDAS; i++)
        visible[i] = true;
}

/* La misma baldosa repetida en grilla hasta cubrir la pantalla. */
static void dibujar_piso(void)
{
    for (int baldosa_y = 0; baldosa_y < fw_screen_height(); baldosa_y += TAM) {
        for (int baldosa_x = 0; baldosa_x < fw_screen_width(); baldosa_x += TAM)
            fw_draw_texture(imagen_piso, (float)baldosa_x, (float)baldosa_y);
    }
}

/* Giran (rotacion) y laten (escala y tinte); cada una con su desfase i. */
static void dibujar_monedas(float tiempo)
{
    for (int i = 0; i < MONEDAS; i++) {
        if (!visible[i])
            continue;
        float escala = 1.0f + 0.15f * sinf(tiempo * 4 + i);
        float tam_actual = TAM * escala;
        float centro_x = MONEDA_X[i] + MEDIO;
        float centro_y = MONEDA_Y[i] + MEDIO;
        float angulo = tiempo * 90 + i * 30;                    /* grados */
        float brillo = 0.5f + 0.5f * sinf(tiempo * 3 + i);      /* 0 blanca, 1 naranja */
        FwColor tinte = fw_color_lerp(FW_WHITE, FW_ORANGE, brillo);
        float mitad = tam_actual / 2;
        fw_draw_texture_ex(imagen_moneda,
                           0, 0, 0, 0,                                  /* la imagen entera */
                           centro_x - mitad, centro_y - mitad, tam_actual, tam_actual,
                           mitad, mitad, angulo,                        /* gira sobre su centro */
                           FW_FLIP_NONE, tinte);
    }
}

int main(void)
{
    if (!fw_init("05 - Sprites", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_window_set_icon("assets/moneda.png");
    if (!cargar_imagenes()) {
        printf("Faltan imagenes: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    while (fw_frame()) {
        /* logica */
        mover_slime();
        juntar_monedas();

        /* dibujo */
        dibujar_piso();
        float tiempo = (float)fw_time();
        dibujar_monedas(tiempo);
        reponer_monedas();      /* las repuestas se ven desde el frame que viene */
        /* cuadro de la animacion; pasado el ultimo, el motor vuelve al primero */
        int cuadro = (int)(tiempo * CUADROS_POR_SEGUNDO);
        fw_draw_frame(imagen_slime, TAM, TAM, cuadro, x, y, volteo);

        /* interfaz */
        char texto[48];
        snprintf(texto, sizeof texto, "Monedas: %d", juntadas);
        fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    }

    fw_shutdown();      /* libera tambien las imagenes */
    return 0;
}
