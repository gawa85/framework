/*
 * Ejemplo 37 - Zonas que recuerdan
 *
 * Un pueblo, una casa y una cueva. Las puertas llevan de una zona a otra
 * con un fundido. Lo que se hace en cada zona queda: las monedas juntadas
 * no vuelven, el cofre sigue abierto y la reja de la cueva sigue levantada.
 *
 *   WASD / flechas     caminar
 *   E                  abrir el cofre o mover la palanca (al lado)
 *   F5                 guardar la partida
 *   F9                 cargar la partida
 *
 * Las zonas, sus puntos de llegada y sus puertas estan en assets/zonas.json;
 * los mapas son texto. Todo lo de las zonas vive en un FwData: guardar es
 * escribirlo en un archivo y cargar es copiar lo leido adentro.
 *
 * Novedades: fw_world_create, fw_world_load, fw_world_set_entity_tag,
 * fw_world_enter, fw_world_entered, fw_world_first_visit, fw_world_zone,
 * fw_world_grid, fw_world_spawn_col, fw_world_spawn_row, fw_world_take_link,
 * fw_world_changing, fw_world_mark, fw_world_is_marked, fw_world_zone_count,
 * fw_world_zone_name, fw_world_visited, fw_world_store, fw_world_restore,
 * fw_data_copy.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ANCHO_PANTALLA  480     /* pantalla logica */
#define ALTO_PANTALLA   270
#define CASILLA         16      /* pixeles */
#define VELOCIDAD       80      /* pixeles por segundo */
#define MEDIO_CUERPO    5       /* el jugador ocupa 10 x 10 pixeles */
#define PISABLE         ".DES"  /* piso, puerta, entrada de la cueva, salida */
#define VALOR_MONEDA    1
#define MONEDAS_COFRE   10
#define DURACION_AVISO  2       /* segundos */

static FwWorld mundo;
static FwData  estado;          /* la partida entera */
static FwGrid  mapa;            /* el de la zona actual (es del mundo) */
static float   jugador_x, jugador_y;
static char    archivo[600];
static char    aviso[64];
static float   aviso_tiempo;

static void mostrar_aviso(const char *texto)
{
    snprintf(aviso, sizeof aviso, "%s", texto);
    aviso_tiempo = DURACION_AVISO;
}

/* Los colores son del dibujo, no de la partida: se ponen al entrar */
static void pintar_mapa(void)
{
    FwColor piso = fw_rgb(78, 120, 60);                 /* pasto del pueblo */
    if (strcmp(fw_world_zone(mundo), "casa") == 0)
        piso = fw_rgb(120, 90, 60);
    if (strcmp(fw_world_zone(mundo), "cueva") == 0)
        piso = fw_rgb(70, 66, 74);
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
    fw_grid_set_color(mapa, ".",  piso);
    fw_grid_set_color(mapa, " ",  FW_BLACK);
    fw_grid_set_color(mapa, "#",  fw_rgb(110, 75, 55));
    fw_grid_set_color(mapa, "M",  fw_rgb(95, 90, 85));
    fw_grid_set_color(mapa, "T",  fw_rgb(35, 70, 35));
    fw_grid_set_color(mapa, "DS", fw_rgb(200, 160, 90));
    fw_grid_set_color(mapa, "E",  fw_rgb(20, 18, 24));
    fw_grid_set_color(mapa, "|",  fw_rgb(150, 150, 160));
    fw_grid_set_color(mapa, "C",  fw_rgb(200, 150, 40));
    fw_grid_set_color(mapa, "c",  fw_rgb(90, 60, 30));
    fw_grid_set_color(mapa, "L",  piso);
}

/* La primera vez: las 'o' del mapa se vuelven monedas de la zona */
static void crear_monedas(void)
{
    for (int fila = 0; fila < fw_grid_rows(mapa); fila++) {
        for (int col = 0; col < fw_grid_cols(mapa); col++) {
            if (!fw_grid_is(mapa, col, fila, "o"))
                continue;
            float x = fw_grid_cell_x(mapa, col, fila);
            float y = fw_grid_cell_y(mapa, col, fila);
            FwEntity moneda = fw_entity_create(x - 3, y - 3, 6, 6);
            fw_entity_add_tag(moneda, "zona");                /* el mundo la guarda con la zona */
            fw_entity_add_tag(moneda, "moneda");
            fw_entity_set(moneda, "valor", VALOR_MONEDA);
            fw_grid_set(mapa, col, fila, '.');
        }
    }
}

