/*
 * Ejemplo 08 - Guardar el record
 *
 * "Atrapa la estrella": hay que hacer click en la estrella la mayor cantidad
 * de veces posible en 15 segundos. El mejor puntaje se guarda en un archivo
 * y sobrevive a cerrar el juego.
 *
 *   Click             atrapar la estrella
 *   Espacio / click   jugar otra ronda (al terminar)
 *
 * Novedades: fw_save_path (carpeta del usuario para guardar datos),
 * fw_file_read_text / fw_file_write_text, fw_random_float.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define DURACION 15.0f    /* segundos de cada ronda */
#define RADIO    10       /* de la estrella, en pixeles logicos */

static char  archivo[1024];         /* donde se guarda el record */
static int   puntaje_record;        /* el mejor puntaje de todas las partidas */
static float estrella_x = 160;
static float estrella_y = 90;
static float restante = DURACION;   /* segundos que le quedan a la ronda */
static int   puntos;
static bool  jugando = true;        /* false: se muestra el resultado */
static bool  nuevo_record;          /* la ultima ronda supero al record */

static void cargar_record(void)
{
    /* Windows: C:\Users\<usuario>\AppData\Roaming\fw-ejemplos\08_record\record.txt */
    snprintf(archivo, sizeof archivo, "%srecord.txt", fw_save_path("fw-ejemplos", "08_record"));
    if (fw_file_exists(archivo))
        puntaje_record = atoi(fw_file_read_text(archivo));
    else
        puntaje_record = 0;
}

static void guardar_record(void)
{
    char texto[16];
    snprintf(texto, sizeof texto, "%d", puntaje_record);
    fw_file_write_text(archivo, texto);
}

static void empezar_ronda(void)
{
    jugando = true;
    puntos = 0;
    restante = DURACION;
}

static void terminar_ronda(void)
{
    jugando = false;
    nuevo_record = puntos > puntaje_record;
    if (nuevo_record) {
        puntaje_record = puntos;
        guardar_record();
    }
}

static void jugar_ronda(float tiempo)
{
    restante -= fw_delta();

    /* RADIO + 2: el tamano mas grande que llega a tener al latir */
    bool atrapada = fw_was_mouse_pressed(FW_MOUSE_LEFT) &&
                    fw_circles_overlap(fw_mouse_x(), fw_mouse_y(), 0,
                                       estrella_x, estrella_y, RADIO + 2);
    if (atrapada) {
        puntos++;
        estrella_x = fw_random_float(20, 300);      /* salta a otro lugar */
        estrella_y = fw_random_float(30, 160);
    }
    if (restante <= 0)
        terminar_ronda();

    float radio = RADIO + 2 * sinf(tiempo * 8);     /* late */
    fw_fill_circle(estrella_x, estrella_y, radio, FW_YELLOW);

    float segundos = restante > 0 ? restante : 0;   /* sin negativos */
    char texto[96];
    snprintf(texto, sizeof texto, "Puntos: %d   Tiempo: %.1f", puntos, segundos);
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
}

static void mostrar_resultado(float tiempo)
{
    fw_draw_text_aligned(FW_NONE, "Fin de la ronda", 160, 60, FW_ALIGN_CENTER, FW_WHITE);
    char texto[96];
    snprintf(texto, sizeof texto, "Puntos: %d", puntos);
    fw_draw_text_aligned(FW_NONE, texto, 160, 80, FW_ALIGN_CENTER, FW_YELLOW);
    if (nuevo_record) {
        FwColor color = fw_hsv(tiempo * 200, 0.7f, 1, 1);     /* cambia rapido de color */
        fw_draw_text_aligned(FW_NONE, "Nuevo record!", 160, 96, FW_ALIGN_CENTER, color);
    }
    fw_draw_text_aligned(FW_NONE, "Espacio o click: otra vez", 160, 130, FW_ALIGN_CENTER, FW_GRAY);

    if (fw_was_key_pressed(FW_KEY_SPACE) || fw_was_mouse_pressed(FW_MOUSE_LEFT))
        empezar_ronda();
}

int main(void)
{
    if (!fw_init("08 - Guardar el record", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(16, 20, 36));
    fw_random_seed((uint32_t)(fw_time() * 1000000));     /* otro azar en cada partida */
    cargar_record();

    while (fw_frame()) {
        float tiempo = (float)fw_time();
        if (jugando)
            jugar_ronda(tiempo);
        else
            mostrar_resultado(tiempo);

        /* el record se ve siempre, arriba a la derecha */
        char texto[96];
        snprintf(texto, sizeof texto, "Record: %d", puntaje_record);
        fw_draw_text_aligned(FW_NONE, texto, 316, 4, FW_ALIGN_RIGHT, FW_ORANGE);
    }

    fw_shutdown();
    return 0;
}
