/*
 * Ejemplo 40 - Unidades que se esquivan
 *
 * Un campo con un rio y dos puentes. Tus tropas (azules) van a donde les
 * digas; una caravana (amarilla) va y viene entre los puentes. Se cruzan,
 * se esquivan y pasan por los puentes sin encimarse.
 *
 *   Click / recuadro   elegir tropas
 *   Click derecho      mandarlas ahi
 *   G                  las elegidas se plantan (nadie las empuja)
 *   D                  ver radios y rumbos
 *   Esc                salir
 *
 * Cada unidad es un agente de una multitud (fw_crowd): el motor busca el
 * camino, mira hacia adelante para correrse antes de chocar, se desliza
 * por la orilla y, cuando llegan muchas al mismo lugar, se juntan
 * alrededor en vez de empujarse para siempre. El juego solo dice a donde
 * ir; la entidad de cada unidad (para elegirla con el mouse) sigue al
 * agente sola.
 *
 * Novedades: fw_crowd_create, fw_crowd_update, fw_crowd_draw_debug,
 * fw_agent_create, fw_agent_set_entity, fw_agent_move_to, fw_agent_arrived,
 * fw_agent_set_anchored, fw_agent_x, fw_agent_y, fw_agent_vel_x,
 * fw_agent_vel_y.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define CASILLA         16       /* pixeles por casilla */
#define NUM_SOLDADOS    30
#define NUM_TANQUES     6
#define NUM_CARAVANA    12
#define NUM_UNIDADES    (NUM_SOLDADOS + NUM_TANQUES + NUM_CARAVANA)
#define RADIO_SOLDADO   5        /* pixeles */
#define RADIO_TANQUE    9
#define VEL_SOLDADO     70       /* pixeles por segundo */
#define VEL_TANQUE      45
#define VEL_CARAVANA    50
#define PISABLE         ".="     /* pasto y puentes */

typedef struct {
    FwAgent  agente;
    FwEntity entidad;            /* para elegirla con el mouse */
    float    radio;
    bool     es_caravana;
    bool     plantada;
} Unidad;

static FwGrid  campo;
static FwCrowd multitud;
static Unidad  unidades[NUM_UNIDADES];
static bool    ver_radios = false;
static int     destino_caravana = 0;     /* 0: puente de arriba, 1: de abajo */

/* Los extremos del viaje de la caravana: de un puente al otro */
static const float CARAVANA_X[2] = { 30 * CASILLA, 30 * CASILLA };
static const float CARAVANA_Y[2] = { 8 * CASILLA + 8, 24 * CASILLA + 8 };

static void crear_unidad(Unidad *unidad, float x, float y, float radio, float velocidad,
                         bool es_caravana)
{
    unidad->agente = fw_agent_create(multitud, x, y, radio, velocidad);
    unidad->radio = radio;
    unidad->es_caravana = es_caravana;
    unidad->plantada = false;
    unidad->entidad = fw_entity_create(0, 0, radio * 2, radio * 2);
    if (!es_caravana)
        fw_entity_add_tag(unidad->entidad, "unidad");   /* solo las propias se eligen */
    fw_agent_set_entity(unidad->agente, unidad->entidad);
}

/* Tropas a la izquierda del rio, caravana en fila sobre la orilla derecha */
static void crear_unidades(void)
{
    int n = 0;
    for (int i = 0; i < NUM_SOLDADOS; i++) {
        float x = 80 + (float)(i % 6) * 16;
        float y = 200 + (float)(i / 6) * 16;
        crear_unidad(&unidades[n++], x, y, RADIO_SOLDADO, VEL_SOLDADO, false);
    }
    for (int i = 0; i < NUM_TANQUES; i++) {
        float x = 220 + (float)(i % 2) * 24;
        float y = 220 + (float)(i / 2) * 24;
        crear_unidad(&unidades[n++], x, y, RADIO_TANQUE, VEL_TANQUE, false);
    }
    for (int i = 0; i < NUM_CARAVANA; i++) {
        float x = 560;
        float y = 160 + (float)i * 18;
        crear_unidad(&unidades[n++], x, y, RADIO_SOLDADO + 1, VEL_CARAVANA, true);
    }
}

