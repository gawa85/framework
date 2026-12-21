/*
 * Ejemplo 30 - Scripting con Lua.
 * La logica de las pelotas esta en assets/logica.lua. Con el ejemplo abierto,
 * editar ese archivo y guardarlo: se recarga solo, sin reiniciar.
 * Arriba/abajo cambian la velocidad, que el programa le pasa al script.
 * Novedades: fw_script_load, fw_script_watch, fw_script_set_number,
 * fw_script_push_number, fw_script_call, fw_script_result_number,
 * fw_script_poll, fw_script_message, fw_script_reloaded.
 */
#include <fw/fw.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    if (!fw_init("30 - Scripting con Lua", 640, 360, FW_INIT_RESIZABLE))
        return 1;
    fw_script_load("assets/logica.lua");
    fw_script_watch(FW_TRUE);                  /* recargar al guardar */
    float velocidad = 150;
    int rebotes = 0;
    char texto[128];

    while (fw_frame()) {
        if (fw_is_key_down(FW_KEY_UP)) velocidad += 200 * fw_delta();
        if (fw_is_key_down(FW_KEY_DOWN)) velocidad = velocidad > 200 * fw_delta() ? velocidad - 200 * fw_delta() : 0;
        fw_script_set_number("velocidad", velocidad);

        fw_script_push_number(fw_delta());
        fw_script_call("actualizar");          /* function actualizar(dt) */
        while (fw_script_poll())               /* fw_emit("rebote") en Lua */
            if (strcmp(fw_script_message(), "rebote") == 0) rebotes++;

        fw_clear(fw_rgb(24, 26, 36));
        fw_script_call("dibujar");
        snprintf(texto, sizeof texto, "%d pelotas  -  %d rebotes  -  velocidad %.0f (arriba/abajo)",
                 (int)fw_script_result_number(), rebotes, velocidad);
        fw_draw_debug_text(texto, 8, 8, FW_WHITE);
        if (fw_script_reloaded()) fw_log(FW_LOG_INFO, "logica.lua recargado");
        if (fw_last_error()[0]) fw_draw_debug_text(fw_last_error(), 8, 344, fw_rgb(255, 110, 110));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
