/*
 * Ejemplo 22 - Mapa generado, costos de terreno, alcance y minimapa (por turnos)
 *
 * Un explorador recorre por turnos un mapa hexagonal que se GENERA con una
 * semilla (fw_grid_generate): agua, pradera, bosque, colinas y montanas.
 *
 *   Click      ir hasta ahi (si le alcanzan los puntos)
 *   Espacio    nueva ronda
 *   N          otro mapa
 *   C          mapa de cuevas
 *   Flechas    mover la camara
 *   Minimapa   click o arrastrar para mirar ese lugar
 *   F1         depuracion
 *
 * El explorador tiene 4 puntos por ronda. Pradera cuesta 1, bosque y colina
 * 2; agua y montana no se pisan. Se pintan los hexagonos a los que llega
 * (fw_grid_reach) y el camino mas barato hasta el mouse, con su costo.
 * Desde una colina ve mas lejos.
 *
 * Novedades: fw_grid_generate, fw_grid_cave, fw_grid_set_cost, fw_grid_reach,
 * fw_reach_*, fw_path_cost, fw_grid_set_color, fw_grid_draw, fw_minimap_*.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO          480             /* pantalla logica, en pixeles */
#define ALTO           270
#define COLUMNAS       60
#define FILAS          40
#define TERRENO        "~~~~....TThh^" /* de lo mas bajo a lo mas alto */
#define ESCALA_TERRENO 0.09f           /* mas chico = manchas mas grandes */
#define PISABLE        ".Th"           /* pradera, bosque y colina */
#define PUNTOS_RONDA   4
#define MAX_PASOS      64
#define PAUSA_PASO     0.15f           /* segundos entre paso y paso */
#define VISTA_LLANO    3               /* casillas que ve alrededor */
#define VISTA_COLINA   5
#define VEL_CAMARA     300             /* pixeles por segundo */

static FwGrid   mapa;
static FwFog    niebla;
static uint32_t semilla = 7;           /* la del mapa actual */
static int      ronda = 1;
static int      col, fila;             /* donde esta el explorador */
static float    puntos;                /* los que le quedan en esta ronda */
static int      camino_col[MAX_PASOS], camino_fila[MAX_PASOS];
static int      pasos;                 /* largo del camino que sigue */
static int      paso_actual;           /* por cual paso va */
static float    espera;                /* falta para dar el proximo paso */
static float    cam_x, cam_y;

static void crear_mapa(void)
{
    mapa = fw_grid_create(COLUMNAS, FILAS, '.');
    fw_grid_set_shape(mapa, FW_GRID_HEX);
    fw_grid_set_cell_size(mapa, 28, 32);
    fw_grid_set_cost(mapa, "Th", 2);                /* bosque y colina cuestan 2 */
    fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 170));
    fw_grid_set_color(mapa, ".", fw_rgb(110, 160, 80));
    fw_grid_set_color(mapa, "T", fw_rgb(60, 120, 60));
    fw_grid_set_color(mapa, "h", fw_rgb(150, 150, 90));
    fw_grid_set_color(mapa, "^", fw_rgb(120, 110, 100));
    niebla = fw_fog_create(mapa);
    fw_fog_set_blockers(niebla, "T^");              /* bosque y montana tapan la vista */
}

/* Pone al explorador en la pradera mas cercana al centro y empieza de cero. */
static void empezar_mapa(void)
{
    int menor_distancia = 1 << 30;
    for (int f = 0; f < FILAS; f++) {
        for (int c = 0; c < COLUMNAS; c++) {
            int distancia = fw_grid_distance(mapa, c, f, COLUMNAS / 2, FILAS / 2);
            if (fw_grid_is(mapa, c, f, ".") && distancia < menor_distancia) {
                menor_distancia = distancia;
                col = c;
                fila = f;
            }
        }
    }
    pasos = 0;
    paso_actual = 0;
    puntos = PUNTOS_RONDA;
    ronda = 1;
    fw_fog_reset(niebla);
    cam_x = fw_grid_cell_x(mapa, col, fila);
    cam_y = fw_grid_cell_y(mapa, col, fila);
}

