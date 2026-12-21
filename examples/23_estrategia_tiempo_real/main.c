/*
 * Ejemplo 23 - Estrategia en tiempo real: seleccion, ordenes, flujo y edificios
 *  - 40 unidades. Click o recuadro: elegir. Shift: sumar. Ctrl+1..9 guarda
 *    el grupo y 1..9 lo vuelve a elegir (fw_select_update).
 *  - Click derecho: van todas al lugar con UN campo de flujo por orden
 *    (fw_flow), rodeando agua y montanas; el bosque las frena.
 *  - B: modo construccion. Un cuartel de 3x3 se puede poner (verde) si todo
 *    es pradera y no hay unidades; al ponerlo, las ordenes se recalculan.
 *  - Camara: mouse en el borde, arrastrar con la rueda apretada, flechas o
 *    click en el minimapa. V: ver las flechas del flujo. F1: depuracion.
 * Novedades: fw_select_*, fw_formation_x/y, fw_flow_*, fw_camera_edge_scroll,
 * fw_camera_drag, fw_grid_area_is, fw_grid_fill_area.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define CASILLA 16
#define PISABLE ".T"
#define UNIDADES 40
#define ORDENES 8
#define LADO 7

static FwGrid mapa;
static FwFlow orden[ORDENES];
static int en_orden[ORDENES];          /* cuantas unidades siguen cada orden */

static bool pisable(float x, float y)
{
    return fw_grid_is(mapa, (int)floorf(x / CASILLA), (int)floorf(y / CASILLA), PISABLE);
}

static void dar_orden(int col, int fila)
{
    int libre = -1;
    for (int i = 0; i < ORDENES && libre < 0; i++) if (en_orden[i] == 0) libre = i;
    if (libre < 0 || !fw_flow_build(orden[libre], col, fila, PISABLE, FW_TRUE)) return;
    for (FwEntity e = fw_entity_next(0, "seleccionada"); e; e = fw_entity_next(e, "seleccionada")) {
        int vieja = (int)fw_entity_get(e, "orden");
        if (vieja > 0) en_orden[vieja - 1]--;
        fw_entity_set(e, "orden", (float)(libre + 1));
        en_orden[libre]++;
    }
}

static void mover(FwEntity e, float dt)
{
    int o = (int)fw_entity_get(e, "orden") - 1;
    float x = fw_entity_x(e), y = fw_entity_y(e), cx = x + LADO / 2.0f, cy = y + LADO / 2.0f;
    if (o >= 0) {
        /* llego: cerca del destino (mas lejos si el grupo es grande) */
        float d = fw_flow_distance(orden[o], cx, cy), llegada = 0.5f + sqrtf((float)en_orden[o]) * 0.45f;
        if (d >= 0 && d <= llegada) { fw_entity_set(e, "orden", 0); en_orden[o]--; o = -1; }
    }
    float nx = x, ny = y;
    if (o >= 0) {
        float vel = 55.0f / (float)fw_grid_cost(mapa, (int)(cx / CASILLA), (int)(cy / CASILLA));
        nx += fw_flow_dir_x(orden[o], cx, cy) * vel * dt;
        ny += fw_flow_dir_y(orden[o], cx, cy) * vel * dt;
    }
    /* separarse de las vecinas */
    int n = fw_entity_query_radius(cx, cy, LADO + 1, "unidad");
    for (int i = 0; i < n; i++) {
        FwEntity v = fw_entity_query_result(i);
        if (v == e) continue;
        float dx = nx - fw_entity_x(v), dy = ny - fw_entity_y(v), dd = sqrtf(dx * dx + dy * dy);
        if (dd < 0.01f) { nx += fw_random_float(-0.5f, 0.5f); continue; }
        float empuje = fminf((LADO + 1 - dd) * 0.3f, 1.5f);
        if (empuje > 0) { nx += dx / dd * empuje; ny += dy / dd * empuje; }
    }
    /* sin meterse en el agua ni en las montanas: probar cada eje */
    if (!pisable(nx + LADO / 2.0f, y + LADO / 2.0f)) nx = x;
    if (!pisable(nx + LADO / 2.0f, ny + LADO / 2.0f)) ny = y;
    fw_entity_set_position(e, nx, ny);
}

