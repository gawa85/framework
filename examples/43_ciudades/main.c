/*
 * Ejemplo 43 - Ciudades y territorio
 *
 * Fundas ciudades en un mapa de hexagonos. Cada una reclama las casillas de
 * alrededor y trabaja tantas como habitantes tiene: la pradera da comida,
 * el bosque produccion, la montana oro. Con comida crece; con los turnos
 * su frontera se agranda y empuja contra la del vecino azul.
 *
 *   Click en tierra libre      fundar una ciudad
 *   Click en una ciudad propia elegirla
 *   Click en su territorio     trabajar / dejar una casilla
 *   Enter                      pasar el turno
 *   Esc                        salir
 *
 * El motor lleva de quien es cada casilla (la ciudad mas cercana que la
 * alcanza), las fronteras, lo que rinde cada casilla y cuales se trabajan
 * (fw_territory). El juego decide como crece cada ciudad.
 *
 * Novedades: fw_territory_create, fw_territory_add_source,
 * fw_territory_set_source_radius, fw_territory_source_col,
 * fw_territory_source_row, fw_territory_source_at, fw_territory_owner,
 * fw_territory_claimed_by, fw_territory_count, fw_territory_set_yield,
 * fw_territory_set_worked, fw_territory_worked, fw_territory_worked_count,
 * fw_territory_work_best, fw_territory_source_yield,
 * fw_territory_set_color, fw_territory_draw, fw_territory_draw_worked.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define COLUMNAS        25
#define FILAS           13
#define SEMILLA         7
#define ESCALA_TERRENO  0.18f
#define TERRENO         "~~....bb^"      /* agua, pradera, bosque, montana */
#define MAX_CIUDADES    16
#define DISTANCIA_MINIMA 3               /* casillas entre ciudades */
#define COMIDA_POR_HABITANTE 2
#define PESOS           "comida:3,produccion:2,oro:1"   /* que prefiere trabajar */

enum { ROJO, AZUL };

typedef struct {
    int   territorio;                    /* numero de la ciudad en fw_territory */
    int   habitantes;
    float comida;                        /* guardada para crecer */
    float cultura;                       /* agranda la frontera */
} Ciudad;

static const FwColor COLOR_JUGADOR[2] = { 0xD04A3CFF, 0x3C78D0FF };

static FwGrid      mapa;
static FwTerritory tierra;
static Ciudad      ciudades[MAX_CIUDADES];
static int         num_ciudades = 0;
static int         elegida = -1;         /* indice en ciudades, -1 = ninguna */
static int         turno = 1;
static float       oro = 0;              /* del jugador rojo */

static void preparar_mapa(void)
{
    mapa = fw_grid_create(COLUMNAS, FILAS, '.');
    fw_grid_set_shape(mapa, FW_GRID_HEX);
    fw_grid_set_cell_size(mapa, 36, 42);
    fw_grid_set_origin(mapa, 20, 20);
    fw_grid_generate(mapa, SEMILLA, ESCALA_TERRENO, TERRENO);
    fw_grid_set_color(mapa, "~", fw_rgb(40, 80, 150));
    fw_grid_set_color(mapa, ".", fw_rgb(110, 160, 80));
    fw_grid_set_color(mapa, "b", fw_rgb(50, 110, 60));
    fw_grid_set_color(mapa, "^", fw_rgb(130, 120, 110));

    tierra = fw_territory_create(mapa);
    fw_territory_set_yield(tierra, ".", "comida:2");
    fw_territory_set_yield(tierra, "b", "comida:1,produccion:2");
    fw_territory_set_yield(tierra, "^", "produccion:1,oro:2");
    fw_territory_set_yield(tierra, "~", "comida:1,oro:1");
    fw_territory_set_color(tierra, ROJO, fw_rgba(208, 74, 60, 70));
    fw_territory_set_color(tierra, AZUL, fw_rgba(60, 120, 208, 70));
}

static void fundar(int jugador, int col, int fila)
{
    Ciudad *ciudad = &ciudades[num_ciudades];
    ciudad->territorio = fw_territory_add_source(tierra, jugador, col, fila, 1);
    ciudad->habitantes = 1;
    ciudad->comida = 0;
    ciudad->cultura = 0;
    fw_territory_work_best(tierra, ciudad->territorio, 1, PESOS);
    num_ciudades++;
}

/* Tierra firme, sin dueno ajeno y lejos de otras ciudades */
static bool se_puede_fundar(int col, int fila)
{
    if (num_ciudades == MAX_CIUDADES || !fw_grid_inside(mapa, col, fila))
        return false;
    if (fw_grid_is(mapa, col, fila, "~"))
        return false;
    int duenio = fw_territory_owner(tierra, col, fila);
    if (duenio != -1 && duenio != ROJO)
        return false;
    for (int i = 0; i < num_ciudades; i++) {
        int otra_col = fw_territory_source_col(tierra, ciudades[i].territorio);
        int otra_fila = fw_territory_source_row(tierra, ciudades[i].territorio);
        if (fw_grid_distance(mapa, col, fila, otra_col, otra_fila) < DISTANCIA_MINIMA)
            return false;
    }
    return true;
}

static int ciudad_de(int territorio)
{
    for (int i = 0; i < num_ciudades; i++) {
        if (ciudades[i].territorio == territorio)
            return i;
    }
    return -1;
}

