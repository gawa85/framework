/*
 * Ejemplo 29 - Red: varios jugadores moviendo su cuadrado
 *
 * Cada ventana es un jugador: el cuadrado propio es amarillo y los de los
 * demas, azules. Abrir el ejemplo dos (o mas) veces: el primero no encuentra
 * a nadie y se vuelve servidor; los demas se conectan a el.
 *
 *   Flechas / WASD   mover el cuadrado
 *
 * Para jugar entre dos computadoras, cambiar "localhost" por la IP del servidor.
 * Mensajes: el cliente manda "x y"; el servidor reenvia "id x y" a los demas
 * (y "id -9999 0" cuando alguien se va).
 *
 * Novedades: fw_net_host, fw_net_connect, fw_net_poll, fw_net_event_peer,
 * fw_net_event_text, fw_net_send, fw_net_broadcast, fw_net_is_host, fw_random_randomize.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define PUERTO          5000
#define MAX_CLIENTES    8
#define MAX_JUGADORES   65       /* ids de los pares: el servidor es el 0 */
#define LADO            20       /* del cuadrado, en pixeles */
#define VELOCIDAD       150      /* pixeles por segundo */
#define INTERVALO_ENVIO 0.05f    /* segundos: la posicion se manda 20 veces por segundo */
#define FUERA           -9999    /* x que avisa "este jugador se fue" */

static float jugador_x, jugador_y;               /* el cuadrado propio */
static float espera_envio = 0;                   /* segundos hasta el proximo envio */
static float otros_x[MAX_JUGADORES];             /* los cuadrados de los demas, por id */
static float otros_y[MAX_JUGADORES];
static bool  hay_otro[MAX_JUGADORES];

/* Nadie contesto en el puerto: este programa pasa a ser el servidor */
static void hacerse_servidor(void)
{
    if (fw_net_host(PUERTO, MAX_CLIENTES))
        printf("Soy el servidor (puerto %d)\n", PUERTO);
}

static void anotar_otro(int id_jugador, float x, float y)
{
    if (id_jugador < 0 || id_jugador >= MAX_JUGADORES)
        return;
    hay_otro[id_jugador] = x > -9000;        /* FUERA: se fue */
    otros_x[id_jugador] = x;
    otros_y[id_jugador] = y;
}

/* Solo el servidor: un cliente se desconecto y se les avisa a los demas */
static void se_fue(int32_t quien)
{
    if (quien >= MAX_JUGADORES)
        return;
    hay_otro[quien] = false;
    char mensaje[64];
    snprintf(mensaje, sizeof mensaje, "%d %d 0", (int)quien, FUERA);
    fw_net_broadcast(mensaje);
}

static void recibir(int32_t quien, const char *texto)
{
    int id_jugador;
    float x, y;
    if (fw_net_is_host()) {
        /* de un cliente llega "x y": se le agrega quien es y se reenvia a los demas */
        if (sscanf(texto, "%f %f", &x, &y) != 2)
            return;
        id_jugador = quien;
        char mensaje[64];
        snprintf(mensaje, sizeof mensaje, "%d %.0f %.0f", id_jugador, x, y);
        for (int32_t i = 0; i < fw_net_peer_count(); i++) {
            if (fw_net_peer(i) != quien)
                fw_net_send(fw_net_peer(i), mensaje);
        }
    } else {
        /* del servidor llega "id x y" */
        if (sscanf(texto, "%d %f %f", &id_jugador, &x, &y) != 3)
            return;
    }
    anotar_otro(id_jugador, x, y);
}

static void atender_red(void)
{
    int32_t evento;
    while ((evento = fw_net_poll()) != FW_NET_NONE) {
        int32_t quien = fw_net_event_peer();
        if (evento == FW_NET_DISCONNECTED && !fw_net_is_host() && !fw_net_is_connected())
            hacerse_servidor();
        else if (evento == FW_NET_CONNECTED)
            printf("Conectado: %d\n", (int)quien);
        else if (evento == FW_NET_DISCONNECTED && fw_net_is_host())
            se_fue(quien);
        else if (evento == FW_NET_MESSAGE)
            recibir(quien, fw_net_event_text());
    }
}

static void mover(void)
{
    jugador_x = fw_clamp(jugador_x + fw_axis_x() * VELOCIDAD * fw_delta(), 0, 640 - LADO);
    jugador_y = fw_clamp(jugador_y + fw_axis_y() * VELOCIDAD * fw_delta(), 0, 360 - LADO);
}

static void enviar_posicion(void)
{
    espera_envio -= fw_delta();
    if (espera_envio > 0 || !fw_net_is_connected())
        return;
    espera_envio = INTERVALO_ENVIO;

    char mensaje[64];
    if (fw_net_is_host()) {
        /* el servidor es el 0 */
        snprintf(mensaje, sizeof mensaje, "0 %.0f %.0f", jugador_x, jugador_y);
        fw_net_broadcast(mensaje);
    } else {
        snprintf(mensaje, sizeof mensaje, "%.0f %.0f", jugador_x, jugador_y);
        fw_net_send(FW_NET_SERVER, mensaje);
    }
}

static void dibujar_jugadores(void)
{
    for (int i = 0; i < MAX_JUGADORES; i++) {
        if (hay_otro[i])
            fw_fill_rect(otros_x[i], otros_y[i], LADO, LADO, fw_rgb(90, 160, 255));
    }
    fw_fill_rect(jugador_x, jugador_y, LADO, LADO, fw_rgb(255, 200, 60));
}

static void dibujar_interfaz(void)
{
    const char *estado = "Buscando...";
    if (fw_net_is_host())
        estado = "Servidor";
    else if (fw_net_is_connected())
        estado = "Cliente";

    char texto[64];
    snprintf(texto, sizeof texto, "%s - %d conectados", estado, (int)fw_net_peer_count());
    fw_draw_debug_text(texto, 8, 8, FW_WHITE);
}

int main(void)
{
    if (!fw_init("29 - Red", 640, 360, FW_INIT_RESIZABLE))
        return 1;
    fw_random_randomize();                    /* cada ventana arranca en otro lugar */
    fw_net_connect("localhost", PUERTO);      /* si no hay nadie, sere el servidor */
    jugador_x = fw_random_float(40, 600);
    jugador_y = fw_random_float(40, 320);

    while (fw_frame()) {
        /* red */
        atender_red();

        /* entrada */
        mover();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();

        /* logica */
        enviar_posicion();

        /* dibujo */
        fw_clear(fw_rgb(30, 34, 48));
        dibujar_jugadores();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
