/*
 * Ejemplo 79 - Musica adaptativa: capas que entran con el peligro
 *
 * Una pieza en cuatro capas (bajo, tambores, arpegio y coro) compuesta con
 * notas, sin archivos de audio. Suenan siempre juntas y el juego decide
 * cuales se oyen con un numero: la intensidad. El golpe de orquesta espera
 * al proximo compas para no caer a destiempo, y las antorchas laten con el
 * pulso de la musica.
 *
 *   1 calma   2 sospecha   3 combate   4 jefe
 *   Espacio   golpe de orquesta (en el proximo compas)
 *   P         pausa        Esc  salir
 *
 * Novedades: fw_sound_sequence, fw_score_add_sound, fw_score_layer_range,
 * fw_score_set_tempo, fw_score_play, fw_score_set_intensity, fw_score_layer,
 * fw_score_on_beat, fw_score_on_bar, fw_score_beat_in_bar, fw_score_stinger,
 * fw_score_pause.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO   320
#define ALTO    180
#define PULSOS  100
#define CAPAS   4

static const char *NOMBRES[CAPAS] = { "bajo", "tambores", "arpegio", "coro" };
static const char *ESTADOS[4] = { "calma", "sospecha", "combate", "jefe" };
static const float INTENSIDADES[4] = { 0.0f, 0.35f, 0.7f, 1.0f };

static FwSound golpe;
static int     estado;
static bool    en_pausa;
static float   latido;          /* 1 al empezar un pulso, se apaga solo */
static int     compases;
static bool    golpe_pedido;

static void componer(void)
{
    FwSound bajo = fw_sound_sequence(
        "wave=triangle lowpass=700 volume=0.4",
        "A1 - - - A1 - E2 - | "
        "F1 - - - F1 - C2 - | "
        "G1 - - - G1 - D2 - | "
        "E1 - - - E1 - B1 -",
        PULSOS, 2);
    FwSound tambores = fw_sound_sequence(
        "wave=sine freq=440 freq_end=110 duration=0.15 volume=0.7 | "
        "wave=noise duration=0.03 lowpass=4000 volume=0.12",
        "A2 . A4 . A2 A2 A4 . | "
        "A2 . A4 . A2 A2 A4 . | "
        "A2 . A4 . A2 A2 A4 . | "
        "A2 . A4 . A2 A4 A4 A4",
        PULSOS, 2);
    FwSound arpegio = fw_sound_sequence(
        "wave=square lowpass=1800 release=0.08 volume=0.12",
        "A3 C4 E4 A4 E4 C4 A3 E3 | "
        "F3 A3 C4 F4 C4 A3 F3 C3 | "
        "G3 B3 D4 G4 D4 B3 G3 D3 | "
        "E3 G#3 B3 E4 B3 G#3 E3 B2",
        PULSOS, 2);
    FwSound coro = fw_sound_sequence(
        "wave=saw lowpass=1100 attack=0.5 release=0.6 volume=0.07 vibrato=5 | "
        "wave=saw lowpass=1100 attack=0.5 release=0.6 volume=0.07 freq=442",
        "A3+C4+E4 - - - - - - - | "
        "F3+A3+C4 - - - - - - - | "
        "G3+B3+D4 - - - - - - - | "
        "E3+G#3+B3 - - - - - - -",
        PULSOS, 2);
    golpe = fw_sound_synth(
        "wave=saw freq=110 duration=0.9 release=0.8 lowpass=900 volume=0.4 | "
        "wave=saw freq=165 duration=0.9 release=0.8 lowpass=900 volume=0.3 | "
        "wave=brown duration=0.6 release=0.5 lowpass=300 volume=0.5");

    fw_score_add_sound("bajo", bajo);
    fw_score_add_sound("tambores", tambores);
    fw_score_add_sound("arpegio", arpegio);
    fw_score_add_sound("coro", coro);
    fw_score_layer_range("bajo", -1, 0);
    fw_score_layer_range("tambores", 0.2f, 0.4f);
    fw_score_layer_range("arpegio", 0.5f, 0.7f);
    fw_score_layer_range("coro", 0.8f, 1.0f);
    fw_score_set_tempo(PULSOS, 4);
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    for (int i = 0; i < 4; i++) {
        if (fw_was_key_pressed(FW_KEY_1 + i)) {
            estado = i;
            fw_score_set_intensity(INTENSIDADES[i], 2);
        }
    }
    if (fw_was_key_pressed(FW_KEY_SPACE)) {
        fw_score_stinger(golpe);
        golpe_pedido = true;
    }
    if (fw_was_key_pressed(FW_KEY_P)) {
        en_pausa = !en_pausa;
        fw_score_pause(en_pausa);
    }
}

static void seguir_el_pulso(void)
{
    if (fw_score_on_beat())
        latido = 1;
    if (fw_score_on_bar()) {
        compases++;
        golpe_pedido = false;
    }
    latido -= fw_delta() * 3;
    if (latido < 0)
        latido = 0;
}

static void dibujar_antorchas(void)
{
    for (int i = 0; i < 2; i++) {
        float x = 40.0f + (float)i * 240;
        float radio = 10 + latido * 8;
        fw_fill_circle(x, 60, radio + 6, fw_rgba(255, 120, 30, 60));
        fw_fill_circle(x, 60, radio, fw_rgb(255, 170, 60));
        fw_fill_rect(x - 2, 70, 4, 24, fw_rgb(90, 60, 40));
    }
}

static void dibujar_capas(void)
{
    for (int i = 0; i < CAPAS; i++) {
        float y = 110.0f + (float)i * 14;
        float volumen = fw_score_layer(NOMBRES[i]);
        fw_draw_debug_text(NOMBRES[i], 70, y, FW_WHITE);
        fw_draw_rect(150, y, 100, 8, fw_rgb(90, 90, 100));
        fw_fill_rect(150, y, 100 * volumen, 8, fw_rgb(120, 200, 140));
    }
}

static void dibujar_compas(void)
{
    for (int i = 0; i < 4; i++) {
        FwColor color = fw_rgb(60, 60, 70);
        if (i == fw_score_beat_in_bar())
            color = fw_rgb(250, 220, 120);
        fw_fill_rect(128.0f + (float)i * 18, 40, 12, 12, color);
    }
    char linea[64];
    snprintf(linea, sizeof linea, "compas %d", compases);
    fw_draw_debug_text(linea, 128, 58, FW_WHITE);
}

int main(void)
{
    if (!fw_init("79 - Musica adaptativa", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    componer();
    fw_score_play(1);

    while (fw_frame()) {
        teclas();
        seguir_el_pulso();
        fw_clear(fw_rgb(16, 14, 20));
        dibujar_antorchas();
        dibujar_compas();
        dibujar_capas();
        char linea[80];
        snprintf(linea, sizeof linea, "%s (1-4)%s", ESTADOS[estado], en_pausa ? "  PAUSA" : "");
        fw_draw_debug_text(linea, 8, 8, FW_WHITE);
        if (golpe_pedido)
            fw_draw_debug_text("golpe en el proximo compas...", 8, 20, fw_rgb(250, 200, 120));
    }

    fw_shutdown();
    return 0;
}
