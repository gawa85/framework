/*
 * Ejemplo 21 - Mapa hexagonal y niebla de guerra (estilo Civilization)
 *
 * Dos exploradores recorren un mapa de hexagonos cubierto por la niebla y
 * buscan los campamentos enemigos.
 *
 *   Click en explorador   elegirlo
 *   Tab                   elegir el otro
 *   Click en hexagono     el elegido va por el camino mas corto
 *   Flechas               mover la camara
 *   F                     ver todo (sin niebla)
 *   F1                    panel de depuracion
 *
 * El mapa es texto (assets/mapa.txt): '.' pradera, 'T' bosque, '^' montana,
 * '~' agua, 'E' campamento enemigo. El camino es A* en 6 direcciones y se
 * ve antes de hacer click. NIEBLA: lo que nunca se vio esta negro, lo
 * explorado se ve oscuro y los campamentos solo aparecen cuando un
 * explorador los ve. Bosques y montanas tapan la vista.
 *
 * Novedades: fw_grid_set_shape(FW_GRID_HEX), fw_grid_mouse_col/row,
 * fw_grid_cell_x/y, fw_grid_draw_cell, fw_fog_* (niebla de guerra).
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define PISABLE               "._T@&E"      /* '@' y '&' marcan donde arranca cada explorador */
#define VISTA                 3             /* casillas que ve un explorador */
#define MAX_PASOS             256
#define CANTIDAD_EXPLORADORES 2
#define ANCHO_CASILLA         28            /* pixeles */
#define ALTO_CASILLA          32
#define VELOCIDAD             6             /* casillas por segundo */
#define VELOCIDAD_CAMARA      250           /* pixeles por segundo */
#define ANCHO_PANTALLA        480           /* tamano logico */
#define ALTO_PANTALLA         270
#define MAX_LADO              64            /* columnas y filas que entran en visto[][] */

typedef struct {
    int     col, fila;                   /* casilla actual */
    int     col_anterior, fila_anterior; /* de donde viene (para suavizar) */
    float   avance;                      /* 0..1 entre la anterior y la actual */
    int     camino_col[MAX_PASOS];
    int     camino_fila[MAX_PASOS];
    int     pasos;                       /* largo del camino */
    int     paso_actual;                 /* el proximo paso a dar */
    FwColor color;
} Explorador;

static FwGrid     mapa;
static FwFog      niebla;
static int        columnas, filas;
static float      ancho_mundo, alto_mundo;          /* pixeles */
static Explorador exploradores[CANTIDAD_EXPLORADORES];
static int        elegido = 0;                      /* el que recibe las ordenes */
static bool       ver_todo = false;                 /* F: sin niebla */
static bool       visto[MAX_LADO][MAX_LADO];        /* campamentos ya vistos [fila][col] */
static int        campamentos_vistos = 0;
static int        total_campamentos = 0;
static float      camara_x = 240;
static float      camara_y = 135;

/* Arranca en la casilla marcada con esa letra en el mapa. */
static Explorador crear_explorador(const char *marca, FwColor color)
{
    Explorador explorador = { 0 };
    explorador.col = fw_grid_find_col(mapa, marca);
    explorador.fila = fw_grid_find_row(mapa, marca);
    explorador.col_anterior = explorador.col;
    explorador.fila_anterior = explorador.fila;
    explorador.avance = 1;
    explorador.color = color;
    return explorador;
}

static void ir_a(Explorador *explorador, int col, int fila)
{
    int pasos = fw_grid_find_path(mapa, explorador->col, explorador->fila, col, fila,
                                  PISABLE, FW_FALSE);
    if (pasos > MAX_PASOS)
        pasos = MAX_PASOS;
    for (int i = 0; i < pasos; i++) {
        explorador->camino_col[i] = fw_path_col(i);
        explorador->camino_fila[i] = fw_path_row(i);
    }
    explorador->pasos = pasos;
    explorador->paso_actual = 0;
}

/* Cuando termina de llegar a una casilla, pasa a la siguiente del camino. */
static void avanzar(Explorador *explorador, float dt)
{
    explorador->avance += dt * VELOCIDAD;
    if (explorador->avance < 1)
        return;
    explorador->avance = 1;
    if (explorador->paso_actual >= explorador->pasos)
        return;                                     /* llego */

    explorador->col_anterior = explorador->col;
    explorador->fila_anterior = explorador->fila;
    explorador->col = explorador->camino_col[explorador->paso_actual];
    explorador->fila = explorador->camino_fila[explorador->paso_actual];
    explorador->paso_actual++;
    explorador->avance = 0;
}

