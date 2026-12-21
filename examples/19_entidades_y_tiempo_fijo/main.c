/*
 * Ejemplo 19 - Entidades, busqueda por zona y tiempo fijo (estilo estrategia)
 *
 * 150 unidades en un campo grande: se eligen con un recuadro y se mandan a
 * un lugar, donde forman un cuadrado sin pisarse.
 *
 *   Arrastrar (izq)     elegir unidades con un recuadro
 *   Click derecho       las elegidas van ahi, en formacion
 *   Flechas / borde     mover la camara (el mouse en el borde de la pantalla)
 *   F1                  panel de depuracion
 *
 * Cada unidad es una ENTIDAD con la etiqueta "unidad" y valores con nombre
 * ("destino_x", "destino_y"). Buscarlas por zona es rapido aunque haya miles
 * (fw_entity_query_rect / _radius usan una grilla espacial). La logica corre
 * a 30 pasos fijos por segundo: la partida es la misma en cualquier PC, y el
 * dibujo se suaviza con fw_entity_render_x/y.
 *
 * Novedades: fw_entity_*, fw_set_fixed_step, fw_fixed_update, fw_fixed_delta.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO_MUNDO       1600
#define ALTO_MUNDO        1000
#define ANCHO_PANTALLA    480       /* tamano logico */
#define ALTO_PANTALLA     270
#define UNIDADES          150
#define LADO_UNIDAD       8         /* pixeles */
#define SEPARACION        3         /* pixeles entre unidades en formacion */
#define VELOCIDAD         70        /* pixeles por segundo */
#define VELOCIDAD_CAMARA  300       /* pixeles por segundo */
#define BORDE             6         /* pixeles: el mouse ahi mueve la camara */
#define PASOS_POR_SEGUNDO 30        /* de la logica */

static float camara_x = 300;
static float camara_y = 250;
static bool  arrastrando = false;    /* se esta dibujando el recuadro */
static float recuadro_x = 0;         /* esquina donde empezo el recuadro */
static float recuadro_y = 0;

static void crear_unidades(void)
{
    for (int i = 0; i < UNIDADES; i++) {
        float x = fw_random_float(100, 500);
        float y = fw_random_float(100, 400);
        FwEntity unidad = fw_entity_create(x, y, LADO_UNIDAD, LADO_UNIDAD);
        fw_entity_add_tag(unidad, "unidad");
        fw_entity_set(unidad, "destino_x", fw_entity_x(unidad));
        fw_entity_set(unidad, "destino_y", fw_entity_y(unidad));
    }
}

/* La camara va en tiempo real, no en pasos fijos. */
static void mover_camara(float pantalla_x, float pantalla_y)
{
    bool en_borde_izquierdo = pantalla_x < BORDE;
    bool en_borde_derecho = pantalla_x > ANCHO_PANTALLA - BORDE;
    bool en_borde_de_arriba = pantalla_y < BORDE;
    bool en_borde_de_abajo = pantalla_y > ALTO_PANTALLA - BORDE;

    float avance = VELOCIDAD_CAMARA * fw_delta();
    if (fw_is_key_down(FW_KEY_LEFT)  || en_borde_izquierdo) camara_x -= avance;
    if (fw_is_key_down(FW_KEY_RIGHT) || en_borde_derecho)   camara_x += avance;
    if (fw_is_key_down(FW_KEY_UP)    || en_borde_de_arriba) camara_y -= avance;
    if (fw_is_key_down(FW_KEY_DOWN)  || en_borde_de_abajo)  camara_y += avance;

    /* que no se vea afuera del mundo */
    camara_x = fw_clamp(camara_x, ANCHO_PANTALLA / 2, ANCHO_MUNDO - ANCHO_PANTALLA / 2);
    camara_y = fw_clamp(camara_y, ALTO_PANTALLA / 2, ALTO_MUNDO - ALTO_PANTALLA / 2);
    fw_camera_set(camara_x, camara_y, 1, 0);
}

static void deseleccionar_todas(void)
{
    for (FwEntity e = fw_entity_next(0, "seleccionada"); e; e = fw_entity_next(e, "seleccionada"))
        fw_entity_remove_tag(e, "seleccionada");
}

/* Al soltar el boton, quedan elegidas las unidades dentro del recuadro. */
static void seleccionar(float mouse_x, float mouse_y)
{
    if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
        arrastrando = true;
        recuadro_x = mouse_x;
        recuadro_y = mouse_y;
    }
    if (arrastrando && fw_was_mouse_released(FW_MOUSE_LEFT)) {
        arrastrando = false;
        deseleccionar_todas();
        float ancho = mouse_x - recuadro_x;
        float alto = mouse_y - recuadro_y;
        int encontradas = fw_entity_query_rect(recuadro_x, recuadro_y, ancho, alto, "unidad");
        for (int i = 0; i < encontradas; i++)
            fw_entity_add_tag(fw_entity_query_result(i), "seleccionada");
    }
}

/* Cada elegida recibe un lugar en un cuadrado centrado en el destino. */
static void dar_orden(float destino_x, float destino_y)
{
    int total = fw_entity_count("seleccionada");
    int por_fila = (int)ceilf(sqrtf((float)total));
    int i = 0;
    for (FwEntity e = fw_entity_next(0, "seleccionada"); e; e = fw_entity_next(e, "seleccionada")) {
        int columna = i % por_fila - por_fila / 2;
        int fila = i / por_fila - por_fila / 2;
        fw_entity_set(e, "destino_x", destino_x + (float)columna * (LADO_UNIDAD + SEPARACION));
        fw_entity_set(e, "destino_y", destino_y + (float)fila * (LADO_UNIDAD + SEPARACION));
        i++;
    }
}

