/*
 * Ejemplo 73 - Red de accion: sala, prediccion e interpolacion
 *
 * Abrirlo dos (o mas) veces. Cada uno busca partidas en la red local; si no
 * encuentra ninguna, abre la suya (servidor) y los que vienen despues la
 * encuentran y entran. En la sala cada uno aprieta Enter cuando esta listo
 * y, con todos listos, el servidor arranca. En la arena cada uno mueve su
 * circulo: el servidor manda, cada cliente predice lo propio (no espera la
 * respuesta para moverse) y ve a los demas interpolados.
 *
 *   Flechas / WASD   mover              L   lag simulado: 0, 100 o 250 ms
 *   Enter            listo (en la sala) P   perder el 10% de los paquetes
 *   Esc              salir              O   prediccion si / no
 *
 * El aro es donde el servidor dice que esta cada uno. Sin prediccion el
 * propio circulo va detras del aro y se siente pesado; con prediccion va
 * adelante y el servidor lo alcanza.
 *
 * Novedades: fw_link_host, fw_link_connect, fw_link_discover, fw_link_poll,
 * fw_link_event_peer, fw_link_event_address, fw_link_me, fw_link_ping,
 * fw_link_simulate, fw_link_peer_count, fw_link_peer, fw_lobby_set_name,
 * fw_lobby_set_ready, fw_lobby_count, fw_lobby_player, fw_lobby_name,
 * fw_lobby_is_ready, fw_lobby_all_ready, fw_lobby_start, fw_lobby_started,
 * fw_replica_set, fw_replica_remove, fw_replica_next_input,
 * fw_replica_input_buttons, fw_replica_send_input, fw_replica_pending_count,
 * fw_replica_pending_buttons, fw_replica_count, fw_replica_id, fw_replica_x,
 * fw_replica_y, fw_replica_latest_x, fw_replica_latest_y.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO        480
#define ALTO         270
#define PUERTO       5000
#define PASOS        60          /* pasos por segundo, iguales en todos */
#define VELOCIDAD    120         /* pixeles por segundo */
#define RADIO        10
#define MAX_JUGADORES 33         /* numeros de par: el servidor es el 1 */
#define TIEMPO_BUSCAR 0.6f       /* segundos esperando respuestas de otras partidas */

#define IZQUIERDA 1
#define DERECHA   2
#define ARRIBA    4
#define ABAJO     8

enum { BUSCANDO, SALA, ARENA };

static const float LAGS[3] = { 0, 100, 250 };

static int   fase = BUSCANDO;
static float espera = TIEMPO_BUSCAR;
static bool  listo;
static bool  nombre_puesto;
static int   lag_elegido;
static bool  perdida;
static bool  prediccion = true;
static float jugador_x[MAX_JUGADORES];        /* servidor: la verdad */
static float jugador_y[MAX_JUGADORES];
static bool  hay_jugador[MAX_JUGADORES];
static float mio_x;                           /* cliente: lo propio, predicho */
static float mio_y;

static FwColor color_de(int par)
{
    if (par % 4 == 1)
        return fw_rgb(240, 200, 60);
    if (par % 4 == 2)
        return fw_rgb(90, 170, 250);
    if (par % 4 == 3)
        return fw_rgb(240, 100, 90);
    return fw_rgb(120, 220, 120);
}

static int botones_apretados(void)
{
    int botones = 0;
    if (fw_is_key_down(FW_KEY_LEFT) || fw_is_key_down(FW_KEY_A))
        botones |= IZQUIERDA;
    if (fw_is_key_down(FW_KEY_RIGHT) || fw_is_key_down(FW_KEY_D))
        botones |= DERECHA;
    if (fw_is_key_down(FW_KEY_UP) || fw_is_key_down(FW_KEY_W))
        botones |= ARRIBA;
    if (fw_is_key_down(FW_KEY_DOWN) || fw_is_key_down(FW_KEY_S))
        botones |= ABAJO;
    return botones;
}

