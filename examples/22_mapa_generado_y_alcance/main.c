/*
 * Ejemplo 22 - Mapa generado, costos de terreno, alcance y minimapa (por turnos)
 *  - El mapa hexagonal se GENERA con una semilla (fw_grid_generate): agua,
 *    pradera, bosque, colinas y montanas. N: otro mapa. C: cuevas.
 *  - El explorador tiene 4 puntos por ronda. Pradera cuesta 1, bosque y
 *    colina 2; agua y montana no se pisan. Se pintan los hexagonos a los que
 *    llega (fw_grid_reach) y el camino mas barato hasta el mouse con su costo.
 *  - Desde una colina ve mas lejos. Espacio: nueva ronda.
 *  - Minimapa abajo a la derecha (con niebla): click o arrastrar para mirar.
 *  - Flechas: mover la camara. F1: depuracion.
 * Novedades: fw_grid_generate, fw_grid_cave, fw_grid_set_cost, fw_grid_reach,
 * fw_reach_*, fw_path_cost, fw_grid_set_color, fw_grid_draw, fw_minimap_*.
 */
#include <fw/fw.h>
#include <stdio.h>

#define PISABLE ".Th"
#define PUNTOS 4
#define MAX_PASOS 64

static FwGrid mapa;
static FwFog niebla;
static int col, fila, pc[MAX_PASOS], pf[MAX_PASOS], pasos, actual;
static float puntos, cam_x, cam_y;

static void preparar(void)
{
    /* el explorador arranca en la pradera mas cercana al centro */
    int mejor = 1 << 30, cols = fw_grid_cols(mapa), filas = fw_grid_rows(mapa);
    for (int f = 0; f < filas; f++)
        for (int c = 0; c < cols; c++) {
            int d = fw_grid_distance(mapa, c, f, cols / 2, filas / 2);
            if (fw_grid_is(mapa, c, f, ".") && d < mejor) { mejor = d; col = c; fila = f; }
        }
    pasos = actual = 0;
    puntos = PUNTOS;
    fw_fog_reset(niebla);
    cam_x = fw_grid_cell_x(mapa, col, fila);
    cam_y = fw_grid_cell_y(mapa, col, fila);
}