static void mapa_nuevo(void)
{
    semilla++;
    fw_grid_generate(mapa, semilla, ESCALA_TERRENO, TERRENO);
    empezar_mapa();
}

static void mapa_de_cuevas(void)
{
    semilla++;
    fw_grid_cave(mapa, semilla, 0.45f, "^", ".", 5);   /* 45% de montana al empezar, 5 pasadas */
    empezar_mapa();
}

static void nueva_ronda(void)
{
    puntos = PUNTOS_RONDA;
    ronda++;
}

static void mover_camara(float dt)
{
    float velocidad = VEL_CAMARA * dt;
    if (fw_is_key_down(FW_KEY_LEFT))  cam_x -= velocidad;
    if (fw_is_key_down(FW_KEY_RIGHT)) cam_x += velocidad;
    if (fw_is_key_down(FW_KEY_UP))    cam_y -= velocidad;
    if (fw_is_key_down(FW_KEY_DOWN))  cam_y += velocidad;
    if (fw_minimap_is_hovered() && fw_is_mouse_down(FW_MOUSE_LEFT)) {
        cam_x = fw_minimap_mouse_x();
        cam_y = fw_minimap_mouse_y();
    }
    /* que no se vea afuera del mapa */
    cam_x = fw_clamp(cam_x, ANCHO / 2, fw_grid_world_width(mapa) - ANCHO / 2);
    cam_y = fw_clamp(cam_y, ALTO / 2, fw_grid_world_height(mapa) - ALTO / 2);
    fw_camera_set(cam_x, cam_y, 1, 0);
}

static void ir_a(int col_destino, int fila_destino)
{
    int largo = fw_grid_find_path(mapa, col, fila, col_destino, fila_destino, PISABLE, FW_FALSE);
    if (largo > MAX_PASOS)
        largo = MAX_PASOS;
    for (int i = 0; i < largo; i++) {
        camino_col[i] = fw_path_col(i);
        camino_fila[i] = fw_path_row(i);
    }
    pasos = largo;
    paso_actual = 0;
}

/* Un paso cada PAUSA_PASO segundos; cada paso gasta el costo de la casilla. */
static void caminar(float dt)
{
    espera -= dt;
    if (paso_actual >= pasos || espera > 0)
        return;
    col = camino_col[paso_actual];
    fila = camino_fila[paso_actual];
    paso_actual++;
    puntos -= (float)fw_grid_cost(mapa, col, fila);
    espera = PAUSA_PASO;
}

/* Desde una colina se ve mas lejos. */
static void descubrir_alrededor(void)
{
    int vista = VISTA_LLANO;
    if (fw_grid_is(mapa, col, fila, "h"))
        vista = VISTA_COLINA;
    fw_fog_begin(niebla);
    fw_fog_reveal(niebla, col, fila, vista);
}

/* Montanas, arboles y colinas, solo en lo que se ve (y un poco mas, para no
 * cortar los del borde). Fuera del mapa fw_grid_get da 0: no se dibuja nada. */
static void dibujar_detalles(void)
{
    float izquierda = cam_x - 260;
    float arriba = cam_y - 150;
    int col_desde = fw_grid_col_at(mapa, izquierda, arriba);
    int fila_desde = fw_grid_row_at(mapa, izquierda, arriba);
    int col_hasta = fw_grid_col_at(mapa, izquierda + 520, arriba + 300);
    int fila_hasta = fw_grid_row_at(mapa, izquierda + 520, arriba + 300);

    for (int f = fila_desde; f <= fila_hasta; f++) {
        for (int c = col_desde; c <= col_hasta; c++) {
            int tipo = fw_grid_get(mapa, c, f);
            float x = fw_grid_cell_x(mapa, c, f);
            float y = fw_grid_cell_y(mapa, c, f);
            if (tipo == '^')
                fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150));
            else if (tipo == 'T')
                fw_fill_circle(x, y - 1, 6, fw_rgb(35, 85, 40));
            else if (tipo == 'h')
                fw_fill_circle(x, y + 6, 8, fw_rgb(170, 170, 105));
        }
    }
}

