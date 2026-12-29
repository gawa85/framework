/*
 * Ejemplo 97 - Mapa encima, como en Diablo
 *
 * Un calabozo a oscuras: se ve solo lo que esta cerca. Con Tab se abre el
 * mapa encima del juego, traslucido y centrado en el heroe: muestra los
 * bordes de las paredes ya vistas como rayitas, y el agua y el barro con su
 * color. Lo que nunca se vio no esta en el mapa: se va descubriendo al
 * caminar.
 *
 *   Flechas   caminar
 *   Tab       abrir o cerrar el mapa
 *   + / -     acercar o alejar el mapa
 *   Esc       salir
 *
 * Novedades: fw_minimap_draw_overlay (el mapa encima, solo lo explorado).
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO        320
#define ALTO         180
#define ZOOM         4
#define CASILLA      16          /* pixeles */
#define COLUMNAS     40
#define FILAS        24
#define VISTA        4           /* casillas que ve el heroe */
#define PASO         6           /* cuadros entre paso y paso con la tecla apretada */
#define CAMINABLE    ".~,"

static const char *PLANO[FILAS] = {
    "########################################",
    "#......#.............#.........,,,,....#",
    "#......#.....~~~.....#.........,,,,....#",
    "#......#....~~~~~....#.................#",
    "#...........~~~~~..........#####.......#",
    "#......#.....~~~.....#.....#...#.......#",
    "#......#.............#.....#...#.......#",
    "####.#####.......#####.....#...####.####",
    "#......#.........#...............#.....#",
    "#......#.........#...............#.....#",
    "#..........,,,...#.......~~~.....#.....#",
    "#......#..,,,,,..#......~~~~~....#.....#",
    "#......#...,,,...#.......~~~...........#",
    "####.###.........#########.......#.....#",
    "#..........#.............#.......#######",
    "#..........#.............#.............#",
    "#..~~~.....#......,,.....#.............#",
    "#.~~~~~....#.....,,,,....#....~~~......#",
    "#..~~~.....#......,,..........~~~......#",
    "#..........#.............#.............#",
    "#..........#######.#######.............#",
    "#......................................#",
    "#......................................#",
    "########################################",
};

static FwGrid mapa;
static FwFog  niebla;
static int    heroe_col = 2;
static int    heroe_fila = 2;
static int    espera = 0;            /* cuadros hasta el proximo paso */
static int    mapa_abierto = 0;
static int    escala_mapa = 2;       /* en cuartos: 2 es 0.5 */

static void preparar(void)
{
    mapa = fw_grid_create(COLUMNAS, FILAS, '#');
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
    for (int fila = 0; fila < FILAS; fila++) {
        for (int col = 0; col < COLUMNAS; col++)
            fw_grid_set(mapa, col, fila, PLANO[fila][col]);
    }
    fw_grid_set_color(mapa, "~", fw_rgba(60, 110, 200, 110));   /* lo que se pinta en el mapa */
    fw_grid_set_color(mapa, ",", fw_rgba(130, 95, 55, 110));
    niebla = fw_fog_create(mapa);
    fw_fog_set_blockers(niebla, "#");
}

/* Un paso por tecla; si se mantiene, sigue cada PASO cuadros */
static void caminar(void)
{
    int hacia_col = 0;
    int hacia_fila = 0;
    if (fw_is_key_down(FW_KEY_LEFT))  hacia_col = -1;
    if (fw_is_key_down(FW_KEY_RIGHT)) hacia_col = 1;
    if (fw_is_key_down(FW_KEY_UP))    hacia_fila = -1;
    if (fw_is_key_down(FW_KEY_DOWN))  hacia_fila = 1;
    if (espera > 0)
        espera--;
    if ((hacia_col == 0 && hacia_fila == 0) || espera > 0)
        return;
    if (fw_grid_is(mapa, heroe_col + hacia_col, heroe_fila + hacia_fila, CAMINABLE)) {
        heroe_col += hacia_col;
        heroe_fila += hacia_fila;
    }
    espera = PASO;
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    if (fw_was_key_pressed(FW_KEY_TAB))    mapa_abierto = 1 - mapa_abierto;
    if (fw_was_key_pressed(FW_KEY_EQUALS) && escala_mapa < 4) escala_mapa++;
    if (fw_was_key_pressed(FW_KEY_MINUS) && escala_mapa > 1)  escala_mapa--;
    caminar();
}

static FwColor color_de(int letra)
{
    if (letra == '#') return fw_rgb(70, 64, 72);
    if (letra == '~') return fw_rgb(30, 60, 110);
    if (letra == ',') return fw_rgb(70, 52, 34);
    return fw_rgb(44, 40, 46);
}

static void dibujar_mundo(void)
{
    for (int fila = 0; fila < FILAS; fila++) {
        for (int col = 0; col < COLUMNAS; col++)
            fw_fill_rect(col * CASILLA, fila * CASILLA, CASILLA, CASILLA,
                         color_de(fw_grid_get(mapa, col, fila)));
    }
    fw_fill_circle(heroe_col * CASILLA + 8, heroe_fila * CASILLA + 8, 5, fw_rgb(230, 200, 120));
    fw_fog_draw(niebla);                    /* tapa lo oculto y oscurece lo ya visto */
}

/* El mapa encima: centrado en el heroe, que es el punto del medio */
static void dibujar_mapa(void)
{
    float escala = escala_mapa / 4.0f;
    float x = heroe_col * CASILLA + 8.0f;
    float y = heroe_fila * CASILLA + 8.0f;
    fw_minimap_draw_overlay(mapa, niebla, x, y, escala, "#", fw_rgba(220, 200, 150, 190));
    fw_fill_rect(ANCHO / 2 - 1, ALTO / 2 - 1, 3, 3, fw_rgb(255, 80, 60));
}

static void dibujar_interfaz(void)
{
    char texto[64];
    int vistas = fw_fog_count(niebla, FW_FOG_SEEN) + fw_fog_count(niebla, FW_FOG_VISIBLE);
    int por_ciento = vistas * 100 / (COLUMNAS * FILAS);
    snprintf(texto, sizeof texto, "explorado %d%%   Tab: mapa", por_ciento);
    fw_draw_debug_text(texto, 4, 4, fw_rgb(220, 220, 230));
}

int main(void)
{
    if (!fw_init("97 - Mapa encima", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    preparar();

    while (fw_frame()) {
        /* entrada */
        teclas();

        /* logica */
        fw_fog_begin(niebla);
        fw_fog_reveal(niebla, heroe_col, heroe_fila, VISTA);

        /* dibujo */
        fw_clear(FW_BLACK);
        fw_camera_set(heroe_col * CASILLA + 8.0f, heroe_fila * CASILLA + 8.0f, 1, 0);
        dibujar_mundo();
        fw_camera_reset();
        if (mapa_abierto)
            dibujar_mapa();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_fog_free(niebla);
    fw_grid_free(mapa);
    fw_shutdown();
    return 0;
}
