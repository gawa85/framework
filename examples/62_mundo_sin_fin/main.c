/*
 * Ejemplo 62 - Un mundo sin fin, por pedazos
 *
 * El mundo no tiene borde: esta cortado en pedazos de 16x16 casillas y solo
 * estan en memoria los que rodean al heroe. Al caminar se generan los de
 * adelante (de a dos por cuadro, primero los mas cercanos) y se sueltan los
 * que quedan lejos. Los arboles que se talan siguen talados al volver: el
 * pedazo cambiado se guarda al soltarlo. Las orillas empalman entre pedazos.
 *
 *   Flechas / WASD   caminar (Shift: correr; en el agua se nada despacio)
 *   Click            talar el arbol (suma madera)
 *   Tab              ver los pedazos
 *   Esc              salir
 *
 * Novedades: fw_chunks_create, fw_chunks_template, fw_chunks_set_radius,
 * fw_chunks_set_budget, fw_chunks_update, fw_chunks_poll,
 * fw_chunks_event_x, fw_chunks_event_y, fw_chunks_event_grid,
 * fw_chunks_get_at, fw_chunks_set, fw_chunks_col_at, fw_chunks_row_at,
 * fw_chunks_grid, fw_chunks_count, fw_chunks_pending, fw_chunks_data,
 * fw_chunks_draw_tiles, fw_grid_noise.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO        480
#define ALTO         270
#define PEDAZO       16          /* casillas por lado */
#define CASILLA      16          /* pixeles */
#define SEMILLA      2024
#define VELOCIDAD    90          /* pixeles por segundo */
#define NADANDO      0.4f        /* en el agua, parte de la velocidad */
#define PRIMER_PASTO 16          /* cuadros de la hoja de suelo (ejemplo 39) */
#define PRIMER_AGUA  64

static FwChunks  mundo;
static FwTileset suelo;
static FwTileset objetos;
static FwTexture hoja_heroe;
static float     heroe_x, heroe_y;
static bool      mirando_izquierda;
static bool      ver_pedazos;
static int       generados;
static int       soltados;
static int       madera;

static void preparar_tilesets(void)
{
    suelo = fw_tileset_create(fw_texture_load("assets/suelo.png"), CASILLA, CASILLA);
    fw_tileset_set_variants(suelo, ":", 0, 4);
    fw_tileset_set_autotile(suelo, ".T^", PRIMER_PASTO, FW_AUTOTILE_BLOB, ".T^");
    fw_tileset_set_autotile(suelo, "~", PRIMER_AGUA, FW_AUTOTILE_EDGES, "~");
    fw_tileset_set_animation(suelo, "~", 2, 2, 16);
    objetos = fw_tileset_create(fw_texture_load("assets/objetos.png"), CASILLA, 24);
    fw_tileset_set_variants(objetos, "T", 0, 3);
    fw_tileset_set_variants(objetos, "^", 3, 2);
}

static void preparar_mundo(void)
{
    mundo = fw_chunks_create(PEDAZO, CASILLA, CASILLA, '.');
    fw_chunks_set_radius(mundo, 1, 2);          /* carga a 1 pedazo, suelta a mas de 2 */
    fw_chunks_set_budget(mundo, 2);              /* de a dos por cuadro */
}

/* Los avisos del mundo: llenar los pedazos nuevos y contar */
static void atender_pedazos(void)
{
    int aviso = fw_chunks_poll(mundo);
    while (aviso != FW_CHUNK_NONE) {
        if (aviso == FW_CHUNK_GENERATE) {
            FwGrid nuevo = fw_chunks_event_grid(mundo);
            fw_grid_noise(nuevo, SEMILLA, 0.06f, "~~~~::.....TTT^^");
            generados++;
        }
        if (aviso == FW_CHUNK_UNLOADED)
            soltados++;
        aviso = fw_chunks_poll(mundo);
    }
}

static bool se_puede_pisar(float x, float y)
{
    int valor = fw_chunks_get_at(mundo, x, y);
    return valor != '^' && valor != -1;
}

