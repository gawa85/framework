/*
 * Ejemplo 77 - Multitud: 600 unidades, vecinos con grilla y caminos en hilos
 *
 * Cada unidad se aparta de las que tiene pegadas. Para saber cuales son, en
 * vez de comparar cada una contra las otras 599 (360.000 cuentas por frame)
 * se pregunta a una grilla espacial, que solo mira las celdas de al lado.
 * Con un clic, todas buscan camino hasta ahi: son 600 busquedas A* que hacen
 * los otros nucleos del procesador mientras el juego sigue andando; cada
 * unidad sale cuando su camino esta listo.
 *
 *   Clic  ir ahi      B  vecinos por fuerza bruta (comparar)
 *   H     con o sin hilos      Esc  salir
 *
 * Al repetir una partida grabada los tiempos no se muestran (cambian en
 * cada maquina) y los caminos se hacen al pedirlos, para que de lo mismo.
 *
 * Novedades: fw_space_create, fw_space_set, fw_space_query_radius,
 * fw_space_result, fw_path_request, fw_job_done, fw_job_path_length,
 * fw_job_path_col, fw_job_path_row, fw_job_free, fw_jobs_pending,
 * fw_jobs_set_threads, fw_jobs_threads.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO     480
#define ALTO      270
#define ARRIBA    22              /* barra de texto */
#define COLUMNAS  120
#define FILAS     62
#define CASILLA   4
#define UNIDADES  600
#define CERCA     3               /* a menos de esto, se apartan */

typedef struct {
    int   x, y;                   /* en pixeles */
    FwJob camino;                 /* 0 = quieta */
    int   paso;
} Unidad;

static FwGrid  mapa;
static FwSpace espacio;
static Unidad  unidades[UNIDADES];
static int     cantidad;
static int     empuje_x[UNIDADES];
static int     empuje_y[UNIDADES];
static bool    fuerza_bruta;
static bool    con_hilos = true;
static int     destino_col = -1;
static int     destino_fila = -1;

static int signo(int valor)
{
    if (valor > 0)
        return 1;
    if (valor < 0)
        return -1;
    return 0;
}

static int columna_de(int x)
{
    return x / CASILLA;
}

static int fila_de(int y)
{
    return (y - ARRIBA) / CASILLA;
}

static bool libre(int x, int y)
{
    int col = columna_de(x);
    int fila = fila_de(y);
    if (col < 0 || fila < 0 || col >= COLUMNAS || fila >= FILAS)
        return false;
    return fw_grid_get(mapa, col, fila) == '.';
}

static void armar_mapa(void)
{
    mapa = fw_grid_create(COLUMNAS, FILAS, '.');
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
    fw_grid_set_origin(mapa, 0, ARRIBA);
    fw_grid_biomes(mapa, 3, 0.09f, 0, "....|....|....|..##");
    fw_grid_set_color(mapa, ".", fw_rgb(34, 40, 34));
    fw_grid_set_color(mapa, "#", fw_rgb(90, 84, 76));

    FwRng azar = fw_rng_create(77);
    cantidad = fw_scatter_grid(mapa, azar, ".", 2.7f, UNIDADES);
    for (int i = 0; i < cantidad; i++) {
        unidades[i].x = (int)fw_scatter_x(i) * CASILLA + 2;
        unidades[i].y = ARRIBA + (int)fw_scatter_y(i) * CASILLA + 2;
    }
    fw_rng_free(azar);
}

/* Cuanto se aparta la unidad i de la otra j (de a un pixel por eje) */
static void apartar(int i, int j)
{
    int dx = unidades[i].x - unidades[j].x;
    int dy = unidades[i].y - unidades[j].y;
    if (dx == 0 && dy == 0) {
        dx = signo(i - j);
    }
    empuje_x[i] += signo(dx);
    empuje_y[i] += signo(dy);
}

static void calcular_empujes(void)
{
    for (int i = 0; i < cantidad; i++) {
        empuje_x[i] = 0;
        empuje_y[i] = 0;
        if (fuerza_bruta) {
            for (int j = 0; j < cantidad; j++) {
                int dx = unidades[i].x - unidades[j].x;
                int dy = unidades[i].y - unidades[j].y;
                if (j != i && dx * dx + dy * dy <= CERCA * CERCA)
                    apartar(i, j);
            }
        } else {
            float x = (float)unidades[i].x;
            float y = (float)unidades[i].y;
            int n = fw_space_query_radius(espacio, x, y, CERCA);
            for (int k = 0; k < n; k++) {
                int j = fw_space_result(k);
                if (j != i)
                    apartar(i, j);
            }
        }
    }
}