static void dibujar_alcance(int alcance)
{
    for (int i = 0; i < alcance; i++) {
        int c = fw_reach_col(i);
        int f = fw_reach_row(i);
        fw_grid_draw_cell(mapa, c, f, fw_rgba(255, 255, 255, 45), FW_TRUE);
    }
}

/* Dibuja el camino mas barato hasta ahi y devuelve lo que cuesta. */
static float dibujar_camino(int col_destino, int fila_destino)
{
    int largo = fw_grid_find_path(mapa, col, fila, col_destino, fila_destino, PISABLE, FW_FALSE);
    for (int i = 0; i < largo; i++)
        fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), fw_rgb(255, 230, 120), FW_FALSE);
    return fw_path_cost();
}

static void dibujar_explorador(void)
{
    float x = fw_grid_cell_x(mapa, col, fila);
    float y = fw_grid_cell_y(mapa, col, fila);
    fw_fill_circle(x, y, 7, fw_rgb(240, 220, 90));
    fw_draw_circle(x, y, 8, fw_rgb(60, 40, 0));
}

/* costo: el del camino hasta el mouse; -1 si no hay camino que mostrar */
static void dibujar_interfaz(float costo)
{
    char texto[128];
    fw_camera_reset();
    fw_minimap_draw(mapa, niebla, 354, 194, 120, 70);
    snprintf(texto, sizeof texto, "Ronda %d   Puntos %.0f/%d   Semilla %u",
             ronda, puntos, PUNTOS_RONDA, (unsigned)semilla);
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    if (costo >= 0) {
        snprintf(texto, sizeof texto, "Ir ahi cuesta %.0f", costo);
        fw_draw_debug_text(texto, 4, 16, fw_rgb(255, 230, 120));
    }
    fw_draw_debug_text("Click: mover  Espacio: ronda  N/C: mapa", 4, 260, fw_rgb(220, 220, 230));
}

int main(void)
{
    if (!fw_init("22 - Mapa generado y alcance", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(0, 0, 0));
    crear_mapa();
    fw_grid_generate(mapa, semilla, ESCALA_TERRENO, TERRENO);
    empezar_mapa();

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_N))      mapa_nuevo();
        if (fw_was_key_pressed(FW_KEY_C))      mapa_de_cuevas();
        if (fw_was_key_pressed(FW_KEY_SPACE))  nueva_ronda();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
        mover_camara(dt);

        /* logica: mientras camina no se muestra el alcance ni se dan ordenes */
        caminar(dt);
        bool quieto = paso_actual >= pasos;
        descubrir_alrededor();
        int alcance = 0;
        if (quieto)
            alcance = fw_grid_reach(mapa, col, fila, puntos, PISABLE, FW_FALSE);
        int col_mouse = fw_grid_mouse_col(mapa);
        int fila_mouse = fw_grid_mouse_row(mapa);
        bool mouse_en_alcance = quieto
                             && !fw_minimap_is_hovered()
                             && fw_reach_contains(col_mouse, fila_mouse);
        if (mouse_en_alcance && fw_was_mouse_pressed(FW_MOUSE_LEFT))
            ir_a(col_mouse, fila_mouse);

        /* dibujo */
        fw_grid_draw(mapa);                 /* el terreno, una tanda por color */
        dibujar_detalles();
        dibujar_alcance(alcance);
        float costo = -1;
        if (mouse_en_alcance)
            costo = dibujar_camino(col_mouse, fila_mouse);
        dibujar_explorador();
        fw_fog_draw(niebla);

        /* interfaz */
        dibujar_interfaz(costo);
    }

    fw_shutdown();
    return 0;
}
