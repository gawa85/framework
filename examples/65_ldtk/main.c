/*
 * Ejemplo 65 - Niveles de LDtk
 *
 * LDtk es un editor de niveles gratuito (ldtk.io). Su proyecto (.ldtk) se
 * carga como un mapa mas: las capas de tiles se dibujan con
 * fw_tilemap_draw, la capa IntGrid "Suelo" da las colisiones (1 = agua) y
 * las entidades (Jugador, Moneda, Cartel) son objetos con sus campos como
 * propiedades. El proyecto tiene dos niveles; Tab pasa al otro.
 * assets/generar_nivel.py arma assets/nivel.ldtk; uno hecho en LDtk se
 * carga igual.
 *
 *   Flechas / WASD   caminar
 *   Tab              otro nivel
 *   Esc              salir
 *
 * Novedades: fw_tilemap_load_ldtk (y las capas IntGrid como valores en
 * fw_tilemap_layer_to_grid).
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ANCHO       480
#define ALTO        270
#define PROYECTO    "assets/nivel.ldtk"
#define VELOCIDAD   90
#define MAX_MONEDAS 32

typedef struct {
    float x, y;
    int   valor;
    bool  juntada;
} Moneda;

static FwTilemap mapa;
static FwGrid    suelo;                  /* '1' agua, '2' arena, '3' pasto */
static FwTexture hoja_heroe;
static FwTexture imagen_moneda;
static Moneda    monedas[MAX_MONEDAS];
static int       cantidad_monedas;
static float     heroe_x, heroe_y;
static float     cartel_x, cartel_y;
static char      cartel_texto[192];
static int       nivel_actual;
static int       puntos;

/* Los nombres de los niveles estan en el mismo .ldtk (es JSON) */
static int cantidad_de_niveles(void)
{
    FwData datos = fw_data_load(PROYECTO);
    int cantidad = fw_data_count(datos, "levels");
    fw_data_free(datos);
    return cantidad;
}

static void nombre_de_nivel(int indice, char *nombre, int largo)
{
    FwData datos = fw_data_load(PROYECTO);
    char camino[64];
    snprintf(camino, sizeof camino, "levels[%d].identifier", indice);
    snprintf(nombre, (size_t)largo, "%s", fw_data_get_text(datos, camino, ""));
    fw_data_free(datos);
}

/* Las entidades del nivel: donde arranca el jugador, monedas y el cartel */
static void leer_entidades(void)
{
    cantidad_monedas = 0;
    cartel_texto[0] = '\0';
    for (int i = 0; i < fw_tilemap_object_count(mapa); i++) {
        const char *tipo = fw_tilemap_object_type(mapa, i);
        float x = fw_tilemap_object_x(mapa, i) + fw_tilemap_object_w(mapa, i) / 2;
        float y = fw_tilemap_object_y(mapa, i) + fw_tilemap_object_h(mapa, i);
        if (strcmp(tipo, "Jugador") == 0) {
            heroe_x = x;
            heroe_y = y;
        }
        if (strcmp(tipo, "Moneda") == 0 && cantidad_monedas < MAX_MONEDAS) {
            Moneda *m = &monedas[cantidad_monedas++];
            m->x = x;
            m->y = y - 8;
            m->valor = atoi(fw_tilemap_object_property(mapa, i, "valor"));
            m->juntada = false;
        }
        if (strcmp(tipo, "Cartel") == 0) {
            cartel_x = x;
            cartel_y = y - 8;
            snprintf(cartel_texto, sizeof cartel_texto, "%s",
                     fw_tilemap_object_property(mapa, i, "texto"));
        }
    }
}

static void cargar_nivel(int indice)
{
    char nombre[64];
    nombre_de_nivel(indice, nombre, sizeof nombre);
    if (mapa)
        fw_tilemap_free(mapa);
    if (suelo)
        fw_grid_free(suelo);
    mapa = fw_tilemap_load_ldtk(PROYECTO, nombre);
    suelo = fw_tilemap_layer_to_grid(mapa, fw_tilemap_layer_find(mapa, "Suelo"));
    fw_grid_set_cell_size(suelo, fw_tilemap_tile_width(mapa), fw_tilemap_tile_height(mapa));
    nivel_actual = indice;
    leer_entidades();
}