/* Un pixel hacia el centro de la proxima casilla del camino */
static void seguir_camino(Unidad *u)
{
    if (u->camino == 0 || !fw_job_done(u->camino))
        return;
    if (u->paso >= fw_job_path_length(u->camino)) {
        fw_job_free(u->camino);
        u->camino = 0;
        return;
    }
    int x = fw_job_path_col(u->camino, u->paso) * CASILLA + 2;
    int y = ARRIBA + fw_job_path_row(u->camino, u->paso) * CASILLA + 2;
    u->x += signo(x - u->x);
    u->y += signo(y - u->y);
    if (u->x == x && u->y == y)
        u->paso++;
}

static void mover(void)
{
    for (int i = 0; i < cantidad; i++) {
        Unidad *u = &unidades[i];
        int nx = u->x + signo(empuje_x[i]);
        int ny = u->y + signo(empuje_y[i]);
        if (libre(nx, u->y))
            u->x = nx;
        if (libre(u->x, ny))
            u->y = ny;
        seguir_camino(u);
        fw_space_set(espacio, i, (float)u->x, (float)u->y, 0);
    }
}

static void mandar_a(int col, int fila)
{
    if (col < 0 || fila < 0 || col >= COLUMNAS || fila >= FILAS)
        return;
    if (fw_grid_get(mapa, col, fila) != '.')
        return;
    destino_col = col;
    destino_fila = fila;
    for (int i = 0; i < cantidad; i++) {
        Unidad *u = &unidades[i];
        if (u->camino != 0)
            fw_job_free(u->camino);
        u->camino = fw_path_request(mapa, columna_de(u->x), fila_de(u->y), col, fila, ".", true);
        u->paso = 0;
    }
}

static void dibujar(void)
{
    fw_grid_draw(mapa);
    if (destino_col >= 0) {
        float x = (float)(destino_col * CASILLA);
        float y = (float)(ARRIBA + destino_fila * CASILLA);
        fw_draw_rect(x - 3, y - 3, CASILLA + 6, CASILLA + 6, fw_rgb(250, 90, 60));
    }
    for (int i = 0; i < cantidad; i++) {
        FwColor color = fw_rgb(200, 200, 210);
        if (unidades[i].camino != 0)
            color = fw_rgb(250, 210, 90);
        fw_fill_rect((float)unidades[i].x - 1, (float)unidades[i].y - 1, 2, 2, color);
    }
}

static void escribir_estado(void)
{
    char tiempo[32] = "--";
    if (!fw_replay_is_active())
        snprintf(tiempo, sizeof tiempo, "%.2f ms", fw_profile_ms("vecinos"));
    const char *modo = fuerza_bruta ? "fuerza bruta" : "grilla";
    char linea[128];
    snprintf(linea, sizeof linea, "%d unidades   vecinos: %s %s   (B)", cantidad, modo, tiempo);
    fw_draw_debug_text(linea, 4, 2, FW_WHITE);
    snprintf(linea, sizeof linea, "caminos por hacer: %d   hilos: %d (H)   clic: ir",
             fw_jobs_pending(), fw_jobs_threads());
    fw_draw_debug_text(linea, 4, 12, FW_WHITE);
}

int main(void)
{
    if (!fw_init("77 - Multitud", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    armar_mapa();
    espacio = fw_space_create(8);
    for (int i = 0; i < cantidad; i++)
        fw_space_set(espacio, i, (float)unidades[i].x, (float)unidades[i].y, 0);

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_B))
            fuerza_bruta = !fuerza_bruta;
        if (fw_was_key_pressed(FW_KEY_H)) {
            con_hilos = !con_hilos;
            fw_jobs_set_threads(con_hilos ? -1 : 0);
        }
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT))
            mandar_a(columna_de((int)fw_mouse_x()), fila_de((int)fw_mouse_y()));

        fw_profile_begin("vecinos");
        calcular_empujes();
        fw_profile_end();
        mover();

        fw_clear(fw_rgb(12, 14, 12));
        dibujar();
        escribir_estado();
    }

    fw_shutdown();
    return 0;
}
