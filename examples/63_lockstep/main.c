/*
 * Ejemplo 63 - Lockstep: estrategia en red
 *
 * Dos ejercitos de 8 unidades. Por la red no viaja donde esta cada unidad:
 * solo las ordenes ("mover 120 80"). Las dos maquinas simulan lo mismo,
 * paso a paso, con numeros enteros, y comparan un resumen del estado para
 * saber que siguen iguales. Solo (S) el otro ejercito lo mueve un bot que
 * usa el azar dentro de los pasos: con la misma semilla hace lo mismo.
 *
 *   S         jugar solo (contra el bot)
 *   H         ser servidor (puerto 5050); Enter arranca con los conectados
 *   J         unirse a un servidor en esta maquina (127.0.0.1)
 *   Click     mandar mis unidades ahi
 *   Esc       salir
 *
 * Para probar en red: abrir dos veces el ejemplo, H en una y J en la otra,
 * y Enter en la del servidor.
 *
 * Novedades: fw_lockstep_start, fw_lockstep_running, fw_lockstep_players,
 * fw_lockstep_me, fw_lockstep_seed, fw_lockstep_send, fw_lockstep_next_tick,
 * fw_lockstep_tick, fw_lockstep_command_count, fw_lockstep_command_player,
 * fw_lockstep_command_text, fw_lockstep_checksum, fw_lockstep_mix,
 * fw_lockstep_desync_tick, fw_lockstep_waiting, fw_lockstep_waiting_for,
 * fw_lockstep_alpha, fw_lockstep_player_left.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO      480
#define ALTO       270
#define PUERTO     5050
#define PASOS      20            /* pasos de simulacion por segundo */
#define DEMORA     3             /* las ordenes se ejecutan 3 pasos despues */
#define EJERCITOS  2
#define UNIDADES   8
#define ESCALA     16            /* posiciones en 1/16 de pixel: enteros exactos */
#define RAPIDEZ    48            /* 1/16 de pixel por paso */

typedef struct {
    int x, y;                    /* ahora (en 1/16 de pixel) */
    int antes_x, antes_y;        /* en el paso anterior: para dibujar suave */
    int destino_x, destino_y;
} Unidad;

enum { MENU, ESPERANDO, JUGANDO };

static Unidad tropas[EJERCITOS][UNIDADES];
static int    estado = MENU;
static bool   hay_bot;
static uint32_t resumen;
static FwColor  colores[EJERCITOS];

/* ---- Simulacion: solo enteros, solo dentro de los pasos ------------------- */

static void preparar_ejercitos(void)
{
    for (int e = 0; e < EJERCITOS; e++) {
        for (int i = 0; i < UNIDADES; i++) {
            Unidad *u = &tropas[e][i];
            u->x = (60 + e * 360 + (i % 2) * 20) * ESCALA;
            u->y = (60 + (i / 2) * 40) * ESCALA;
            u->antes_x = u->x;
            u->antes_y = u->y;
            u->destino_x = u->x;
            u->destino_y = u->y;
        }
    }
}

/* En formacion: dos columnas alrededor del punto */
static void mandar(int ejercito, int x, int y)
{
    for (int i = 0; i < UNIDADES; i++) {
        Unidad *u = &tropas[ejercito][i];
        u->destino_x = (x - 10 + (i % 2) * 20) * ESCALA;
        u->destino_y = (y - 45 + (i / 2) * 30) * ESCALA;
    }
}

static int acercar(int desde, int hasta)
{
    if (hasta > desde + RAPIDEZ)
        return desde + RAPIDEZ;
    if (hasta < desde - RAPIDEZ)
        return desde - RAPIDEZ;
    return hasta;
}

static void ejecutar_orden(int jugador, const char *orden)
{
    int x = 0;
    int y = 0;
    if (sscanf(orden, "mover %d %d", &x, &y) == 2 && jugador < EJERCITOS)
        mandar(jugador, x, y);
}

static void simular_paso(void)
{
    for (int i = 0; i < fw_lockstep_command_count(); i++)
        ejecutar_orden(fw_lockstep_command_player(i), fw_lockstep_command_text(i));
    if (hay_bot && fw_lockstep_tick() % 40 == 0) {          /* el bot: azar dentro del paso */
        /* primero x y despues y, en lineas aparte: el orden tiene que ser fijo */
        int x = fw_random_int(60, ANCHO - 60);
        int y = fw_random_int(90, ALTO - 50);
        mandar(1, x, y);
    }
    resumen = 0;
    for (int e = 0; e < EJERCITOS; e++) {
        for (int i = 0; i < UNIDADES; i++) {
            Unidad *u = &tropas[e][i];
            u->antes_x = u->x;
            u->antes_y = u->y;
            u->x = acercar(u->x, u->destino_x);
            u->y = acercar(u->y, u->destino_y);
            resumen = fw_lockstep_mix(resumen, u->x);
            resumen = fw_lockstep_mix(resumen, u->y);
        }
    }
    fw_lockstep_checksum(resumen);
}

/* ---- Arranque y red ---------------------------------------------------------- */