/* Donde se dibuja: entre el centro de la casilla anterior y el de la actual. */
static float posicion_x(const Explorador *explorador)
{
    float desde = fw_grid_cell_x(mapa, explorador->col_anterior, explorador->fila_anterior);
    float hasta = fw_grid_cell_x(mapa, explorador->col, explorador->fila);
    return fw_lerp(desde, hasta, explorador->avance);
}

static float posicion_y(const Explorador *explorador)
{
    float desde = fw_grid_cell_y(mapa, explorador->col_anterior, explorador->fila_anterior);
    float hasta = fw_grid_cell_y(mapa, explorador->col, explorador->fila);
    return fw_lerp(desde, hasta, explorador->avance);
}

static void contar_campamentos(void)
{
    for (int fila = 0; fila < filas; fila++) {
        for (int col = 0; col < columnas; col++) {
            if (fw_grid_get(mapa, col, fila) == 'E')
                total_campamentos++;
        }
    }
}

static void mover_camara(float dt)
{
    float avance = VELOCIDAD_CAMARA * dt;
    if (fw_is_key_down(FW_KEY_LEFT))  camara_x -= avance;
    if (fw_is_key_down(FW_KEY_RIGHT)) camara_x += avance;
    if (fw_is_key_down(FW_KEY_UP))    camara_y -= avance;
    if (fw_is_key_down(FW_KEY_DOWN))  camara_y += avance;

    /* que no se vea afuera del mapa */
    camara_x = fw_clamp(camara_x, ANCHO_PANTALLA / 2, ancho_mundo - ANCHO_PANTALLA / 2);
    camara_y = fw_clamp(camara_y, ALTO_PANTALLA / 2, alto_mundo - ALTO_PANTALLA / 2);
    fw_camera_set(camara_x, camara_y, 1, 0);
}

/* Que explorador esta en esa casilla (-1 si ninguno). */
static int explorador_en(int col, int fila)
{
    for (int i = 0; i < CANTIDAD_EXPLORADORES; i++) {
        if (exploradores[i].col == col && exploradores[i].fila == fila)
            return i;
    }
    return -1;
}

/* Click sobre un explorador: elegirlo. Sobre otra casilla: mandar al elegido. */
static void hacer_click(int col, int fila)
{
    int otro = explorador_en(col, fila);
    if (otro >= 0)
        elegido = otro;
    else
        ir_a(&exploradores[elegido], col, fila);
}

static FwColor color_terreno(int casilla)
{
    switch (casilla) {
    case '~': return fw_rgb(50, 90, 170);
    case '^': return fw_rgb(120, 110, 100);
    case 'T': return fw_rgb(60, 120, 60);
    default:  return fw_rgb(110, 160, 80);       /* pradera */
    }
}

static void dibujar_casilla(int col, int fila)
{
    int estado = fw_fog_state(niebla, col, fila);
    if (estado == FW_FOG_HIDDEN && !ver_todo)
        return;                                     /* lo tapa la niebla */

    int casilla = fw_grid_get(mapa, col, fila);
    float x = fw_grid_cell_x(mapa, col, fila);
    float y = fw_grid_cell_y(mapa, col, fila);
    fw_grid_draw_cell(mapa, col, fila, color_terreno(casilla), FW_TRUE);
    fw_grid_draw_cell(mapa, col, fila, fw_rgba(0, 0, 0, 60), FW_FALSE);   /* el borde */

    if (casilla == '^')
        fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150));
    if (casilla == 'T') {
        fw_fill_circle(x - 5, y + 1, 5, fw_rgb(30, 80, 40));
        fw_fill_circle(x + 4, y - 3, 6, fw_rgb(40, 95, 45));
    }

    /* los campamentos solo aparecen si alguien los ve ahora, no en lo explorado */
    bool se_ve_ahora = estado == FW_FOG_VISIBLE || ver_todo;
    if (casilla == 'E' && se_ve_ahora) {
        fw_fill_triangle(x - 8, y + 7, x, y - 8, x + 8, y + 7, fw_rgb(200, 60, 50));
        if (!visto[fila][col]) {
            visto[fila][col] = true;
            campamentos_vistos++;
        }
    }
}

