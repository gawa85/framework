/*
 * Ejemplo 20 - Datos (JSON) y orden por profundidad
 *
 * Un personaje camina por un pueblo con arboles y casas y junta monedas.
 *
 *   Flechas / WASD   caminar
 *   F5               guardar la partida (posicion, monedas, tiempo)
 *   F9               cargar la partida guardada
 *   R                recargar assets/mundo.json sin cerrar el juego
 *
 * El mundo (arboles, casas, monedas) sale de assets/mundo.json: se edita a
 * mano y R lo recarga (contenido por datos). La partida es otro .json, en la
 * carpeta del usuario. Entre los arboles, el personaje pasa por delante o
 * por detras segun donde tiene los pies: fw_sort_depth(y de los pies).
 *
 * Novedades: fw_data_* y fw_sort_begin / fw_sort_depth / fw_sort_end.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_MONEDAS  32
#define ANCHO_MUNDO  640
#define ALTO_MUNDO   360
#define VELOCIDAD    80        /* pixeles por segundo */
#define ALCANCE      10        /* pixeles: mas cerca, la moneda se junta */

static FwData mundo;                       /* lo que se leyo de mundo.json */
static char   archivo_partida[600];
static float  jugador_x, jugador_y;        /* los pies del personaje */
static float  tiempo = 0;                  /* segundos jugados */
static bool   juntada[MAX_MONEDAS];        /* por numero de moneda */
static char   mensaje[128] = "";
static float  segundos_mensaje = 0;        /* cuanto mas se ve el mensaje */

/* Un numero de un elemento de una lista: campo(mundo, "casas", 2, "x") lee "casas[2].x". */
static float campo(FwData datos, const char *lista, int i, const char *nombre)
{
    char camino[80];
    snprintf(camino, sizeof camino, "%s[%d].%s", lista, i, nombre);
    return (float)fw_data_get_number(datos, camino, 0);
}

static void mostrar_mensaje(const char *texto, float segundos)
{
    snprintf(mensaje, sizeof mensaje, "%s", texto);
    segundos_mensaje = segundos;
}

static void preparar_teclas(void)
{
    fw_action_bind_key("izquierda", FW_KEY_LEFT);
    fw_action_bind_key("izquierda", FW_KEY_A);
    fw_action_bind_key("derecha", FW_KEY_RIGHT);
    fw_action_bind_key("derecha", FW_KEY_D);
    fw_action_bind_key("arriba", FW_KEY_UP);
    fw_action_bind_key("arriba", FW_KEY_W);
    fw_action_bind_key("abajo", FW_KEY_DOWN);
    fw_action_bind_key("abajo", FW_KEY_S);
}

/* Cuantas monedas hay en el mundo (las que entran en la lista). */
static int contar_monedas(void)
{
    int monedas = fw_data_count(mundo, "monedas");
    if (monedas > MAX_MONEDAS)
        monedas = MAX_MONEDAS;
    return monedas;
}

static void mover_jugador(float dt)
{
    float avance = VELOCIDAD * dt;
    float direccion_x = fw_action_axis("izquierda", "derecha");    /* -1, 0 o 1 */
    float direccion_y = fw_action_axis("arriba", "abajo");
    jugador_x = fw_clamp(jugador_x + direccion_x * avance, 5, ANCHO_MUNDO - 5);
    jugador_y = fw_clamp(jugador_y + direccion_y * avance, 16, ALTO_MUNDO - 5);
}

static void juntar_monedas(int monedas)
{
    for (int i = 0; i < monedas; i++) {
        float x = campo(mundo, "monedas", i, "x");
        float y = campo(mundo, "monedas", i, "y");
        if (!juntada[i] && fw_distance(jugador_x, jugador_y, x, y) < ALCANCE)
            juntada[i] = true;
    }
}

/* La partida es un objeto JSON armado con caminos ("jugador.x", ...). */
static void guardar_partida(int monedas)
{
    FwData partida = fw_data_create();
    fw_data_set_number(partida, "jugador.x", jugador_x);
    fw_data_set_number(partida, "jugador.y", jugador_y);
    fw_data_set_number(partida, "tiempo", tiempo);
    fw_data_set_list(partida, "monedas_juntadas");
    for (int i = 0; i < monedas; i++) {
        if (juntada[i])
            fw_data_set_number(partida, "monedas_juntadas[]", i);   /* [] = agregar al final */
    }

    if (fw_data_save(partida, archivo_partida))
        mostrar_mensaje("Partida guardada", 2);
    else
        mostrar_mensaje("No se pudo guardar", 2);
    fw_data_free(partida);
}

static void cargar_partida(void)
{
    FwData partida = fw_data_load(archivo_partida);
    if (!partida) {
        mostrar_mensaje("Todavia no hay partida guardada", 2);
        return;
    }
    jugador_x = (float)fw_data_get_number(partida, "jugador.x", jugador_x);
    jugador_y = (float)fw_data_get_number(partida, "jugador.y", jugador_y);
    tiempo = (float)fw_data_get_number(partida, "tiempo", 0);

    for (int i = 0; i < MAX_MONEDAS; i++)
        juntada[i] = false;
    int juntadas = fw_data_count(partida, "monedas_juntadas");
    for (int i = 0; i < juntadas; i++) {
        char camino[64];
        snprintf(camino, sizeof camino, "monedas_juntadas[%d]", i);
        int moneda = (int)fw_data_get_number(partida, camino, -1);
        if (moneda >= 0 && moneda < MAX_MONEDAS)
            juntada[moneda] = true;
    }
    fw_data_free(partida);
    mostrar_mensaje("Partida cargada", 2);
}