static void empezar(void)
{
    fw_random_seed(fw_lockstep_seed());
    preparar_ejercitos();
    hay_bot = fw_lockstep_players() == 1;
    estado = JUGANDO;
}

static void atender_menu(void)
{
    if (fw_was_key_pressed(FW_KEY_S)) {
        fw_lockstep_start(PASOS, DEMORA, 1234);
        empezar();
    }
    if (fw_was_key_pressed(FW_KEY_H) && fw_net_host(PUERTO, 3))
        estado = ESPERANDO;
    if (fw_was_key_pressed(FW_KEY_J) && fw_net_connect("127.0.0.1", PUERTO))
        estado = ESPERANDO;
}

static void atender_espera(void)
{
    while (fw_net_poll() != FW_NET_NONE) {
    }
    if (fw_net_is_host() && fw_was_key_pressed(FW_KEY_ENTER)) {
        fw_lockstep_start(PASOS, DEMORA, (uint32_t)fw_random_int(1, 1000000));
        empezar();
    }
    if (!fw_net_is_host() && fw_lockstep_running())        /* llego el aviso del servidor */
        empezar();
}

/* ---- Dibujo -------------------------------------------------------------------- */

static void dibujar_unidades(void)
{
    float alfa = fw_lockstep_alpha();
    for (int e = 0; e < EJERCITOS; e++) {
        for (int i = 0; i < UNIDADES; i++) {
            const Unidad *u = &tropas[e][i];
            float x = fw_lerp((float)u->antes_x, (float)u->x, alfa) / ESCALA;
            float y = fw_lerp((float)u->antes_y, (float)u->y, alfa) / ESCALA;
            fw_fill_circle(x, y, 7, colores[e]);
            fw_draw_circle(x, y, 7, fw_rgb(20, 20, 30));
        }
    }
}

static void dibujar_datos(void)
{
    char linea[128];
    fw_fill_rect(0, 0, ANCHO, 26, fw_rgba(0, 0, 0, 170));
    snprintf(linea, sizeof linea, "paso %d   jugadores %d   yo %d   resumen %08X",
             fw_lockstep_tick(), fw_lockstep_players(), fw_lockstep_me(), resumen);
    fw_draw_debug_text(linea, 4, 4, FW_WHITE);
    const char *aviso = "iguales en todas las maquinas";
    FwColor color = fw_rgb(150, 230, 150);
    if (fw_lockstep_waiting()) {
        snprintf(linea, sizeof linea, "esperando al jugador %d...", fw_lockstep_waiting_for());
        aviso = linea;
        color = fw_rgb(240, 220, 120);
    }
    if (fw_lockstep_player_left(1 - fw_lockstep_me()) && fw_lockstep_players() > 1) {
        aviso = "el otro jugador se fue";
        color = fw_rgb(240, 220, 120);
    }
    if (fw_lockstep_desync_tick() >= 0) {
        snprintf(linea, sizeof linea, "DESINCRONIZADOS desde el paso %d",
                 fw_lockstep_desync_tick());
        aviso = linea;
        color = fw_rgb(255, 90, 90);
    }
    fw_draw_debug_text(aviso, 4, 15, color);
}

static void dibujar_menu(void)
{
    fw_draw_debug_text("LOCKSTEP", 200, 70, FW_WHITE);
    if (estado == MENU) {
        fw_draw_debug_text("S  jugar solo (contra el bot)", 120, 110, fw_rgb(220, 220, 230));
        fw_draw_debug_text("H  ser servidor", 120, 126, fw_rgb(220, 220, 230));
        fw_draw_debug_text("J  unirse (127.0.0.1)", 120, 142, fw_rgb(220, 220, 230));
        return;
    }
    char linea[96];
    if (fw_net_is_host()) {
        snprintf(linea, sizeof linea, "servidor: %d conectados. Enter para empezar",
                 fw_net_peer_count());
        fw_draw_debug_text(linea, 90, 120, fw_rgb(240, 220, 120));
        return;
    }
    const char *texto = "conectando...";
    if (fw_net_is_connected())
        texto = "conectado: esperando que empiece el servidor";
    fw_draw_debug_text(texto, 90, 120, fw_rgb(240, 220, 120));
}

int main(void)
{
    if (!fw_init("63 - Lockstep", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
    colores[0] = fw_rgb(90, 140, 240);
    colores[1] = fw_rgb(224, 96, 74);

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        fw_clear(fw_rgb(34, 44, 36));
        if (estado == MENU)
            atender_menu();
        else if (estado == ESPERANDO)
            atender_espera();
        if (estado != JUGANDO) {
            dibujar_menu();
            continue;
        }

        if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) {        /* la orden viaja; no se mueve nada aca */
            char orden[48];
            snprintf(orden, sizeof orden, "mover %d %d", (int)fw_mouse_x(), (int)fw_mouse_y());
            fw_lockstep_send(orden);
        }
        while (fw_net_poll() != FW_NET_NONE) {
        }
        while (fw_lockstep_next_tick())
            simular_paso();
        dibujar_unidades();
        dibujar_datos();
    }

    fw_net_close();
    fw_shutdown();
    return 0;
}
