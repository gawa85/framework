/*
 * Ejemplo 78 - Accesibilidad: daltonismo, letra, subtitulos, temblor y destellos
 *
 * Un tablero donde el color importa (enemigos rojos, aliados verdes, gemas
 * de colores) y una guardiana que habla. Cada opcion de accesibilidad se
 * prueba con una tecla; el motor las aplica solo a todo el juego.
 *
 *   1  corregir colores (rojo, verde, azul)   2  simular como lo ve
 *   T  tamano de letra      S  subtitulos     C  carteles de sonidos
 *   M  temblor              F  destellos      Espacio  golpe   Esc  salir
 *
 * Los pasos suenan a la izquierda y a la derecha: con los carteles prendidos
 * se escribe de que lado vienen.
 *
 * Novedades: fw_access_set_colorblind, fw_access_simulate_colorblind,
 * fw_access_set_text_scale, fw_access_set_shake, fw_access_set_flashes,
 * fw_subtitle_show, fw_subtitles_set_enabled, fw_subtitles_set_captions,
 * fw_subtitles_set_font, fw_sound_set_caption.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO   480
#define ALTO    270
#define FRASES  4
#define GEMAS   6

static const char *TIPOS[4] = { "no", "rojo", "verde", "azul" };
static const float LETRAS[4] = { 1.0f, 1.25f, 1.5f, 2.0f };
static const float NIVELES[3] = { 1.0f, 0.5f, 0.0f };

static const char *FRASES_GUARDIANA[FRASES] = {
    "Los rojos son enemigos; los verdes, de los nuestros.",
    "Si no los distinguis, proba la tecla 1.",
    "Escucha: alguien camina cerca.",
    "La gema dorada abre la puerta del norte.",
};

static FwFont  letra;
static FwSound pasos;
static FwSound golpe;
static int     corregir;
static int     simular;
static int     tamano;
static int     temblor;
static int     destellos;
static bool    subtitulos = true;
static bool    carteles;
static float   reloj_frase;
static int     frase;
static float   reloj_pasos;
static bool    pasos_izquierda = true;

static FwColor color_gema(int i)
{
    switch (i) {
    case 0:  return fw_rgb(220, 50, 40);
    case 1:  return fw_rgb(60, 180, 70);
    case 2:  return fw_rgb(240, 200, 40);
    case 3:  return fw_rgb(240, 130, 30);
    case 4:  return fw_rgb(50, 110, 230);
    default: return fw_rgb(160, 70, 200);
    }
}

static void dibujar_tablero(void)
{
    fw_fill_rect(20, 20, 260, 170, fw_rgb(36, 34, 40));
    fw_draw_rect(20, 20, 260, 170, fw_rgb(90, 86, 96));
    for (int i = 0; i < 12; i++) {
        float x = 40.0f + (float)((i * 53) % 220);
        float y = 40.0f + (float)((i * 37) % 130);
        FwColor color = i % 2 == 0 ? fw_rgb(220, 50, 40) : fw_rgb(60, 180, 70);
        fw_fill_circle(x, y, 6, color);
    }
    for (int i = 0; i < GEMAS; i++)
        fw_fill_rect(30.0f + (float)i * 42, 200, 30, 20, color_gema(i));
}

static void escribir(const char *texto, float *y)
{
    fw_draw_text(letra, texto, 300, *y, FW_WHITE);
    *y += (float)fw_text_line_height(letra);
}

static void dibujar_panel(void)
{
    char linea[96];
    float y = 20;
    if (simular > 0)
        snprintf(linea, sizeof linea, "Simula: %s (2)", TIPOS[simular]);
    else
        snprintf(linea, sizeof linea, "Corrige: %s (1)", TIPOS[corregir]);
    escribir(linea, &y);
    snprintf(linea, sizeof linea, "Letra: %.0f%% (T)", LETRAS[tamano] * 100);
    escribir(linea, &y);
    snprintf(linea, sizeof linea, "Subtitulos: %s (S)", subtitulos ? "si" : "no");
    escribir(linea, &y);
    snprintf(linea, sizeof linea, "Carteles: %s (C)", carteles ? "si" : "no");
    escribir(linea, &y);
    snprintf(linea, sizeof linea, "Temblor: %.0f%% (M)", NIVELES[temblor] * 100);
    escribir(linea, &y);
    snprintf(linea, sizeof linea, "Destellos: %.0f%% (F)", NIVELES[destellos] * 100);
    escribir(linea, &y);
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    if (fw_was_key_pressed(FW_KEY_1)) {
        corregir = (corregir + 1) % 4;
        simular = 0;
        fw_access_set_colorblind(corregir, 1);
    }
    if (fw_was_key_pressed(FW_KEY_2)) {
        simular = (simular + 1) % 4;
        corregir = 0;
        fw_access_simulate_colorblind(simular);
    }
    if (fw_was_key_pressed(FW_KEY_T)) {
        tamano = (tamano + 1) % 4;
        fw_access_set_text_scale(LETRAS[tamano]);
    }
    if (fw_was_key_pressed(FW_KEY_S)) {
        subtitulos = !subtitulos;
        fw_subtitles_set_enabled(subtitulos);
    }
    if (fw_was_key_pressed(FW_KEY_C)) {
        carteles = !carteles;
        fw_subtitles_set_captions(carteles);
    }
    if (fw_was_key_pressed(FW_KEY_M)) {
        temblor = (temblor + 1) % 3;
        fw_access_set_shake(NIVELES[temblor]);
    }
    if (fw_was_key_pressed(FW_KEY_F)) {
        destellos = (destellos + 1) % 3;
        fw_access_set_flashes(NIVELES[destellos]);
    }
    if (fw_was_key_pressed(FW_KEY_SPACE)) {
        fw_camera_shake(6, 0.4f);
        fw_post_flash(fw_rgba(255, 255, 255, 200), 0.25f);
        fw_sound_play(golpe);
    }
}

/* La guardiana habla cada tanto y alguien camina, de un lado y del otro */
static void sonidos_y_frases(void)
{
    reloj_frase -= fw_delta();
    if (reloj_frase <= 0) {
        fw_subtitle_show("Guardiana", FRASES_GUARDIANA[frase], 3.5f);
        frase = (frase + 1) % FRASES;
        reloj_frase = 4;
    }
    reloj_pasos -= fw_delta();
    if (reloj_pasos <= 0) {
        float lado = pasos_izquierda ? -1.0f : 1.0f;
        fw_sound_play_ex(pasos, 0.6f, lado, 1, false);
        pasos_izquierda = !pasos_izquierda;
        reloj_pasos = 2.5f;
    }
}

int main(void)
{
    if (!fw_init("78 - Accesibilidad", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE | FW_INIT_SHADERS))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    letra = fw_font_load("assets/DejaVuSans.ttf", 11);
    fw_subtitles_set_font(letra);
    pasos = fw_sound_synth("wave=brown lowpass=500 duration=0.12 release=0.1");
    golpe = fw_sound_synth("wave=noise lowpass=900 duration=0.25 release=0.2");
    fw_sound_set_caption(pasos, "[pasos]");
    fw_sound_set_caption(golpe, "[golpe seco]");

    while (fw_frame()) {
        teclas();
        sonidos_y_frases();
        fw_clear(fw_rgb(18, 16, 22));
        dibujar_tablero();
        dibujar_panel();
    }

    fw_shutdown();
    return 0;
}
