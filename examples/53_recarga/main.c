/*
 * Ejemplo 53 - Cambiar el arte y los datos sin cerrar el juego
 *
 * Con el ejemplo abierto, edita assets/caballero.png con cualquier editor
 * de imagenes y guarda: el dibujo cambia en pantalla. Lo mismo con
 * assets/escena.json (el color de fondo, el titulo y las cajas): el juego
 * se entera y lo vuelve a leer. Ideal mientras se hace el juego; para la
 * version final se apaga.
 *
 *   H          prender / apagar la recarga sola
 *   R          mirar ya si algo cambio
 *   Esc        salir
 *
 * Novedades: fw_hotreload_enable, fw_hotreload_enabled,
 * fw_hotreload_set_interval, fw_hotreload_check, fw_hotreload_count,
 * fw_hotreload_last, fw_watch_file, fw_watch_changed, fw_watch_forget.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO_PANTALLA  640
#define ALTO_PANTALLA   360
#define ESCENA          "assets/escena.json"
#define ZOOM            3

static FwFont    letra;
static FwTexture caballero;
static FwData    escena;            /* lo que se lee de escena.json */

static FwColor color_de(const char *camino)
{
    char canal[64];
    int rgb[3];
    for (int i = 0; i < 3; i++) {
        snprintf(canal, sizeof canal, "%s[%d]", camino, i);
        rgb[i] = (int)fw_data_get_number(escena, canal, 255);
    }
    return fw_rgb(rgb[0], rgb[1], rgb[2]);
}

/* Si el archivo esta mal escrito se queda la escena de antes */
static void leer_escena(void)
{
    FwData nueva = fw_data_load(ESCENA);
    if (!nueva) {
        fw_log(FW_LOG_WARN, fw_last_error());
        return;
    }
    if (escena)
        fw_data_free(escena);
    escena = nueva;
}

/* Un numero de la caja i: "cajas[i].campo" */
static float dato_de_caja(int i, const char *campo, float si_falta)
{
    char camino[64];
    snprintf(camino, sizeof camino, "cajas[%d].%s", i, campo);
    return (float)fw_data_get_number(escena, camino, si_falta);
}

static void dibujar_cajas(void)
{
    for (int i = 0; i < fw_data_count(escena, "cajas"); i++) {
        float x = dato_de_caja(i, "x", 0);
        float y = dato_de_caja(i, "y", 0);
        float ancho = dato_de_caja(i, "ancho", 10);
        float alto = dato_de_caja(i, "alto", 10);
        char color[64];
        snprintf(color, sizeof color, "cajas[%d].color", i);
        fw_fill_rect(x, y, ancho, alto, color_de(color));
    }
}

static void dibujar_estado(void)
{
    FwColor gris = fw_rgb(150, 150, 160);
    char linea[128];
    snprintf(linea, sizeof linea, "Recarga sola: %s   (H)", fw_hotreload_enabled() ? "si" : "no");
    fw_draw_text(letra, linea, 40, 290, FW_WHITE);
    snprintf(linea, sizeof linea, "Recargas: %d   ultimo: %s", fw_hotreload_count(),
             fw_hotreload_last()[0] ? fw_hotreload_last() : "-");
    fw_draw_text(letra, linea, 40, 312, gris);
    fw_draw_text(letra, "R: mirar ya   Esc: salir", 40, 334, gris);
}

int main(void)
{
    if (!fw_init("53 - Recarga en caliente", ANCHO_PANTALLA, ALTO_PANTALLA, 0))
        return 1;
    letra = fw_font_load("assets/DejaVuSans.ttf", 16);
    caballero = fw_texture_load("assets/caballero.png");   /* las texturas se vigilan solas */
    leer_escena();
    fw_watch_file(ESCENA);                                  /* los datos del juego, a mano */
    fw_hotreload_set_interval(0.5f);
    fw_hotreload_enable(FW_TRUE);

    while (fw_frame()) {
        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_H))
            fw_hotreload_enable(!fw_hotreload_enabled());
        if (fw_was_key_pressed(FW_KEY_R))
            fw_hotreload_check();
        if (fw_watch_changed(ESCENA))
            leer_escena();

        /* dibujo */
        fw_clear(color_de("fondo"));
        fw_draw_text(letra, fw_data_get_text(escena, "titulo", ""), 40, 30, FW_WHITE);
        float ancho = (float)fw_texture_width(caballero) * ZOOM;
        float alto = (float)fw_texture_height(caballero) * ZOOM;
        fw_draw_texture_ex(caballero, 0, 0, (float)fw_texture_width(caballero),
                           (float)fw_texture_height(caballero), 40, 80, ancho, alto,
                           0, 0, 0, FW_FLIP_NONE, FW_WHITE);
        dibujar_cajas();
        dibujar_estado();
    }

    fw_watch_forget(ESCENA);
    fw_data_free(escena);
    fw_shutdown();
    return 0;
}
