/*
 * Ejemplo 07 - Texto y menu
 *
 * Pantalla de titulo con un menu y una pantalla para escribir el nombre
 * del jugador (acepta acentos y enie). Cada pantalla es un estado: en cada
 * frame se atiende solo la que se esta viendo.
 *
 *   Flechas / W S       moverse por el menu
 *   Enter / Espacio     elegir
 *   Mouse               pasar por encima marca la opcion, el click la elige
 *   Escape              volver al menu
 *
 * Fuente: DejaVu Sans (licencia libre, ver assets/DejaVu-LICENSE.txt).
 *
 * Novedades: fw_font_load, fw_draw_text_aligned, fw_text_width,
 * fw_text_input_start/get/stop y una maquina de estados simple.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define CANTIDAD_OPCIONES 3
#define LARGO_NOMBRE      32    /* bytes, contando el 0 del final */

/* las pantallas (los estados) */
enum { PANTALLA_MENU, PANTALLA_NOMBRE, PANTALLA_JUEGO };

static const char *OPCIONES[CANTIDAD_OPCIONES] = { "Jugar", "Cambiar nombre", "Salir" };

static FwFont fuente_titulo;                    /* 48 puntos */
static FwFont fuente_texto;                     /* 24 puntos */
static int    pantalla = PANTALLA_MENU;         /* la que se esta viendo */
static int    seleccion;                        /* opcion marcada en el menu */
static char   nombre[LARGO_NOMBRE] = "Jugador"; /* en UTF-8 */

static bool cargar_fuentes(void)
{
    fuente_titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 48);
    fuente_texto  = fw_font_load("assets/DejaVuSans.ttf", 24);
    return fuente_titulo && fuente_texto;
}

static void elegir_opcion(void)
{
    switch (seleccion) {
    case 0:                                     /* Jugar */
        pantalla = PANTALLA_JUEGO;
        break;
    case 1:                                     /* Cambiar nombre */
        pantalla = PANTALLA_NOMBRE;
        fw_text_input_start();
        break;
    case 2:                                     /* Salir */
        fw_quit();
        break;
    }
}

static void mostrar_menu(float centro_x, float tiempo)
{
    /* teclado: arriba y abajo cambian la opcion; de la ultima se pasa a la primera */
    if (fw_was_key_pressed(FW_KEY_UP) || fw_was_key_pressed(FW_KEY_W))
        seleccion = (seleccion + CANTIDAD_OPCIONES - 1) % CANTIDAD_OPCIONES;
    if (fw_was_key_pressed(FW_KEY_DOWN) || fw_was_key_pressed(FW_KEY_S))
        seleccion = (seleccion + 1) % CANTIDAD_OPCIONES;
    bool elegir = fw_was_key_pressed(FW_KEY_ENTER) || fw_was_key_pressed(FW_KEY_SPACE);

    FwColor color_titulo = fw_hsv(tiempo * 40, 0.6f, 1, 1);    /* va cambiando de tono */
    fw_draw_text_aligned(fuente_titulo, "Mi Juego", centro_x, 50, FW_ALIGN_CENTER, color_titulo);

    for (int i = 0; i < CANTIDAD_OPCIONES; i++) {
        float y = 170 + i * 44.0f;
        float ancho = (float)fw_text_width(fuente_texto, OPCIONES[i]);
        float alto = (float)fw_text_height(fuente_texto);
        float izquierda = centro_x - ancho / 2;

        /* mouse: moverlo por encima marca la opcion; el click la elige */
        if (fw_point_in_rect(fw_mouse_x(), fw_mouse_y(), izquierda, y, ancho, alto)) {
            if (fw_mouse_dx() != 0 || fw_mouse_dy() != 0)
                seleccion = i;
            if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
                seleccion = i;
                elegir = true;
            }
        }

        if (i == seleccion) {
            char marcada[64];
            snprintf(marcada, sizeof marcada, "> %s <", OPCIONES[i]);
            fw_draw_text_aligned(fuente_texto, marcada, centro_x, y, FW_ALIGN_CENTER, FW_YELLOW);
        } else {
            fw_draw_text_aligned(fuente_texto, OPCIONES[i], centro_x, y, FW_ALIGN_CENTER, FW_GRAY);
        }
    }

    char texto[64];
    snprintf(texto, sizeof texto, "Jugador: %s", nombre);
    fw_draw_text(fuente_texto, texto, 16, 320, FW_WHITE);

    if (elegir)
        elegir_opcion();
}

/* En UTF-8 una letra con acento ocupa mas de un byte: se borran los bytes
 * de continuacion (10xxxxxx) y despues el primero de la letra. */
static void borrar_ultima_letra(void)
{
    size_t largo = strlen(nombre);
    if (largo == 0)
        return;
    do {
        largo--;
    } while (largo > 0 && (nombre[largo] & 0xC0) == 0x80);
    nombre[largo] = '\0';
}

static void pedir_nombre(float centro_x, float tiempo)
{
    /* lo que se tipeo en este frame, en UTF-8 (acentos y enie incluidos) */
    const char *tipeado = fw_text_input_get();
    if (strlen(nombre) + strlen(tipeado) < sizeof nombre)
        strcat(nombre, tipeado);
    if (fw_was_key_pressed(FW_KEY_BACKSPACE))
        borrar_ultima_letra();
    if (fw_was_key_pressed(FW_KEY_ENTER) || fw_was_key_pressed(FW_KEY_ESCAPE)) {
        fw_text_input_stop();
        pantalla = PANTALLA_MENU;
    }

    fw_draw_text_aligned(fuente_texto, "Escribí tu nombre:", centro_x, 120,
                         FW_ALIGN_CENTER, FW_WHITE);
    fw_draw_rect(centro_x - 160, 165, 320, 44, FW_WHITE);      /* la caja */
    float ancho = (float)fw_text_width(fuente_texto, nombre);
    fw_draw_text(fuente_texto, nombre, centro_x - ancho / 2, 172, FW_YELLOW);

    /* el cursor parpadea: medio segundo se ve y medio segundo no */
    if (fmodf(tiempo, 1.0f) < 0.5f) {
        float alto = (float)fw_text_height(fuente_texto);
        fw_fill_rect(centro_x + ancho / 2 + 3, 172, 2, alto, FW_YELLOW);
    }
    fw_draw_text_aligned(FW_NONE, "Enter: aceptar", centro_x, 240, FW_ALIGN_CENTER, FW_GRAY);
}

static void jugar(float centro_x, float tiempo)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        pantalla = PANTALLA_MENU;

    char saludo[64];
    snprintf(saludo, sizeof saludo, "¡Hola, %s!", nombre);
    float y = 140 + sinf(tiempo * 3) * 12;                    /* sube y baja */
    fw_draw_text_aligned(fuente_titulo, saludo, centro_x, y, FW_ALIGN_CENTER, FW_ORANGE);
    fw_draw_text_aligned(FW_NONE, "Esc: volver al menu", centro_x, 300, FW_ALIGN_CENTER, FW_GRAY);
}

int main(void)
{
    if (!fw_init("07 - Texto y menu", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(640, 360, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(24, 20, 44));
    if (!cargar_fuentes()) {
        printf("Faltan fuentes: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    while (fw_frame()) {
        float centro_x = fw_screen_width() / 2.0f;
        float tiempo = (float)fw_time();

        if (pantalla == PANTALLA_MENU)
            mostrar_menu(centro_x, tiempo);
        else if (pantalla == PANTALLA_NOMBRE)
            pedir_nombre(centro_x, tiempo);
        else
            jugar(centro_x, tiempo);
    }

    fw_shutdown();
    return 0;
}
