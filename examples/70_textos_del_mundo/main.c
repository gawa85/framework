/*
 * Ejemplo 70 - Textos del mundo
 *
 * El menu de la cripta en espanol, arabe, hebreo y japones, con los textos
 * en assets/textos.json. El arabe y el hebreo se escriben de derecha a
 * izquierda: el motor parte cada renglon en tramos (los numeros y el nombre
 * "Aria" siguen de izquierda a derecha), une las letras arabes y, con
 * FW_ALIGN_START, alinea a la derecha. Al japones no lo tiene DejaVuSans:
 * esas letras salen de la fuente de respaldo (un recorte de Noto Sans JP).
 *
 *   Tab / Izquierda / Derecha   cambiar de idioma
 *   Arriba / Abajo              elegir en el menu
 *   D                           direccion: auto, forzar izquierda, forzar derecha
 *   R                           sacar o poner el respaldo japones
 *   Esc                         salir
 *
 * Novedades: fw_font_add_fallback, fw_font_remove_fallback,
 * fw_font_set_direction, fw_font_direction, fw_text_direction,
 * fw_text_visual, FW_ALIGN_START, FW_ALIGN_END, FW_TEXT_AUTO, FW_TEXT_LTR,
 * FW_TEXT_RTL.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO      480
#define ALTO       270
#define IDIOMAS    4
#define OPCIONES   3
#define MARGEN     40
#define ANCHO_TEXTO (ANCHO - MARGEN * 2)

static const char *NOMBRES_DIRECCION[3] = { "auto", "izquierda", "derecha" };

static FwData textos;
static FwFont fuente_titulo;
static FwFont fuente_texto;
static FwFont japonesa_titulo;
static FwFont japonesa_texto;
static int    idioma;
static int    elegido;
static int    direccion = FW_TEXT_AUTO;
static bool   con_respaldo = true;

/* Un texto del idioma actual, por ejemplo campo = "menu[1]" */
static const char *texto(int numero_idioma, const char *campo)
{
    char ruta[64];
    snprintf(ruta, sizeof ruta, "idiomas[%d].%s", numero_idioma, campo);
    return fw_data_get_text(textos, ruta, "?");
}

static void poner_respaldo(bool poner)
{
    if (poner) {
        fw_font_add_fallback(fuente_titulo, japonesa_titulo);
        fw_font_add_fallback(fuente_texto, japonesa_texto);
    } else {
        fw_font_remove_fallback(fuente_titulo, japonesa_titulo);
        fw_font_remove_fallback(fuente_texto, japonesa_texto);
    }
    con_respaldo = poner;
}

static void cambiar_direccion(void)
{
    direccion = (direccion + 1) % 3;
    fw_font_set_direction(fuente_titulo, direccion);
    fw_font_set_direction(fuente_texto, direccion);
}

static void manejar_teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    if (fw_was_key_pressed(FW_KEY_TAB) || fw_was_key_pressed(FW_KEY_RIGHT))
        idioma = (idioma + 1) % IDIOMAS;
    if (fw_was_key_pressed(FW_KEY_LEFT))
        idioma = (idioma + IDIOMAS - 1) % IDIOMAS;
    if (fw_was_key_pressed(FW_KEY_UP) && elegido > 0)
        elegido--;
    if (fw_was_key_pressed(FW_KEY_DOWN) && elegido < OPCIONES - 1)
        elegido++;
    if (fw_was_key_pressed(FW_KEY_D))
        cambiar_direccion();
    if (fw_was_key_pressed(FW_KEY_R))
        poner_respaldo(!con_respaldo);
}

static void dibujar_idiomas(void)
{
    float x = 12;
    for (int i = 0; i < IDIOMAS; i++) {
        const char *nombre = texto(i, "nombre");
        int ancho = fw_text_width(fuente_texto, nombre);
        if (i == idioma)
            fw_fill_rect(x - 4, 6, (float)ancho + 8, 20, fw_rgb(90, 60, 40));
        fw_draw_text(fuente_texto, nombre, x, 8, fw_rgb(230, 220, 200));
        x += (float)ancho + 24;
    }
}

static void dibujar_menu(void)
{
    fw_draw_text_aligned(fuente_titulo, texto(idioma, "titulo"), ANCHO / 2, 40, FW_ALIGN_CENTER,
                         fw_rgb(240, 200, 120));
    for (int i = 0; i < OPCIONES; i++) {
        char campo[16];
        snprintf(campo, sizeof campo, "menu[%d]", i);
        float y = 84 + i * 24;
        if (i == elegido)
            fw_fill_rect(MARGEN - 6, y - 2, ANCHO_TEXTO + 12, 22, fw_rgb(60, 44, 36));
        FwColor color = i == elegido ? fw_rgb(255, 240, 200) : fw_rgb(180, 170, 160);
        fw_draw_text_wrapped(fuente_texto, texto(idioma, campo), MARGEN, y, ANCHO_TEXTO,
                             FW_ALIGN_START, color);
    }
    fw_draw_rect(MARGEN - 6, 162, ANCHO_TEXTO + 12, 64, fw_rgb(80, 70, 60));
    fw_draw_text_wrapped(fuente_texto, texto(idioma, "parrafo"), MARGEN, 168, ANCHO_TEXTO,
                         FW_ALIGN_START, fw_rgb(210, 200, 190));
}

static void dibujar_ayuda(void)
{
    const char *parrafo = texto(idioma, "parrafo");
    bool al_reves = fw_text_direction(parrafo) == FW_TEXT_RTL;
    const char *lectura = al_reves ? "der. a izq." : "izq. a der.";
    const char *nombre_direccion = NOMBRES_DIRECCION[fw_font_direction(fuente_texto)];
    const char *respaldo = con_respaldo ? "si" : "no";
    char linea[128];
    snprintf(linea, sizeof linea, "se lee de %s  D direccion: %s  R respaldo: %s", lectura,
             nombre_direccion, respaldo);
    fw_draw_debug_text(linea, 8, ALTO - 24, fw_rgb(150, 140, 130));
    fw_draw_debug_text("Tab idioma   Arriba/Abajo menu   Esc salir", 8, ALTO - 12,
                       fw_rgb(150, 140, 130));
}

int main(void)
{
    if (!fw_init("70 - Textos del mundo", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
    textos = fw_data_load("assets/textos.json");
    fuente_titulo = fw_font_load("assets/DejaVuSans.ttf", 26);
    fuente_texto = fw_font_load("assets/DejaVuSans.ttf", 13);
    japonesa_titulo = fw_font_load("assets/NotoSansJP-recorte.ttf", 26);
    japonesa_texto = fw_font_load("assets/NotoSansJP-recorte.ttf", 13);
    poner_respaldo(true);

    while (fw_frame()) {
        manejar_teclas();
        fw_clear(fw_rgb(24, 20, 22));
        dibujar_idiomas();
        dibujar_menu();
        dibujar_ayuda();
    }

    fw_data_free(textos);
    fw_shutdown();
    return 0;
}
