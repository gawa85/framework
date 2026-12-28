/*
 * Ejemplo 83 - Lectura en voz alta: menus, dialogos y avisos que se escuchan
 *
 * Con la lectura en voz alta prendida, el motor lee solo el control elegido
 * con el teclado (o el mando), cada linea de los dialogos con sus opciones
 * y los subtitulos. El juego puede decir lo que quiera en cualquier momento.
 * Usa las voces de Windows (si hay una en castellano, la elige). Abajo se
 * escribe lo ultimo que dijo.
 *
 *   flechas  moverse por el menu y cambiar valores    Enter  elegir
 *   H        decir cuanta vida queda                  V      voz si / no
 *   Esc      salir
 *
 * Novedades: fw_speech_set_enabled, fw_speech_say_now, fw_speech_set_language,
 * fw_speech_last, fw_speech_enabled; fw_ui, fw_dialog y fw_subtitle_show se
 * leen solos.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO 320
#define ALTO  180

static FwDialog bruja;
static float    musica = 0.8f;
static FwBool   subtitulos = 1;
static int      dificultad = 1;
static int      vida = 80;

static void armar_dialogo(void)
{
    bruja = fw_dialog_create();
    fw_dialog_add_node(bruja, "inicio", "Bruja", "Llegas tarde, viajero. Que buscas?");
    fw_dialog_add_choice(bruja, "inicio", "Una pocion", "pocion", "", "");
    fw_dialog_add_choice(bruja, "inicio", "El camino al norte", "camino", "", "");
    fw_dialog_add_choice(bruja, "inicio", "Nada", "", "", "");
    fw_dialog_add_node(bruja, "pocion", "Bruja", "Toma. Cuidado, que quema.");
    fw_dialog_add_node(bruja, "camino", "Bruja", "Segui el rio hasta la torre rota.");
    fw_dialog_set_speed(bruja, 0);
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    if (fw_was_key_pressed(FW_KEY_V)) {
        fw_speech_set_enabled(!fw_speech_enabled());
        fw_speech_say_now(fw_speech_enabled() ? "Voz prendida" : "Voz apagada");
    }
    if (fw_was_key_pressed(FW_KEY_H)) {
        char aviso[64];
        snprintf(aviso, sizeof aviso, "Vida: %d de 100", vida);
        fw_speech_say_now(aviso);
    }
}

static void menu(void)
{
    fw_ui_begin("Menu", 8, 36, 170);
    if (fw_ui_button("Jugar")) {
        vida = vida - 10;
        fw_subtitle_show("Guardia", "Todavia no se puede pasar.", 3);
    }
    musica = fw_ui_slider("Musica", musica, 0, 1);
    subtitulos = fw_ui_checkbox("Subtitulos", subtitulos);
    dificultad = fw_ui_choice("Dificultad", dificultad, "Facil|Normal|Dificil");
    if (fw_ui_button("Hablar con la bruja"))
        fw_dialog_start(bruja, "inicio");
    fw_ui_end();
}

static void dibujar_lo_dicho(void)
{
    char linea[600];
    snprintf(linea, sizeof linea, "dice: %s", fw_speech_last());
    fw_fill_rect(0, 0, ANCHO, 30, fw_rgb(30, 30, 44));
    fw_draw_text_wrapped(FW_NONE, linea, 6, 4, ANCHO - 110, FW_ALIGN_LEFT, fw_rgb(200, 220, 255));
}

int main(void)
{
    if (!fw_init("83 - Lectura en voz alta", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    armar_dialogo();
    fw_speech_set_language("es");
    fw_speech_set_enabled(1);
    fw_speech_say_now("Menu principal. Usa las flechas.");

    while (fw_frame()) {
        teclas();
        fw_clear(fw_rgb(16, 16, 24));
        dibujar_lo_dicho();
        fw_draw_debug_text(fw_speech_enabled() ? "voz: si (V)" : "voz: no (V)", 230, 4, FW_WHITE);
        if (fw_dialog_is_active(bruja)) {
            fw_dialog_update(bruja);
            fw_dialog_draw(bruja, FW_NONE, 8, 40, 304, 90);
        } else {
            menu();
        }
    }

    fw_dialog_free(bruja);
    fw_shutdown();
    return 0;
}
