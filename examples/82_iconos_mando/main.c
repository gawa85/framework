/*
 * Ejemplo 82 - Iconos de botones: el cartel muestra el boton del mando que
 * se esta usando
 *
 * Cada accion del juego tiene una tecla y un boton del mando. Los carteles
 * se dibujan con el icono que corresponde: teclas y mouse si se juega con
 * teclado, o los botones del mando apenas se lo toca, con los colores y
 * simbolos de cada familia (Xbox, PlayStation, Nintendo).
 *
 *   Espacio / A    saltar          Click / X     atacar
 *   Q / Y          magia           Shift / B     esquivar
 *   flechas / cruceta   moverse    Tab / Start   menu
 *   T   probar las familias de mandos (Xbox, PlayStation, Nintendo)
 *   Esc salir
 *
 * Novedades: fw_prompt_text, fw_prompt_draw, fw_prompt_label,
 * fw_input_device, fw_input_device_changed, fw_prompt_set_pad_style,
 * fw_prompt_set_device, fw_prompt_pad_style.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO    320
#define ALTO     180
#define ACCIONES 6

static const char *ACCION[ACCIONES] = { "saltar", "atacar", "magia", "esquivar", "subir", "menu" };
static const char *TITULO[ACCIONES] = { "Saltar", "Atacar", "Magia", "Esquivar", "Subir", "Menu" };
static const char *FAMILIAS[4] = { "generico", "Xbox", "PlayStation", "Nintendo" };

static float brillo[ACCIONES];
static int   probando = -1;          /* familia forzada con T (-1 = la del mando) */
static float aviso;                  /* segundos que queda el cartel de cambio */

static void asignar(void)
{
    fw_action_bind_key("saltar", FW_KEY_SPACE);
    fw_action_bind_pad("saltar", FW_PAD_A);
    fw_action_bind_mouse("atacar", FW_MOUSE_LEFT);
    fw_action_bind_pad("atacar", FW_PAD_X);
    fw_action_bind_key("magia", FW_KEY_Q);
    fw_action_bind_pad("magia", FW_PAD_Y);
    fw_action_bind_key("esquivar", FW_KEY_LSHIFT);
    fw_action_bind_pad("esquivar", FW_PAD_B);
    fw_action_bind_key("subir", FW_KEY_UP);
    fw_action_bind_pad("subir", FW_PAD_DPAD_UP);
    fw_action_bind_key("menu", FW_KEY_TAB);
    fw_action_bind_pad("menu", FW_PAD_START);
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    if (fw_was_key_pressed(FW_KEY_T)) {
        probando = probando + 1;
        if (probando > 3)
            probando = -1;
        fw_prompt_set_pad_style(probando);
        fw_prompt_set_device(probando >= 0 ? FW_DEVICE_PAD : FW_DEVICE_AUTO);
    }
    if (fw_input_device_changed())
        aviso = 1.5f;
    aviso -= fw_delta();
    for (int i = 0; i < ACCIONES; i++) {
        if (fw_action_pressed(ACCION[i]))
            brillo[i] = 1;
        brillo[i] -= fw_delta() * 2;
        if (brillo[i] < 0)
            brillo[i] = 0;
    }
}

static void dibujar_lista(void)
{
    for (int i = 0; i < ACCIONES; i++) {
        float y = 40.0f + (float)i * 18;
        int luz = (int)(brillo[i] * 120);
        fw_fill_rect(20, y - 3, 270, 16, fw_rgb(30 + luz, 30 + luz, 40 + luz / 2));
        float ancho = fw_prompt_draw(ACCION[i], 26, y - 1, 12);
        fw_draw_debug_text(TITULO[i], 34 + ancho, y + 1, FW_WHITE);
        fw_draw_debug_text(fw_prompt_label(ACCION[i]), 180, y + 1, fw_rgb(150, 150, 160));
    }
}

static void dibujar_estado(void)
{
    char linea[80];
    if (fw_prompt_device() == FW_DEVICE_PAD)
        snprintf(linea, sizeof linea, "usando: mando (%s)", FAMILIAS[fw_prompt_pad_style()]);
    else
        snprintf(linea, sizeof linea, "usando: teclado y mouse");
    fw_draw_debug_text(linea, 8, 8, FW_WHITE);
    if (probando >= 0)
        fw_draw_debug_text("probando con T", 8, 20, fw_rgb(250, 200, 120));
    if (aviso > 0)
        fw_draw_debug_text("cambio el control!", 150, 20, fw_rgb(120, 220, 160));
}

int main(void)
{
    if (!fw_init("82 - Iconos de botones", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    asignar();

    while (fw_frame()) {
        teclas();
        fw_clear(fw_rgb(18, 18, 26));
        dibujar_estado();
        dibujar_lista();
        fw_prompt_text("{atacar} pegar  {saltar} saltar  {menu} menu", 8, 156, FW_WHITE);
    }

    fw_shutdown();
    return 0;
}
