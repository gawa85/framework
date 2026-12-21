/*
 * Ejemplo 07 - Texto y menu
 * Pantalla de titulo con menu (teclado o mouse) y una pantalla para
 * escribir el nombre del jugador (acepta acentos y enie).
 * Novedades: fw_font_load, fw_draw_text_aligned, fw_text_width,
 * fw_text_input_start/get/stop y una maquina de estados simple.
 * Fuente: DejaVu Sans (licencia libre, ver assets/DejaVu-LICENSE.txt).
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { MENU, NOMBRE, JUGANDO };

int main(void)
{
    if (!fw_init("07 - Texto y menu", 960, 540, FW_INIT_RESIZABLE))
        return 1;

    fw_set_logical_size(640, 360, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(24, 20, 44));

    FwFont titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 48);
    FwFont texto  = fw_font_load("assets/DejaVuSans.ttf", 24);
    if (!titulo || !texto) {
        printf("Faltan fuentes: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    const char *opciones[3] = { "Jugar", "Cambiar nombre", "Salir" };
    char nombre[32] = "Jugador";
    int  estado = MENU, sel = 0;
    char linea[64];

    while (fw_frame()) {
        float cx = fw_screen_width() / 2.0f;
        float t = (float)fw_time();

        if (estado == MENU) {
            /* Teclado: arriba/abajo cambia la opcion */
            if (fw_was_key_pressed(FW_KEY_UP) || fw_was_key_pressed(FW_KEY_W))   sel = (sel + 2) % 3;
            if (fw_was_key_pressed(FW_KEY_DOWN) || fw_was_key_pressed(FW_KEY_S)) sel = (sel + 1) % 3;
            int elegir = fw_was_key_pressed(FW_KEY_ENTER) || fw_was_key_pressed(FW_KEY_SPACE);

            fw_draw_text_aligned(titulo, "Mi Juego", cx, 50, FW_ALIGN_CENTER, fw_hsv(t * 40, 0.6f, 1, 1));

            for (int i = 0; i < 3; i++) {
                float y = 170 + i * 44.0f;
                float w = (float)fw_text_width(texto, opciones[i]);
                /* Mouse: pasar por encima selecciona, click elige */
                if (fw_point_in_rect(fw_mouse_x(), fw_mouse_y(), cx - w / 2, y, w, (float)fw_text_height(texto))) {
                    if (fw_mouse_dx() != 0 || fw_mouse_dy() != 0) sel = i;
                    if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) { sel = i; elegir = 1; }
                }
                if (i == sel) {
                    snprintf(linea, sizeof linea, "> %s <", opciones[i]);
                    fw_draw_text_aligned(texto, linea, cx, y, FW_ALIGN_CENTER, FW_YELLOW);
                } else {
                    fw_draw_text_aligned(texto, opciones[i], cx, y, FW_ALIGN_CENTER, FW_GRAY);
                }
            }

            snprintf(linea, sizeof linea, "Jugador: %s", nombre);
            fw_draw_text(texto, linea, 16, 320, FW_WHITE);

            if (elegir) {
                if (sel == 0) estado = JUGANDO;
                if (sel == 1) { estado = NOMBRE; fw_text_input_start(); }
                if (sel == 2) fw_quit();
            }
        } else if (estado == NOMBRE) {
            /* Lo tipeado en este frame (UTF-8: acentos y enie incluidos) */
            const char *nuevo = fw_text_input_get();
            if (strlen(nombre) + strlen(nuevo) < sizeof nombre) strcat(nombre, nuevo);

            if (fw_was_key_pressed(FW_KEY_BACKSPACE) && nombre[0]) {
                size_t n = strlen(nombre);
                do n--; while (n > 0 && (nombre[n] & 0xC0) == 0x80);   /* borrar un caracter UTF-8 */
                nombre[n] = '\0';
            }
            if (fw_was_key_pressed(FW_KEY_ENTER) || fw_was_key_pressed(FW_KEY_ESCAPE)) {
                fw_text_input_stop();
                estado = MENU;
            }

            fw_draw_text_aligned(texto, "Escribí tu nombre:", cx, 120, FW_ALIGN_CENTER, FW_WHITE);
            fw_draw_rect(cx - 160, 165, 320, 44, FW_WHITE);
            float w = (float)fw_text_width(texto, nombre);
            fw_draw_text(texto, nombre, cx - w / 2, 172, FW_YELLOW);
            if (fmodf(t, 1.0f) < 0.5f)                           /* cursor que parpadea */
                fw_fill_rect(cx + w / 2 + 3, 172, 2, (float)fw_text_height(texto), FW_YELLOW);
            fw_draw_text_aligned(FW_NONE, "Enter: aceptar", cx, 240, FW_ALIGN_CENTER, FW_GRAY);
        } else { /* JUGANDO */
            if (fw_was_key_pressed(FW_KEY_ESCAPE)) estado = MENU;
            snprintf(linea, sizeof linea, "¡Hola, %s!", nombre);
            fw_draw_text_aligned(titulo, linea, cx, 140 + sinf(t * 3) * 12, FW_ALIGN_CENTER, FW_ORANGE);
            fw_draw_text_aligned(FW_NONE, "Esc: volver al menu", cx, 300, FW_ALIGN_CENTER, FW_GRAY);
        }
    }

    fw_shutdown();
    return 0;
}