static void mover_unidad(FwEntity unidad, float dt)
{
    float x = fw_entity_x(unidad);
    float y = fw_entity_y(unidad);

    /* ir hacia el destino */
    float destino_x = fw_entity_get(unidad, "destino_x");
    float destino_y = fw_entity_get(unidad, "destino_y");
    float distancia = fw_distance(x, y, destino_x, destino_y);
    if (distancia > 1) {
        float avance = fminf(VELOCIDAD * dt, distancia);    /* sin pasarse */
        x += (destino_x - x) / distancia * avance;
        y += (destino_y - y) / distancia * avance;
    }

    /* separarse de las vecinas (sin esto se apilan todas en un punto) */
    float centro_x = x + LADO_UNIDAD / 2;
    float centro_y = y + LADO_UNIDAD / 2;
    int vecinas = fw_entity_query_radius(centro_x, centro_y, LADO_UNIDAD + 1, "unidad");
    for (int i = 0; i < vecinas; i++) {
        FwEntity vecina = fw_entity_query_result(i);
        if (vecina == unidad)
            continue;
        float vecina_x = fw_entity_x(vecina);
        float vecina_y = fw_entity_y(vecina);
        float separacion = fw_distance(x, y, vecina_x, vecina_y);
        if (separacion < 0.01f) {
            /* justo encima: no hay hacia donde empujar, se corre al azar */
            x += fw_random_float(-1, 1);
            continue;
        }
        float empuje = (LADO_UNIDAD + 1 - separacion) * 0.25f;
        if (empuje > 0) {
            x += (x - vecina_x) / separacion * empuje;
            y += (y - vecina_y) / separacion * empuje;
        }
    }

    x = fw_clamp(x, 0, ANCHO_MUNDO - LADO_UNIDAD);
    y = fw_clamp(y, 0, ALTO_MUNDO - LADO_UNIDAD);
    fw_entity_set_position(unidad, x, y);
}

/* Se dibuja entre el paso anterior y el actual, para que no salte. */
static void dibujar_unidades(void)
{
    for (FwEntity e = fw_entity_next(0, "unidad"); e; e = fw_entity_next(e, "unidad")) {
        float x = fw_entity_render_x(e);
        float y = fw_entity_render_y(e);
        fw_fill_rect(x, y, LADO_UNIDAD, LADO_UNIDAD, fw_rgb(90, 170, 240));
        if (fw_entity_has_tag(e, "seleccionada"))
            fw_draw_rect(x - 1, y - 1, LADO_UNIDAD + 2, LADO_UNIDAD + 2, fw_rgb(120, 255, 120));
    }
}

static void dibujar_recuadro(float mouse_x, float mouse_y)
{
    float x = fminf(recuadro_x, mouse_x);
    float y = fminf(recuadro_y, mouse_y);
    float ancho = fabsf(mouse_x - recuadro_x);
    float alto = fabsf(mouse_y - recuadro_y);
    fw_draw_rect(x, y, ancho, alto, fw_rgb(120, 255, 120));
}

static void dibujar_interfaz(void)
{
    char texto[96];
    int seleccionadas = fw_entity_count("seleccionada");
    int unidades = fw_entity_count("unidad");
    snprintf(texto, sizeof texto, "Seleccionadas %d/%d   paso %lld",
             seleccionadas, unidades, (long long)fw_fixed_tick());
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    fw_draw_debug_text("Izq: seleccionar  Der: mover  Borde: camara  F1", 4, 260,
                       fw_rgb(200, 220, 200));
}

int main(void)
{
    if (!fw_init("19 - Entidades y tiempo fijo", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(34, 52, 36));
    fw_set_fixed_step(PASOS_POR_SEGUNDO);
    fw_entity_set_cell_size(32);                /* la grilla que acelera las busquedas */

    crear_unidades();
    fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);

    while (fw_frame()) {
        /* entrada */
        float pantalla_x = fw_mouse_x();
        float pantalla_y = fw_mouse_y();
        mover_camara(pantalla_x, pantalla_y);
        float mouse_x = fw_screen_to_world_x(pantalla_x, pantalla_y);
        float mouse_y = fw_screen_to_world_y(pantalla_x, pantalla_y);
        seleccionar(mouse_x, mouse_y);
        if (fw_was_mouse_pressed(FW_MOUSE_RIGHT)) dar_orden(mouse_x, mouse_y);

        /* logica: en pasos fijos, 0, 1 o varios por frame */
        while (fw_fixed_update())
            for (FwEntity e = fw_entity_next(0, "unidad"); e; e = fw_entity_next(e, "unidad"))
                mover_unidad(e, fw_fixed_delta());

        /* dibujo */
        dibujar_unidades();
        if (arrastrando)
            dibujar_recuadro(mouse_x, mouse_y);
        fw_draw_rect(0, 0, ANCHO_MUNDO, ALTO_MUNDO, fw_rgb(80, 110, 80));

        /* interfaz, en coordenadas de pantalla */
        fw_camera_reset();
        dibujar_interfaz();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
