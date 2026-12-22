/*
 * Ejemplo 39 - Mapas con tilesets y autotiling
 *
 * Una isla generada al azar, dibujada con imagenes en vez de colores: la
 * orilla del agua, el borde del pasto y los arboles se acomodan solos segun
 * las casillas vecinas. Se puede pintar encima y ver como se acomodan.
 *
 *   Flechas / WASD   mover la camara
 *   1..5             elegir terreno (agua, arena, pasto, bosque, montana)
 *   Click            pintar
 *   Tab              vista cuadrada / isometrica
 *   R                otra isla
 *   Esc              salir
 *
 * El mapa (FwGrid) dice QUE hay en cada casilla; el tileset dice COMO se
 * ve. Los dos tilesets de suelo (cuadrado e isometrico) tienen los cuadros
 * en el mismo orden, asi que las reglas se escriben una sola vez y cambiar
 * de vista es cambiar de tileset. Las hojas las dibuja
 * assets/generar_assets.py.
 *
 * Novedades: fw_tileset_create, fw_tileset_set_variants,
 * fw_tileset_set_autotile, fw_tileset_set_animation, fw_tileset_set_raised,
 * fw_tileset_draw, fw_tileset_frame, fw_autotile_blob_mask.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define COLUMNAS        64
#define FILAS           48
#define VELOCIDAD_CAMARA 220     /* pixeles por segundo */
#define PRIMER_PASTO    16       /* cuadros de las hojas de suelo (ver generar_assets.py) */
#define PRIMER_AGUA     64
#define PASOS_AGUA      2
#define VELOCIDAD_AGUA  2        /* pasos por segundo */

/* Lo que se puede pintar, en el orden de las teclas 1..5 */
static const char  TERRENOS[] = "~:.T^";
static const char *NOMBRES[] = { "agua", "arena", "pasto", "bosque", "montana" };

typedef struct {
    FwTileset suelo;
    FwTileset objetos;
    float     ancho_casilla, alto_casilla;
} Vista;

static FwGrid isla;
static Vista  cuadrada;
static Vista  isometrica;
static bool   es_isometrica = false;
static int    terreno_elegido = 2;          /* indice en TERRENOS */
static float  camara_x, camara_y;           /* centro de la pantalla, en el mundo */
static unsigned semilla = 7;

/* Las mismas reglas para las dos vistas: los cuadros estan en el mismo orden. */
static void configurar_suelo(FwTileset suelo)
{
    fw_tileset_set_variants(suelo, ":", 0, 4);
    /* bosque y montana llevan pasto abajo: se unen con el pasto */
    fw_tileset_set_autotile(suelo, ".T^", PRIMER_PASTO, FW_AUTOTILE_BLOB, ".T^");
    fw_tileset_set_autotile(suelo, "~", PRIMER_AGUA, FW_AUTOTILE_EDGES, "~");
    fw_tileset_set_animation(suelo, "~", PASOS_AGUA, VELOCIDAD_AGUA, 16);
}

static void configurar_objetos(FwTileset objetos)
{
    fw_tileset_set_variants(objetos, "T", 0, 3);
    fw_tileset_set_variants(objetos, "^", 3, 2);
    fw_tileset_set_raised(objetos, "T^", FW_TRUE);   /* tapan lo que esta detras */
}

static bool crear_vista(Vista *vista, const char *suelo, const char *objetos,
                        float ancho, float alto, int alto_objeto)
{
    FwTexture hoja_suelo = fw_texture_load(suelo);
    FwTexture hoja_objetos = fw_texture_load(objetos);
    if (!hoja_suelo || !hoja_objetos)
        return false;
    vista->suelo = fw_tileset_create(hoja_suelo, (int)ancho, (int)alto);
    vista->objetos = fw_tileset_create(hoja_objetos, (int)ancho, alto_objeto);
    vista->ancho_casilla = ancho;
    vista->alto_casilla = alto;
    configurar_suelo(vista->suelo);
    configurar_objetos(vista->objetos);
    return true;
}

static void generar_isla(void)
{
    fw_grid_generate(isla, semilla, 0.09f, "~~~~~:::....TT^");
}

static Vista *vista_actual(void)
{
    if (es_isometrica)
        return &isometrica;
    return &cuadrada;
}

/* Cambia la forma del mapa sin mover lo que se mira: misma casilla al centro. */
static void cambiar_vista(void)
{
    int col = fw_grid_col_at(isla, camara_x, camara_y);
    int fila = fw_grid_row_at(isla, camara_x, camara_y);
    es_isometrica = !es_isometrica;
    int forma = FW_GRID_SQUARE;
    if (es_isometrica)
        forma = FW_GRID_ISO;
    Vista *vista = vista_actual();
    fw_grid_set_shape(isla, forma);
    fw_grid_set_cell_size(isla, vista->ancho_casilla, vista->alto_casilla);
    camara_x = fw_grid_cell_x(isla, col, fila);
    camara_y = fw_grid_cell_y(isla, col, fila);
}

