/*
 * Ejemplo 86 - Rebobinar: volver el tiempo atras y ver de nuevo la jugada
 *
 * Caen piedras (al azar) y hay que esquivarlas. Con R el tiempo vuelve
 * atras; al soltarla se sigue desde ahi y lo de adelante se borra. El
 * azar tambien vuelve: si no te moves, caen las mismas piedras. Con
 * Espacio se ve de nuevo lo que paso en los ultimos 2 segundos.
 *
 *   flechas  mover     R  rebobinar (mantener)     Espacio  repeticion
 *
 * Novedades: fw_rewind_start, fw_rewind_set, fw_rewind_get,
 * fw_rewind_record, fw_rewind_back, fw_rewind_forward, fw_rewind_at_end,
 * fw_rewind_peek, fw_rewind_seconds.
 */
#include <fw/fw.h>
#include <stdio.h>
#include <stdlib.h>

#define ANCHO    320
#define ALTO     180
#define PIEDRAS  8
#define SEGUNDOS 5
#define NUMEROS  (5 + PIEDRAS * 3)

static int x = 160;
static int y = 150;
static int vida = 5;
static int espera = 0;
static int cuantas = 0;
static int piedra_x[PIEDRAS];
static int piedra_y[PIEDRAS];
static int piedra_v[PIEDRAS];
static int viendo = 0;

static void guardar(void)
{
    fw_rewind_set(0, x);
    fw_rewind_set(1, y);
    fw_rewind_set(2, vida);
    fw_rewind_set(3, espera);
    fw_rewind_set(4, cuantas);
    for (int i = 0; i < PIEDRAS; i++) {
        fw_rewind_set(5 + i * 3, piedra_x[i]);
        fw_rewind_set(6 + i * 3, piedra_y[i]);
        fw_rewind_set(7 + i * 3, piedra_v[i]);
    }
    fw_rewind_record();
}

static void cargar(void)
{
    x = (int)fw_rewind_get(0);
    y = (int)fw_rewind_get(1);
    vida = (int)fw_rewind_get(2);
    espera = (int)fw_rewind_get(3);
    cuantas = (int)fw_rewind_get(4);
    for (int i = 0; i < PIEDRAS; i++) {
        piedra_x[i] = (int)fw_rewind_get(5 + i * 3);
        piedra_y[i] = (int)fw_rewind_get(6 + i * 3);
        piedra_v[i] = (int)fw_rewind_get(7 + i * 3);
    }
}

static void sacar_piedra(int i)
{
    cuantas = cuantas - 1;
    piedra_x[i] = piedra_x[cuantas];
    piedra_y[i] = piedra_y[cuantas];
    piedra_v[i] = piedra_v[cuantas];
}

static void jugar(void)
{
    if (vida <= 0)
        return;
    if (fw_is_key_down(FW_KEY_LEFT) && x > 8)          x = x - 2;
    if (fw_is_key_down(FW_KEY_RIGHT) && x < ANCHO - 8) x = x + 2;
    if (fw_is_key_down(FW_KEY_UP) && y > 40)           y = y - 2;
    if (fw_is_key_down(FW_KEY_DOWN) && y < ALTO - 8)   y = y + 2;
    espera = espera - 1;
    if (espera <= 0 && cuantas < PIEDRAS) {
        piedra_x[cuantas] = fw_random_int(10, ANCHO - 10);
        piedra_y[cuantas] = -6;
        piedra_v[cuantas] = fw_random_int(1, 3);
        cuantas = cuantas + 1;
        espera = 14;
    }
    int i = 0;
    while (i < cuantas) {
        piedra_y[i] = piedra_y[i] + piedra_v[i];
        if (abs(piedra_x[i] - x) < 10 && abs(piedra_y[i] - y) < 10) {
            vida = vida - 1;
            sacar_piedra(i);
        } else if (piedra_y[i] > ALTO + 6) {
            sacar_piedra(i);
        } else {
            i = i + 1;
        }
    }
}

static void tiempo(void)
{
    if (viendo) {                                     /* repeticion: hacia adelante de a uno */
        fw_rewind_forward(1);
        cargar();
        if (fw_rewind_at_end())
            viendo = 0;
        return;
    }
    if (fw_was_key_pressed(FW_KEY_SPACE) && fw_rewind_back(120) > 0) {
        cargar();
        viendo = 1;
        return;
    }
    if (fw_is_key_down(FW_KEY_R)) {
        if (fw_rewind_back(2) > 0)                     /* el doble de rapido */
            cargar();
        return;
    }
    jugar();
    guardar();
}

static void dibujar(void)
{
    char texto[48];
    fw_clear(fw_rgb(26, 30, 40));
    for (int atras = 30; atras >= 10; atras = atras - 10) {     /* el rastro de antes */
        float fx = (float)fw_rewind_peek(atras, 0);
        float fy = (float)fw_rewind_peek(atras, 1);
        fw_fill_rect(fx - 5, fy - 5, 10, 10, fw_rgba(120, 170, 255, 50));
    }
    for (int i = 0; i < cuantas; i++)
        fw_fill_circle((float)piedra_x[i], (float)piedra_y[i], 6, fw_rgb(150, 120, 100));
    fw_fill_rect((float)x - 7, (float)y - 7, 14, 14, fw_rgb(120, 170, 255));
    snprintf(texto, sizeof texto, "vida %d", vida);
    fw_draw_debug_text(texto, 8, 8, FW_WHITE);
    fw_fill_rect(8, 20, 100, 4, fw_rgb(50, 56, 70));
    fw_fill_rect(8, 20, fw_rewind_seconds() * 100 / SEGUNDOS, 4, fw_rgb(120, 200, 255));
    if (viendo)
        fw_draw_debug_text("REPETICION", 120, 8, FW_YELLOW);
    else if (fw_is_key_down(FW_KEY_R))
        fw_draw_debug_text("<< REBOBINANDO", 120, 8, fw_rgb(120, 200, 255));
    else if (vida <= 0)
        fw_draw_debug_text("Perdiste. R para volver", 120, 8, fw_rgb(255, 120, 110));
}

int main(void)
{
    if (!fw_init("86 - Rebobinar", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    fw_random_seed(7);
    fw_rewind_start(SEGUNDOS, NUMEROS);
    guardar();

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        tiempo();
        dibujar();
    }

    fw_shutdown();
    return 0;
}
