/*
 * Ejemplo 14 - Mapa isometrico de Tiled
 *
 * Un mapa isometrico de 40x40 casillas (assets/mapa.tmx, editable con Tiled)
 * mucho mas grande que la pantalla: la camara sigue al heroe y el mapa corre.
 *
 *   Click    caminar hasta ahi, esquivando arboles, ruinas y agua (A*)
 *   Rueda    zoom
 *
 * fw dibuja solo lo que se ve y ordena los arboles y ruinas del mapa con el
 * heroe: si pasa por detras de un arbol, queda tapado.
 *
 * Novedades: fw_tilemap_load con mapas isometricos, fw_tilemap_draw (1a capa
 * piso, el resto ordenado), fw_tilemap_layer_to_grid, fw_tilemap_object_col/row,
 * fw_camera_set_bounds con el rombo del mapa.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO_VISTA  480     /* pixeles del mundo que entran en la pantalla */
#define ALTO_VISTA   270
#define AGUA         3       /* numero del tile de agua en el tileset */
#define MAX_PASOS    512
#define VELOCIDAD    4       /* casillas por segundo */
#define ANCHO_CUADRO 16      /* cada cuadro de heroe.png */
#define ALTO_CUADRO  24
#define ZOOM_MINIMO  1
#define ZOOM_MAXIMO  4
#define PASO_ZOOM    0.25f   /* por cada vuelta de la rueda */

static FwTilemap mapa;
static FwTexture imagen_heroe;            /* 4 cuadros de 16x24 */
static FwGrid    caminable;               /* '.' se puede pisar, '#' no */
static float     col, fila;               /* el heroe, en casillas (con decimales) */
static int       camino_col[MAX_PASOS], camino_fila[MAX_PASOS];
static int       pasos;                   /* largo del camino que sigue */
static int       actual;                  /* paso al que esta yendo */
static bool      caminando;
static int       espejo = FW_FLIP_NONE;   /* el dibujo mira a la derecha */
static int       col_mouse, fila_mouse;   /* casilla bajo el mouse */
static int       largo_al_mouse;          /* pasos hasta ahi; 0 si no se llega */
static float     zoom;

/* Se camina donde no hay objetos (la capa "objetos" pasa a '#') ni agua. */
static void preparar_caminable(void)
{
    int suelo = fw_tilemap_layer_find(mapa, "suelo");
    int objetos = fw_tilemap_layer_find(mapa, "objetos");
    caminable = fw_tilemap_layer_to_grid(mapa, objetos);
    for (int f = 0; f < fw_tilemap_rows(mapa); f++) {
        for (int c = 0; c < fw_tilemap_cols(mapa); c++) {
            if (fw_tilemap_get(mapa, suelo, c, f) == AGUA)
                fw_grid_set(caminable, c, f, '#');
        }
    }
}

/* Se busca el camino hasta el mouse en cada frame, para mostrarlo antes del click. */
static void buscar_camino_al_mouse(void)
{
    col_mouse = fw_iso_mouse_col();
    fila_mouse = fw_iso_mouse_row();
    largo_al_mouse = fw_grid_find_path(caminable, (int)floorf(col), (int)floorf(fila),
                                       col_mouse, fila_mouse, ".", FW_TRUE);
}

static void seguir_camino_al_mouse(void)
{
    pasos = largo_al_mouse < MAX_PASOS ? largo_al_mouse : MAX_PASOS;
    for (int i = 0; i < pasos; i++) {
        camino_col[i] = fw_path_col(i);
        camino_fila[i] = fw_path_row(i);
    }
    actual = 0;
}

