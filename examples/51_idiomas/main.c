/*
 * Ejemplo 51 - El juego en varios idiomas
 *
 * Un menu en castellano, ingles y portugues. Los textos estan en
 * assets/textos.json, uno por idioma, con tildes, enes y comillas (UTF-8).
 * Arranca en el idioma del sistema si esta; si a un idioma le falta una
 * frase, se usa la del idioma de respaldo. Los plurales ("una moneda",
 * "3 monedas", "ninguna") y los huecos ({nombre}) los arma fw_lang.
 *
 *   L          cambiar de idioma
 *   <- ->      menos / mas monedas
 *   Esc        salir
 *
 * Letra: DejaVu Sans (licencia libre, ver el ejemplo 07).
 *
 * Novedades: fw_lang_load, fw_lang_load_data, fw_lang_set, fw_lang_current,
 * fw_lang_set_fallback, fw_lang_count, fw_lang_code, fw_lang_name,
 * fw_lang_system, fw_lang_clear, fw_tr, fw_tr_count, fw_tr_vars, fw_tr_has,
 * fw_lang_missing, fw_utf8_length.
 */
#include <fw/fw.h>
#include <stdio.h>
#include <string.h>

#define ANCHO_PANTALLA  640
#define ALTO_PANTALLA   360
#define MARGEN          40

static FwFont  letra;
static FwFont  letra_grande;
static FwData  datos;            /* lo que se mete en los huecos {nombre} y {oro} */
static int     monedas = 3;
static int     idioma;           /* indice del idioma elegido */

static void cargar_textos(void)
{
    fw_lang_clear();
    fw_lang_load("assets/textos.json");
    fw_lang_set_fallback("es");
    /* una frase suelta tambien se puede sumar desde el codigo */
    FwData extra = fw_data_parse("{ \"en\": { \"extra\": \"Added from code\" },"
                                 "  \"es\": { \"extra\": \"Agregada desde el codigo\" } }");
    fw_lang_load_data(extra);
    fw_data_free(extra);
}

/* El del sistema si esta cargado; si no, el primero */
static void elegir_idioma_del_sistema(void)
{
    idioma = 0;
    for (int i = 0; i < fw_lang_count(); i++)
        if (strcmp(fw_lang_code(i), fw_lang_system()) == 0)
            idioma = i;
    fw_lang_set(fw_lang_code(idioma));
}

static void cambiar_idioma(void)
{
    idioma = (idioma + 1) % fw_lang_count();
    fw_lang_set(fw_lang_code(idioma));
}

static void dibujar_menu(void)
{
    static const char *OPCIONES[] = { "menu.jugar", "menu.opciones", "menu.salir" };
    for (int i = 0; i < 3; i++)
        fw_draw_text(letra, fw_tr(OPCIONES[i]), MARGEN + 20, 90 + i * 30, FW_WHITE);
}

static void dibujar_frases(void)
{
    FwColor dorado = fw_rgb(240, 200, 90);
    fw_draw_text(letra, fw_tr_count("monedas", monedas), MARGEN, 180, dorado);
    fw_data_set_number(datos, "oro", monedas * 10);
    fw_draw_text(letra, fw_tr_vars("saludo", datos), MARGEN, 208, FW_WHITE);

    /* la clave esta solo en castellano: en los otros sale la de respaldo */
    FwColor gris = fw_rgb(160, 160, 170);
    if (fw_tr_has("solo_aca"))
        fw_draw_text(letra, fw_tr("solo_aca"), MARGEN, 236, gris);
    fw_draw_text(letra, fw_tr("extra"), MARGEN, 260, gris);

    const char *nombre = fw_data_get_text(datos, "nombre", "");
    fw_data_set_text(datos, "texto", nombre);
    fw_data_set_number(datos, "letras", fw_utf8_length(nombre));
    fw_draw_text(letra, fw_tr_vars("letras", datos), MARGEN, 284, gris);
}

/* Abajo: los idiomas cargados, el elegido resaltado */
static void dibujar_idiomas(void)
{
    float x = MARGEN;
    for (int i = 0; i < fw_lang_count(); i++) {
        FwColor color = i == idioma ? fw_rgb(120, 200, 255) : fw_rgb(90, 90, 100);
        fw_draw_text(letra, fw_lang_name(i), x, ALTO_PANTALLA - 28, color);
        x += fw_text_width(letra, fw_lang_name(i)) + 24;
    }
    char texto[64];
    snprintf(texto, sizeof texto, "%s  (faltan: %d)", fw_lang_current(), fw_lang_missing());
    fw_draw_text(letra, texto, ANCHO_PANTALLA - 170, ALTO_PANTALLA - 28, fw_rgb(90, 90, 100));
}

int main(void)
{
    if (!fw_init("51 - Idiomas", ANCHO_PANTALLA, ALTO_PANTALLA, 0))
        return 1;
    letra = fw_font_load("assets/DejaVuSans.ttf", 18);
    letra_grande = fw_font_load("assets/DejaVuSans.ttf", 30);
    datos = fw_data_create();
    fw_data_set_text(datos, "nombre", "Íñigo");
    cargar_textos();
    elegir_idioma_del_sistema();

    while (fw_frame()) {
        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_L))
            cambiar_idioma();
        if (fw_was_key_pressed(FW_KEY_RIGHT))
            monedas++;
        if (fw_was_key_pressed(FW_KEY_LEFT) && monedas > 0)
            monedas--;

        /* dibujo */
        fw_clear(fw_rgb(24, 26, 34));
        fw_draw_text(letra_grande, fw_tr("titulo"), MARGEN, 30, fw_rgb(255, 230, 160));
        dibujar_menu();
        dibujar_frases();
        fw_draw_text(letra, fw_tr("ayuda"), ANCHO_PANTALLA - 330, 96, fw_rgb(130, 130, 140));
        dibujar_idiomas();
    }

    fw_data_free(datos);
    fw_shutdown();
    return 0;
}
