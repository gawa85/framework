/*
 * Ejemplo 59 - Menu de opciones
 *
 * Un caballero que camina con musica de fondo. Esc abre el menu de
 * opciones que trae el motor: volumen general, musica y efectos, pantalla
 * completa, idioma y controles (se elige una accion y se aprieta la tecla
 * nueva). Todo se guarda en opciones.json y se aplica al volver a abrir.
 * Con el idioma en ingles, el menu tambien sale en ingles.
 *
 *   Flechas o WASD   moverse (o lo que se asigne)
 *   Espacio          campana
 *   Esc              opciones / volver
 *
 * Novedades: fw_options_load, fw_options_save, fw_options_apply,
 * fw_options_reset, fw_options_set, fw_options_get, fw_options_set_text,
 * fw_options_get_text, fw_options_add_action, fw_options_menu,
 * fw_options_menu_reset, fw_action_count, fw_action_name,
 * fw_action_binding_name, fw_action_get_bindings, fw_action_set_bindings,
 * fw_action_listen, fw_action_listening, fw_action_listen_cancel,
 * fw_key_name, fw_mouse_button_name, fw_pad_button_name.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO 640
#define ALTO  360
#define VELOCIDAD 120.0f

static FwFont    letra;
static FwTexture caballero;
static FwSound   campana;
static FwMusic   musica;
static float     x = ANCHO / 2.0f;
static float     y = ALTO / 2.0f;
static bool      en_opciones;

static void preparar_controles(void)
{
    fw_action_bind_key("arriba", FW_KEY_UP);
    fw_action_bind_key("arriba", FW_KEY_W);
    fw_action_bind_pad("arriba", FW_PAD_DPAD_UP);
    fw_action_bind_key("abajo", FW_KEY_DOWN);
    fw_action_bind_key("abajo", FW_KEY_S);
    fw_action_bind_pad("abajo", FW_PAD_DPAD_DOWN);
    fw_action_bind_key("izquierda", FW_KEY_LEFT);
    fw_action_bind_key("izquierda", FW_KEY_A);
    fw_action_bind_pad("izquierda", FW_PAD_DPAD_LEFT);
    fw_action_bind_key("derecha", FW_KEY_RIGHT);
    fw_action_bind_key("derecha", FW_KEY_D);
    fw_action_bind_pad("derecha", FW_PAD_DPAD_RIGHT);
    fw_action_bind_key("campana", FW_KEY_SPACE);
    fw_action_bind_pad("campana", FW_PAD_A);
}

/* Las acciones que salen en el menu, con su nombre en el idioma actual */
static void mostrar_en_opciones(void)
{
    static const char *ACCIONES[] = { "arriba", "abajo", "izquierda", "derecha", "campana" };
    char clave[48];
    for (int i = 0; i < 5; i++) {
        snprintf(clave, sizeof clave, "acciones.%s", ACCIONES[i]);
        fw_options_add_action(ACCIONES[i], fw_tr(clave));
    }
}

static void jugar(float dt)
{
    x += fw_action_axis("izquierda", "derecha") * VELOCIDAD * dt;
    y += fw_action_axis("arriba", "abajo") * VELOCIDAD * dt;
    x = fw_clamp(x, 20, ANCHO - 20);
    y = fw_clamp(y, 60, ALTO - 20);
    if (fw_action_pressed("campana"))
        fw_sound_play(campana);
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) {
        en_opciones = true;
        fw_options_menu_reset();
    }
}

static void dibujar(void)
{
    fw_clear(fw_rgb(30, 34, 28));
    for (int i = 0; i < 12; i++)
        fw_fill_rect(i * 60.0f, 300, 40, 6, fw_rgb(50, 56, 44));
    fw_draw_texture_ex(caballero, 0, 0, 16, 28, x - 24, y - 84, 48, 84,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE);
    fw_draw_text(letra, fw_tr("ayuda"), 12, 10, fw_rgb(240, 230, 200));
    char porcentaje[8];
    snprintf(porcentaje, sizeof porcentaje, "%d", (int)(fw_options_get("volumen") * 100 + 0.5f));
    FwData variables = fw_data_create();
    fw_data_set_text(variables, "v", porcentaje);
    fw_draw_text(letra, fw_tr_vars("volumen", variables), 12, 32, fw_rgb(180, 180, 160));
    fw_data_free(variables);
}

int main(void)
{
    if (!fw_init("59 - Opciones", ANCHO, ALTO, 0))
        return 1;
    letra = fw_font_load("assets/DejaVuSans.ttf", 14);
    fw_ui_set_font(letra);
    caballero = fw_texture_load("assets/caballero.png");
    campana = fw_sound_load("assets/campana.wav");
    musica = fw_music_load("assets/musica_calma.wav");
    fw_lang_load("assets/textos.json");
    fw_lang_set("es");
    fw_savegame_set_folder(fw_save_path("fw-ejemplos", "59_opciones"));
    preparar_controles();
    mostrar_en_opciones();
    fw_options_load();                      /* lo guardado: volumen, idioma, teclas */
    fw_music_play(musica, FW_TRUE, 1.0f);

    while (fw_frame()) {
        dibujar();
        if (en_opciones) {
            if (fw_options_menu(fw_tr("opciones.titulo")))
                en_opciones = false;
            continue;
        }
        jugar(fw_delta());
    }

    fw_shutdown();
    return 0;
}
