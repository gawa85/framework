/*
 * Ejemplo 23 - Estrategia en tiempo real: seleccion, ordenes, flujo y edificios
 *
 * 40 unidades en un mapa generado. Se eligen, se les da una orden y van todas
 * juntas rodeando el agua y las montanas; el bosque las frena.
 *
 *   Click o recuadro   elegir unidades (fw_select_update)
 *   Shift              sumar a las elegidas
 *   Ctrl+1..9          guardar el grupo elegido
 *   1..9               volver a elegir ese grupo
 *   Click derecho      ir ahi
 *   B                  modo construccion (click: poner un cuartel)
 *   V                  ver las flechas del flujo
 *   Flechas            mover la camara (tambien: mouse en el borde, arrastrar
 *                      con la rueda apretada o click en el minimapa)
 *   F1                 depuracion
 *
 * Cada orden es UN campo de flujo (fw_flow) para todo el grupo, no un camino
 * por unidad. El cuartel de 3x3 se puede poner (verde) si todo es pradera y
 * no hay unidades; al ponerlo, las ordenes se recalculan.
 *
 * Novedades: fw_select_*, fw_formation_x/y, fw_flow_*, fw_camera_edge_scroll,
 * fw_camera_drag, fw_grid_area_is, fw_grid_fill_area.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define CASILLA    16       /* pixeles */
#define PISABLE    ".T"     /* pradera y bosque */
#define UNIDADES   40
#define ORDENES    8        /* ordenes distintas en marcha a la vez */
#define LADO       7        /* de una unidad, en pixeles */
#define VEL_UNIDAD 55       /* de una unidad en pradera, pixeles por segundo */
#define CUARTEL    3        /* lado del cuartel, en casillas */
#define VEL_CAMARA 300      /* pixeles por segundo */
#define INICIO_X   560      /* centro de la formacion inicial, en pixeles */
#define INICIO_Y   440
#define SEPARACION 11       /* entre unidades de la formacion, en pixeles */

static FwGrid mapa;
static FwFlow orden[ORDENES];
static int    en_orden[ORDENES];   /* cuantas unidades siguen cada orden */
static bool   construir;           /* modo construccion */
static bool   ver_flechas;         /* dibujar el flujo */

static bool es_pisable(float x, float y)
{
    return fw_grid_is(mapa, (int)floorf(x / CASILLA), (int)floorf(y / CASILLA), PISABLE);
}

static void crear_mapa(void)
{
    mapa = fw_grid_create(80, 50, '.');
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
    fw_grid_generate(mapa, 3, 0.08f, "~~...........TTT^");
    fw_grid_set_cost(mapa, "T", 2);                 /* en el bosque van a mitad de velocidad */
    fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 170));
    fw_grid_set_color(mapa, ".", fw_rgb(100, 150, 75));
    fw_grid_set_color(mapa, "T", fw_rgb(55, 110, 55));
    fw_grid_set_color(mapa, "^", fw_rgb(120, 110, 100));
    fw_grid_set_color(mapa, "H", fw_rgb(150, 90, 60));   /* cuartel */
    for (int i = 0; i < ORDENES; i++)
        orden[i] = fw_flow_create(mapa);
}

/* Las unidades arrancan en formacion, en una pradera cerca del centro del
 * mapa: fw_formation_x/y dan el centro del lugar numero i de un cuadrado. */
static void crear_unidades(void)
{
    for (int i = 0; i < UNIDADES; i++) {
        float centro_x = fw_formation_x(i, UNIDADES, INICIO_X, SEPARACION);
        float centro_y = fw_formation_y(i, UNIDADES, INICIO_Y, SEPARACION);
        FwEntity unidad = fw_entity_create(centro_x - LADO / 2.0f, centro_y - LADO / 2.0f,
                                           LADO, LADO);
        fw_entity_add_tag(unidad, "unidad");
    }
}

/* La primera orden que no sigue nadie, o -1 si estan todas en uso. */
static int orden_libre(void)
{
    for (int i = 0; i < ORDENES; i++) {
        if (en_orden[i] == 0)
            return i;
    }
    return -1;
}

/* Cada unidad guarda en "orden" cual sigue: 0 = ninguna, n = orden[n - 1]. */
static void dar_orden(int col, int fila)
{
    int libre = orden_libre();
    if (libre < 0)
        return;
    if (!fw_flow_build(orden[libre], col, fila, PISABLE, FW_TRUE))
        return;
    FwEntity unidad = fw_entity_next(0, "seleccionada");
    while (unidad) {
        int vieja = (int)fw_entity_get(unidad, "orden");
        if (vieja > 0)
            en_orden[vieja - 1]--;
        fw_entity_set(unidad, "orden", (float)(libre + 1));
        en_orden[libre]++;
        unidad = fw_entity_next(unidad, "seleccionada");
    }
}

