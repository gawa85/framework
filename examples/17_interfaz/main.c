/*
 * Ejemplo 17 - Interfaz: menus y opciones con fw_ui
 * Botones, casillas, deslizadores, opciones, campo de texto, barra y columnas.
 * Todo se maneja con mouse, con teclado (flechas + Enter/Espacio) o con
 * joystick (cruceta + A), sin escribir nada de eso: lo hace el motor.
 * El valor entra y sale de cada control (modo inmediato): no hay callbacks.
 * Novedades: fw_ui_begin/end, fw_ui_button, fw_ui_checkbox, fw_ui_slider,
 * fw_ui_choice, fw_ui_text, fw_ui_progress, fw_ui_columns, fw_ui_set_font.
 */
#include <fw/fw.h>
#include <stdio.h>
#include <string.h>

enum { MENU, OPCIONES, JUEGO, PAUSA };
#define MAX_PELOTAS 80

static float px[MAX_PELOTAS], py[MAX_PELOTAS], pvx[MAX_PELOTAS], pvy[MAX_PELOTAS];
static FwColor pcolor[MAX_PELOTAS];

/* Opciones (lo que se guarda) */
static float volumen = 0.8f, velocidad = 1.0f;
static FwBool pantalla_completa = FW_FALSE;
static int32_t cantidad = 1;                  /* 0 pocas, 1 normal, 2 muchas */
static char nombre[32] = "Jugador";

static int pelotas(void) { return cantidad == 0 ? 10 : cantidad == 1 ? 30 : MAX_PELOTAS; }

static void fondo(void)
{
    float dt = fw_delta() * velocidad;
    for (int i = 0; i < pelotas(); i++) {
        px[i] += pvx[i] * dt; py[i] += pvy[i] * dt;
        if (px[i] < 4 || px[i] > 316) pvx[i] = -pvx[i];
        if (py[i] < 4 || py[i] > 176) pvy[i] = -pvy[i];
        fw_fill_circle(px[i], py[i], 4, pcolor[i]);
    }
}

int main(void)
{
    if (!fw_init("17 - Interfaz", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(20, 24, 36));
    FwFont letra = fw_font_load("assets/DejaVuSans.ttf", 10);
    fw_ui_set_font(letra);                        /* sin esto usa la letra de depuracion */
    fw_ui_set_color(FW_UI_COLOR_ACCENT, fw_rgb(90, 200, 140));

    for (int i = 0; i < MAX_PELOTAS; i++) {
        px[i] = fw_random_float(10, 310); py[i] = fw_random_float(10, 170);
        pvx[i] = fw_random_float(-60, 60); pvy[i] = fw_random_float(-60, 60);
        pcolor[i] = fw_hsv(fw_random_float(0, 360), 0.5f, 0.6f, 0.6f);
    }

    /* copia para "Volver" sin guardar */
    float vol0 = 0, vel0 = 0; FwBool pc0 = 0; int32_t cant0 = 0; char nom0[32] = "";
    char texto[64];

    while (fw_frame()) {
        int escena = fw_scene_current();
        if (escena != PAUSA) fondo();
        else for (int i = 0; i < pelotas(); i++) fw_fill_circle(px[i], py[i], 4, pcolor[i]);

        if (escena == MENU) {
            fw_ui_begin("MENU", -1, -1, 150);
            snprintf(texto, sizeof texto, "Hola, %s", nombre);
            fw_ui_label(texto);
            if (fw_ui_button("Jugar")) fw_scene_go(JUEGO);
            if (fw_ui_button("Opciones")) fw_scene_go(OPCIONES);
            if (fw_ui_button("Salir")) fw_quit();
            fw_ui_end();
        } else if (escena == OPCIONES) {
            if (fw_scene_entered()) {
                vol0 = volumen; vel0 = velocidad; pc0 = pantalla_completa; cant0 = cantidad;
                strcpy(nom0, nombre);
            }
            fw_ui_begin("OPCIONES", -1, -1, 220);
            volumen = fw_ui_slider("Volumen", volumen, 0, 1);
            velocidad = fw_ui_slider("Velocidad", velocidad, 0.5f, 3);
            FwBool pc = fw_ui_checkbox("Pantalla completa", pantalla_completa);
            cantidad = fw_ui_choice("Pelotas", cantidad, "Pocas|Normal|Muchas");
            snprintf(nombre, sizeof nombre, "%s", fw_ui_text("Nombre", nombre, 16));
            fw_ui_separator();
            fw_ui_columns(2);
            if (fw_ui_button("Aceptar")) fw_scene_go(MENU);
            if (fw_ui_button("Volver")) {              /* deshacer */
                volumen = vol0; velocidad = vel0; pc = pc0; cantidad = cant0;
                strcpy(nombre, nom0);
                fw_scene_go(MENU);
            }
            fw_ui_end();
            if (pc != pantalla_completa) { pantalla_completa = pc; fw_window_set_fullscreen(pc); }
            fw_audio_set_master_volume(volumen);
        } else if (escena == JUEGO || escena == PAUSA) {
            fw_ui_begin("", 4, 4, 110);                  /* HUD */
            snprintf(texto, sizeof texto, "%s: %.0f s", nombre, fw_scene_time());
            fw_ui_label(texto);
            fw_ui_progress(fw_scene_time() / 30);
            if (fw_ui_button("Pausa") && escena == JUEGO) fw_scene_push(PAUSA);
            fw_ui_end();
            if (escena == JUEGO && fw_was_key_pressed(FW_KEY_ESCAPE)) fw_scene_push(PAUSA);
            if (escena == PAUSA) {
                fw_ui_begin("PAUSA", -1, -1, 140);
                if (fw_ui_button("Seguir")) fw_scene_pop();
                if (fw_ui_button("Menu principal")) fw_scene_go(MENU);
                fw_ui_end();
            }
        }
        if (escena == MENU && fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
