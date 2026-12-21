/*
 * Ejemplo 10 - Caminos y mapas desde archivo
 * El nivel esta en assets/mapa.txt (editalo y apreta R para recargarlo).
 * Click en una casilla: el heroe va hasta ahi ESQUIVANDO obstaculos (A*).
 * Un slime te persigue buscando su propio camino.
 * Novedades: fw_grid_load (mapa de texto), fw_grid_is / fw_grid_find_col/row,
 * fw_grid_find_path + fw_path_col/row (busqueda de caminos), fw_distance.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define PISABLE ".-@S"          /* caracteres del mapa que se pueden pisar */
#define MAX_PASOS 512

typedef struct {                /* algo que camina siguiendo un camino */
    float col, fila;            /* pies, en casillas */
    int   paso_c[MAX_PASOS], paso_f[MAX_PASOS], pasos, actual;
    float velocidad;
    int   flip;
} Caminante;

/* Busca camino hasta (dc, df) y lo copia (fw_path_* se pisa en cada busqueda). */
static void ir_a(Caminante *w, FwGrid mapa, int dc, int df)
{
    int n = fw_grid_find_path(mapa, (int)floorf(w->col), (int)floorf(w->fila), dc, df, PISABLE, FW_TRUE);
    if (n > MAX_PASOS) n = MAX_PASOS;
    for (int i = 0; i < n; i++) { w->paso_c[i] = fw_path_col(i); w->paso_f[i] = fw_path_row(i); }
    w->pasos = n;
    w->actual = 0;
}

/* Avanza hacia el centro de la proxima casilla del camino. Devuelve 1 si camina. */
static int avanzar(Caminante *w)
{
    if (w->actual >= w->pasos) return 0;
    float tc = (float)w->paso_c[w->actual] + 0.5f, tf = (float)w->paso_f[w->actual] + 0.5f;
    float nc = fw_move_towards_x(w->col, w->fila, tc, tf, w->velocidad * fw_delta());
    float nf = fw_move_towards_y(w->col, w->fila, tc, tf, w->velocidad * fw_delta());
    float dx_pantalla = (nc - w->col) - (nf - w->fila);
    if (dx_pantalla < -0.001f) w->flip = FW_FLIP_H;
    if (dx_pantalla > 0.001f) w->flip = FW_FLIP_NONE;
    w->col = nc; w->fila = nf;
    if (nc == tc && nf == tf) w->actual++;
    return 1;
}

static void a_la_salida(Caminante *w, FwGrid mapa, const char *marca)
{
    w->col = (float)fw_grid_find_col(mapa, marca) + 0.5f;
    w->fila = (float)fw_grid_find_row(mapa, marca) + 0.5f;
    w->pasos = w->actual = 0;
}