static void mover_camara(float dt)
{
    camara_x += fw_axis_x() * VELOCIDAD_CAMARA * dt;
    camara_y += fw_axis_y() * VELOCIDAD_CAMARA * dt;
}

/* Pintar es cambiar el mapa: el tileset lee las vecinas al dibujar. */
static void pintar(void)
{
    int col = fw_grid_mouse_col(isla);
    int fila = fw_grid_mouse_row(isla);
    if (fw_grid_inside(isla, col, fila))
        fw_grid_set(isla, col, fila, TERRENOS[terreno_elegido]);
}

static void dibujar_isla(void)
{
    Vista *vista = vista_actual();
    fw_tileset_draw(vista->suelo, isla);
    fw_tileset_draw(vista->objetos, isla);
    int col = fw_grid_mouse_col(isla);
    int fila = fw_grid_mouse_row(isla);
    if (fw_grid_inside(isla, col, fila))
        fw_grid_draw_cell(isla, col, fila, fw_rgba(255, 255, 255, 200), FW_FALSE);
}

/* Que tile eligio el autotiling bajo el mouse y que vecinas tiene. */
static void dibujar_detalle(void)
{
    int col = fw_grid_mouse_col(isla);
    int fila = fw_grid_mouse_row(isla);
    if (!fw_grid_inside(isla, col, fila))
        return;
    int cuadro = fw_tileset_frame(vista_actual()->suelo, isla, col, fila);
    char texto[96];
    snprintf(texto, sizeof texto, "Casilla %d,%d  tile %d", col, fila, cuadro);
    bool es_pasto = cuadro >= PRIMER_PASTO && cuadro < PRIMER_PASTO + 47;
    if (es_pasto) {
        int vecinas = fw_autotile_blob_mask(cuadro - PRIMER_PASTO);
        snprintf(texto, sizeof texto, "Casilla %d,%d  tile %d  vecinas %d",
                 col, fila, cuadro, vecinas);
    }
    fw_draw_debug_text(texto, 4, 16, fw_rgb(230, 230, 200));
}

static void dibujar_interfaz(void)
{
    char texto[96];
    const char *vista = "cuadrada";
    if (es_isometrica)
        vista = "isometrica";
    snprintf(texto, sizeof texto, "Pintar: %d %s   Vista: %s",
             terreno_elegido + 1, NOMBRES[terreno_elegido], vista);
    fw_fill_rect(0, 0, 480, 28, fw_rgba(0, 0, 0, 150));
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    dibujar_detalle();
    fw_fill_rect(0, 254, 480, 16, fw_rgba(0, 0, 0, 150));
    fw_draw_debug_text("1-5 terreno  Click pintar  Tab vista  R otra", 4, 258,
                       fw_rgb(220, 220, 230));
}

int main(void)
{
    if (!fw_init("39 - Tilesets y autotiling", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);

    bool hay_hojas = crear_vista(&cuadrada, "assets/suelo.png", "assets/objetos.png", 16, 16, 24)
                  && crear_vista(&isometrica, "assets/suelo_iso.png", "assets/objetos_iso.png",
                                 32, 16, 40);
    if (!hay_hojas) {
        printf("Faltan imagenes: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    isla = fw_grid_create(COLUMNAS, FILAS, '~');
    fw_grid_set_cell_size(isla, cuadrada.ancho_casilla, cuadrada.alto_casilla);
    generar_isla();
    camara_x = fw_grid_cell_x(isla, COLUMNAS / 2, FILAS / 2);
    camara_y = fw_grid_cell_y(isla, COLUMNAS / 2, FILAS / 2);

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        for (int i = 0; i < 5; i++) {
            if (fw_was_key_pressed(FW_KEY_1 + i))
                terreno_elegido = i;
        }
        if (fw_was_key_pressed(FW_KEY_TAB))    cambiar_vista();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
        if (fw_was_key_pressed(FW_KEY_R)) {
            semilla++;
            generar_isla();
        }

        /* logica */
        mover_camara(dt);
        fw_camera_set(camara_x, camara_y, 1, 0);
        if (fw_is_mouse_down(FW_MOUSE_LEFT))
            pintar();

        /* dibujo */
        fw_clear(fw_rgb(40, 70, 120));
        dibujar_isla();

        /* interfaz */
        fw_camera_reset();
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