/* Un paso de movimiento: lo usan el servidor (la verdad) y el cliente (la prediccion) */
static void mover(float *x, float *y, int botones)
{
    float paso = (float)VELOCIDAD / PASOS;
    if (botones & IZQUIERDA)
        *x -= paso;
    if (botones & DERECHA)
        *x += paso;
    if (botones & ARRIBA)
        *y -= paso;
    if (botones & ABAJO)
        *y += paso;
    *x = fw_clamp(*x, RADIO, ANCHO - RADIO);
    *y = fw_clamp(*y, 40 + RADIO, ALTO - RADIO);
}

static void agregar_jugador(int par)
{
    hay_jugador[par] = true;
    jugador_x[par] = 40.0f + par * 50;
    jugador_y[par] = 150;
}

static void sacar_jugador(int par)
{
    hay_jugador[par] = false;
    fw_replica_remove(par);
}

/* Nadie contesto: se abre una partida; si el puerto ya esta tomado, hay una aca */
static void dejar_de_buscar(void)
{
    if (fw_link_host(PUERTO, 8, "Arena del ejemplo 73")) {
        agregar_jugador(FW_LINK_SERVER);
    } else {
        fw_link_connect("127.0.0.1", PUERTO);
    }
    fase = SALA;
}

static void leer_red(void)
{
    int evento;
    while ((evento = fw_link_poll()) != FW_LINK_NONE) {
        int par = fw_link_event_peer();
        if (evento == FW_LINK_FOUND && fase == BUSCANDO) {
            fw_link_connect(fw_link_event_address(), 0);
            fase = SALA;
        }
        if (evento == FW_LINK_CONNECTED && fw_link_is_host()) {
            agregar_jugador(par);
            if (fase == ARENA)
                fw_lobby_start("arena");                 /* para el que entra tarde */
        }
        if (evento == FW_LINK_DISCONNECTED && fw_link_is_host())
            sacar_jugador(par);
        if (evento == FW_LINK_DISCONNECTED && par == FW_LINK_SERVER)
            fw_quit();                                   /* el servidor se fue */
    }
}

static void manejar_teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    if (fw_was_key_pressed(FW_KEY_L)) {
        lag_elegido = (lag_elegido + 1) % 3;
        fw_link_simulate(LAGS[lag_elegido], LAGS[lag_elegido] / 5, perdida ? 10 : 0);
    }
    if (fw_was_key_pressed(FW_KEY_P)) {
        perdida = !perdida;
        fw_link_simulate(LAGS[lag_elegido], LAGS[lag_elegido] / 5, perdida ? 10 : 0);
    }
    if (fw_was_key_pressed(FW_KEY_O))
        prediccion = !prediccion;
    if (fase == SALA && fw_was_key_pressed(FW_KEY_ENTER)) {
        listo = !listo;
        fw_lobby_set_ready(listo);
    }
}

static void actualizar_sala(void)
{
    if (!nombre_puesto && fw_link_me() != 0) {
        char nombre[32];
        snprintf(nombre, sizeof nombre, "Jugador %d", fw_link_me());
        fw_lobby_set_name(nombre);
        nombre_puesto = true;
    }
    if (fw_link_is_host() && fw_lobby_all_ready())
        fw_lobby_start("arena");
    if (fw_lobby_started())
        fase = ARENA;
}

/* El servidor aplica las entradas de cada cliente, mueve lo suyo y manda la foto */
static void paso_servidor(void)
{
    mover(&jugador_x[FW_LINK_SERVER], &jugador_y[FW_LINK_SERVER], botones_apretados());
    for (int i = 0; i < fw_link_peer_count(); i++) {
        int par = fw_link_peer(i);
        while (fw_replica_next_input(par))
            mover(&jugador_x[par], &jugador_y[par], fw_replica_input_buttons());
    }
    for (int par = 1; par < MAX_JUGADORES; par++) {
        if (hay_jugador[par])
            fw_replica_set(par, jugador_x[par], jugador_y[par], 0, 0);
    }
}