int main(void)
{
    if (!fw_init("22 - Mapa generado y alcance", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(0, 0, 0));

    mapa = fw_grid_create(60, 40, '.');
    fw_grid_set_shape(mapa, FW_GRID_HEX);
    fw_grid_set_cell_size(mapa, 28, 32);
    fw_grid_set_cost(mapa, "Th", 2);                       /* bosque y colina cuestan 2 */
    fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 170));
    fw_grid_set_color(mapa, ".", fw_rgb(110, 160, 80));
    fw_grid_set_color(mapa, "T", fw_rgb(60, 120, 60));
    fw_grid_set_color(mapa, "h", fw_rgb(150, 150, 90));
    fw_grid_set_color(mapa, "^", fw_rgb(120, 110, 100));
    niebla = fw_fog_create(mapa);
    fw_fog_set_blockers(niebla, "T^");
    uint32_t semilla = 7;
    int ronda = 1;
    fw_grid_generate(mapa, semilla, 0.09f, "~~~~....TThh^");
    preparar();
    float mundo_w = fw_grid_world_width(mapa), mundo_h = fw_grid_world_height(mapa);
    char texto[128];

    while (fw_frame()) {
        float dt = fw_delta(), vel = 300 * dt;
        if (fw_was_key_pressed(FW_KEY_N)) { fw_grid_generate(mapa, ++semilla, 0.09f, "~~~~....TThh^"); preparar(); ronda = 1; }
        if (fw_was_key_pressed(FW_KEY_C)) { fw_grid_cave(mapa, ++semilla, 0.45f, "^", ".", 5); preparar(); ronda = 1; }
        if (fw_was_key_pressed(FW_KEY_SPACE)) { puntos = PUNTOS; ronda++; }
        if (fw_is_key_down(FW_KEY_LEFT))  cam_x -= vel;
        if (fw_is_key_down(FW_KEY_RIGHT)) cam_x += vel;
        if (fw_is_key_down(FW_KEY_UP))    cam_y -= vel;
        if (fw_is_key_down(FW_KEY_DOWN))  cam_y += vel;
        if (fw_minimap_is_hovered() && fw_is_mouse_down(FW_MOUSE_LEFT)) { cam_x = fw_minimap_mouse_x(); cam_y = fw_minimap_mouse_y(); }
        cam_x = fw_clamp(cam_x, 240, mundo_w - 240);
        cam_y = fw_clamp(cam_y, 135, mundo_h - 135);
        fw_camera_set(cam_x, cam_y, 1, 0);

        /* Caminar paso a paso; cada paso gasta el costo de la casilla */
        static float espera = 0;
        espera -= dt;
        if (actual < pasos && espera <= 0) {
            col = pc[actual]; fila = pf[actual]; actual++;
            puntos -= (float)fw_grid_cost(mapa, col, fila);
            espera = 0.15f;
        }
        bool quieto = actual >= pasos;

        /* Niebla: desde una colina se ve mas lejos */
        fw_fog_begin(niebla);
        fw_fog_reveal(niebla, col, fila, fw_grid_is(mapa, col, fila, "h") ? 5 : 3);

        /* A donde llega con los puntos que le quedan */
        int alcance = quieto ? fw_grid_reach(mapa, col, fila, puntos, PISABLE, FW_FALSE) : 0;
        int mc = fw_grid_mouse_col(mapa), mf = fw_grid_mouse_row(mapa);
        if (quieto && !fw_minimap_is_hovered() && fw_was_mouse_pressed(FW_MOUSE_LEFT) && fw_reach_contains(mc, mf)) {
            int n = fw_grid_find_path(mapa, col, fila, mc, mf, PISABLE, FW_FALSE);
            if (n > MAX_PASOS) n = MAX_PASOS;
            for (int i = 0; i < n; i++) { pc[i] = fw_path_col(i); pf[i] = fw_path_row(i); }
            pasos = n; actual = 0;
        }

        /* Dibujo: terreno (una tanda por color), detalles solo en lo que se ve */
        fw_grid_draw(mapa);
        float x0 = cam_x - 260, y0 = cam_y - 150;
        int c0 = fw_grid_col_at(mapa, x0, y0), f0 = fw_grid_row_at(mapa, x0, y0);
        int c1 = fw_grid_col_at(mapa, x0 + 520, y0 + 300), f1 = fw_grid_row_at(mapa, x0 + 520, y0 + 300);
        for (int f = f0; f <= f1; f++)
            for (int c = c0; c <= c1; c++) {
                int v = fw_grid_get(mapa, c, f);
                float x = fw_grid_cell_x(mapa, c, f), y = fw_grid_cell_y(mapa, c, f);
                if (v == '^') fw_fill_triangle(x - 9, y + 7, x, y - 9, x + 9, y + 7, fw_rgb(170, 160, 150));
                else if (v == 'T') fw_fill_circle(x, y - 1, 6, fw_rgb(35, 85, 40));
                else if (v == 'h') fw_fill_circle(x, y + 6, 8, fw_rgb(170, 170, 105));
            }
        for (int i = 0; i < alcance; i++)
            fw_grid_draw_cell(mapa, fw_reach_col(i), fw_reach_row(i), fw_rgba(255, 255, 255, 45), FW_TRUE);
        float costo = -1;
        if (quieto && fw_reach_contains(mc, mf) && !fw_minimap_is_hovered()) {
            int n = fw_grid_find_path(mapa, col, fila, mc, mf, PISABLE, FW_FALSE);
            for (int i = 0; i < n; i++) fw_grid_draw_cell(mapa, fw_path_col(i), fw_path_row(i), fw_rgb(255, 230, 120), FW_FALSE);
            costo = fw_path_cost();
        }
        float ux = fw_grid_cell_x(mapa, col, fila), uy = fw_grid_cell_y(mapa, col, fila);
        fw_fill_circle(ux, uy, 7, fw_rgb(240, 220, 90));
        fw_draw_circle(ux, uy, 8, fw_rgb(60, 40, 0));
        fw_fog_draw(niebla);

        fw_camera_reset();
        fw_minimap_draw(mapa, niebla, 354, 194, 120, 70);
        snprintf(texto, sizeof texto, "Ronda %d   Puntos %.0f/%d   Semilla %u", ronda, puntos, PUNTOS, (unsigned)semilla);
        fw_draw_debug_text(texto, 4, 4, FW_WHITE);
        if (costo >= 0) {
            snprintf(texto, sizeof texto, "Ir ahi cuesta %.0f", costo);
            fw_draw_debug_text(texto, 4, 16, fw_rgb(255, 230, 120));
        }
        fw_draw_debug_text("Click: mover  Espacio: ronda  N/C: mapa", 4, 260, fw_rgb(220, 220, 230));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
