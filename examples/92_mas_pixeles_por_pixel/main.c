/*
 * Ejemplo 92 - Mas pixeles por pixel
 *
 * El juego mide 320x180, pero cada pixel logico puede tener 1, 2, 3 o 4
 * pixeles de verdad por lado. Las cuentas no cambian; lo que se dibuja a
 * medio pixel (el damero fino, la pelota que avanza un cuarto de pixel por
 * cuadro) se ve recien con mas detalle. Asi una figura dibujada al doble,
 * a escala 0.5, se ve con todo su detalle.
 *
 *   1 2 3 4    pixeles de verdad por pixel logico
 *   Espacio    frenar la pelota (se puede cambiar en Opciones > Teclas)
 *   Esc        opciones: ventana, resolucion y teclas
 *
 * Novedades: fw_set_pixel_detail, fw_pixel_detail, fw_window_display_width,
 * fw_window_display_height.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO       320
#define ALTO        180
#define LADO_DAMERO 32      /* cuadritos de medio pixel por lado */
#define RECORRIDO   480     /* cuadros que tarda la pelota en cruzar */

static int  cuadro;          /* cuadros que lleva andando la pelota */
static bool en_opciones;     /* el menu de opciones esta abierto */

/* La ventana mas grande que entra en el monitor (de a 320x180) */
static int zoom_que_entra(void)
{
    int ancho_monitor = fw_window_display_width();
    int alto_monitor = fw_window_display_height();
    if (ancho_monitor <= 0)
        return 4;
    int zoom = 1;
    while ((zoom + 1) * ANCHO <= ancho_monitor && (zoom + 1) * ALTO <= alto_monitor)
        zoom++;
    return zoom;
}

static void preparar_controles(void)
{
    fw_action_bind_key("frenar", FW_KEY_SPACE);
    fw_action_bind_pad("frenar", FW_PAD_A);
    fw_savegame_set_folder(fw_save_path("fw-ejemplos", "92_mas_pixeles_por_pixel"));
    fw_options_add_action("frenar", "Frenar la pelota");
    fw_options_load();
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_1))      fw_set_pixel_detail(1);
    if (fw_was_key_pressed(FW_KEY_2))      fw_set_pixel_detail(2);
    if (fw_was_key_pressed(FW_KEY_3))      fw_set_pixel_detail(3);
    if (fw_was_key_pressed(FW_KEY_4))      fw_set_pixel_detail(4);
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) en_opciones = true;
}

/* Cuadritos de medio pixel: con un pixel de verdad por pixel logico no entran */
static void dibujar_damero(float x, float y)
{
    fw_fill_rect(x - 2, y - 2, LADO_DAMERO / 2 + 4, LADO_DAMERO / 2 + 4, fw_rgb(40, 40, 52));
    for (int fila = 0; fila < LADO_DAMERO; fila++) {
        for (int col = 0; col < LADO_DAMERO; col++) {
            if ((fila + col) % 2 == 0)
                fw_fill_rect(x + col * 0.5f, y + fila * 0.5f, 0.5f, 0.5f, fw_rgb(220, 210, 180));
        }
    }
}

/* Una escalera de medio pixel de alto por escalon */
static void dibujar_rampa(float x, float y)
{
    for (int paso = 0; paso < 40; paso++)
        fw_fill_rect(x + paso, y - paso * 0.5f, 1, 0.5f, fw_rgb(150, 200, 230));
}

/* La pelota avanza un cuarto de pixel por cuadro */
static void dibujar_pelota(void)
{
    float x = 40 + (cuadro % RECORRIDO) * 0.25f;
    fw_fill_rect(x, 140, 3, 3, fw_rgb(240, 120, 80));
    fw_draw_line(40, 146, 40 + RECORRIDO * 0.25f, 146, fw_rgb(70, 70, 90));
}

static void dibujar_interfaz(void)
{
    char texto[64];
    int detalle = fw_pixel_detail();
    snprintf(texto, sizeof texto, "Detalle %d: se dibuja en %dx%d", detalle, ANCHO * detalle,
             ALTO * detalle);
    fw_draw_debug_text(texto, 8, 8, fw_rgb(220, 220, 230));
    fw_draw_debug_text("1-4 detalle Espacio frena Esc opciones", 8, ALTO - 14,
                       fw_rgb(130, 130, 150));
}

int main(void)
{
    if (!fw_init("92 - Mas pixeles por pixel", ANCHO * 4, ALTO * 4, FW_INIT_RESIZABLE))
        return 1;
    int zoom = zoom_que_entra();
    fw_window_set_size(ANCHO * zoom, ALTO * zoom);
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    preparar_controles();

    while (fw_frame()) {
        /* menu */
        if (en_opciones) {
            fw_clear(fw_rgb(16, 16, 22));
            if (fw_options_menu("Opciones"))
                en_opciones = false;
            continue;
        }

        /* entrada */
        teclas();

        /* logica */
        if (!fw_action_down("frenar"))
            cuadro++;

        /* dibujo */
        fw_clear(fw_rgb(16, 16, 22));
        dibujar_damero(40, 40);
        dibujar_rampa(120, 100);
        dibujar_pelota();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
