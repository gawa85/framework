/*
 * Ejemplo 08 - Guardar el record
 * "Atrapa la estrella": hace click en la estrella la mayor cantidad de
 * veces posible en 15 segundos. El mejor puntaje se guarda en un archivo
 * y sobrevive a cerrar el juego.
 * Novedades: fw_save_path (carpeta del usuario para guardar datos),
 * fw_file_read_text / fw_file_write_text, fw_random_float.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define DURACION 15.0f

int main(void)
{
    if (!fw_init("08 - Guardar el record", 960, 540, FW_INIT_RESIZABLE))
        return 1;

    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(16, 20, 36));
    fw_random_seed((uint32_t)(fw_time() * 1000000));

    /* Windows: C:\Users\<usuario>\AppData\Roaming\fw-ejemplos\08_record\record.txt */
    char archivo[1024];
    snprintf(archivo, sizeof archivo, "%srecord.txt", fw_save_path("fw-ejemplos", "08_record"));
    int record = fw_file_exists(archivo) ? atoi(fw_file_read_text(archivo)) : 0;

    float sx = 160, sy = 90, radio = 10;
    float restante = DURACION;
    int   puntos = 0, jugando = 1, nuevo_record = 0;
    char  linea[96];

    while (fw_frame()) {
        float t = (float)fw_time();

        if (jugando) {
            restante -= fw_delta();
            if (fw_was_mouse_pressed(FW_MOUSE_LEFT) &&
                fw_circles_overlap(fw_mouse_x(), fw_mouse_y(), 0, sx, sy, radio + 2)) {
                puntos++;
                sx = fw_random_float(20, 300);      /* nueva posicion al azar */
                sy = fw_random_float(30, 160);
            }
            if (restante <= 0) {                    /* fin de la ronda */
                jugando = 0;
                nuevo_record = puntos > record;
                if (nuevo_record) {
                    record = puntos;
                    snprintf(linea, sizeof linea, "%d", record);
                    fw_file_write_text(archivo, linea);
                }
            }
            fw_fill_circle(sx, sy, radio + 2 * sinf(t * 8), FW_YELLOW);
            snprintf(linea, sizeof linea, "Puntos: %d   Tiempo: %.1f", puntos, restante > 0 ? restante : 0);
            fw_draw_debug_text(linea, 4, 4, FW_WHITE);
        } else {
            fw_draw_text_aligned(FW_NONE, "Fin de la ronda", 160, 60, FW_ALIGN_CENTER, FW_WHITE);
            snprintf(linea, sizeof linea, "Puntos: %d", puntos);
            fw_draw_text_aligned(FW_NONE, linea, 160, 80, FW_ALIGN_CENTER, FW_YELLOW);
            if (nuevo_record)
                fw_draw_text_aligned(FW_NONE, "Nuevo record!", 160, 96, FW_ALIGN_CENTER, fw_hsv(t * 200, 0.7f, 1, 1));
            fw_draw_text_aligned(FW_NONE, "Espacio o click: otra vez", 160, 130, FW_ALIGN_CENTER, FW_GRAY);
            if (fw_was_key_pressed(FW_KEY_SPACE) || fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
                jugando = 1;
                puntos = 0;
                restante = DURACION;
            }
        }
        snprintf(linea, sizeof linea, "Record: %d", record);
        fw_draw_text_aligned(FW_NONE, linea, 316, 4, FW_ALIGN_RIGHT, FW_ORANGE);
    }

    fw_shutdown();
    return 0;
}