static void click(void)
{
    int col = fw_grid_mouse_col(mapa);
    int fila = fw_grid_mouse_row(mapa);
    int en_la_casilla = ciudad_de(fw_territory_source_at(tierra, col, fila));
    if (en_la_casilla >= 0) {
        if (fw_territory_owner(tierra, col, fila) == ROJO)
            elegida = en_la_casilla;
        return;
    }
    /* una casilla de la ciudad elegida: trabajarla o dejarla */
    int de_quien = fw_territory_claimed_by(tierra, col, fila);
    if (elegida >= 0 && de_quien == ciudades[elegida].territorio) {
        const Ciudad *ciudad = &ciudades[elegida];
        bool trabajada = fw_territory_worked(tierra, col, fila);
        bool hay_lugar = fw_territory_worked_count(tierra, ciudad->territorio) < ciudad->habitantes;
        if (trabajada || hay_lugar)
            fw_territory_set_worked(tierra, ciudad->territorio, col, fila, !trabajada);
        return;
    }
    if (se_puede_fundar(col, fila)) {
        fundar(ROJO, col, fila);
        elegida = num_ciudades - 1;
    }
}

/* Comer, crecer y agrandar la frontera */
static void crecer(Ciudad *ciudad)
{
    float comida = fw_territory_source_yield(tierra, ciudad->territorio, "comida");
    ciudad->comida += comida - (float)(ciudad->habitantes * COMIDA_POR_HABITANTE);
    if (ciudad->comida < 0)
        ciudad->comida = 0;
    float para_crecer = (float)(6 + ciudad->habitantes * 4);
    if (ciudad->comida >= para_crecer) {
        ciudad->comida = 0;
        ciudad->habitantes++;
        fw_territory_work_best(tierra, ciudad->territorio, ciudad->habitantes, PESOS);
    }
    ciudad->cultura += 1 + fw_territory_source_yield(tierra, ciudad->territorio, "produccion") / 2;
    float radio = 1 + ciudad->cultura / 12;
    if (radio > 3)
        radio = 3;
    fw_territory_set_source_radius(tierra, ciudad->territorio, radio);
}

static void pasar_turno(void)
{
    for (int i = 0; i < num_ciudades; i++) {
        crecer(&ciudades[i]);
        if (fw_territory_source_owner(tierra, ciudades[i].territorio) == ROJO)
            oro += fw_territory_source_yield(tierra, ciudades[i].territorio, "oro");
    }
    turno++;
}

static void dibujar_ciudades(void)
{
    for (int i = 0; i < num_ciudades; i++) {
        int territorio = ciudades[i].territorio;
        int col = fw_territory_source_col(tierra, territorio);
        int fila = fw_territory_source_row(tierra, territorio);
        float x = fw_grid_cell_x(mapa, col, fila);
        float y = fw_grid_cell_y(mapa, col, fila);
        FwColor color = COLOR_JUGADOR[fw_territory_source_owner(tierra, territorio)];
        fw_fill_rect(x - 11, y - 9, 22, 18, color);
        char habitantes[8];
        snprintf(habitantes, sizeof habitantes, "%d", ciudades[i].habitantes);
        fw_draw_debug_text(habitantes, x - 3, y - 4, FW_WHITE);
        if (i == elegida)
            fw_draw_rect(x - 14, y - 12, 28, 24, fw_rgb(255, 240, 120));
    }
}

static void dibujar_interfaz(void)
{
    char texto[120];
    fw_fill_rect(0, 480, 960, 60, fw_rgb(30, 30, 36));
    snprintf(texto, sizeof texto, "Turno %d   Oro: %.0f   Casillas: rojo %d, azul %d",
             turno, oro, fw_territory_count(tierra, ROJO), fw_territory_count(tierra, AZUL));
    fw_draw_debug_text(texto, 8, 488, fw_rgb(255, 230, 120));
    if (elegida >= 0) {
        const Ciudad *ciudad = &ciudades[elegida];
        int territorio = ciudad->territorio;
        snprintf(texto, sizeof texto,
                 "Ciudad: %d habitantes, trabaja %d - comida %.0f, produccion %.0f, oro %.0f",
                 ciudad->habitantes, fw_territory_worked_count(tierra, territorio),
                 fw_territory_source_yield(tierra, territorio, "comida"),
                 fw_territory_source_yield(tierra, territorio, "produccion"),
                 fw_territory_source_yield(tierra, territorio, "oro"));
        fw_draw_debug_text(texto, 8, 504, FW_WHITE);
    }
    fw_draw_debug_text("Click fundar / elegir / trabajar casilla   Enter pasar turno",
                       8, 520, fw_rgb(170, 170, 170));
}

int main(void)
{
    if (!fw_init("43 - Ciudades y territorio", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(960, 540, FW_SCALE_LETTERBOX);
    preparar_mapa();
    fundar(AZUL, 19, 4);                 /* el vecino */
    fundar(AZUL, 20, 9);
    fundar(ROJO, 5, 4);
    elegida = 2;

    while (fw_frame()) {
        /* entrada */
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) click();
        if (fw_was_key_pressed(FW_KEY_ENTER))    pasar_turno();
        if (fw_was_key_pressed(FW_KEY_ESCAPE))   fw_quit();

        /* dibujo */
        fw_grid_draw(mapa);
        fw_territory_draw(tierra);
        if (elegida >= 0)
            fw_territory_draw_worked(tierra, ciudades[elegida].territorio, FW_WHITE);
        dibujar_ciudades();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
