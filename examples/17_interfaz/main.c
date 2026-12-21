/*
 * Ejemplo 17 - Interfaz: menus y opciones con fw_ui
 *
 * Botones, casillas, deslizadores, opciones, campo de texto, barra y columnas,
 * sobre un fondo de pelotas que rebotan.
 *
 *   Mouse                     usar los controles
 *   Flechas + Enter/Espacio   lo mismo con el teclado
 *   Cruceta + A               lo mismo con el mando
 *   Escape                    pausa (en el juego) o salir (en el menu)
 *
 * El teclado y el mando no se programan: lo hace el motor. El valor entra y
 * sale de cada control (modo inmediato): no hay callbacks.
 *
 * Novedades: fw_ui_begin/end, fw_ui_button, fw_ui_checkbox, fw_ui_slider,
 * fw_ui_choice, fw_ui_text, fw_ui_progress, fw_ui_columns, fw_ui_set_font.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO_VISTA     320     /* pixeles que entran en la pantalla */
#define ALTO_VISTA      180
#define MAX_PELOTAS     80
#define RADIO           4       /* de cada pelota, en pixeles */
#define DURACION_BARRA  30      /* segundos que tarda en llenarse la barra del juego */

/* Escenas: fw_scene las numera, empieza en la 0 */
#define ESCENA_MENU     0
#define ESCENA_OPCIONES 1
#define ESCENA_JUEGO    2
#define ESCENA_PAUSA    3

typedef struct {
    float   x, y;
    float   velocidad_x, velocidad_y;     /* pixeles por segundo */
    FwColor color;
} Pelota;

typedef struct {
    float   volumen;                      /* 0 a 1 */
    float   velocidad;                    /* de las pelotas: 1 = normal */
    FwBool  pantalla_completa;
    int32_t cantidad;                     /* 0 pocas, 1 normal, 2 muchas */
    char    nombre[32];
} Opciones;

static Pelota   pelotas[MAX_PELOTAS];
static Opciones opciones = { 0.8f, 1.0f, FW_FALSE, 1, "Jugador" };
static Opciones copia;                    /* para "Volver" sin guardar */

static void crear_pelotas(void)
{
    for (int i = 0; i < MAX_PELOTAS; i++) {
        pelotas[i].x = fw_random_float(10, 310);
        pelotas[i].y = fw_random_float(10, 170);
        pelotas[i].velocidad_x = fw_random_float(-60, 60);
        pelotas[i].velocidad_y = fw_random_float(-60, 60);
        pelotas[i].color = fw_hsv(fw_random_float(0, 360), 0.5f, 0.6f, 0.6f);
    }
}

static int cuantas_pelotas(void)
{
    if (opciones.cantidad == 0)
        return 10;
    if (opciones.cantidad == 1)
        return 30;
    return MAX_PELOTAS;
}

/* Rebotan contra los bordes de la pantalla. */
static void mover_pelotas(void)
{
    float dt = fw_delta() * opciones.velocidad;
    for (int i = 0; i < cuantas_pelotas(); i++) {
        Pelota *pelota = &pelotas[i];
        pelota->x += pelota->velocidad_x * dt;
        pelota->y += pelota->velocidad_y * dt;
        if (pelota->x < RADIO || pelota->x > ANCHO_VISTA - RADIO)
            pelota->velocidad_x = -pelota->velocidad_x;
        if (pelota->y < RADIO || pelota->y > ALTO_VISTA - RADIO)
            pelota->velocidad_y = -pelota->velocidad_y;
    }
}

static void dibujar_pelotas(void)
{
    for (int i = 0; i < cuantas_pelotas(); i++)
        fw_fill_circle(pelotas[i].x, pelotas[i].y, RADIO, pelotas[i].color);
}

