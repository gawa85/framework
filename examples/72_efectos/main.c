/*
 * Ejemplo 72 - Efectos de pantalla listos
 *
 * Un caballero en una sala con antorchas y los efectos que el motor trae
 * hechos (sin escribir ni compilar shaders): golpe con los colores
 * corridos, veneno que hace ondular todo, bordes rojos con poca vida, el
 * mundo en gris al morir y una transicion pixelada. Los golpes se van
 * solos; los fijos quedan hasta apagarlos. Las barras de la derecha
 * muestran cuanto vale cada efecto (la interfaz no pasa por los efectos).
 *
 *   1    golpe (aberracion)       4    muerto (gris y oscuro)
 *   2    veneno (ondas)           5    transicion (pixelar)
 *   3    poca vida (sangre)       Esc  salir
 *
 * Novedades: fw_effects_begin, fw_effects_end, fw_effects_set,
 * fw_effects_pulse, fw_effects_get, fw_effects_active, fw_effects_clear,
 * fw_effects_supported, FW_EFFECT_* (y FW_INIT_SHADERS).
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO  480
#define ALTO   270
#define CELDA  30

static const char *NOMBRES[FW_EFFECT_COUNT] = { "gris", "aberracion", "ondas", "sangre", "pixelar",
                                                "oscuro" };
static const float MAXIMOS[FW_EFFECT_COUNT] = { 1, 4, 1, 1, 16, 1 };

static FwTexture caballero;
static int       cuadros;
static bool      poca_vida;
static bool      muerto;

static void manejar_teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    if (fw_was_key_pressed(FW_KEY_1))
        fw_effects_pulse(FW_EFFECT_ABERRATION, 4, 0.5f);
    if (fw_was_key_pressed(FW_KEY_2))
        fw_effects_pulse(FW_EFFECT_WAVE, 1, 4);
    if (fw_was_key_pressed(FW_KEY_3)) {
        poca_vida = !poca_vida;
        fw_effects_set(FW_EFFECT_BLOOD, poca_vida ? 0.85f : 0);
    }
    if (fw_was_key_pressed(FW_KEY_4)) {
        muerto = !muerto;
        fw_effects_set(FW_EFFECT_DESATURATE, muerto ? 1 : 0);
        fw_effects_set(FW_EFFECT_DARKEN, muerto ? 0.25f : 0);
    }
    if (fw_was_key_pressed(FW_KEY_5))
        fw_effects_pulse(FW_EFFECT_PIXELATE, 16, 1);
}

static void dibujar_sala(void)
{
    fw_clear(fw_rgb(20, 16, 22));
    for (int fila = 0; fila < ALTO / CELDA; fila++) {
        for (int col = 0; col < 320 / CELDA + 1; col++) {
            bool oscura = (fila + col) % 2 == 0;
            FwColor color = oscura ? fw_rgb(54, 44, 52) : fw_rgb(66, 54, 60);
            fw_fill_rect(col * CELDA, 60 + fila * CELDA, CELDA, CELDA, color);
        }
    }
    fw_fill_rect(0, 0, 330, 60, fw_rgb(40, 34, 44));
    for (int i = 0; i < 3; i++) {
        float x = 50 + i * 110;
        int llama = (cuadros / 6 + i) % 3;              /* titila: 0, 1, 2 */
        fw_fill_circle(x, 34, 22 + llama, fw_rgba(255, 140, 40, 50));
        fw_fill_rect(x - 3, 30, 6, 16, fw_rgb(90, 60, 30));
        fw_fill_circle(x, 26, 6 + llama, fw_rgb(255, 190, 80));
    }
}

static void dibujar_caballero(void)
{
    int cuadro = (cuadros / 8) % 4;
    int paso = cuadros % 240;                            /* va y vuelve */
    float x = 80 + (paso < 120 ? paso : 240 - paso);
    fw_fill_circle(x + 24, 200, 18, fw_rgba(0, 0, 0, 90));
    fw_draw_texture_ex(caballero, cuadro * 16, 0, 16, 28, x, 100, 48, 84, 0, 0, 0, FW_FLIP_NONE,
                       FW_WHITE);
}

static void dibujar_panel(void)
{
    fw_fill_rect(330, 0, 150, ALTO, fw_rgb(14, 12, 16));
    const char *soporte = fw_effects_supported() ? "efectos: si" : "efectos: no (sin GPU)";
    fw_draw_debug_text(soporte, 340, 10, fw_rgb(200, 190, 170));
    for (int i = 0; i < FW_EFFECT_COUNT; i++) {
        float y = 34 + i * 26;
        float valor = fw_effects_get(i);
        float parte = valor / MAXIMOS[i];
        float ancho = 128 * (parte < 1 ? parte : 1);
        fw_draw_debug_text(NOMBRES[i], 340, y, fw_rgb(170, 160, 150));
        fw_fill_rect(340, y + 10, 128, 6, fw_rgb(40, 36, 44));
        fw_fill_rect(340, y + 10, ancho, 6, fw_rgb(220, 120, 60));
    }
    fw_draw_debug_text("1 golpe  2 veneno", 340, 200, fw_rgb(150, 140, 130));
    fw_draw_debug_text("3 poca vida", 340, 212, fw_rgb(150, 140, 130));
    fw_draw_debug_text("4 muerto", 340, 224, fw_rgb(150, 140, 130));
    fw_draw_debug_text("5 transicion", 340, 236, fw_rgb(150, 140, 130));
    const char *estado = fw_effects_active() ? "activos" : "apagados";
    fw_draw_debug_text(estado, 340, 254, fw_rgb(120, 200, 140));
}

int main(void)
{
    int opciones = FW_INIT_RESIZABLE | FW_INIT_SHADERS;
    if (!fw_init("72 - Efectos de pantalla", ANCHO * 2, ALTO * 2, opciones))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    caballero = fw_texture_load("assets/caballero.png");

    while (fw_frame()) {
        manejar_teclas();
        cuadros++;
        fw_effects_begin();
        dibujar_sala();
        dibujar_caballero();
        fw_effects_end();
        dibujar_panel();
    }

    fw_shutdown();
    return 0;
}