static bool se_puede_pisar(float x, float y)
{
    int col = fw_grid_col_at(suelo, x, y);
    int fila = fw_grid_row_at(suelo, x, y);
    return fw_grid_inside(suelo, col, fila) && !fw_grid_is(suelo, col, fila, "1");
}

static void mover_heroe(float dt)
{
    float nuevo_x = heroe_x + fw_axis_x() * VELOCIDAD * dt;
    float nuevo_y = heroe_y + fw_axis_y() * VELOCIDAD * dt;
    if (se_puede_pisar(nuevo_x, heroe_y))
        heroe_x = nuevo_x;
    if (se_puede_pisar(heroe_x, nuevo_y))
        heroe_y = nuevo_y;
}

static void juntar_monedas(void)
{
    for (int i = 0; i < cantidad_monedas; i++) {
        Moneda *m = &monedas[i];
        if (!m->juntada && fw_distance(heroe_x, heroe_y - 8, m->x, m->y) < 12) {
            m->juntada = true;
            puntos += m->valor;
        }
    }
}

static void dibujar_mundo(void)
{
    fw_tilemap_draw(mapa);
    for (int i = 0; i < cantidad_monedas; i++) {
        if (!monedas[i].juntada)
            fw_draw_texture(imagen_moneda, monedas[i].x - 8, monedas[i].y - 8);
    }
    if (cartel_texto[0]) {
        fw_fill_rect(cartel_x - 6, cartel_y - 6, 12, 10, fw_rgb(150, 100, 50));
        fw_fill_rect(cartel_x - 1, cartel_y + 4, 2, 6, fw_rgb(110, 70, 40));
    }
    int cuadro = 0;
    if (fw_axis_x() != 0 || fw_axis_y() != 0)
        cuadro = (int)(fw_time() * 8) % 4;
    fw_draw_frame(hoja_heroe, 16, 24, cuadro, heroe_x - 8, heroe_y - 22, FW_FLIP_NONE);
}

static void dibujar_datos(void)
{
    char linea[128];
    fw_fill_rect(0, 0, ANCHO, 26, fw_rgba(0, 0, 0, 170));
    snprintf(linea, sizeof linea, "%s  (nivel %d de %d: %s)", fw_tilemap_property(mapa, "titulo"),
             nivel_actual + 1, cantidad_de_niveles(), fw_tilemap_property(mapa, "identifier"));
    fw_draw_debug_text(linea, 4, 4, FW_WHITE);
    snprintf(linea, sizeof linea, "puntos %d   capas %d   entidades %d", puntos,
             fw_tilemap_layer_count(mapa), fw_tilemap_object_count(mapa));
    fw_draw_debug_text(linea, 4, 15, fw_rgb(240, 220, 120));
    if (cartel_texto[0] && fw_distance(heroe_x, heroe_y, cartel_x, cartel_y) < 28) {
        fw_fill_rect(80, ALTO - 50, ANCHO - 160, 22, fw_rgba(0, 0, 0, 200));
        fw_draw_debug_text(cartel_texto, 90, ALTO - 43, fw_rgb(255, 240, 200));
    }
    fw_fill_rect(0, ALTO - 14, ANCHO, 14, fw_rgba(0, 0, 0, 150));
    fw_draw_debug_text("WASD caminar   Tab otro nivel", 4, ALTO - 11, fw_rgb(220, 220, 230));
}

int main(void)
{
    if (!fw_init("65 - Niveles de LDtk", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
    hoja_heroe = fw_texture_load("assets/heroe.png");
    imagen_moneda = fw_texture_load("assets/moneda.png");
    cargar_nivel(0);
    if (!mapa) {
        printf("No se pudo cargar el nivel: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_TAB))
            cargar_nivel((nivel_actual + 1) % cantidad_de_niveles());
        mover_heroe(fw_delta());
        juntar_monedas();

        fw_clear(fw_rgb(30, 42, 68));
        fw_camera_set(heroe_x, heroe_y, 1, 0);
        fw_camera_set_bounds(0, 0, (float)fw_tilemap_width(mapa), (float)fw_tilemap_height(mapa));
        dibujar_mundo();
        fw_camera_reset();
        dibujar_datos();
    }

    fw_shutdown();
    return 0;
}
