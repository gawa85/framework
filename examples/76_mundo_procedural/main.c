/*
 * Ejemplo 76 - Mundo procedural: biomas, ciudades con nombre y un pueblo
 *
 * Todo sale de una semilla con nombre. El mundo (estilo Civilization) mezcla
 * dos ruidos, altura y humedad, y una tabla de biomas; los bordes se hunden
 * para que quede un continente. Las ciudades se reparten sin amontonarse y
 * cada una recibe un nombre inventado a partir de nombres de verdad. El
 * pueblo copia el estilo de una muestra chica (casas, puertas, calles,
 * arboles) alrededor de dos calles que se dejan puestas a mano.
 *
 *   Tab  mundo / pueblo      S  otra semilla      Esc  salir
 *
 * Novedades: fw_seed_text, fw_rng_create, fw_rng_seed, fw_scatter_grid,
 * fw_scatter_x, fw_scatter_y, fw_grid_biomes, fw_grid_synthesize,
 * fw_names_create, fw_names_make.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO        480
#define ALTO         270
#define ARRIBA       20           /* barra de texto */
#define MUNDO_COLS   96
#define MUNDO_FILAS  50
#define CASILLA      5
#define PUEBLO_COLS  60
#define PUEBLO_FILAS 31
#define CASILLA_PUEBLO 8
#define CIUDADES     14
#define SEMILLAS     4

/* De lo mas bajo a lo mas alto; en cada renglon, de seco a humedo */
static const char *BIOMAS = "~~~~|~~--|-aap|dppb|dpbs|mmbs|mmmn";

static const char *SEMILLAS_NOMBRE[SEMILLAS] = { "Valle Hondo", "Costa Brava", "Tierra Rota",
                                                 "Mar de Sal" };

static const char *LUGARES =
    "Valparaiso, Valdivia, Varela, Avellaneda, Aldaba, Albarracin, Salamanca, "
    "Saladillo, Tandil, Tafi, Merlo, Mercedes, Junin, Jachal, Olavarria, Oran, "
    "Rauch, Rufino, Lobos, Lujan, Zarate, Zapala, Belen, Bragado, Chascomus";

static const char *MUESTRA_PUEBLO =
    "..T....#....T.\n"
    ".HHH...#.HHH..\n"
    ".HdH...#.HdH..\n"
    ".......#......\n"
    "##############\n"
    "...T...#..TT..\n"
    ".HHHH..#......\n"
    ".HddH..#.HHH..\n"
    ".......#.HdH..\n"
    "..TT...#......";

static FwGrid  mundo;
static FwGrid  pueblo;
static FwGrid  muestra;
static FwRng   azar;
static FwNames nombres;
static int     semilla_elegida;
static bool    ver_pueblo;
static bool    pueblo_ok;
static int     ciudades;
static float   ciudad_col[CIUDADES];
static float   ciudad_fila[CIUDADES];
static char    ciudad_nombre[CIUDADES][32];

static void colores(void)
{
    fw_grid_set_color(mundo, "~", fw_rgb(20, 46, 100));
    fw_grid_set_color(mundo, "-", fw_rgb(40, 86, 150));
    fw_grid_set_color(mundo, "a", fw_rgb(214, 196, 138));
    fw_grid_set_color(mundo, "d", fw_rgb(200, 170, 100));
    fw_grid_set_color(mundo, "p", fw_rgb(96, 158, 70));
    fw_grid_set_color(mundo, "b", fw_rgb(44, 112, 52));
    fw_grid_set_color(mundo, "s", fw_rgb(30, 86, 60));
    fw_grid_set_color(mundo, "m", fw_rgb(128, 118, 108));
    fw_grid_set_color(mundo, "n", fw_rgb(236, 236, 246));
    fw_grid_set_color(pueblo, ".", fw_rgb(84, 140, 64));
    fw_grid_set_color(pueblo, "T", fw_rgb(36, 92, 44));
    fw_grid_set_color(pueblo, "H", fw_rgb(150, 70, 50));
    fw_grid_set_color(pueblo, "d", fw_rgb(90, 50, 30));
    fw_grid_set_color(pueblo, "#", fw_rgb(170, 150, 120));
    fw_grid_set_color(pueblo, "?", fw_rgb(0, 0, 0));
}

