/*
 * Ejemplo 85 - Consola: comandos y variables para probar el juego en vivo
 *
 * La tecla de arriba a la izquierda (la de º) abre la consola. Ahi se
 * cambian variables mientras el juego corre y se dan ordenes de prueba.
 * Mientras esta abierta el juego no ve el teclado.
 *
 *   flechas  mover                     º  abrir / cerrar la consola
 *   En la consola: velocidad 4, color rojo, dar pocion 3, ir 40 60, dios,
 *   ayuda, vars, tiempo 0.5 ... Tab completa, flechas: lo anterior.
 *
 * Novedades: fw_cvar_add, fw_cvar_add_text, fw_cvar_get, fw_cvar_get_text,
 * fw_cvar_set_file, fw_console_add_command, fw_console_next,
 * fw_console_command, fw_console_arg, fw_console_arg_number, fw_console_print.
 */
#include <fw/fw.h>
#include <stdio.h>
#include <string.h>

#define ANCHO 320
#define ALTO  180
#define COSAS 6

static int x = 150;
static int y = 100;
static int dios = 0;
static char cosas[COSAS][24];
static int cantidades[COSAS];
static int cuantas = 0;

static void preparar_consola(void)
{
    fw_cvar_add("velocidad", 2, 1, 6, "pixeles por frame");
    fw_cvar_add_text("color", "azul", "azul, rojo o verde");
    fw_console_add_command("dar", "dar <cosa> [cantidad]");
    fw_console_add_command("ir", "ir <x> <y>");
    fw_console_add_command("dios", "no te hacen dano");
    fw_cvar_set_file("85_consola.cfg");
}

static void dar(const char *cosa, int cantidad)
{
    char aviso[64];
    for (int i = 0; i < cuantas; i++) {
        if (strcmp(cosas[i], cosa) == 0) {
            cantidades[i] = cantidades[i] + cantidad;
            return;
        }
    }
    if (cuantas == COSAS)
        return;
    snprintf(cosas[cuantas], sizeof cosas[cuantas], "%s", cosa);
    cantidades[cuantas] = cantidad;
    cuantas = cuantas + 1;
    snprintf(aviso, sizeof aviso, "tenes %s nuevo", cosa);
    fw_console_print(aviso);
}

static void leer_comandos(void)
{
    while (fw_console_next()) {
        const char *orden = fw_console_command();
        if (strcmp(orden, "dar") == 0 && fw_console_arg_count() > 1)
            dar(fw_console_arg(1), (int)fw_console_arg_number(2, 1));
        if (strcmp(orden, "ir") == 0) {
            x = (int)fw_console_arg_number(1, (float)x);
            y = (int)fw_console_arg_number(2, (float)y);
        }
        if (strcmp(orden, "dios") == 0) {
            dios = !dios;
            fw_console_print(dios ? "modo dios: si" : "modo dios: no");
        }
    }
}

static void mover(void)
{
    int paso = (int)fw_cvar_get("velocidad");
    if (fw_is_key_down(FW_KEY_LEFT))  x = x - paso;
    if (fw_is_key_down(FW_KEY_RIGHT)) x = x + paso;
    if (fw_is_key_down(FW_KEY_UP))    y = y - paso;
    if (fw_is_key_down(FW_KEY_DOWN))  y = y + paso;
}

static FwColor color_elegido(void)
{
    const char *nombre = fw_cvar_get_text("color");
    if (strcmp(nombre, "rojo") == 0)
        return fw_rgb(230, 80, 70);
    if (strcmp(nombre, "verde") == 0)
        return fw_rgb(110, 210, 110);
    return fw_rgb(90, 150, 240);
}

static void dibujar(void)
{
    char linea[48];
    fw_clear(fw_rgb(22, 24, 30));
    fw_fill_rect((float)x - 8, (float)y - 8, 16, 16, color_elegido());
    if (dios)
        fw_draw_rect((float)x - 11, (float)y - 11, 22, 22, FW_YELLOW);
    fw_draw_debug_text("Mochila:", 8, 100, FW_WHITE);
    for (int i = 0; i < cuantas; i++) {
        snprintf(linea, sizeof linea, "%s x%d", cosas[i], cantidades[i]);
        fw_draw_debug_text(linea, 8, 112 + (float)i * 10, fw_rgb(200, 200, 160));
    }
    snprintf(linea, sizeof linea, "velocidad %d", (int)fw_cvar_get("velocidad"));
    fw_draw_debug_text(linea, 230, ALTO - 12, fw_rgb(150, 160, 180));
    fw_draw_debug_text("tecla junto al 1: consola", 8, ALTO - 12, fw_rgb(150, 160, 180));
}

int main(void)
{
    if (!fw_init("85 - Consola", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    preparar_consola();

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        leer_comandos();
        mover();
        dibujar();
    }

    fw_shutdown();
    return 0;
}