/* Llego si esta cerca del destino; mas lejos cuanto mas grande es el grupo,
 * porque no entran todas en la misma casilla. */
static bool llego(int o, float x, float y)
{
    float distancia = fw_flow_distance(orden[o], x, y);
    float radio = 0.5f + sqrtf((float)en_orden[o]) * 0.45f;
    return distancia >= 0 && distancia <= radio;
}

/* Empuja (x, y) lejos de las otras unidades que tiene encima. */
static void separar_de_vecinas(FwEntity unidad, float centro_x, float centro_y,
                               float *x, float *y)
{
    int vecinas = fw_entity_query_radius(centro_x, centro_y, LADO + 1, "unidad");
    for (int i = 0; i < vecinas; i++) {
        FwEntity vecina = fw_entity_query_result(i);
        if (vecina == unidad)
            continue;
        float dx = *x - fw_entity_x(vecina);
        float dy = *y - fw_entity_y(vecina);
        float distancia = sqrtf(dx * dx + dy * dy);
        if (distancia < 0.01f) {
            *x += fw_random_float(-0.5f, 0.5f);   /* justo encima: para cualquier lado */
            continue;
        }
        float empuje = fminf((LADO + 1 - distancia) * 0.3f, 1.5f);
        if (empuje > 0) {
            *x += dx / distancia * empuje;
            *y += dy / distancia * empuje;
        }
    }
}

static void mover(FwEntity unidad, float dt)
{
    int o = (int)fw_entity_get(unidad, "orden") - 1;
    float x = fw_entity_x(unidad);
    float y = fw_entity_y(unidad);
    float centro_x = x + LADO / 2.0f;
    float centro_y = y + LADO / 2.0f;
    if (o >= 0 && llego(o, centro_x, centro_y)) {
        fw_entity_set(unidad, "orden", 0);
        en_orden[o]--;
        o = -1;
    }

    float nueva_x = x;
    float nueva_y = y;
    if (o >= 0) {
        int costo = fw_grid_cost(mapa, (int)(centro_x / CASILLA), (int)(centro_y / CASILLA));
        float velocidad = VEL_UNIDAD / (float)costo;
        nueva_x += fw_flow_dir_x(orden[o], centro_x, centro_y) * velocidad * dt;
        nueva_y += fw_flow_dir_y(orden[o], centro_x, centro_y) * velocidad * dt;
    }
    separar_de_vecinas(unidad, centro_x, centro_y, &nueva_x, &nueva_y);

    /* sin meterse en el agua ni en las montanas: cada eje por separado,
     * asi se desliza por la orilla en vez de frenarse */
    if (!es_pisable(nueva_x + LADO / 2.0f, y + LADO / 2.0f))
        nueva_x = x;
    if (!es_pisable(nueva_x + LADO / 2.0f, nueva_y + LADO / 2.0f))
        nueva_y = y;
    fw_entity_set_position(unidad, nueva_x, nueva_y);
}

static void mover_unidades(float dt)
{
    FwEntity unidad = fw_entity_next(0, "unidad");
    while (unidad) {
        mover(unidad, dt);
        unidad = fw_entity_next(unidad, "unidad");
    }
}

/* Camara: mouse en el borde, rueda apretada, flechas o minimapa. */
static void mover_camara(float dt)
{
    fw_camera_edge_scroll(350, 6);
    fw_camera_drag(FW_MOUSE_MIDDLE);
    float cam_x = fw_camera_x();
    float cam_y = fw_camera_y();
    float velocidad = VEL_CAMARA * dt;
    if (fw_is_key_down(FW_KEY_LEFT))  cam_x -= velocidad;
    if (fw_is_key_down(FW_KEY_RIGHT)) cam_x += velocidad;
    if (fw_is_key_down(FW_KEY_UP))    cam_y -= velocidad;
    if (fw_is_key_down(FW_KEY_DOWN))  cam_y += velocidad;
    if (fw_minimap_is_hovered() && fw_is_mouse_down(FW_MOUSE_LEFT)) {
        cam_x = fw_minimap_mouse_x();
        cam_y = fw_minimap_mouse_y();
    }
    fw_camera_set(cam_x, cam_y, 1, 0);
}

/* Todo pradera y sin unidades encima. */
static bool se_puede_construir(int col, int fila)
{
    float x = (float)col * CASILLA;
    float y = (float)fila * CASILLA;
    if (!fw_grid_area_is(mapa, col, fila, CUARTEL, CUARTEL, "."))
        return false;
    return fw_entity_query_rect(x, y, CUARTEL * CASILLA, CUARTEL * CASILLA, "unidad") == 0;
}

/* El cuartel tapa el paso: las ordenes en marcha buscan otra vuelta. */
static void poner_cuartel(int col, int fila)
{
    fw_grid_fill_area(mapa, col, fila, CUARTEL, CUARTEL, 'H');
    for (int i = 0; i < ORDENES; i++) {
        if (en_orden[i] > 0)
            fw_flow_rebuild(orden[i]);
    }
}