/* Avanza hacia el centro de la proxima casilla del camino. */
static void caminar(void)
{
    caminando = actual < pasos;
    if (!caminando)
        return;
    float destino_col = camino_col[actual] + 0.5f;
    float destino_fila = camino_fila[actual] + 0.5f;
    float avance = VELOCIDAD * fw_delta();
    float nueva_col = fw_move_towards_x(col, fila, destino_col, destino_fila, avance);
    float nueva_fila = fw_move_towards_y(col, fila, destino_col, destino_fila, avance);

    /* en isometrico, ir a la derecha en pantalla es sumar columnas o restar filas */
    float hacia_la_derecha = (nueva_col - col) - (nueva_fila - fila);
    if (hacia_la_derecha < -0.001f)
        espejo = FW_FLIP_H;
    if (hacia_la_derecha > 0.001f)
        espejo = FW_FLIP_NONE;

    col = nueva_col;
    fila = nueva_fila;
    if (col == destino_col && fila == destino_fila)
        actual++;
}

/* La camara sigue al heroe sin salirse del mapa; la rueda cambia el zoom. */
static void mover_camara(void)
{
    zoom = fw_clamp(fw_camera_zoom() + fw_mouse_wheel() * PASO_ZOOM, ZOOM_MINIMO, ZOOM_MAXIMO);
    fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0);
    float x = fw_iso_to_world_x(col, fila, 0);
    float y = fw_iso_to_world_y(col, fila, 0) - 12;     /* mirar al cuerpo, no a los pies */
    fw_camera_follow(x, y, 6);
}

static int elegir_cuadro(void)
{
    if (!caminando)
        return 0;
    return (int)(fw_time() * 8) % 4;      /* 8 cuadros por segundo */
}

/* El mapa (piso + objetos ordenados), el camino hasta el mouse y el heroe. */
static void dibujar_mundo(void)
{
    fw_tilemap_draw(mapa);
    for (int i = 0; i < largo_al_mouse; i++) {
        float c = (float)fw_path_col(i);
        float f = (float)fw_path_row(i);
        fw_iso_draw_diamond(c, f, 0, fw_rgba(255, 255, 120, 90), FW_TRUE);
    }
    if (fw_grid_inside(caminable, col_mouse, fila_mouse)) {
        FwColor borde = largo_al_mouse ? FW_WHITE : fw_rgb(255, 60, 60);   /* rojo: no se llega */
        fw_iso_draw_diamond((float)col_mouse, (float)fila_mouse, 0, borde, FW_FALSE);
    }
    /* el dibujo se apoya en el centro de la casilla */
    fw_iso_draw_frame(imagen_heroe, ANCHO_CUADRO, ALTO_CUADRO, elegir_cuadro(),
                      col - 0.5f, fila - 0.5f, 0, espejo);
}

static void dibujar_interfaz(void)
{
    fw_camera_reset();
    char texto[64];
    snprintf(texto, sizeof texto, "Casilla %d,%d   zoom %.2f   FPS %d",
             (int)floorf(col), (int)floorf(fila), zoom, (int)fw_fps());
    fw_fill_rect(0, 0, ANCHO_VISTA, 14, fw_rgba(0, 0, 0, 140));
    fw_draw_debug_text(texto, 4, 3, FW_WHITE);
    fw_draw_debug_text("Click: caminar   Rueda: zoom", 4, 256, fw_rgb(200, 200, 220));
}

int main(void)
{
    if (!fw_init("14 - Isometrico con Tiled", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(24, 26, 40));

    mapa = fw_tilemap_load("assets/mapa.tmx");          /* tambien configura fw_iso */
    imagen_heroe = fw_texture_load("assets/heroe.png");
    if (!mapa || !imagen_heroe) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    preparar_caminable();

    int inicio = fw_tilemap_object_find(mapa, "inicio");
    col = fw_tilemap_object_col(mapa, inicio);
    fila = fw_tilemap_object_row(mapa, inicio);

    fw_camera_set_bounds(0, 0, (float)fw_tilemap_width(mapa), (float)fw_tilemap_height(mapa));
    fw_camera_set(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0), 1.5f, 0);

    while (fw_frame()) {
        /* entrada */
        buscar_camino_al_mouse();
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT) && largo_al_mouse > 0)
            seguir_camino_al_mouse();

        /* logica */
        caminar();
        mover_camara();

        /* dibujo */
        dibujar_mundo();

        /* interfaz */
        dibujar_interfaz();
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
    }

    fw_shutdown();
    return 0;
}
