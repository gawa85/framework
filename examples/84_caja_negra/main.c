/*
 * Ejemplo 84 - Caja negra: que queda cuando el juego se cae o se cuelga
 *
 * Con FW_INIT_BLACKBOX el motor graba la partida y vigila. Si el juego se
 * cae o deja de responder, escribe un informe (motivo, pila de llamadas,
 * ultimos mensajes, notas del juego) y la partida hasta ese momento, para
 * repetirla con FW_REPLAY. Al abrir el juego otra vez, muestra el informe.
 *
 *   flechas  mover el cuadrado              I  escribir un informe ya mismo
 *   1        romper el juego (un error)     2  colgarlo 5 segundos
 *   Enter    cerrar el informe              Esc  salir
 *
 * Novedades: FW_INIT_BLACKBOX, fw_blackbox_note, fw_blackbox_report,
 * fw_blackbox_pending, fw_blackbox_pending_text, fw_blackbox_dismiss,
 * fw_blackbox_set_hang_seconds.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO 320
#define ALTO  180

static float x = 150;
static float y = 90;
static float aviso = 0;

static void romper(void)
{
    volatile int *nada = NULL;
    *nada = 1;                       /* escribir en la direccion 0: el programa se cae */
}

static void mover(float dt)
{
    char posicion[32];
    if (fw_is_key_down(FW_KEY_LEFT))  x = x - 80 * dt;
    if (fw_is_key_down(FW_KEY_RIGHT)) x = x + 80 * dt;
    if (fw_is_key_down(FW_KEY_UP))    y = y - 80 * dt;
    if (fw_is_key_down(FW_KEY_DOWN))  y = y + 80 * dt;
    snprintf(posicion, sizeof posicion, "%d, %d", (int)x, (int)y);
    fw_blackbox_note("posicion", posicion);
    fw_blackbox_note("zona", x < ANCHO / 2 ? "oeste" : "este");
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    if (fw_was_key_pressed(FW_KEY_1))
        romper();
    if (fw_was_key_pressed(FW_KEY_2))
        fw_sleep_ms(5000);           /* el vigilante avisa a los 3 segundos */
    if (fw_was_key_pressed(FW_KEY_I)) {
        fw_blackbox_report("el jugador aviso un problema");
        aviso = 3;
    }
}

static void mostrar_informe(void)
{
    fw_clear(fw_rgb(40, 16, 16));
    fw_draw_debug_text("La vez anterior el juego termino mal:", 8, 6, fw_rgb(255, 200, 120));
    fw_draw_text_wrapped(FW_NONE, fw_blackbox_pending_text(), 8, 20, ANCHO - 16, FW_ALIGN_LEFT,
                         FW_WHITE);
    fw_draw_debug_text("Enter: seguir", 8, ALTO - 12, fw_rgb(255, 200, 120));
    if (fw_was_key_pressed(FW_KEY_ENTER))
        fw_blackbox_dismiss();
}

static void dibujar(void)
{
    fw_clear(fw_rgb(16, 20, 28));
    fw_draw_line(ANCHO / 2, 0, ANCHO / 2, ALTO, fw_rgb(40, 50, 70));
    fw_fill_rect(x - 6, y - 6, 12, 12, fw_rgb(120, 200, 255));
    fw_draw_debug_text("1: romper  2: colgar  I: informe", 8, 6, FW_WHITE);
    if (fw_blackbox_running())
        fw_draw_debug_text("caja negra: vigilando", 8, 18, fw_rgb(140, 220, 140));
    else
        fw_draw_debug_text("caja negra: apagada", 8, 18, fw_rgb(140, 220, 140));
    if (aviso > 0)
        fw_draw_debug_text("informe escrito en la carpeta cajanegra", 8, ALTO - 12, FW_YELLOW);
}

int main(void)
{
    if (!fw_init("84 - Caja negra", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE | FW_INIT_BLACKBOX))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    fw_blackbox_set_hang_seconds(3);
    fw_blackbox_note("version", "1.0 de prueba");

    while (fw_frame()) {
        if (fw_blackbox_pending()) {
            mostrar_informe();
            continue;
        }
        float dt = fw_delta();
        aviso = aviso - dt;
        teclas();
        mover(dt);
        dibujar();
    }

    fw_shutdown();
    return 0;
}