/* Todas las elegidas al mismo punto: el motor las acomoda alrededor. */
static void mandar_elegidas(float x, float y)
{
    for (int i = 0; i < NUM_UNIDADES; i++) {
        Unidad *unidad = &unidades[i];
        if (fw_entity_has_tag(unidad->entidad, "seleccionada") && !unidad->plantada)
            fw_agent_move_to(unidad->agente, x, y);
    }
}

static void plantar_elegidas(void)
{
    for (int i = 0; i < NUM_UNIDADES; i++) {
        Unidad *unidad = &unidades[i];
        if (!fw_entity_has_tag(unidad->entidad, "seleccionada"))
            continue;
        unidad->plantada = !unidad->plantada;
        fw_agent_set_anchored(unidad->agente, unidad->plantada);
    }
}

/* Cuando llegaron todas, la caravana sale para el otro puente. */
static void mover_caravana(void)
{
    bool llegaron = true;
    for (int i = 0; i < NUM_UNIDADES; i++) {
        if (unidades[i].es_caravana && !fw_agent_arrived(unidades[i].agente))
            llegaron = false;
    }
    if (!llegaron)
        return;
    destino_caravana = 1 - destino_caravana;
    for (int i = 0; i < NUM_UNIDADES; i++) {
        if (unidades[i].es_caravana)
            fw_agent_move_to(unidades[i].agente, CARAVANA_X[destino_caravana],
                             CARAVANA_Y[destino_caravana]);
    }
}

static void preparar_campo(void)
{
    fw_grid_set_cell_size(campo, CASILLA, CASILLA);
    fw_grid_set_color(campo, ".", fw_rgb(78, 112, 64));
    fw_grid_set_color(campo, "~", fw_rgb(50, 92, 160));
    fw_grid_set_color(campo, "=", fw_rgb(130, 100, 70));
    fw_grid_set_color(campo, "#", fw_rgb(110, 108, 104));
}

/* Un circulo por unidad con una raya hacia donde camina. */
static void dibujar_unidades(void)
{
    for (int i = 0; i < NUM_UNIDADES; i++) {
        Unidad *unidad = &unidades[i];
        float x = fw_agent_x(unidad->agente);
        float y = fw_agent_y(unidad->agente);
        FwColor color = fw_rgb(90, 140, 230);
        if (unidad->es_caravana)
            color = fw_rgb(230, 200, 80);
        if (unidad->plantada)
            color = fw_rgb(160, 110, 230);
        fw_fill_circle(x, y, unidad->radio, color);
        float rumbo_x = fw_agent_vel_x(unidad->agente) * 0.15f;
        float rumbo_y = fw_agent_vel_y(unidad->agente) * 0.15f;
        fw_draw_line(x, y, x + rumbo_x, y + rumbo_y, fw_rgb(20, 20, 30));
        if (fw_entity_has_tag(unidad->entidad, "seleccionada"))
            fw_draw_circle(x, y, unidad->radio + 2, fw_rgb(140, 255, 140));
    }
}

static void dibujar_interfaz(void)
{
    char texto[96];
    snprintf(texto, sizeof texto, "Elegidas: %d", fw_select_count());
    fw_draw_debug_text(texto, 6, 6, FW_WHITE);
    fw_draw_debug_text("Click: elegir  Der: mandar  G: plantar  D: radios", 6, 528,
                       fw_rgb(230, 230, 230));
}

int main(void)
{
    if (!fw_init("40 - Unidades que se esquivan", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(960, 540, FW_SCALE_LETTERBOX);

    campo = fw_grid_load("assets/campo.txt");
    if (!campo) {
        printf("Falta el mapa: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    preparar_campo();
    multitud = fw_crowd_create(campo, PISABLE);
    crear_unidades();

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        fw_select_update("unidad");
        if (fw_was_mouse_pressed(FW_MOUSE_RIGHT))
            mandar_elegidas(fw_mouse_x(), fw_mouse_y());
        if (fw_was_key_pressed(FW_KEY_G))      plantar_elegidas();
        if (fw_was_key_pressed(FW_KEY_D))      ver_radios = !ver_radios;
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();

        /* logica */
        mover_caravana();
        fw_crowd_update(multitud, dt);

        /* dibujo */
        fw_grid_draw(campo);
        dibujar_unidades();
        if (ver_radios)
            fw_crowd_draw_debug(multitud, fw_rgba(255, 255, 255, 160));
        fw_select_draw(fw_rgb(140, 255, 140));

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