static void mover_heroe(float dt)
{
    float rapidez = VELOCIDAD;
    if (fw_is_key_down(FW_KEY_LSHIFT))
        rapidez = VELOCIDAD * 4;
    if (fw_chunks_get_at(mundo, heroe_x, heroe_y) == '~')
        rapidez = rapidez * NADANDO;
    float nuevo_x = heroe_x + fw_axis_x() * rapidez * dt;
    float nuevo_y = heroe_y + fw_axis_y() * rapidez * dt;
    if (se_puede_pisar(nuevo_x, heroe_y))
        heroe_x = nuevo_x;
    if (se_puede_pisar(heroe_x, nuevo_y))
        heroe_y = nuevo_y;
    if (fw_axis_x() < 0)
        mirando_izquierda = true;
    if (fw_axis_x() > 0)
        mirando_izquierda = false;
}

/* Talar: el cambio queda en el pedazo y se guarda al soltarlo */
static void talar(void)
{
    float x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
    float y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    int col = fw_chunks_col_at(mundo, x);
    int fila = fw_chunks_row_at(mundo, y);
    if (fw_chunks_get(mundo, col, fila) == 'T') {
        fw_chunks_set(mundo, col, fila, '.');
        madera++;
    }
}

static void dibujar_pedazos(void)
{
    int centro_x = fw_chunks_col_at(mundo, heroe_x) / PEDAZO;
    int centro_y = fw_chunks_row_at(mundo, heroe_y) / PEDAZO;
    float lado = PEDAZO * CASILLA;
    for (int y = centro_y - 4; y <= centro_y + 4; y++) {
        for (int x = centro_x - 4; x <= centro_x + 4; x++) {
            if (fw_chunks_grid(mundo, x, y) != FW_NONE)
                fw_draw_rect(x * lado, y * lado, lado, lado, fw_rgba(255, 255, 0, 160));
        }
    }
}

static void dibujar_heroe(void)
{
    int cuadro = 0;
    if (fw_axis_x() != 0 || fw_axis_y() != 0)
        cuadro = (int)(fw_time() * 8) % 4;
    int giro = FW_FLIP_NONE;
    if (mirando_izquierda)
        giro = FW_FLIP_H;
    fw_draw_frame(hoja_heroe, 16, 24, cuadro, heroe_x - 8, heroe_y - 22, giro);
}

static void dibujar_datos(void)
{
    char linea[128];
    int col = fw_chunks_col_at(mundo, heroe_x);
    int fila = fw_chunks_row_at(mundo, heroe_y);
    int cambiados = fw_data_count(fw_chunks_data(mundo), "");
    fw_fill_rect(0, 0, ANCHO, 26, fw_rgba(0, 0, 0, 170));
    snprintf(linea, sizeof linea, "casilla %d,%d   cargados %d  esperando %d",
             col, fila, fw_chunks_count(mundo), fw_chunks_pending(mundo));
    fw_draw_debug_text(linea, 4, 4, FW_WHITE);
    snprintf(linea, sizeof linea, "generados %d  soltados %d  con cambios %d  madera %d",
             generados, soltados, cambiados, madera);
    fw_draw_debug_text(linea, 4, 15, fw_rgb(200, 220, 160));
    fw_fill_rect(0, ALTO - 14, ANCHO, 14, fw_rgba(0, 0, 0, 150));
    fw_draw_debug_text("WASD caminar  Shift correr  Click talar  Tab pedazos", 4, ALTO - 11,
                       fw_rgb(220, 220, 230));
}

int main(void)
{
    if (!fw_init("62 - Mundo sin fin", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
    preparar_tilesets();
    preparar_mundo();
    hoja_heroe = fw_texture_load("assets/heroe.png");

    /* Al empezar se carga todo lo de alrededor de una vez, y se busca pasto */
    fw_chunks_set_budget(mundo, 0);
    fw_chunks_update(mundo, heroe_x, heroe_y);
    atender_pedazos();
    fw_chunks_set_budget(mundo, 2);
    while (!se_puede_pisar(heroe_x, heroe_y) && heroe_x < PEDAZO * CASILLA * 2)
        heroe_x += CASILLA;

    while (fw_frame()) {
        float dt = fw_delta();
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_TAB))
            ver_pedazos = !ver_pedazos;
        mover_heroe(dt);
        fw_chunks_update(mundo, heroe_x, heroe_y);
        atender_pedazos();

        fw_camera_set(heroe_x, heroe_y, 1, 0);
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT))
            talar();
        fw_clear(fw_rgb(20, 30, 50));
        fw_chunks_draw_tiles(mundo, suelo);
        fw_chunks_draw_tiles(mundo, objetos);
        dibujar_heroe();
        if (ver_pedazos)
            dibujar_pedazos();

        fw_camera_reset();
        dibujar_datos();
    }

    fw_shutdown();
    return 0;
}