static void dibujar_terreno(void)
{
    for (int fila = 0; fila < filas; fila++) {
        for (int col = 0; col < columnas; col++)
            dibujar_casilla(col, fila);
    }
}

/* El camino que haria el elegido hasta el mouse; rojo si no se puede llegar. */
static void dibujar_recorrido(int col, int fila)
{
    Explorador *explorador = &exploradores[elegido];
    int pasos = fw_grid_find_path(mapa, explorador->col, explorador->fila, col, fila,
                                  PISABLE, FW_FALSE);
    FwColor sombra = fw_rgba(255, 255, 255, 70);
    for (int i = 0; i < pasos; i++)
        fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), sombra, FW_TRUE);

    if (pasos > 0)
        fw_grid_draw_cell(mapa, col, fila, FW_WHITE, FW_FALSE);
    else
        fw_grid_draw_cell(mapa, col, fila, FW_RED, FW_FALSE);
}

static void dibujar_exploradores(void)
{
    for (int i = 0; i < CANTIDAD_EXPLORADORES; i++) {
        float x = posicion_x(&exploradores[i]);
        float y = posicion_y(&exploradores[i]);
        if (i == elegido)
            fw_draw_circle(x, y, 9, FW_WHITE);
        fw_fill_circle(x, y, 6, exploradores[i].color);
    }
}

static void dibujar_interfaz(void)
{
    int casillas = columnas * filas;
    int descubiertas = casillas - fw_fog_count(niebla, FW_FOG_HIDDEN);
    int explorado = descubiertas * 100 / casillas;          /* por ciento */

    char texto[128];
    snprintf(texto, sizeof texto, "Explorado %d%%   Campamentos %d/%d",
             explorado, campamentos_vistos, total_campamentos);
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    fw_draw_debug_text("Click: elegir/mover  Tab  Flechas  F: ver todo", 4, 260,
                       fw_rgb(200, 200, 210));
}

int main(void)
{
    if (!fw_init("21 - Hexagonos y niebla", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(10, 10, 16));

    mapa = fw_grid_load("assets/mapa.txt");
    if (!mapa) {
        printf("Falta el mapa: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    fw_grid_set_shape(mapa, FW_GRID_HEX);
    fw_grid_set_cell_size(mapa, ANCHO_CASILLA, ALTO_CASILLA);
    columnas = fw_grid_cols(mapa);
    filas = fw_grid_rows(mapa);

    /* Las filas de hexagonos se encastran: cada una baja 3/4 del alto, y
     * las impares se corren media casilla a la derecha. */
    ancho_mundo = (columnas + 0.5f) * ANCHO_CASILLA;
    alto_mundo = filas * (ALTO_CASILLA * 3 / 4) + ALTO_CASILLA / 4;

    niebla = fw_fog_create(mapa);
    fw_fog_set_blockers(niebla, "T^");      /* bosques y montanas tapan lo que hay detras */

    exploradores[0] = crear_explorador("@", fw_rgb(240, 220, 90));
    exploradores[1] = crear_explorador("&", fw_rgb(90, 220, 240));
    contar_campamentos();

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        mover_camara(dt);
        if (fw_was_key_pressed(FW_KEY_TAB)) elegido = 1 - elegido;
        if (fw_was_key_pressed(FW_KEY_F))   ver_todo = !ver_todo;

        int col_mouse = fw_grid_mouse_col(mapa);
        int fila_mouse = fw_grid_mouse_row(mapa);
        bool mouse_en_mapa = fw_grid_inside(mapa, col_mouse, fila_mouse);
        if (mouse_en_mapa && fw_was_mouse_pressed(FW_MOUSE_LEFT))
            hacer_click(col_mouse, fila_mouse);

        /* logica */
        for (int i = 0; i < CANTIDAD_EXPLORADORES; i++)
            avanzar(&exploradores[i], dt);

        /* niebla: lo de antes queda explorado, y cada explorador ve a su alrededor */
        fw_fog_begin(niebla);
        for (int i = 0; i < CANTIDAD_EXPLORADORES; i++)
            fw_fog_reveal(niebla, exploradores[i].col, exploradores[i].fila, VISTA);

        /* dibujo */
        dibujar_terreno();
        if (mouse_en_mapa)
            dibujar_recorrido(col_mouse, fila_mouse);
        dibujar_exploradores();
        if (!ver_todo)
            fw_fog_draw(niebla);

        /* interfaz, en coordenadas de pantalla */
        fw_camera_reset();
        dibujar_interfaz();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
