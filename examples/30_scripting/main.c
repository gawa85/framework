/*
 * Ejemplo 30 - Scripting con Lua
 *
 * Pelotas que rebotan por la pantalla. Como se mueven y como se dibujan lo
 * decide el script assets/logica.lua, no este programa.
 *
 *   Arriba    mas velocidad
 *   Abajo     menos velocidad
 *
 * Con el ejemplo abierto, editar logica.lua y guardarlo: se recarga solo,
 * sin reiniciar. El programa le pasa la velocidad al script y el script le
 * avisa cada rebote con un mensaje.
 *
 * Novedades: fw_script_load, fw_script_watch, fw_script_set_number,
 * fw_script_push_number, fw_script_call, fw_script_result_number,
 * fw_script_poll, fw_script_message, fw_script_reloaded.
 */
#include <fw/fw.h>
#include <stdio.h>
#include <string.h>

#define VELOCIDAD_INICIAL 150   /* pixeles por segundo */
#define ACELERACION       200   /* pixeles por segundo, cada segundo */

static float velocidad = VELOCIDAD_INICIAL;  /* la usa el script para mover las pelotas */
static int   rebotes = 0;                    /* los cuenta el programa, con los avisos del script */

static void cambiar_velocidad(void)
{
    float cambio = ACELERACION * fw_delta();
    if (fw_is_key_down(FW_KEY_UP))
        velocidad += cambio;
    if (fw_is_key_down(FW_KEY_DOWN)) {
        velocidad -= cambio;
        if (velocidad < 0)
            velocidad = 0;
    }
}

/* El script avisa cada rebote con fw_emit("rebote") */
static void contar_rebotes(void)
{
    while (fw_script_poll()) {
        if (strcmp(fw_script_message(), "rebote") == 0)
            rebotes++;
    }
}

static void dibujar_interfaz(int pelotas)
{
    char texto[128];
    snprintf(texto, sizeof texto, "%d pelotas  -  %d rebotes  -  velocidad %.0f (arriba/abajo)",
             pelotas, rebotes, velocidad);
    fw_draw_debug_text(texto, 8, 8, FW_WHITE);

    /* si el script tiene un error, se ve abajo hasta que se arregla y se guarda */
    if (fw_last_error()[0])
        fw_draw_debug_text(fw_last_error(), 8, 344, fw_rgb(255, 110, 110));
}

int main(void)
{
    if (!fw_init("30 - Scripting con Lua", 640, 360, FW_INIT_RESIZABLE))
        return 1;
    fw_script_load("assets/logica.lua");
    fw_script_watch(FW_TRUE);                  /* recargar al guardar */

    while (fw_frame()) {
        /* entrada */
        cambiar_velocidad();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();

        /* logica: la hace el script */
        if (fw_script_reloaded())
            fw_log(FW_LOG_INFO, "logica.lua recargado");
        fw_script_set_number("velocidad", velocidad);
        fw_script_push_number(fw_delta());
        fw_script_call("actualizar");          /* function actualizar(dt) */
        contar_rebotes();

        /* dibujo: tambien lo hace el script, y devuelve cuantas pelotas hay */
        fw_clear(fw_rgb(24, 26, 36));
        fw_script_call("dibujar");
        int pelotas = (int)fw_script_result_number();

        /* interfaz */
        dibujar_interfaz(pelotas);
    }

    fw_shutdown();
    return 0;
}