/* Primer frame en una zona: mapa, lugar de llegada y, si es nueva, lo que tiene */
static void preparar_zona(void)
{
    mapa = fw_world_grid(mundo);
    pintar_mapa();
    if (fw_world_spawn_col(mundo) >= 0) {
        jugador_x = fw_grid_cell_x(mapa, fw_world_spawn_col(mundo), fw_world_spawn_row(mundo));
        jugador_y = fw_grid_cell_y(mapa, fw_world_spawn_col(mundo), fw_world_spawn_row(mundo));
    }
    if (fw_world_first_visit(mundo))
        crear_monedas();
}

static bool puede_pararse(float x, float y)
{
    for (int esquina = 0; esquina < 4; esquina++) {
        float esquina_x = x - MEDIO_CUERPO + (float)(esquina % 2) * 2 * MEDIO_CUERPO;
        float esquina_y = y - MEDIO_CUERPO + (float)(esquina / 2) * 2 * MEDIO_CUERPO;
        int col = fw_grid_col_at(mapa, esquina_x, esquina_y);
        int fila = fw_grid_row_at(mapa, esquina_x, esquina_y);
        if (!fw_grid_is(mapa, col, fila, PISABLE))
            return false;
    }
    return true;
}

static void mover_jugador(float dt)
{
    float paso_x = fw_axis_x() * VELOCIDAD * dt;
    float paso_y = fw_axis_y() * VELOCIDAD * dt;
    if (puede_pararse(jugador_x + paso_x, jugador_y))
        jugador_x += paso_x;
    if (puede_pararse(jugador_x, jugador_y + paso_y))
        jugador_y += paso_y;
}

static void juntar_monedas(void)
{
    FwEntity moneda = fw_entity_nearest(jugador_x, jugador_y, "moneda", 9);
    if (moneda == FW_NONE)
        return;
    float total = (float)fw_data_get_number(estado, "monedas", 0) + fw_entity_get(moneda, "valor");
    fw_data_set_number(estado, "monedas", total);
    fw_entity_destroy(moneda);
}

/* Lo que hay en las cuatro casillas de al lado que sea de 'cosas', o 0 */
static int cosa_al_lado(const char *cosas, int *col_cosa, int *fila_cosa)
{
    int col = fw_grid_col_at(mapa, jugador_x, jugador_y);
    int fila = fw_grid_row_at(mapa, jugador_x, jugador_y);
    const int pasos_col[4] = { 1, -1, 0, 0 };
    const int pasos_fila[4] = { 0, 0, 1, -1 };
    for (int i = 0; i < 4; i++) {
        *col_cosa = col + pasos_col[i];
        *fila_cosa = fila + pasos_fila[i];
        if (fw_grid_is(mapa, *col_cosa, *fila_cosa, cosas))
            return fw_grid_get(mapa, *col_cosa, *fila_cosa);
    }
    return 0;
}

/* El cofre queda abierto en el mapa; la palanca, en una marca de la zona */
static void usar_cosa(void)
{
    int col, fila;
    int cosa = cosa_al_lado("CL", &col, &fila);
    if (cosa == 'C') {
        fw_grid_set(mapa, col, fila, 'c');
        float total = (float)fw_data_get_number(estado, "monedas", 0) + MONEDAS_COFRE;
        fw_data_set_number(estado, "monedas", total);
        mostrar_aviso("El cofre tenia 10 monedas");
    }
    if (cosa == 'L' && !fw_world_is_marked(mundo, "palanca")) {
        fw_world_mark(mundo, "palanca");
        int col_reja = fw_grid_find_col(mapa, "|");
        int fila_reja = fw_grid_find_row(mapa, "|");
        fw_grid_set(mapa, col_reja, fila_reja, '.');
        mostrar_aviso("Se escucha una reja que sube");
    }
}

static void guardar(void)
{
    fw_world_store(mundo);                              /* la zona actual pasa al FwData */
    fw_data_set_number(estado, "jugador.x", jugador_x);
    fw_data_set_number(estado, "jugador.y", jugador_y);
    if (fw_data_save(estado, archivo))
        mostrar_aviso("Partida guardada");
}

static void cargar(void)
{
    FwData leida = fw_data_load(archivo);
    if (leida == FW_NONE) {
        mostrar_aviso("No hay partida guardada");
        return;
    }
    fw_data_copy(estado, "", leida, "");                /* el mismo FwData, con lo leido */
    fw_data_free(leida);
    fw_world_restore(mundo);
    jugador_x = (float)fw_data_get_number(estado, "jugador.x", jugador_x);
    jugador_y = (float)fw_data_get_number(estado, "jugador.y", jugador_y);
    mostrar_aviso("Partida cargada");
}

