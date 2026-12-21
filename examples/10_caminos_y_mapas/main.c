/*
 * Ejemplo 10 - Caminos y mapas desde archivo
 *
 * El heroe va hasta la casilla del click ESQUIVANDO obstaculos (A*) y un
 * slime lo persigue buscando su propio camino.
 *
 *   Click             ir hasta esa casilla
 *   R                 recargar assets/mapa.txt
 *   Rueda del mouse   zoom
 *
 * El nivel esta en assets/mapa.txt: se puede editar con cualquier editor de
 * texto y apretar R para verlo sin cerrar el juego.
 *
 * Novedades: fw_grid_load (mapa de texto), fw_grid_is / fw_grid_find_col/row,
 * fw_grid_find_path + fw_path_col/row (busqueda de caminos), fw_distance.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define PISABLE          ".-@S"   /* caracteres del mapa que se pueden pisar */
#define MAX_PASOS        512
#define VELOCIDAD_HEROE  3.5f     /* casillas por segundo */
#define VELOCIDAD_SLIME  1.6f
#define PENSAR_CADA      0.4f     /* segundos entre busquedas del slime */
#define DISTANCIA_ATRAPA 0.5f     /* en casillas */
#define ZOOM_PASO        0.25f    /* cuanto acerca cada vuelta de la rueda */

/* Algo que camina siguiendo un camino de casillas. */
typedef struct {
    float col, fila;              /* pies, en casillas (con decimales) */
    int   camino_col[MAX_PASOS];  /* las casillas del camino, en orden */
    int   camino_fila[MAX_PASOS];
    int   pasos;                  /* largo del camino */
    int   actual;                 /* por que paso del camino va */
    float velocidad;              /* casillas por segundo */
    int   flip;                   /* hacia donde mira */
} Caminante;

static FwTexture pasto;
static FwTexture camino;
static FwTexture bloque;
static FwTexture arbol;
static FwTexture heroe;           /* 4 cuadros 16x24 */
static FwTexture slime;           /* 4 cuadros 16x16 */
static FwGrid    mapa;

static Caminante jugador = { .velocidad = VELOCIDAD_HEROE, .flip = FW_FLIP_NONE };
static Caminante perseguidor = { .velocidad = VELOCIDAD_SLIME, .flip = FW_FLIP_NONE };
static float     tiempo_para_pensar;  /* el slime recalcula su camino cada tanto */
static int       veces_atrapado;

/* Busca el camino hasta la casilla y lo copia: fw_path_* se pisa en cada busqueda. */
static void ir_a(Caminante *quien, int destino_col, int destino_fila)
{
    int desde_col = (int)floorf(quien->col);
    int desde_fila = (int)floorf(quien->fila);
    int pasos = fw_grid_find_path(mapa, desde_col, desde_fila, destino_col, destino_fila,
                                  PISABLE, FW_TRUE);
    if (pasos > MAX_PASOS)
        pasos = MAX_PASOS;
    for (int i = 0; i < pasos; i++) {
        quien->camino_col[i] = fw_path_col(i);
        quien->camino_fila[i] = fw_path_row(i);
    }
    quien->pasos = pasos;
    quien->actual = 0;
}

/* Avanza hacia el centro de la proxima casilla del camino.
 * Devuelve true si esta caminando. */
static bool avanzar(Caminante *quien)
{
    if (quien->actual >= quien->pasos)
        return false;

    float meta_col = (float)quien->camino_col[quien->actual] + 0.5f;
    float meta_fila = (float)quien->camino_fila[quien->actual] + 0.5f;
    float paso = quien->velocidad * fw_delta();
    float nueva_col = fw_move_towards_x(quien->col, quien->fila, meta_col, meta_fila, paso);
    float nueva_fila = fw_move_towards_y(quien->col, quien->fila, meta_col, meta_fila, paso);

    /* en pantalla, subir de columna va a la derecha y subir de fila a la izquierda */
    float movimiento_x = (nueva_col - quien->col) - (nueva_fila - quien->fila);
    if (movimiento_x < -0.001f)
        quien->flip = FW_FLIP_H;
    if (movimiento_x > 0.001f)
        quien->flip = FW_FLIP_NONE;

    quien->col = nueva_col;
    quien->fila = nueva_fila;
    if (nueva_col == meta_col && nueva_fila == meta_fila)
        quien->actual++;
    return true;
}

/* Lo pone en la casilla del mapa marcada con esa letra, quieto. */
static void volver_a_la_salida(Caminante *quien, const char *marca)
{
    quien->col = (float)fw_grid_find_col(mapa, marca) + 0.5f;
    quien->fila = (float)fw_grid_find_row(mapa, marca) + 0.5f;
    quien->pasos = 0;
    quien->actual = 0;
}

static bool cargar_archivos(void)
{
    pasto  = fw_texture_load("assets/pasto.png");
    camino = fw_texture_load("assets/tierra.png");
    bloque = fw_texture_load("assets/bloque.png");
    arbol  = fw_texture_load("assets/arbol.png");
    heroe  = fw_texture_load("assets/heroe.png");
    slime  = fw_texture_load("assets/slime.png");
    mapa   = fw_grid_load("assets/mapa.txt");
    return pasto && camino && bloque && arbol && heroe && slime && mapa;
}

/* R: vuelve a leer mapa.txt (por si lo editaste). */
static void recargar_mapa(void)
{
    FwGrid nuevo = fw_grid_load("assets/mapa.txt");
    if (!nuevo)
        return;
    fw_grid_free(mapa);
    mapa = nuevo;
    volver_a_la_salida(&jugador, "@");
    volver_a_la_salida(&perseguidor, "S");
}

