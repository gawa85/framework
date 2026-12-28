/*
 * Ejemplo 81 - Rollback: pelea en red sin esperar al otro
 *
 * Dos luchadores en una arena. El jugador 2 "llega tarde": sus botones
 * tardan unos frames, como en una red con demora. El motor adivina lo que
 * hizo (lo mismo que antes), simula igual, y cuando llegan sus botones de
 * verdad vuelve atras y corrige en el mismo cuadro. Arriba se ve cuantas
 * correcciones hubo y cuantos frames tuvo que rehacer.
 *
 *   Jugador 1: A D mover, W saltar, F golpe
 *   Jugador 2: flechas, Enter golpe
 *   L  demora del jugador 2 (0, 4 u 8 frames)
 *   H  ser servidor    C  conectarse a esta PC (en red cada uno usa A D W F)
 *   Esc  salir
 *
 * Novedades: fw_rollback_start, fw_rollback_set_input, fw_rollback_next_frame,
 * fw_rollback_input, fw_rollback_get, fw_rollback_set, fw_rollback_random,
 * fw_rollback_resimulating, fw_rollback_set_lag, fw_rollback_rollbacks,
 * fw_rollback_last_depth, fw_rollback_confirmed_frame, fw_rollback_me.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO     320
#define ALTO      180
#define PUERTO    5300
#define DEMORA    2
#define PISO      140

/* Botones: un bit cada uno */
#define IZQUIERDA 1
#define DERECHA   2
#define SALTO     4
#define GOLPE     8

/* El estado vive en el motor: 5 enteros por luchador */
#define X         0
#define Y         1
#define VY        2
#define VIDA      3
#define ESPERA    4
#define CAMPOS    5
#define ESTADO    (CAMPOS * 2)

static const int DEMORAS[3] = { 0, 4, 8 };
static int       demora = 1;
static FwSound   golpe;

static int campo(int jugador, int cual)
{
    return fw_rollback_get(jugador * CAMPOS + cual);
}

static void poner(int jugador, int cual, int valor)
{
    fw_rollback_set(jugador * CAMPOS + cual, valor);
}

static void empezar_sin_red(void)
{
    fw_rollback_start(2, DEMORA, ESTADO);
    fw_rollback_set_lag(1, DEMORAS[demora]);
}

static int botones_jugador_1(void)
{
    int b = 0;
    if (fw_is_key_down(FW_KEY_A))
        b |= IZQUIERDA;
    if (fw_is_key_down(FW_KEY_D))
        b |= DERECHA;
    if (fw_is_key_down(FW_KEY_W))
        b |= SALTO;
    if (fw_is_key_down(FW_KEY_F))
        b |= GOLPE;
    return b;
}

static int botones_jugador_2(void)
{
    int b = 0;
    if (fw_is_key_down(FW_KEY_LEFT))
        b |= IZQUIERDA;
    if (fw_is_key_down(FW_KEY_RIGHT))
        b |= DERECHA;
    if (fw_is_key_down(FW_KEY_UP))
        b |= SALTO;
    if (fw_is_key_down(FW_KEY_ENTER))
        b |= GOLPE;
    return b;
}

/* ---- La simulacion: solo enteros, solo con lo que guarda el motor ---- */
static void mover(int j, int botones)
{
    int x = campo(j, X);
    if (botones & IZQUIERDA)
        x -= 2;
    if (botones & DERECHA)
        x += 2;
    if (x < 10)
        x = 10;
    if (x > ANCHO - 26)
        x = ANCHO - 26;
    poner(j, X, x);
    int y = campo(j, Y);
    int vy = campo(j, VY);
    if ((botones & SALTO) && y == PISO)
        vy = -7;
    y += vy;
    vy += 1;
    if (y >= PISO) {
        y = PISO;
        vy = 0;
    }
    poner(j, Y, y);
    poner(j, VY, vy);
}

static void pegar(int j, int botones)
{
    int otro = 1 - j;
    int espera = campo(j, ESPERA);
    if (espera > 0) {
        poner(j, ESPERA, espera - 1);
        return;
    }
    if (!(botones & GOLPE))
        return;
    poner(j, ESPERA, 20);
    int distancia = campo(otro, X) - campo(j, X);
    if (distancia < -28 || distancia > 28)
        return;
    int dano = 10 + fw_rollback_random(6);
    poner(otro, VIDA, campo(otro, VIDA) - dano);
    if (distancia > 0)
        poner(otro, X, campo(otro, X) + 12);
    else
        poner(otro, X, campo(otro, X) - 12);
    if (!fw_rollback_resimulating())       /* al corregir no se repite el sonido */
        fw_sound_play(golpe);
}