/* El cliente manda lo que aprieta y predice: lo ultimo del servidor + lo no confirmado */
static void paso_cliente(void)
{
    int yo = fw_link_me();
    fw_replica_send_input(botones_apretados(), 0, 0);
    if (!fw_replica_exists(yo))
        return;
    mio_x = fw_replica_latest_x(yo);
    mio_y = fw_replica_latest_y(yo);
    for (int i = 0; i < fw_replica_pending_count(); i++)
        mover(&mio_x, &mio_y, fw_replica_pending_buttons(i));
}

static void dibujar_sala(void)
{
    fw_draw_debug_text("SALA DE ESPERA", 180, 60, FW_WHITE);
    for (int i = 0; i < fw_lobby_count(); i++) {
        int par = fw_lobby_player(i);
        const char *estado = fw_lobby_is_ready(par) ? "listo" : "...";
        char linea[64];
        snprintf(linea, sizeof linea, "%-12s %s", fw_lobby_name(par), estado);
        fw_draw_debug_text(linea, 160, 90 + i * 14, color_de(par));
    }
    fw_draw_debug_text("Enter: listo", 180, 220, fw_rgb(160, 160, 170));
}

static void dibujar_jugador(int id)
{
    float x = fw_replica_x(id);
    float y = fw_replica_y(id);
    bool propio = id == fw_link_me() && !fw_link_is_host();
    if (propio && prediccion) {
        x = mio_x;
        y = mio_y;
    }
    if (propio && !prediccion) {
        x = fw_replica_latest_x(id);
        y = fw_replica_latest_y(id);
    }
    fw_fill_circle(x, y, RADIO, color_de(id));
    fw_draw_circle(fw_replica_latest_x(id), fw_replica_latest_y(id), RADIO + 3, FW_WHITE);
}

static void dibujar_arena(void)
{
    fw_fill_rect(0, 40, ANCHO, ALTO - 40, fw_rgb(30, 34, 44));
    for (int i = 0; i < fw_replica_count(); i++)
        dibujar_jugador(fw_replica_id(i));
}

static void dibujar_estado(void)
{
    char linea[128];
    const char *papel = fw_link_is_host() ? "servidor" : "cliente";
    float ping = fw_link_is_host() ? 0 : fw_link_ping(FW_LINK_SERVER);
    snprintf(linea, sizeof linea, "%s %d  ping %3.0f ms  lag %3.0f  perdida %s  prediccion %s",
             papel, fw_link_me(), ping, LAGS[lag_elegido], perdida ? "10%" : "no",
             prediccion ? "si" : "no");
    fw_draw_debug_text(linea, 6, 8, FW_WHITE);
    snprintf(linea, sizeof linea, "sin confirmar: %d   L lag  P perdida  O prediccion",
             fw_replica_pending_count());
    fw_draw_debug_text(linea, 6, 22, fw_rgb(160, 160, 170));
}

int main(void)
{
    if (!fw_init("73 - Red de accion", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    fw_set_fixed_step(PASOS);
    fw_link_discover(PUERTO);

    while (fw_frame()) {
        leer_red();
        manejar_teclas();
        if (fase == BUSCANDO) {
            espera -= fw_delta();
            if (espera <= 0)
                dejar_de_buscar();
        }
        if (fase == SALA)
            actualizar_sala();
        while (fw_fixed_update()) {
            if (fase == ARENA && fw_link_is_host())
                paso_servidor();
            if (fase == ARENA && !fw_link_is_host())
                paso_cliente();
        }
        fw_clear(fw_rgb(16, 18, 24));
        if (fase == BUSCANDO)
            fw_draw_debug_text("buscando partidas...", 170, 130, FW_WHITE);
        if (fase == SALA)
            dibujar_sala();
        if (fase == ARENA)
            dibujar_arena();
        dibujar_estado();
    }

    fw_shutdown();
    return 0;
}
