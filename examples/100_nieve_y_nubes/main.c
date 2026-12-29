/*
 * Ejemplo 100 - Nieve y nubes
 *
 * Un campo de dia. La nieve cae lenta, se mece y el viento la lleva mucho
 * mas que a la lluvia. Las nubes no tapan la vista: son sombras grandes y
 * suaves que el viento arrastra por el suelo. Todo llega de a poco.
 *
 *   Arriba / abajo         mas o menos nieve
 *   Derecha / izquierda    el viento, hacia un lado o el otro
 *   N / M                  mas o menos nubes
 *   1 2 3 4                despejado, nublado, nevada, ventisca
 *   Esc                    salir
 *
 * Novedades: fw_weather_set_snow, fw_weather_set_clouds, fw_weather_snow_level,
 * fw_weather_cloud_level, fw_weather_wind_level.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO          320
#define ALTO           180
#define ZOOM           4
#define CAMBIO         1        /* segundos que tarda en llegar a lo pedido */

static int nieve = 4;           /* en decimos: 0 a 10 */
static int nubes = 5;
static int viento = 2;          /* en decimos: -10 a 10 */

/* Entre un minimo y un maximo */
static int acotar(int valor, int minimo, int maximo)
{
    if (valor < minimo)
        return minimo;
    if (valor > maximo)
        return maximo;
    return valor;
}

static void pedir(int nueva_nieve, int nuevas_nubes, int nuevo_viento)
{
    nieve = acotar(nueva_nieve, 0, 10);
    nubes = acotar(nuevas_nubes, 0, 10);
    viento = acotar(nuevo_viento, -10, 10);
    fw_weather_set_snow(nieve / 10.0f);
    fw_weather_set_clouds(nubes / 10.0f);
    fw_weather_set_wind(viento / 10.0f);
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    if (fw_was_key_pressed(FW_KEY_UP))     pedir(nieve + 1, nubes, viento);
    if (fw_was_key_pressed(FW_KEY_DOWN))   pedir(nieve - 1, nubes, viento);
    if (fw_was_key_pressed(FW_KEY_RIGHT))  pedir(nieve, nubes, viento + 1);
    if (fw_was_key_pressed(FW_KEY_LEFT))   pedir(nieve, nubes, viento - 1);
    if (fw_was_key_pressed(FW_KEY_N))      pedir(nieve, nubes + 1, viento);
    if (fw_was_key_pressed(FW_KEY_M))      pedir(nieve, nubes - 1, viento);
    if (fw_was_key_pressed(FW_KEY_1))      pedir(0, 1, 1);        /* despejado */
    if (fw_was_key_pressed(FW_KEY_2))      pedir(0, 9, 3);        /* nublado */
    if (fw_was_key_pressed(FW_KEY_3))      pedir(7, 8, 1);        /* nevada */
    if (fw_was_key_pressed(FW_KEY_4))      pedir(10, 10, -9);     /* ventisca */
}

/* Un campo de dia: pasto, un camino y una casa */
static void dibujar_campo(void)
{
    fw_clear(fw_rgb(96, 112, 80));
    fw_fill_rect(0, 100, ANCHO, 16, fw_rgb(140, 124, 96));
    for (int x = 0; x < ANCHO; x += 24)
        fw_fill_rect(x + 6, 60 + (x / 24) % 3 * 14, 2, 2, fw_rgb(70, 86, 58));
    fw_fill_rect(200, 50, 60, 40, fw_rgb(150, 136, 120));
    fw_fill_rect(196, 40, 68, 12, fw_rgb(110, 60, 50));
    fw_fill_rect(224, 70, 12, 20, fw_rgb(70, 50, 40));
}

/* Una barra: lo pedido (el numero) y lo que hay ahora (lleno: llega de a poco) */
static void dibujar_barra(const char *nombre, int pedido, float ahora, float y)
{
    fw_fill_rect(4, y - 2, 236, 12, fw_rgba(0, 0, 0, 120));
    fw_draw_debug_text(nombre, 8, y, fw_rgb(230, 230, 240));
    fw_draw_rect(100, y, 101, 8, fw_rgb(200, 200, 220));
    int lleno = (int)(99 * ahora);
    fw_fill_rect(101, y + 1, lleno, 6, fw_rgb(220, 226, 240));
    char texto[16];
    snprintf(texto, sizeof texto, "%d/10", pedido);
    fw_draw_debug_text(texto, 206, y, fw_rgb(230, 230, 240));
}

int main(void)
{
    if (!fw_init("100 - Nieve y nubes", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    fw_weather_set_transition(CAMBIO);
    pedir(nieve, nubes, viento);

    while (fw_frame()) {
        /* entrada */
        teclas();

        /* dibujo */
        dibujar_campo();
        fw_weather_draw();

        /* interfaz */
        dibujar_barra("Nieve", nieve, fw_weather_snow_level(), 8);
        dibujar_barra("Nubes", nubes, fw_weather_cloud_level(), 22);
        char texto[32];
        snprintf(texto, sizeof texto, "Viento %d/10", viento);
        fw_draw_debug_text(texto, 8, 36, fw_rgb(230, 230, 240));
        fw_draw_debug_text("1 sol 2 nublado 3 nevada 4 ventisca", 4, ALTO - 12,
                           fw_rgb(30, 34, 30));
    }

    fw_shutdown();
    return 0;
}
