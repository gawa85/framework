/*
 * Ejemplo 74 - Punto fijo: la misma partida en cualquier maquina
 *
 * Dos copias de la misma simulacion, con los mismos numeros al azar: 60
 * bichos que giran, rebotan en las paredes, cada tanto miran al centro y no
 * lo pisan. La de la izquierda usa punto fijo (fw_fx_*, solo enteros); la de
 * la derecha, float. Arriba esta el resumen de cada una: el de punto fijo
 * da lo mismo en C, Python y Pascal (y en cualquier computadora); el de
 * float cambia con el lenguaje (Python cuenta con double) y con la maquina.
 * En una partida en lockstep esa diferencia termina siendo otra partida.
 *
 *   Espacio  pausa      R  empezar de nuevo      Esc  salir
 *
 * Al salir se escribe el resumen en la consola, para comparar.
 * Para que de igual en todos los lenguajes: dividir con fw_fx_div o
 * multiplicar con fw_fx_mul (el / de Python redondea distinto que el de C).
 *
 * Novedades: fw_fx_int, fw_fx_ratio, fw_fx_mul, fw_fx_div, fw_fx_sin,
 * fw_fx_cos, fw_fx_atan2, fw_fx_angle_diff, fw_fx_distance, fw_fx_to_float,
 * fw_fx_text, fw_fx_signature, FW_FX_ONE.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO    480
#define ALTO     270
#define BICHOS   60
#define MUNDO_W  220
#define MUNDO_H  200
#define CENTRO_X 110
#define CENTRO_Y 100
#define SEMILLA  7
#define PI_F     3.14159265f

/* La copia con punto fijo: todo en 1/65536 */
static int32_t fijo_x[BICHOS];
static int32_t fijo_y[BICHOS];
static int32_t fijo_angulo[BICHOS];
static int32_t fijo_velocidad[BICHOS];
static int32_t fijo_giro[BICHOS];

/* La copia con float */
static float flot_x[BICHOS];
static float flot_y[BICHOS];
static float flot_angulo[BICHOS];
static float flot_velocidad[BICHOS];
static float flot_giro[BICHOS];

static int  pasos;
static bool pausa;

/* Los mismos numeros al azar para las dos copias (cada uno en su linea) */
static void empezar(void)
{
    fw_random_seed(SEMILLA);
    for (int i = 0; i < BICHOS; i++) {
        int x = fw_random_int(10, MUNDO_W - 10);
        int y = fw_random_int(10, MUNDO_H - 10);
        int angulo = fw_random_int(0, 359);
        int velocidad = fw_random_int(5, 15);           /* decimas de pixel por paso */
        int giro = fw_random_int(-20, 20);              /* decimas de grado por paso */
        fijo_x[i] = fw_fx_int(x);
        fijo_y[i] = fw_fx_int(y);
        fijo_angulo[i] = fw_fx_int(angulo);
        fijo_velocidad[i] = fw_fx_ratio(velocidad, 10);
        fijo_giro[i] = fw_fx_ratio(giro, 10);
        flot_x[i] = (float)x;
        flot_y[i] = (float)y;
        flot_angulo[i] = (float)angulo;
        flot_velocidad[i] = velocidad / 10.0f;
        flot_giro[i] = giro / 10.0f;
    }
    pasos = 0;
}

static void paso_fijo(int i)
{
    int32_t vuelta = fw_fx_int(360);
    fijo_angulo[i] += fijo_giro[i];
    if (pasos % 20 == 0) {
        int32_t dx = fw_fx_int(CENTRO_X) - fijo_x[i];
        int32_t dy = fw_fx_int(CENTRO_Y) - fijo_y[i];
        int32_t hacia_centro = fw_fx_atan2(dy, dx);
        int32_t diferencia = fw_fx_angle_diff(fijo_angulo[i], hacia_centro);
        fijo_angulo[i] += fw_fx_mul(diferencia, fw_fx_ratio(1, 4));
    }
    if (fijo_angulo[i] >= vuelta)
        fijo_angulo[i] -= vuelta;
    if (fijo_angulo[i] < 0)
        fijo_angulo[i] += vuelta;
    fijo_x[i] += fw_fx_mul(fw_fx_cos(fijo_angulo[i]), fijo_velocidad[i]);
    fijo_y[i] += fw_fx_mul(fw_fx_sin(fijo_angulo[i]), fijo_velocidad[i]);
    if (fijo_x[i] < 0 || fijo_x[i] > fw_fx_int(MUNDO_W)) {
        fijo_x[i] = fijo_x[i] < 0 ? -fijo_x[i] : fw_fx_int(2 * MUNDO_W) - fijo_x[i];
        fijo_angulo[i] = fw_fx_int(180) - fijo_angulo[i];
    }
    if (fijo_y[i] < 0 || fijo_y[i] > fw_fx_int(MUNDO_H)) {
        fijo_y[i] = fijo_y[i] < 0 ? -fijo_y[i] : fw_fx_int(2 * MUNDO_H) - fijo_y[i];
        fijo_angulo[i] = -fijo_angulo[i];
    }
    int32_t distancia = fw_fx_distance(fijo_x[i], fijo_y[i], fw_fx_int(CENTRO_X),
                                       fw_fx_int(CENTRO_Y));
    if (distancia > 0 && distancia < fw_fx_int(20)) {            /* el centro empuja */
        fijo_x[i] += fw_fx_div(fijo_x[i] - fw_fx_int(CENTRO_X), distancia);
        fijo_y[i] += fw_fx_div(fijo_y[i] - fw_fx_int(CENTRO_Y), distancia);
    }
}