static void dibujar_zona(void)
{
    fw_clear(FW_BLACK);
    fw_grid_draw(mapa);
    int col_palanca = fw_grid_find_col(mapa, "L");
    if (col_palanca >= 0) {
        float x = fw_grid_cell_x(mapa, col_palanca, fw_grid_find_row(mapa, "L"));
        float y = fw_grid_cell_y(mapa, col_palanca, fw_grid_find_row(mapa, "L"));
        float punta_x = x - 5;
        if (fw_world_is_marked(mundo, "palanca"))
            punta_x = x + 5;
        fw_draw_line(x, y + 5, punta_x, y - 5, fw_rgb(200, 200, 210));
        fw_fill_rect(x - 4, y + 3, 8, 4, fw_rgb(90, 90, 100));
    }
    FwEntity moneda = fw_entity_next(FW_NONE, "moneda");
    while (moneda != FW_NONE) {
        fw_fill_circle(fw_entity_x(moneda) + 3, fw_entity_y(moneda) + 3, 3, fw_rgb(250, 210, 60));
        moneda = fw_entity_next(moneda, "moneda");
    }
    fw_fill_rect(jugador_x - MEDIO_CUERPO, jugador_y - MEDIO_CUERPO, 10, 10, fw_rgb(60, 140, 255));
}

/* Arriba: donde estoy y las monedas. Abajo: las zonas ya visitadas */
static void dibujar_interfaz(void)
{
    char texto[96];
    snprintf(texto, sizeof texto, "%s   Monedas: %.0f", fw_world_zone(mundo),
             fw_data_get_number(estado, "monedas", 0));
    fw_fill_rect(0, 256, ANCHO_PANTALLA, 14, FW_BLACK);
    fw_draw_debug_text(texto, 6, 259, fw_rgb(240, 210, 120));
    float x = 250;
    fw_draw_debug_text("Visitadas:", x, 259, fw_rgb(160, 160, 160));
    x += 88;
    for (int i = 0; i < fw_world_zone_count(mundo); i++) {
        const char *zona = fw_world_zone_name(mundo, i);
        if (!fw_world_visited(mundo, zona))
            continue;
        fw_draw_debug_text(zona, x, 259, FW_WHITE);
        x += (float)fw_text_width(FW_NONE, zona) + 8;
    }
    int col, fila;
    if (cosa_al_lado("CL", &col, &fila) != 0)
        fw_draw_debug_text("E", jugador_x - 4, jugador_y - 18, FW_YELLOW);
    if (aviso_tiempo > 0) {
        float ancho = (float)fw_text_width(FW_NONE, aviso);
        float aviso_x = (ANCHO_PANTALLA - ancho) / 2;
        fw_fill_rect(aviso_x - 8, 6, ancho + 16, 18, fw_rgba(20, 18, 30, 220));
        fw_draw_debug_text(aviso, aviso_x, 11, fw_rgb(255, 230, 140));
    }
}

int main(void)
{
    if (!fw_init("37 - Zonas que recuerdan", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
    snprintf(archivo, sizeof archivo, "%szonas.json", fw_save_path("fw", "ejemplo37"));
    estado = fw_data_create();
    mundo = fw_world_create(estado);
    FwData zonas = fw_data_load("assets/zonas.json");
    if (!fw_world_load(mundo, zonas, ""))
        printf("Ojo con zonas.json: %s\n", fw_last_error());
    fw_data_free(zonas);
    fw_world_set_entity_tag(mundo, "zona");
    fw_world_enter(mundo, "pueblo", "inicio");

    while (fw_frame()) {
        float dt = fw_delta();
        if (fw_world_entered(mundo))
            preparar_zona();

        /* entrada: durante el fundido no se hace nada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
        if (!fw_world_changing(mundo)) {
            if (fw_was_key_pressed(FW_KEY_E))  usar_cosa();
            if (fw_was_key_pressed(FW_KEY_F5)) guardar();
            if (fw_was_key_pressed(FW_KEY_F9)) cargar();
        }

        /* logica */
        if (!fw_world_changing(mundo))
            mover_jugador(dt);
        juntar_monedas();
        int col = fw_grid_col_at(mapa, jugador_x, jugador_y);
        int fila = fw_grid_row_at(mapa, jugador_x, jugador_y);
        fw_world_take_link(mundo, col, fila);           /* pisar una puerta */
        aviso_tiempo -= dt;

        /* dibujo */
        dibujar_zona();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