/* Si el archivo tiene un error, sigue el mundo de antes. */
static void recargar_mundo(void)
{
    FwData nuevo = fw_data_load("assets/mundo.json");
    if (nuevo) {
        fw_data_free(mundo);
        mundo = nuevo;
        mostrar_mensaje("mundo.json recargado", 3);
    } else {
        char error[101];                                /* el error, hasta 100 letras */
        snprintf(error, sizeof error, "%s", fw_last_error());
        mostrar_mensaje(error, 3);
    }
}

/* Con un nombre que no conoce, la casa queda gris. */
static FwColor color_de(const char *nombre)
{
    if (strcmp(nombre, "rojo") == 0)
        return fw_rgb(170, 70, 60);
    if (strcmp(nombre, "azul") == 0)
        return fw_rgb(70, 100, 170);
    return fw_rgb(150, 150, 150);
}

static void dibujar_casas(void)
{
    int casas = fw_data_count(mundo, "casas");
    for (int i = 0; i < casas; i++) {
        float x = campo(mundo, "casas", i, "x");
        float y = campo(mundo, "casas", i, "y");
        float ancho = campo(mundo, "casas", i, "w");
        float alto = campo(mundo, "casas", i, "h");
        char camino[64];
        snprintf(camino, sizeof camino, "casas[%d].color", i);
        FwColor color = color_de(fw_data_get_text(mundo, camino, ""));

        fw_sort_depth(y + alto);                               /* la base de la casa */
        fw_fill_rect(x, y, ancho, alto, color);
        fw_fill_triangle(x - 4, y, x + ancho / 2, y - 18, x + ancho + 4, y, fw_rgb(90, 50, 40));
        fw_fill_rect(x + ancho / 2 - 5, y + alto - 14, 10, 14, fw_rgb(60, 40, 30));   /* puerta */
    }
}

static void dibujar_arbol(float x, float y)
{
    fw_fill_rect(x - 2, y - 14, 4, 14, fw_rgb(100, 70, 40));
    fw_fill_circle(x, y - 22, 12, fw_rgb(40, 120, 60));
    fw_fill_circle(x - 4, y - 25, 6, fw_rgb(60, 150, 80));
}

static void dibujar_arboles(void)
{
    int arboles = fw_data_count(mundo, "arboles");
    for (int i = 0; i < arboles; i++) {
        float x = campo(mundo, "arboles", i, "x");
        float y = campo(mundo, "arboles", i, "y");
        fw_sort_depth(y);                                      /* los pies del arbol */
        dibujar_arbol(x, y);
    }
}

static void dibujar_monedas(int monedas)
{
    for (int i = 0; i < monedas; i++) {
        if (juntada[i])
            continue;
        float x = campo(mundo, "monedas", i, "x");
        float y = campo(mundo, "monedas", i, "y");
        fw_sort_depth(y);
        fw_fill_circle(x, y - 3, 3, fw_rgb(250, 210, 60));
    }
}

static void dibujar_jugador(void)
{
    fw_sort_depth(jugador_y);                                  /* los pies del personaje */
    fw_fill_rect(jugador_x - 5, jugador_y - 14, 10, 14, fw_rgb(60, 80, 200));
    fw_fill_circle(jugador_x, jugador_y - 17, 4, fw_rgb(240, 200, 160));
}

static void dibujar_interfaz(int monedas)
{
    int juntadas = 0;
    for (int i = 0; i < monedas; i++) {
        if (juntada[i])
            juntadas++;
    }
    char texto[96];
    snprintf(texto, sizeof texto, "Monedas %d/%d   %.0f s", juntadas, monedas, tiempo);
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    fw_draw_debug_text("F5 guardar  F9 cargar  R recargar mundo", 4, 170, fw_rgb(230, 240, 220));
    if (segundos_mensaje > 0)
        fw_draw_debug_text(mensaje, 4, 16, FW_YELLOW);
}

int main(void)
{
    if (!fw_init("20 - Datos y profundidad", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(90, 140, 70));

    mundo = fw_data_load("assets/mundo.json");
    if (!mundo) {
        printf("%s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    snprintf(archivo_partida, sizeof archivo_partida, "%spartida.json",
             fw_save_path("fw-ejemplos", "20_datos"));
    jugador_x = (float)fw_data_get_number(mundo, "inicio.x", 100);
    jugador_y = (float)fw_data_get_number(mundo, "inicio.y", 100);

    preparar_teclas();
    fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);

    while (fw_frame()) {
        float dt = fw_delta();
        tiempo += dt;
        segundos_mensaje -= dt;

        /* logica */
        mover_jugador(dt);
        int monedas = contar_monedas();
        juntar_monedas(monedas);

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_F5)) guardar_partida(monedas);
        if (fw_was_key_pressed(FW_KEY_F9)) cargar_partida();
        if (fw_was_key_pressed(FW_KEY_R))  recargar_mundo();

        /* dibujo: lo de aca adentro se ordena por profundidad */
        fw_camera_follow(jugador_x, jugador_y, 6);
        fw_sort_begin();
        dibujar_casas();
        dibujar_arboles();
        dibujar_monedas(monedas);
        dibujar_jugador();
        fw_sort_end();

        /* interfaz, en coordenadas de pantalla */
        fw_camera_reset();
        dibujar_interfaz(monedas);
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
