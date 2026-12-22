/*
 * Ejemplo 45 - Grabar y repetir partidas, entrada simulada
 *
 * Juntar monedas con un circulo. Se puede grabar una partida y verla otra
 * vez identica (las monedas salen en los mismos lugares porque la semilla
 * del azar tambien se graba), o dejar jugar a un piloto automatico que
 * aprieta las flechas con fw_input_simulate_key, como si fuera una persona.
 * Si se graba mientras juega el piloto, la grabacion es suya.
 *
 *   Flechas / WASD   mover
 *   G                empezar / terminar de grabar (partida.rec)
 *   R                repetir la ultima grabacion (Esc la corta)
 *   P                piloto automatico si / no
 *   Esc              salir
 *
 * Para probar un juego sin tocarlo: FW_RECORD=partida.rec graba desde que
 * arranca y FW_REPLAY=partida.rec la repite y sale solo al terminar.
 *
 * Novedades: fw_record_start, fw_record_stop, fw_record_is_active,
 * fw_record_frames, fw_replay_start, fw_replay_stop, fw_replay_is_active,
 * fw_replay_frame, fw_replay_length, fw_replay_live_key,
 * fw_input_simulate_key.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO_PANTALLA  480     /* pantalla logica */
#define ALTO_PANTALLA   270
#define VELOCIDAD       130     /* pixeles por segundo */
#define RADIO_JUGADOR   8
#define RADIO_MONEDA    5
#define MONEDAS         5
#define ARCHIVO         "partida.rec"
#define DIRECCIONES     4

/* Las flechas que aprieta el piloto */
static const int32_t FLECHAS[DIRECCIONES] = { FW_KEY_RIGHT, FW_KEY_LEFT, FW_KEY_DOWN, FW_KEY_UP };

static float jugador_x, jugador_y;
static float monedas_x[MONEDAS], monedas_y[MONEDAS];
static int   puntos;
static float tiempo;
static bool  piloto;
static bool  sostenidas[DIRECCIONES];   /* flechas que el piloto tiene apretadas */

static void poner_moneda(int i)
{
    monedas_x[i] = fw_random_float(20, ANCHO_PANTALLA - 20);
    monedas_y[i] = fw_random_float(40, ALTO_PANTALLA - 20);
}

/* Todo vuelve al principio: grabar y repetir arrancan desde aca */
static void empezar_partida(void)
{
    fw_random_randomize();                 /* grabando, la semilla queda en el archivo */
    jugador_x = ANCHO_PANTALLA / 2.0f;
    jugador_y = ALTO_PANTALLA / 2.0f;
    puntos = 0;
    tiempo = 0;
    for (int i = 0; i < MONEDAS; i++)
        poner_moneda(i);
}

static void grabar(void)
{
    if (fw_record_is_active()) {
        fw_record_stop();
        return;
    }
    if (fw_record_start(ARCHIVO))
        empezar_partida();
}

/* El piloto suelta lo que tenia apretado: la repeticion trae su propia entrada */
static void apretar(int direccion, bool quiere)
{
    if (sostenidas[direccion] == quiere)
        return;
    fw_input_simulate_key(FLECHAS[direccion], quiere);   /* llega en el proximo frame */
    sostenidas[direccion] = quiere;
}

static void repetir(void)
{
    piloto = false;
    for (int d = 0; d < DIRECCIONES; d++)
        apretar(d, false);
    if (fw_replay_start(ARCHIVO))
        empezar_partida();
}

/* Va hacia la moneda mas cercana apretando flechas, como una persona */
static void pilotear(void)
{
    int cercana = 0;
    for (int i = 1; i < MONEDAS; i++) {
        float d = fw_distance(jugador_x, jugador_y, monedas_x[i], monedas_y[i]);
        if (d < fw_distance(jugador_x, jugador_y, monedas_x[cercana], monedas_y[cercana]))
            cercana = i;
    }
    float dx = monedas_x[cercana] - jugador_x;
    float dy = monedas_y[cercana] - jugador_y;
    apretar(0, dx > 3);
    apretar(1, dx < -3);
    apretar(2, dy > 3);
    apretar(3, dy < -3);
}

static void mover_jugador(float dt)
{
    jugador_x += fw_axis_x() * VELOCIDAD * dt;
    jugador_y += fw_axis_y() * VELOCIDAD * dt;
    jugador_x = fw_clamp(jugador_x, RADIO_JUGADOR, ANCHO_PANTALLA - RADIO_JUGADOR);
    jugador_y = fw_clamp(jugador_y, 30, ALTO_PANTALLA - RADIO_JUGADOR);
}

static void juntar_monedas(void)
{
    for (int i = 0; i < MONEDAS; i++) {
        float distancia = fw_distance(jugador_x, jugador_y, monedas_x[i], monedas_y[i]);
        if (distancia < RADIO_JUGADOR + RADIO_MONEDA) {
            puntos++;
            poner_moneda(i);
        }
    }
}

static void dibujar_juego(void)
{
    fw_clear(fw_rgb(24, 28, 36));
    for (int i = 0; i < MONEDAS; i++)
        fw_fill_circle(monedas_x[i], monedas_y[i], RADIO_MONEDA, fw_rgb(250, 210, 60));
    FwColor color = piloto ? fw_rgb(120, 220, 140) : fw_rgb(90, 150, 255);
    fw_fill_circle(jugador_x, jugador_y, RADIO_JUGADOR, color);
}

static void dibujar_interfaz(void)
{
    char texto[96];
    fw_fill_rect(0, 0, ANCHO_PANTALLA, 26, fw_rgba(0, 0, 0, 150));
    snprintf(texto, sizeof texto, "Puntos %d   Tiempo %.1f", puntos, tiempo);
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    if (fw_record_is_active()) {
        snprintf(texto, sizeof texto, "GRABANDO  %lld frames  (G termina)",
                 (long long)fw_record_frames());
        fw_draw_debug_text(texto, 4, 15, FW_RED);
    } else if (fw_replay_is_active()) {
        snprintf(texto, sizeof texto, "REPITIENDO  %lld / %lld  (Esc corta)",
                 (long long)fw_replay_frame(), (long long)fw_replay_length());
        fw_draw_debug_text(texto, 4, 15, fw_rgb(120, 200, 255));
    } else {
        fw_draw_debug_text("G grabar   R repetir   P piloto", 4, 15, fw_rgb(180, 180, 190));
    }
}

int main(void)
{
    if (!fw_init("45 - Grabar y repetir partidas", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
    empezar_partida();

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada: repitiendo, el teclado real no le llega al juego */
        if (fw_replay_is_active()) {
            if (fw_replay_live_key() == FW_KEY_ESCAPE)
                fw_replay_stop();
        } else {
            if (fw_was_key_pressed(FW_KEY_ESCAPE))
                fw_quit();
            if (fw_was_key_pressed(FW_KEY_G))
                grabar();
            if (fw_was_key_pressed(FW_KEY_R))
                repetir();
            if (fw_was_key_pressed(FW_KEY_P))
                piloto = !piloto;
            if (piloto) {
                pilotear();
            } else {
                for (int d = 0; d < DIRECCIONES; d++)
                    apretar(d, false);
            }
        }

        /* logica */
        tiempo += dt;
        mover_jugador(dt);
        juntar_monedas();

        /* dibujo */
        dibujar_juego();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
