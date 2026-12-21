/*
 * Ejemplo 29 - Red: varios jugadores moviendo su cuadrado.
 * Abrir el ejemplo dos (o mas) veces: el primero no encuentra a nadie y se
 * vuelve servidor; los demas se conectan a el. Flechas/WASD para moverse.
 * Para jugar entre dos computadoras, cambiar "localhost" por la IP del servidor.
 * Mensajes: el cliente manda "x y"; el servidor reenvia "id x y" a los demas.
 * Novedades: fw_net_host, fw_net_connect, fw_net_poll, fw_net_event_peer,
 * fw_net_event_text, fw_net_send, fw_net_broadcast, fw_net_is_host, fw_random_randomize.
 */
#include <fw/fw.h>
#include <stdio.h>

#define PUERTO 5000
#define MAX 65

static float ox[MAX], oy[MAX];      /* los otros, por id (el servidor es el 0) */
static bool  hay[MAX];

int main(void)
{
    if (!fw_init("29 - Red", 640, 360, FW_INIT_RESIZABLE))
        return 1;
    fw_random_randomize();                            /* cada ventana arranca en otro lugar */
    fw_net_connect("localhost", PUERTO);              /* si no hay nadie, sere el servidor */
    float x = fw_random_float(40, 600), y = fw_random_float(40, 320), envio = 0;
    char msg[64];

    while (fw_frame()) {
        int32_t ev;
        while ((ev = fw_net_poll()) != FW_NET_NONE) {
            int32_t de = fw_net_event_peer();
            if (ev == FW_NET_DISCONNECTED && !fw_net_is_host() && !fw_net_is_connected()) {
                if (fw_net_host(PUERTO, 8)) printf("Soy el servidor (puerto %d)\n", PUERTO);
            } else if (ev == FW_NET_CONNECTED) {
                printf("Conectado: %d\n", (int)de);
            } else if (ev == FW_NET_DISCONNECTED && fw_net_is_host() && de < MAX) {
                hay[de] = false;
                snprintf(msg, sizeof msg, "%d -9999 0", (int)de);   /* avisar que se fue */
                fw_net_broadcast(msg);
            } else if (ev == FW_NET_MESSAGE) {
                int id = de;
                float mx, my;
                if (fw_net_is_host()) {                               /* "x y": reenviar a los demas */
                    if (sscanf(fw_net_event_text(), "%f %f", &mx, &my) != 2) continue;
                    snprintf(msg, sizeof msg, "%d %.0f %.0f", id, mx, my);
                    for (int32_t i = 0; i < fw_net_peer_count(); i++)
                        if (fw_net_peer(i) != de) fw_net_send(fw_net_peer(i), msg);
                } else if (sscanf(fw_net_event_text(), "%d %f %f", &id, &mx, &my) != 3) continue;
                if (id >= 0 && id < MAX) { hay[id] = mx > -9000; ox[id] = mx; oy[id] = my; }
            }
        }

        x = fw_clamp(x + fw_axis_x() * 150 * fw_delta(), 0, 620);
        y = fw_clamp(y + fw_axis_y() * 150 * fw_delta(), 0, 340);
        if ((envio -= fw_delta()) <= 0 && fw_net_is_connected()) {    /* 20 veces por segundo */
            envio = 0.05f;
            if (fw_net_is_host()) { snprintf(msg, sizeof msg, "0 %.0f %.0f", x, y); fw_net_broadcast(msg); }
            else { snprintf(msg, sizeof msg, "%.0f %.0f", x, y); fw_net_send(FW_NET_SERVER, msg); }
        }

        fw_clear(fw_rgb(30, 34, 48));
        for (int i = 0; i < MAX; i++) if (hay[i]) fw_fill_rect(ox[i], oy[i], 20, 20, fw_rgb(90, 160, 255));
        fw_fill_rect(x, y, 20, 20, fw_rgb(255, 200, 60));
        snprintf(msg, sizeof msg, "%s - %d conectados", fw_net_is_host() ? "Servidor" : fw_net_is_connected() ? "Cliente" : "Buscando...",
                 (int)fw_net_peer_count());
        fw_draw_debug_text(msg, 8, 8, FW_WHITE);
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