static void simular_frame(void)
{
    if (fw_rollback_frame() == 0) {
        for (int j = 0; j < 2; j++) {
            poner(j, X, 80 + j * 140);
            poner(j, Y, PISO);
            poner(j, VIDA, 100);
        }
    }
    for (int j = 0; j < 2; j++)
        mover(j, fw_rollback_input(j));
    for (int j = 0; j < 2; j++)
        pegar(j, fw_rollback_input(j));
    for (int j = 0; j < 2; j++) {
        if (campo(j, VIDA) <= 0)
            poner(j, VIDA, 100);
    }
}

/* ---- Teclas y red ---- */
static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    if (fw_was_key_pressed(FW_KEY_L) && !fw_net_is_connected()) {
        demora = (demora + 1) % 3;
        fw_rollback_set_lag(1, DEMORAS[demora]);
    }
    if (fw_was_key_pressed(FW_KEY_H)) {
        fw_rollback_stop();
        fw_net_host(PUERTO, 1);
    }
    if (fw_was_key_pressed(FW_KEY_C)) {
        fw_rollback_stop();
        fw_net_connect("127.0.0.1", PUERTO);
    }
    int evento;
    while ((evento = fw_net_poll()) != FW_NET_NONE) {
        if (evento == FW_NET_CONNECTED && fw_net_is_host())
            fw_rollback_start(2, DEMORA, ESTADO);
    }
}

static void dar_botones(void)
{
    if (fw_net_is_connected()) {
        fw_rollback_set_input(fw_rollback_me(), botones_jugador_1());
        return;
    }
    fw_rollback_set_input(0, botones_jugador_1());
    fw_rollback_set_input(1, botones_jugador_2());
}

/* ---- Dibujo ---- */
static void dibujar_luchador(int j, FwColor color)
{
    float x = (float)campo(j, X);
    float y = (float)campo(j, Y);
    fw_fill_rect(x, y - 24, 16, 24, color);
    if (campo(j, ESPERA) > 14)
        fw_fill_rect(x - 8, y - 16, 32, 4, FW_WHITE);
    float barra = (float)campo(j, VIDA);
    fw_fill_rect(10.0f + (float)j * 170, 28, barra * 1.4f, 6, color);
}

static void dibujar_datos(void)
{
    char linea[96];
    if (fw_net_is_connected())
        snprintf(linea, sizeof linea, "en red: soy el jugador %d", fw_rollback_me() + 1);
    else
        snprintf(linea, sizeof linea, "demora del jugador 2: %d frames (L)", DEMORAS[demora]);
    fw_draw_debug_text(linea, 4, 4, FW_WHITE);
    snprintf(linea, sizeof linea, "correcciones %d (la ultima rehizo %d)",
             fw_rollback_rollbacks(), fw_rollback_last_depth());
    fw_draw_debug_text(linea, 4, 14, fw_rgb(200, 200, 120));
    int adivinados = fw_rollback_frame() + 1 - fw_rollback_confirmed_frame();
    snprintf(linea, sizeof linea, "frames adivinados ahora: %d", adivinados);
    fw_draw_debug_text(linea, 4, 44, fw_rgb(160, 160, 160));
    if (fw_rollback_waiting())
        fw_draw_debug_text("esperando al otro...", 4, 164, fw_rgb(250, 150, 120));
}

int main(void)
{
    if (!fw_init("81 - Rollback", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    golpe = fw_sound_synth("wave=noise lowpass=1200 duration=0.08 release=0.06");
    empezar_sin_red();

    while (fw_frame()) {
        teclas();
        dar_botones();
        while (fw_rollback_next_frame())
            simular_frame();
        fw_clear(fw_rgb(24, 22, 30));
        fw_fill_rect(0, PISO, ANCHO, ALTO - PISO, fw_rgb(60, 50, 44));
        if (fw_rollback_running()) {
            dibujar_luchador(0, fw_rgb(90, 160, 240));
            dibujar_luchador(1, fw_rgb(240, 110, 90));
        }
        dibujar_datos();
    }

    fw_net_close();
    fw_shutdown();
    return 0;
}
