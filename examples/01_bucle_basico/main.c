/*
 * Ejemplo 01 - Bucle basico
 * Lo minimo de cualquier juego: iniciar, correr frames, salir.
 * Por ahora corre "headless" (sin ventana): la ventana llega en el ejemplo 02.
 */
#include <fw/fw.h>
#include <stdio.h>

int main(void)
{
    if (!fw_init("01 - Bucle basico", 800, 600, FW_INIT_HEADLESS))
        return 1;

    fw_set_target_fps(60);

    while (fw_frame()) {
        if (fw_frame_count() % 60 == 0)
            printf("frame %lld  tiempo %.2f s  delta %.4f s\n",
                   (long long)fw_frame_count(), fw_time(), fw_delta());

        if (fw_time() >= 3.0)          /* a los 3 segundos, salir */
            fw_quit();
    }

    printf("Fin: %lld frames, %d FPS\n", (long long)fw_frame_count(), fw_fps());
    fw_shutdown();
    return 0;
}
