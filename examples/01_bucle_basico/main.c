/*
 * Ejemplo 01 - Bucle basico
 *
 * Lo minimo de cualquier juego: iniciar, correr frames y salir.
 * Corre "headless" (sin ventana): durante 3 segundos escribe en la consola
 * cuantos frames lleva y despues termina. La ventana llega en el ejemplo 02.
 */
#include <fw/fw.h>
#include <stdio.h>

#define FPS_DESEADOS 60
#define DURACION     3.0     /* segundos hasta salir */

int main(void)
{
    if (!fw_init("01 - Bucle basico", 800, 600, FW_INIT_HEADLESS))
        return 1;
    fw_set_target_fps(FPS_DESEADOS);

    /* fw_frame() espera al proximo frame; da falso cuando hay que salir */
    while (fw_frame()) {
        /* una linea cada 60 frames: una por segundo */
        if (fw_frame_count() % FPS_DESEADOS == 0) {
            printf("frame %lld  tiempo %.2f s  delta %.4f s\n",
                   (long long)fw_frame_count(), fw_time(), fw_delta());
        }

        if (fw_time() >= DURACION)
            fw_quit();
    }

    printf("Fin: %lld frames, %d FPS\n", (long long)fw_frame_count(), fw_fps());
    fw_shutdown();
    return 0;
}
