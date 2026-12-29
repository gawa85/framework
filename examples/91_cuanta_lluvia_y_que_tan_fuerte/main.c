/*
 * Ejemplo 91 - Cuanta lluvia y que tan fuerte
 *
 * La cantidad (cuantas gotas) y la intensidad (que tan fuerte cae cada una)
 * van por separado: una garua espesa es mucha lluvia floja; el aguacero que
 * empieza, pocas gotas que caen con fuerza. Con mas fuerza las gotas caen
 * mas rapido, son rayas mas largas, se notan mas y salpican mas.
 *
 *   Arriba / abajo         mas o menos cantidad
 *   Derecha / izquierda    mas o menos intensidad
 *   1 2 3 4                garua, llovizna, aguacero, el aguacero que empieza
 *   Esc                    salir
 *
 * Novedades: fw_weather_set_rain_intensity, fw_weather_rain_intensity_level.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO          320
#define ALTO           180
#define ZOOM           4
#define CAMBIO         1        /* segundos que tarda en llegar a lo pedido */

static int cantidad = 5;        /* en decimos: 0 a 10 */
static int intensidad = 5;

/* De 0 a 10 */
static int acotar(int valor)
{
    if (valor < 0)
        return 0;
    if (valor > 10)
        return 10;
    return valor;
}

static void pedir(int nueva_cantidad, int nueva_intensidad)
{
    cantidad = acotar(nueva_cantidad);
    intensidad = acotar(nueva_intensidad);
    fw_weather_set_rain(cantidad / 10.0f);
    fw_weather_set_rain_intensity(intensidad / 10.0f);
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    if (fw_was_key_pressed(FW_KEY_UP))     pedir(cantidad + 1, intensidad);
    if (fw_was_key_pressed(FW_KEY_DOWN))   pedir(cantidad - 1, intensidad);
    if (fw_was_key_pressed(FW_KEY_RIGHT))  pedir(cantidad, intensidad + 1);
    if (fw_was_key_pressed(FW_KEY_LEFT))   pedir(cantidad, intensidad - 1);
    if (fw_was_key_pressed(FW_KEY_1))      pedir(10, 1);      /* garua */
    if (fw_was_key_pressed(FW_KEY_2))      pedir(3, 3);       /* llovizna */
    if (fw_was_key_pressed(FW_KEY_3))      pedir(10, 10);     /* aguacero */
    if (fw_was_key_pressed(FW_KEY_4))      pedir(2, 9);       /* empieza */
}

/* Un patio de noche: piso, una pared y un farol */
static void dibujar_patio(void)
{
    fw_clear(fw_rgb(14, 14, 20));
    fw_fill_rect(0, 120, ANCHO, 60, fw_rgb(34, 34, 40));
    fw_fill_rect(0, 60, ANCHO, 60, fw_rgb(24, 22, 28));
    for (int x = 0; x < ANCHO; x += 32)
        fw_fill_rect(x, 60, 1, 60, fw_rgb(18, 16, 22));
    fw_fill_rect(220, 80, 3, 40, fw_rgb(40, 38, 44));
    fw_fill_rect(217, 74, 9, 7, fw_rgb(250, 190, 90));
}

/* Una barra: lo pedido (el marco) y lo que hay ahora (lleno: llega de a poco) */
static void dibujar_barra(const char *nombre, int pedido, float ahora, float y)
{
    fw_draw_debug_text(nombre, 8, y, fw_rgb(190, 190, 210));
    fw_draw_rect(100, y, 101, 8, fw_rgb(90, 90, 110));
    int lleno = (int)(99 * ahora);
    fw_fill_rect(101, y + 1, lleno, 6, fw_rgb(120, 150, 200));
    char texto[16];
    snprintf(texto, sizeof texto, "%d/10", pedido);
    fw_draw_debug_text(texto, 210, y, fw_rgb(190, 190, 210));
}

int main(void)
{
    if (!fw_init("91 - Cuanta lluvia y que tan fuerte", ANCHO * ZOOM, ALTO * ZOOM,
                 FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    fw_weather_set_transition(CAMBIO);
    fw_weather_set_wind(-0.25f);
    pedir(cantidad, intensidad);

    while (fw_frame()) {
        /* entrada */
        teclas();

        /* dibujo */
        dibujar_patio();
        fw_weather_draw();

        /* interfaz */
        dibujar_barra("Cantidad", cantidad, fw_weather_rain_level(), 8);
        dibujar_barra("Intensidad", intensidad, fw_weather_rain_intensity_level(), 22);
        fw_draw_debug_text("1 garua 2 llovizna 3 aguacero 4 empieza", 4, ALTO - 12,
                           fw_rgb(130, 130, 150));
    }

    fw_shutdown();
    return 0;
}