int main(void)
{
    if (!fw_init("23 - Estrategia en tiempo real", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);

    mapa = fw_grid_create(80, 50, '.');
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
    fw_grid_generate(mapa, 3, 0.08f, "~~...........TTT^");
    fw_grid_set_cost(mapa, "T", 2);
    fw_grid_set_color(mapa, "~", fw_rgb(50, 90, 170));
    fw_grid_set_color(mapa, ".", fw_rgb(100, 150, 75));
    fw_grid_set_color(mapa, "T", fw_rgb(55, 110, 55));
    fw_grid_set_color(mapa, "^", fw_rgb(120, 110, 100));
    fw_grid_set_color(mapa, "H", fw_rgb(150, 90, 60));
    for (int i = 0; i < ORDENES; i++) orden[i] = fw_flow_create(mapa);
    float mundo_w = fw_grid_world_width(mapa), mundo_h = fw_grid_world_height(mapa);

    /* unidades en pradera, cerca del centro */
    for (int i = 0; i < UNIDADES;) {
        float x = fw_random_float(560, 720), y = fw_random_float(330, 470);
        if (!pisable(x + LADO / 2.0f, y + LADO / 2.0f) || !fw_grid_is(mapa, (int)(x / CASILLA), (int)(y / CASILLA), ".")) continue;
        FwEntity u = fw_entity_create(x, y, LADO, LADO);
        fw_entity_add_tag(u, "unidad");
        i++;
    }
    fw_entity_set_cell_size(32);
    fw_camera_set_bounds(0, 0, mundo_w, mundo_h);
    fw_camera_set(640, 400, 1, 0);
    bool construir = false, flechas = false;
    char texto[128];

    while (fw_frame()) {
        float dt = fw_delta(), vel = 300 * dt;
        /* Camara: borde, rueda apretada, flechas, minimapa */
        fw_camera_edge_scroll(350, 6);
        fw_camera_drag(FW_MOUSE_MIDDLE);
        float camx = fw_camera_x(), camy = fw_camera_y();
        if (fw_is_key_down(FW_KEY_LEFT))  camx -= vel;
        if (fw_is_key_down(FW_KEY_RIGHT)) camx += vel;
        if (fw_is_key_down(FW_KEY_UP))    camy -= vel;
        if (fw_is_key_down(FW_KEY_DOWN))  camy += vel;
        if (fw_minimap_is_hovered() && fw_is_mouse_down(FW_MOUSE_LEFT)) { camx = fw_minimap_mouse_x(); camy = fw_minimap_mouse_y(); }
        fw_camera_set(camx, camy, 1, 0);

        if (fw_was_key_pressed(FW_KEY_B)) construir = !construir;
        if (fw_was_key_pressed(FW_KEY_V)) flechas = !flechas;
        int mc = fw_grid_mouse_col(mapa), mf = fw_grid_mouse_row(mapa);

        /* Construir: cuartel de 3x3 centrado en el mouse */
        int bc = mc - 1, bf = mf - 1;
        bool se_puede = fw_grid_area_is(mapa, bc, bf, 3, 3, ".") &&
                        fw_entity_query_rect((float)bc * CASILLA, (float)bf * CASILLA, 3 * CASILLA, 3 * CASILLA, "unidad") == 0;
        if (construir) {
            if (se_puede && fw_was_mouse_pressed(FW_MOUSE_LEFT) && !fw_minimap_is_hovered()) {
                fw_grid_fill_area(mapa, bc, bf, 3, 3, 'H');
                for (int i = 0; i < ORDENES; i++) if (en_orden[i] > 0) fw_flow_rebuild(orden[i]);
            }
        } else {
            fw_select_update("unidad");
            if (fw_was_mouse_pressed(FW_MOUSE_RIGHT) && fw_select_count() > 0 && fw_grid_is(mapa, mc, mf, PISABLE))
                dar_orden(mc, mf);
        }

        for (FwEntity e = fw_entity_next(0, "unidad"); e; e = fw_entity_next(e, "unidad")) mover(e, dt);

        /* Dibujo */
        fw_grid_draw(mapa);
        FwEntity primera = fw_entity_next(0, "seleccionada");
        if (flechas && primera && fw_entity_get(primera, "orden") > 0)
            fw_flow_draw(orden[(int)fw_entity_get(primera, "orden") - 1], fw_rgba(255, 255, 255, 120));
        for (int i = 0; i < ORDENES; i++) {
            if (en_orden[i] == 0) continue;
            float tx = fw_grid_cell_x(mapa, fw_flow_target_col(orden[i]), fw_flow_target_row(orden[i]));
            float ty = fw_grid_cell_y(mapa, fw_flow_target_col(orden[i]), fw_flow_target_row(orden[i]));
            fw_draw_circle(tx, ty, 5 + 2 * sinf((float)fw_time() * 6), fw_rgb(255, 230, 120));
        }
        for (FwEntity e = fw_entity_next(0, "unidad"); e; e = fw_entity_next(e, "unidad")) {
            float x = fw_entity_x(e), y = fw_entity_y(e);
            fw_fill_rect(x, y, LADO, LADO, fw_rgb(70, 140, 230));
            if (fw_entity_has_tag(e, "seleccionada")) fw_draw_rect(x - 1, y - 1, LADO + 2, LADO + 2, fw_rgb(140, 255, 140));
        }
        if (construir && fw_grid_inside(mapa, mc, mf))
            fw_fill_rect((float)bc * CASILLA, (float)bf * CASILLA, 3 * CASILLA, 3 * CASILLA,
                         se_puede ? fw_rgba(80, 255, 80, 110) : fw_rgba(255, 60, 60, 110));
        fw_select_draw(fw_rgb(140, 255, 140));

        fw_camera_reset();
        fw_minimap_draw(mapa, FW_NONE, 374, 194, 100, 62);
        int activas = 0;
        for (int i = 0; i < ORDENES; i++) activas += en_orden[i] > 0;
        snprintf(texto, sizeof texto, "Elegidas %d/%d   Ordenes %d%s", fw_select_count(), UNIDADES, activas,
                 construir ? "   CONSTRUYENDO" : "");
        fw_draw_debug_text(texto, 4, 4, FW_WHITE);
        fw_draw_debug_text("Izq: elegir  Der: ir  B: construir  V: flujo", 4, 260, fw_rgb(230, 230, 230));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