/* Lo mismo, con float */
static void paso_float(int i)
{
    flot_angulo[i] += flot_giro[i];
    if (pasos % 20 == 0) {
        float dx = CENTRO_X - flot_x[i];
        float dy = CENTRO_Y - flot_y[i];
        float hacia_centro = atan2f(dy, dx) * 180 / PI_F;
        float diferencia = fmodf(hacia_centro - flot_angulo[i] + 540, 360) - 180;
        flot_angulo[i] += diferencia / 4;
    }
    if (flot_angulo[i] >= 360)
        flot_angulo[i] -= 360;
    if (flot_angulo[i] < 0)
        flot_angulo[i] += 360;
    flot_x[i] += cosf(flot_angulo[i] * PI_F / 180) * flot_velocidad[i];
    flot_y[i] += sinf(flot_angulo[i] * PI_F / 180) * flot_velocidad[i];
    if (flot_x[i] < 0 || flot_x[i] > MUNDO_W) {
        flot_x[i] = flot_x[i] < 0 ? -flot_x[i] : 2 * MUNDO_W - flot_x[i];
        flot_angulo[i] = 180 - flot_angulo[i];
    }
    if (flot_y[i] < 0 || flot_y[i] > MUNDO_H) {
        flot_y[i] = flot_y[i] < 0 ? -flot_y[i] : 2 * MUNDO_H - flot_y[i];
        flot_angulo[i] = -flot_angulo[i];
    }
    float dx = flot_x[i] - CENTRO_X;
    float dy = flot_y[i] - CENTRO_Y;
    float distancia = sqrtf(dx * dx + dy * dy);
    if (distancia > 0 && distancia < 20) {
        flot_x[i] += dx / distancia;
        flot_y[i] += dy / distancia;
    }
}

static uint32_t resumen_fijo(void)
{
    uint32_t resumen = 0;
    for (int i = 0; i < BICHOS; i++) {
        resumen = fw_lockstep_mix(resumen, fijo_x[i]);
        resumen = fw_lockstep_mix(resumen, fijo_y[i]);
    }
    return resumen;
}

static uint32_t resumen_float(void)
{
    uint32_t resumen = 0;
    for (int i = 0; i < BICHOS; i++) {
        resumen = fw_lockstep_mix(resumen, (int)(flot_x[i] * 1000));
        resumen = fw_lockstep_mix(resumen, (int)(flot_y[i] * 1000));
    }
    return resumen;
}

static void dibujar_mundo(float izquierda, const char *titulo, uint32_t resumen, bool fijo)
{
    char linea[64];
    fw_fill_rect(izquierda, 50, MUNDO_W, MUNDO_H, fw_rgb(26, 30, 40));
    fw_draw_circle(izquierda + CENTRO_X, 50 + CENTRO_Y, 20, fw_rgb(70, 70, 90));
    for (int i = 0; i < BICHOS; i++) {
        float x = fijo ? fw_fx_to_float(fijo_x[i]) : flot_x[i];
        float y = fijo ? fw_fx_to_float(fijo_y[i]) : flot_y[i];
        FwColor color = fw_hsv(i * 6.0f, 0.6f, 1, 1);
        fw_fill_rect(izquierda + x - 1, 50 + y - 1, 3, 3, color);
    }
    snprintf(linea, sizeof linea, "%s  %08X", titulo, (unsigned)resumen);
    fw_draw_debug_text(linea, izquierda, 34, FW_WHITE);
}

int main(void)
{
    if (!fw_init("74 - Punto fijo", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    empezar();

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_SPACE))
            pausa = !pausa;
        if (fw_was_key_pressed(FW_KEY_R))
            empezar();
        if (!pausa) {
            for (int i = 0; i < BICHOS; i++)
                paso_fijo(i);
            for (int i = 0; i < BICHOS; i++)
                paso_float(i);
            pasos++;
        }
        fw_clear(fw_rgb(12, 14, 20));
        char linea[96];
        snprintf(linea, sizeof linea, "paso %d   firma %08X   x del primero %s", pasos,
                 (unsigned)fw_fx_signature(), fw_fx_text(fijo_x[0], 3));
        fw_draw_debug_text(linea, 10, 10, fw_rgb(170, 170, 180));
        dibujar_mundo(10, "punto fijo", resumen_fijo(), true);
        dibujar_mundo(250, "float     ", resumen_float(), false);
        fw_draw_debug_text("Espacio pausa   R de nuevo", 10, 256, fw_rgb(120, 120, 130));
    }

    printf("fijo %08X float %08X\n", (unsigned)resumen_fijo(), (unsigned)resumen_float());
    fw_shutdown();
    return 0;
}