int main(void)
{
    if (!fw_init("10 - Caminos y mapas", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(24, 26, 40));

    FwTexture pasto  = fw_texture_load("assets/pasto.png");
    FwTexture camino = fw_texture_load("assets/tierra.png");
    FwTexture bloque = fw_texture_load("assets/bloque.png");
    FwTexture arbol  = fw_texture_load("assets/arbol.png");
    FwTexture heroe  = fw_texture_load("assets/heroe.png");   /* 4 cuadros 16x24 */
    FwTexture slime  = fw_texture_load("assets/slime.png");   /* 4 cuadros 16x16 */
    FwGrid    mapa   = fw_grid_load("assets/mapa.txt");
    if (!pasto || !camino || !bloque || !arbol || !heroe || !slime || !mapa) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    fw_iso_setup(32, 16);

    Caminante yo = { .velocidad = 3.5f }, bicho = { .velocidad = 1.6f };
    a_la_salida(&yo, mapa, "@");
    a_la_salida(&bicho, mapa, "S");
    float pensar = 0;            /* el slime recalcula su camino cada tanto */
    int atrapado = 0;
    char hud[96];

    fw_camera_set(fw_iso_to_world_x(yo.col, yo.fila, 0), fw_iso_to_world_y(yo.col, yo.fila, 0), 2.0f, 0);

    while (fw_frame()) {
        /* R: recargar el mapa (editaste mapa.txt?) */
        if (fw_was_key_pressed(FW_KEY_R)) {
            FwGrid nuevo = fw_grid_load("assets/mapa.txt");
            if (nuevo) {
                fw_grid_free(mapa);
                mapa = nuevo;
                a_la_salida(&yo, mapa, "@");
                a_la_salida(&bicho, mapa, "S");
            }
        }

        /* Click: camino hasta la casilla (si se puede llegar) */
        int mc = fw_iso_mouse_col(), mf = fw_iso_mouse_row();
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) ir_a(&yo, mapa, mc, mf);
        int camina = avanzar(&yo);

        /* El slime: cada 0.4 s busca el camino hacia el heroe */
        pensar -= fw_delta();
        if (pensar <= 0) {
            pensar = 0.4f;
            ir_a(&bicho, mapa, (int)floorf(yo.col), (int)floorf(yo.fila));
        }
        avanzar(&bicho);
        if (fw_distance(yo.col, yo.fila, bicho.col, bicho.fila) < 0.5f) {
            atrapado++;
            a_la_salida(&bicho, mapa, "S");
        }

        /* Camara y zoom */
        float zoom = fw_clamp(fw_camera_zoom() + fw_mouse_wheel() * 0.25f, 1, 4);
        fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0);
        fw_camera_follow(fw_iso_to_world_x(yo.col, yo.fila, 0), fw_iso_to_world_y(yo.col, yo.fila, 0) - 12, 5);

        /* Mundo */
        for (int f = 0; f < fw_grid_rows(mapa); f++)
            for (int c = 0; c < fw_grid_cols(mapa); c++) {
                fw_iso_draw_floor(fw_grid_is(mapa, c, f, "-") ? camino : pasto, (float)c, (float)f);
                if (fw_grid_is(mapa, c, f, "#")) fw_iso_draw_block(bloque, (float)c, (float)f, 16);
                if (fw_grid_is(mapa, c, f, "T")) fw_iso_draw_sprite(arbol, (float)c, (float)f, 0, FW_FLIP_NONE);
            }
        /* Vista previa: el camino que haria si haces click ahi */
        int n = fw_grid_find_path(mapa, (int)floorf(yo.col), (int)floorf(yo.fila), mc, mf, PISABLE, FW_TRUE);
        for (int i = 0; i < n; i++)
            fw_iso_draw_diamond((float)fw_path_col(i), (float)fw_path_row(i), 0, fw_rgba(255, 255, 120, 110), FW_TRUE);
        if (fw_grid_inside(mapa, mc, mf))
            fw_iso_draw_diamond((float)mc, (float)mf, 0, n ? fw_rgba(255, 255, 255, 200) : fw_rgba(255, 60, 60, 200), FW_FALSE);

        fw_iso_draw_frame(heroe, 16, 24, camina ? (int)(fw_time() * 8) % 4 : 0, yo.col - 0.5f, yo.fila - 0.5f, 0, yo.flip);
        fw_iso_draw_frame(slime, 16, 16, (int)(fw_time() * 6) % 4, bicho.col - 0.5f, bicho.fila - 0.5f, 0, bicho.flip);

        /* HUD */
        fw_camera_reset();
        snprintf(hud, sizeof hud, "Atrapado: %d   %s", atrapado, n ? "click: ir" : (fw_grid_inside(mapa, mc, mf) ? "no se puede llegar" : ""));
        fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140));
        fw_draw_debug_text(hud, 4, 3, FW_WHITE);
        fw_draw_debug_text("R: recargar assets/mapa.txt  Rueda: zoom", 4, 256, fw_rgb(200, 200, 220));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
