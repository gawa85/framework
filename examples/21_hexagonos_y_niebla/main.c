/*
 * Ejemplo 21 - Mapa hexagonal y niebla de guerra (estilo Civilization)
 *  - El mapa es texto (assets/mapa.txt) dibujado con casillas HEXAGONALES:
 *    '.' pradera, 'T' bosque, '^' montana, '~' agua, 'E' campamento enemigo.
 *  - Click en un explorador para elegirlo (o Tab) y click en un hexagono:
 *    va por el camino mas corto (A* en 6 direcciones); se ve el recorrido
 *    antes de hacer click.
 *  - NIEBLA: lo que nunca se vio esta negro, lo explorado se ve oscuro y
 *    los campamentos solo aparecen cuando un explorador los ve. Bosques y
 *    montanas tapan la vista.
 *  - Flechas: mover la camara. F: ver todo (sin niebla). F1: depuracion.
 * Novedades: fw_grid_set_shape(FW_GRID_HEX), fw_grid_mouse_col/row,
 * fw_grid_cell_x/y, fw_grid_draw_cell, fw_fog_* (niebla de guerra).
 */
#include <fw/fw.h>
#include <stdio.h>

#define PISABLE "._T@&E"
#define VISTA 3
#define MAX_PASOS 256

typedef struct {
    int col, fila, ant_col, ant_fila;     /* casilla actual y la anterior (para suavizar) */
    float t;                              /* 0..1 entre la anterior y la actual */
    int pc[MAX_PASOS], pf[MAX_PASOS], pasos, actual;
    FwColor color;
} Explorador;

static FwGrid mapa;

static void ir_a(Explorador *e, int c, int f)
{
    int n = fw_grid_find_path(mapa, e->col, e->fila, c, f, PISABLE, FW_FALSE);
    if (n > MAX_PASOS) n = MAX_PASOS;
    for (int i = 0; i < n; i++) { e->pc[i] = fw_path_col(i); e->pf[i] = fw_path_row(i); }
    e->pasos = n;
    e->actual = 0;
}

static void avanzar(Explorador *e, float dt)
{
    e->t += dt * 6;                       /* 6 casillas por segundo */
    if (e->t < 1) return;
    e->t = 1;
    if (e->actual >= e->pasos) return;
    e->ant_col = e->col; e->ant_fila = e->fila;
    e->col = e->pc[e->actual]; e->fila = e->pf[e->actual];
    e->actual++;
    e->t = 0;
}

static float pos_x(const Explorador *e) { return fw_lerp(fw_grid_cell_x(mapa, e->ant_col, e->ant_fila), fw_grid_cell_x(mapa, e->col, e->fila), e->t); }
static float pos_y(const Explorador *e) { return fw_lerp(fw_grid_cell_y(mapa, e->ant_col, e->ant_fila), fw_grid_cell_y(mapa, e->col, e->fila), e->t); }

static FwColor color_terreno(int v)
{
    switch (v) {
    case '~': return fw_rgb(50, 90, 170);
    case '^': return fw_rgb(120, 110, 100);
    case 'T': return fw_rgb(60, 120, 60);
    default:  return fw_rgb(110, 160, 80);
    }
}