static void armar_mundo(uint32_t semilla)
{
    fw_grid_biomes(mundo, semilla, 0.07f, 0.8f, BIOMAS);
    fw_rng_seed(azar, semilla);
    ciudades = fw_scatter_grid(mundo, azar, "pdb", 9, CIUDADES);
    for (int i = 0; i < ciudades; i++) {
        ciudad_col[i] = fw_scatter_x(i);
        ciudad_fila[i] = fw_scatter_y(i);
        snprintf(ciudad_nombre[i], sizeof ciudad_nombre[i], "%s",
                 fw_names_make(nombres, azar, 4, 9));
    }
}

/* Dos calles puestas a mano; el resto lo completa la muestra */
static void armar_pueblo(uint32_t semilla)
{
    for (int fila = 0; fila < PUEBLO_FILAS; fila++) {
        for (int col = 0; col < PUEBLO_COLS; col++)
            fw_grid_set(pueblo, col, fila, '?');
    }
    for (int col = 0; col < PUEBLO_COLS; col++)
        fw_grid_set(pueblo, col, 15, '#');
    for (int fila = 0; fila < PUEBLO_FILAS; fila++)
        fw_grid_set(pueblo, 22, fila, '#');
    pueblo_ok = fw_grid_synthesize(pueblo, muestra, semilla, '?');
}

static void armar_todo(void)
{
    uint32_t semilla = fw_seed_text(SEMILLAS_NOMBRE[semilla_elegida]);
    armar_mundo(semilla);
    armar_pueblo(semilla);
}

static void dibujar_mundo(void)
{
    fw_grid_draw(mundo);
    for (int i = 0; i < ciudades; i++) {
        float x = ciudad_col[i] * CASILLA + CASILLA / 2.0f;
        float y = ARRIBA + ciudad_fila[i] * CASILLA + CASILLA / 2.0f;
        fw_fill_rect(x - 2, y - 2, 5, 5, fw_rgb(250, 230, 120));
        fw_draw_rect(x - 3, y - 3, 7, 7, fw_rgb(40, 20, 10));
        fw_draw_debug_text(ciudad_nombre[i], x + 6, y - 2, fw_rgb(0, 0, 0));
        fw_draw_debug_text(ciudad_nombre[i], x + 5, y - 3, FW_WHITE);
    }
}

int main(void)
{
    if (!fw_init("76 - Mundo procedural", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    mundo = fw_grid_create(MUNDO_COLS, MUNDO_FILAS, '~');
    fw_grid_set_cell_size(mundo, CASILLA, CASILLA);
    fw_grid_set_origin(mundo, 0, ARRIBA);
    pueblo = fw_grid_create(PUEBLO_COLS, PUEBLO_FILAS, '?');
    fw_grid_set_cell_size(pueblo, CASILLA_PUEBLO, CASILLA_PUEBLO);
    fw_grid_set_origin(pueblo, 0, ARRIBA);
    muestra = fw_grid_from_text(MUESTRA_PUEBLO);
    azar = fw_rng_create(1);
    nombres = fw_names_create(LUGARES, 2);
    colores();
    armar_todo();

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_TAB))
            ver_pueblo = !ver_pueblo;
        if (fw_was_key_pressed(FW_KEY_S)) {
            semilla_elegida = (semilla_elegida + 1) % SEMILLAS;
            armar_todo();
        }
        fw_clear(fw_rgb(10, 12, 18));
        if (ver_pueblo)
            fw_grid_draw(pueblo);
        else
            dibujar_mundo();
        char linea[96];
        const char *vista = ver_pueblo ? (pueblo_ok ? "pueblo" : "pueblo (no encajo)") : "mundo";
        snprintf(linea, sizeof linea, "semilla \"%s\" (%08X)   %s   Tab  S",
                 SEMILLAS_NOMBRE[semilla_elegida],
                 (unsigned)fw_seed_text(SEMILLAS_NOMBRE[semilla_elegida]), vista);
        fw_draw_debug_text(linea, 6, 6, FW_WHITE);
    }

    fw_shutdown();
    return 0;
}