/* El slime busca el camino hacia el heroe cada tanto; si lo alcanza, vuelve a salir. */
static void perseguir(void)
{
    tiempo_para_pensar -= fw_delta();
    if (tiempo_para_pensar <= 0) {
        tiempo_para_pensar = PENSAR_CADA;
        ir_a(&perseguidor, (int)floorf(jugador.col), (int)floorf(jugador.fila));
    }
    avanzar(&perseguidor);

    float distancia = fw_distance(jugador.col, jugador.fila, perseguidor.col, perseguidor.fila);
    if (distancia < DISTANCIA_ATRAPA) {
        veces_atrapado++;
        volver_a_la_salida(&perseguidor, "S");
    }
}

static void mover_camara(void)
{
    float zoom = fw_clamp(fw_camera_zoom() + fw_mouse_wheel() * ZOOM_PASO, 1, 4);
    fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0);

    /* la camara sigue al heroe, un poco arriba de los pies */
    float x = fw_iso_to_world_x(jugador.col, jugador.fila, 0);
    float y = fw_iso_to_world_y(jugador.col, jugador.fila, 0) - 12;
    fw_camera_follow(x, y, 5);
}

static void dibujar_mapa(void)
{
    for (int fila = 0; fila < fw_grid_rows(mapa); fila++) {
        for (int col = 0; col < fw_grid_cols(mapa); col++) {
            if (fw_grid_is(mapa, col, fila, "-"))
                fw_iso_draw_floor(camino, (float)col, (float)fila);
            else
                fw_iso_draw_floor(pasto, (float)col, (float)fila);
            if (fw_grid_is(mapa, col, fila, "#"))
                fw_iso_draw_block(bloque, (float)col, (float)fila, 16);
            if (fw_grid_is(mapa, col, fila, "T"))
                fw_iso_draw_sprite(arbol, (float)col, (float)fila, 0, FW_FLIP_NONE);
        }
    }
}

/* El camino que haria con un click ahi: es la ultima busqueda, la que guarda fw_path_*.
 * El rombo del mouse es blanco si se puede llegar y rojo si no. */
static void dibujar_vista_previa(int pasos, int col_mouse, int fila_mouse)
{
    for (int i = 0; i < pasos; i++) {
        float col = (float)fw_path_col(i);
        float fila = (float)fw_path_row(i);
        fw_iso_draw_diamond(col, fila, 0, fw_rgba(255, 255, 120, 110), FW_TRUE);
    }
    if (!fw_grid_inside(mapa, col_mouse, fila_mouse))
        return;
    FwColor color = fw_rgba(255, 60, 60, 200);
    if (pasos > 0)
        color = fw_rgba(255, 255, 255, 200);
    fw_iso_draw_diamond((float)col_mouse, (float)fila_mouse, 0, color, FW_FALSE);
}

static void dibujar_personajes(bool heroe_camina)
{
    int cuadro_heroe = 0;
    if (heroe_camina)
        cuadro_heroe = (int)(fw_time() * 8) % 4;
    int cuadro_slime = (int)(fw_time() * 6) % 4;

    /* (col, fila) son los pies; draw_frame espera la casilla */
    fw_iso_draw_frame(heroe, 16, 24, cuadro_heroe,
                      jugador.col - 0.5f, jugador.fila - 0.5f, 0, jugador.flip);
    fw_iso_draw_frame(slime, 16, 16, cuadro_slime,
                      perseguidor.col - 0.5f, perseguidor.fila - 0.5f, 0, perseguidor.flip);
}

/* Sin camara: en coordenadas de pantalla. */
static void dibujar_interfaz(int pasos, int col_mouse, int fila_mouse)
{
    const char *estado = "";
    if (pasos > 0)
        estado = "click: ir";
    else if (fw_grid_inside(mapa, col_mouse, fila_mouse))
        estado = "no se puede llegar";

    char texto[96];
    snprintf(texto, sizeof texto, "Atrapado: %d   %s", veces_atrapado, estado);
    fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140));
    fw_draw_debug_text(texto, 4, 3, FW_WHITE);
    fw_draw_debug_text("R: recargar assets/mapa.txt  Rueda: zoom", 4, 256, fw_rgb(200, 200, 220));
}

int main(void)
{
    if (!fw_init("10 - Caminos y mapas", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(24, 26, 40));

    if (!cargar_archivos()) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    fw_iso_setup(32, 16);

    volver_a_la_salida(&jugador, "@");
    volver_a_la_salida(&perseguidor, "S");
    float camara_x = fw_iso_to_world_x(jugador.col, jugador.fila, 0);
    float camara_y = fw_iso_to_world_y(jugador.col, jugador.fila, 0);
    fw_camera_set(camara_x, camara_y, 2.0f, 0);

    while (fw_frame()) {
        /* entrada */
        if (fw_was_key_pressed(FW_KEY_R)) recargar_mapa();
        int col_mouse = fw_iso_mouse_col();
        int fila_mouse = fw_iso_mouse_row();
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) ir_a(&jugador, col_mouse, fila_mouse);

        /* logica */
        bool heroe_camina = avanzar(&jugador);
        perseguir();
        mover_camara();

        /* dibujo */
        dibujar_mapa();
        int pasos = fw_grid_find_path(mapa, (int)floorf(jugador.col), (int)floorf(jugador.fila),
                                      col_mouse, fila_mouse, PISABLE, FW_TRUE);
        dibujar_vista_previa(pasos, col_mouse, fila_mouse);
        dibujar_personajes(heroe_camina);

        /* interfaz */
        fw_camera_reset();
        dibujar_interfaz(pasos, col_mouse, fila_mouse);
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