/* Las flechas del flujo que sigue la primera elegida. */
static void dibujar_flujo(void)
{
    FwEntity primera = fw_entity_next(0, "seleccionada");
    if (!primera)
        return;
    int o = (int)fw_entity_get(primera, "orden") - 1;
    if (o >= 0)
        fw_flow_draw(orden[o], fw_rgba(255, 255, 255, 120));
}

/* Un circulo que late en el destino de cada orden en marcha. */
static void dibujar_destinos(void)
{
    for (int i = 0; i < ORDENES; i++) {
        if (en_orden[i] == 0)
            continue;
        int col = fw_flow_target_col(orden[i]);
        int fila = fw_flow_target_row(orden[i]);
        float x = fw_grid_cell_x(mapa, col, fila);
        float y = fw_grid_cell_y(mapa, col, fila);
        float radio = 5 + 2 * sinf((float)fw_time() * 6);
        fw_draw_circle(x, y, radio, fw_rgb(255, 230, 120));
    }
}

static void dibujar_unidades(void)
{
    FwEntity unidad = fw_entity_next(0, "unidad");
    while (unidad) {
        float x = fw_entity_x(unidad);
        float y = fw_entity_y(unidad);
        fw_fill_rect(x, y, LADO, LADO, fw_rgb(70, 140, 230));
        if (fw_entity_has_tag(unidad, "seleccionada"))
            fw_draw_rect(x - 1, y - 1, LADO + 2, LADO + 2, fw_rgb(140, 255, 140));
        unidad = fw_entity_next(unidad, "unidad");
    }
}

/* Donde quedaria el cuartel: verde si se puede, rojo si no. */
static void dibujar_cuartel(int col, int fila, bool se_puede)
{
    FwColor color = fw_rgba(255, 60, 60, 110);
    if (se_puede)
        color = fw_rgba(80, 255, 80, 110);
    float x = (float)col * CASILLA;
    float y = (float)fila * CASILLA;
    fw_fill_rect(x, y, CUARTEL * CASILLA, CUARTEL * CASILLA, color);
}

static void dibujar_interfaz(void)
{
    fw_camera_reset();
    fw_minimap_draw(mapa, FW_NONE, 374, 194, 100, 62);

    int activas = 0;
    for (int i = 0; i < ORDENES; i++) {
        if (en_orden[i] > 0)
            activas++;
    }
    const char *modo = "";
    if (construir)
        modo = "   CONSTRUYENDO";
    char texto[128];
    snprintf(texto, sizeof texto, "Elegidas %d/%d   Ordenes %d%s",
             fw_select_count(), UNIDADES, activas, modo);
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    fw_draw_debug_text("Izq: elegir  Der: ir  B: construir  V: flujo", 4, 260,
                       fw_rgb(230, 230, 230));
}

int main(void)
{
    if (!fw_init("23 - Estrategia en tiempo real", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    crear_mapa();
    crear_unidades();
    fw_entity_set_cell_size(32);
    fw_camera_set_bounds(0, 0, fw_grid_world_width(mapa), fw_grid_world_height(mapa));
    fw_camera_set(640, 400, 1, 0);

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_B))      construir = !construir;
        if (fw_was_key_pressed(FW_KEY_V))      ver_flechas = !ver_flechas;
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
        mover_camara(dt);

        /* logica */
        int col_mouse = fw_grid_mouse_col(mapa);
        int fila_mouse = fw_grid_mouse_row(mapa);
        int col_cuartel = col_mouse - 1;            /* el cuartel, centrado en el mouse */
        int fila_cuartel = fila_mouse - 1;
        bool se_puede = se_puede_construir(col_cuartel, fila_cuartel);
        if (construir) {
            bool click = fw_was_mouse_pressed(FW_MOUSE_LEFT) && !fw_minimap_is_hovered();
            if (se_puede && click)
                poner_cuartel(col_cuartel, fila_cuartel);
        } else {
            fw_select_update("unidad");
            bool hay_elegidas = fw_select_count() > 0;
            bool destino_pisable = fw_grid_is(mapa, col_mouse, fila_mouse, PISABLE);
            if (fw_was_mouse_pressed(FW_MOUSE_RIGHT) && hay_elegidas && destino_pisable)
                dar_orden(col_mouse, fila_mouse);
        }
        mover_unidades(dt);

        /* dibujo */
        fw_grid_draw(mapa);
        if (ver_flechas)
            dibujar_flujo();
        dibujar_destinos();
        dibujar_unidades();
        if (construir && fw_grid_inside(mapa, col_mouse, fila_mouse))
            dibujar_cuartel(col_cuartel, fila_cuartel, se_puede);
        fw_select_draw(fw_rgb(140, 255, 140));

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