int main(void)
{
    if (!fw_init("21 - Hexagonos y niebla", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(10, 10, 16));

    mapa = fw_grid_load("assets/mapa.txt");
    if (!mapa) { printf("Falta el mapa: %s\n", fw_last_error()); fw_shutdown(); return 1; }
    fw_grid_set_shape(mapa, FW_GRID_HEX);
    fw_grid_set_cell_size(mapa, 28, 32);
    int cols = fw_grid_cols(mapa), filas = fw_grid_rows(mapa);
    float ancho = (cols + 0.5f) * 28, alto = filas * 24 + 8;

    FwFog niebla = fw_fog_create(mapa);
    fw_fog_set_blockers(niebla, "T^");    /* bosques y montanas tapan lo que hay detras */

    Explorador ex[2] = {
        { .col = fw_grid_find_col(mapa, "@"), .fila = fw_grid_find_row(mapa, "@"), .t = 1, .color = fw_rgb(240, 220, 90) },
        { .col = fw_grid_find_col(mapa, "&"), .fila = fw_grid_find_row(mapa, "&"), .t = 1, .color = fw_rgb(90, 220, 240) },
    };
    for (int i = 0; i < 2; i++) { ex[i].ant_col = ex[i].col; ex[i].ant_fila = ex[i].fila; }
    int elegido = 0, total_campos = 0, vistos = 0;
    bool visto[64][64] = { { false } }, ver_todo = false;
    for (int f = 0; f < filas; f++)
        for (int c = 0; c < cols; c++) total_campos += fw_grid_get(mapa, c, f) == 'E';
    float cam_x = 240, cam_y = 135;
    char texto[128];

    while (fw_frame()) {
        float dt = fw_delta(), vel = 250 * dt;
        if (fw_is_key_down(FW_KEY_LEFT))  cam_x -= vel;
        if (fw_is_key_down(FW_KEY_RIGHT)) cam_x += vel;
        if (fw_is_key_down(FW_KEY_UP))    cam_y -= vel;
        if (fw_is_key_down(FW_KEY_DOWN))  cam_y += vel;
        cam_x = fw_clamp(cam_x, 240, ancho - 240);
        cam_y = fw_clamp(cam_y, 135, alto - 135);
        fw_camera_set(cam_x, cam_y, 1, 0);
        if (fw_was_key_pressed(FW_KEY_TAB)) elegido = 1 - elegido;
        if (fw_was_key_pressed(FW_KEY_F)) ver_todo = !ver_todo;

        int mc = fw_grid_mouse_col(mapa), mf = fw_grid_mouse_row(mapa);
        bool en_mapa = fw_grid_inside(mapa, mc, mf);
        if (en_mapa && fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
            int otro = -1;
            for (int i = 0; i < 2; i++) if (ex[i].col == mc && ex[i].fila == mf) otro = i;
            if (otro >= 0) elegido = otro;
            else ir_a(&ex[elegido], mc, mf);
        }
        for (int i = 0; i < 2; i++) avanzar(&ex[i], dt);

        /* Niebla: lo de antes queda explorado, y cada explorador ve a su alrededor */
        fw_fog_begin(niebla);
        for (int i = 0; i < 2; i++) fw_fog_reveal(niebla, ex[i].col, ex[i].fila, VISTA);

        /* Terreno */
        for (int f = 0; f < filas; f++) {
            for (int c = 0; c < cols; c++) {
                int estado = fw_fog_state(niebla, c, f), v = fw_grid_get(mapa, c, f);
                if (estado == FW_FOG_HIDDEN && !ver_todo) continue;      /* lo tapa la niebla */
                float x = fw_grid_cell_x(mapa, c, f), y = fw_grid_cell_y(mapa, c, f);
                fw_grid_draw_cell(mapa, c, f, color_terreno(v), FW_TRUE);
                fw_grid_draw_cell(mapa, c, f, fw_rgba(0, 0, 0, 60), FW_FALSE);
                if (v == '^') fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150));
                if (v == 'T') { fw_fill_circle(x - 5, y + 1, 5, fw_rgb(30, 80, 40)); fw_fill_circle(x + 4, y - 3, 6, fw_rgb(40, 95, 45)); }
                if (v == 'E' && (estado == FW_FOG_VISIBLE || ver_todo)) {    /* lo que pasa: solo si se ve ahora */
                    fw_fill_triangle(x - 8, y + 7, x, y - 8, x + 8, y + 7, fw_rgb(200, 60, 50));
                    if (!visto[f][c]) { visto[f][c] = true; vistos++; }
                }
            }
        }

        /* Recorrido posible hasta el mouse */
        if (en_mapa) {
            int n = fw_grid_find_path(mapa, ex[elegido].col, ex[elegido].fila, mc, mf, PISABLE, FW_FALSE);
            for (int i = 0; i < n; i++)
                fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), fw_rgba(255, 255, 255, 70), FW_TRUE);
            fw_grid_draw_cell(mapa, mc, mf, n ? FW_WHITE : FW_RED, FW_FALSE);
        }

        for (int i = 0; i < 2; i++) {
            float x = pos_x(&ex[i]), y = pos_y(&ex[i]);
            if (i == elegido) fw_draw_circle(x, y, 9, FW_WHITE);
            fw_fill_circle(x, y, 6, ex[i].color);
        }
        if (!ver_todo) fw_fog_draw(niebla);

        fw_camera_reset();
        int celdas = cols * filas;
        snprintf(texto, sizeof texto, "Explorado %d%%   Campamentos %d/%d",
                 (celdas - fw_fog_count(niebla, FW_FOG_HIDDEN)) * 100 / celdas, vistos, total_campos);
        fw_draw_debug_text(texto, 4, 4, FW_WHITE);
        fw_draw_debug_text("Click: elegir/mover  Tab  Flechas  F: ver todo", 4, 260, fw_rgb(200, 200, 210));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