/* x, y = -1: la ventana va centrada. */
static void mostrar_menu(void)
{
    char saludo[64];
    snprintf(saludo, sizeof saludo, "Hola, %s", opciones.nombre);
    fw_ui_begin("MENU", -1, -1, 150);
    fw_ui_label(saludo);
    if (fw_ui_button("Jugar"))    fw_scene_go(ESCENA_JUEGO);
    if (fw_ui_button("Opciones")) fw_scene_go(ESCENA_OPCIONES);
    if (fw_ui_button("Salir"))    fw_quit();
    fw_ui_end();
}

/* Cada control recibe el valor actual y devuelve el nuevo. */
static void mostrar_opciones(void)
{
    if (fw_scene_entered())
        copia = opciones;
    FwBool pantalla_antes = opciones.pantalla_completa;

    fw_ui_begin("OPCIONES", -1, -1, 220);
    opciones.volumen = fw_ui_slider("Volumen", opciones.volumen, 0, 1);
    opciones.velocidad = fw_ui_slider("Velocidad", opciones.velocidad, 0.5f, 3);
    opciones.pantalla_completa = fw_ui_checkbox("Pantalla completa", opciones.pantalla_completa);
    opciones.cantidad = fw_ui_choice("Pelotas", opciones.cantidad, "Pocas|Normal|Muchas");
    const char *nombre = fw_ui_text("Nombre", opciones.nombre, 16);   /* hasta 16 letras */
    snprintf(opciones.nombre, sizeof opciones.nombre, "%s", nombre);
    fw_ui_separator();
    fw_ui_columns(2);                     /* los dos botones, uno al lado del otro */
    if (fw_ui_button("Aceptar"))
        fw_scene_go(ESCENA_MENU);
    if (fw_ui_button("Volver")) {
        opciones = copia;                 /* deshacer */
        fw_scene_go(ESCENA_MENU);
    }
    fw_ui_end();

    if (opciones.pantalla_completa != pantalla_antes)
        fw_window_set_fullscreen(opciones.pantalla_completa);
    fw_audio_set_master_volume(opciones.volumen);
}

/* Juego y pausa comparten el HUD; la pausa se apila encima del juego. */
static void mostrar_juego(int escena)
{
    char texto[64];
    snprintf(texto, sizeof texto, "%s: %.0f s", opciones.nombre, fw_scene_time());
    fw_ui_begin("", 4, 4, 110);           /* HUD: sin titulo, en la esquina */
    fw_ui_label(texto);
    fw_ui_progress(fw_scene_time() / DURACION_BARRA);
    if (fw_ui_button("Pausa") && escena == ESCENA_JUEGO)
        fw_scene_push(ESCENA_PAUSA);
    fw_ui_end();
    if (escena == ESCENA_JUEGO && fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_scene_push(ESCENA_PAUSA);

    if (escena != ESCENA_PAUSA)
        return;
    fw_ui_begin("PAUSA", -1, -1, 140);
    if (fw_ui_button("Seguir"))         fw_scene_pop();
    if (fw_ui_button("Menu principal")) fw_scene_go(ESCENA_MENU);
    fw_ui_end();
}

int main(void)
{
    if (!fw_init("17 - Interfaz", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(20, 24, 36));
    FwFont letra = fw_font_load("assets/DejaVuSans.ttf", 10);
    fw_ui_set_font(letra);                /* sin esto usa la letra de depuracion */
    fw_ui_set_color(FW_UI_COLOR_ACCENT, fw_rgb(90, 200, 140));
    crear_pelotas();

    while (fw_frame()) {
        int escena = fw_scene_current();

        /* fondo: en la pausa las pelotas se quedan quietas */
        if (escena != ESCENA_PAUSA)
            mover_pelotas();
        dibujar_pelotas();

        /* interfaz */
        if (escena == ESCENA_MENU)
            mostrar_menu();
        else if (escena == ESCENA_OPCIONES)
            mostrar_opciones();
        else
            mostrar_juego(escena);
        if (escena == ESCENA_MENU && fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
    }

    fw_shutdown();
    return 0;
}
