/*
 * Ejemplo 24 - Luces y sombras (mazmorra estilo rol de accion)
 *  - Cueva generada (fw_grid_cave). Esta oscuro: solo se ve lo iluminado.
 *  - Tu antorcha titila (ruido) y la linterna apunta al mouse (luz en cono).
 *    Las paredes se iluminan de frente y tiran sombra detras.
 *  - Braseros de colores por el mapa. Fantasmas que te persiguen SOLO si
 *    estas iluminado (fw_light_level): apaga la linterna para esconderte.
 *  - WASD: moverse. F: linterna. L: luces si/no. Q: sombras si/no. F1.
 * Novedades: fw_light_set_ambient, fw_light_add, fw_light_add_cone,
 * fw_light_add_occluder_grid, fw_light_draw, fw_light_level, fw_noise.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define CASILLA 16
#define BRASEROS 10
#define FANTASMAS 6

static FwGrid mapa;

static bool libre(float x, float y)
{
    return fw_grid_is(mapa, (int)floorf(x / CASILLA), (int)floorf(y / CASILLA), ".");
}

static void lugar_libre(float *x, float *y)
{
    do { *x = fw_random_float(0, 60 * CASILLA); *y = fw_random_float(0, 40 * CASILLA); } while (!libre(*x, *y));
    *x = (floorf(*x / CASILLA) + 0.5f) * CASILLA;
    *y = (floorf(*y / CASILLA) + 0.5f) * CASILLA;
}

int main(void)
{
    if (!fw_init("24 - Luces y sombras", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(0, 0, 0));

    mapa = fw_grid_create(60, 40, '#');
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
    fw_grid_cave(mapa, 11, 0.44f, "#", ".", 5);
    fw_grid_set_color(mapa, "#", fw_rgb(95, 85, 80));
    fw_grid_set_color(mapa, ".", fw_rgb(150, 135, 110));
    fw_random_seed(5);

    float px, py, bx[BRASEROS], by[BRASEROS], fx[FANTASMAS], fy[FANTASMAS];
    FwColor bc[BRASEROS];
    lugar_libre(&px, &py);
    for (int i = 0; i < BRASEROS; i++) {
        lugar_libre(&bx[i], &by[i]);
        bc[i] = fw_hsv(fw_random_float(0, 360), 0.6f, 1, 1);
    }
    for (int i = 0; i < FANTASMAS; i++) lugar_libre(&fx[i], &fy[i]);
    fw_camera_set_bounds(0, 0, 60 * CASILLA, 40 * CASILLA);
    fw_light_set_ambient(fw_rgb(18, 18, 32));
    bool linterna = true, luces = true, sombras = true;
    char texto[96];

    while (fw_frame()) {
        float dt = fw_delta(), t = (float)fw_time();
        if (fw_was_key_pressed(FW_KEY_F)) linterna = !linterna;
        if (fw_was_key_pressed(FW_KEY_L)) { luces = !luces; fw_light_set_ambient(luces ? fw_rgb(18, 18, 32) : FW_WHITE); }
        if (fw_was_key_pressed(FW_KEY_Q)) { sombras = !sombras; fw_light_set_shadows(sombras); }

        /* Moverse sin atravesar paredes (cada eje por separado) */
        float vx = fw_axis_x() * 70 * dt, vy = fw_axis_y() * 70 * dt;
        if (libre(px + vx, py)) px += vx;
        if (libre(px, py + vy)) py += vy;
        fw_camera_follow(px, py, 8);
        float mx = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y()), my = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
        float apunta = fw_angle_to(px, py, mx, my);

        /* Luces de este frame (y lo que tapa) */
        fw_light_add_occluder_grid(mapa, "#");
        float titila = 0.85f + 0.3f * fw_noise(t * 4, 0);
        fw_light_add(px, py, 90 * titila, fw_rgba(255, 190, 120, 230));
        if (linterna) fw_light_add_cone(px, py, 230, fw_rgba(255, 255, 230, 255), apunta, 22);
        for (int i = 0; i < BRASEROS; i++) fw_light_add(bx[i], by[i], 70 + 6 * fw_noise(t * 3, (float)i), bc[i]);

        /* Fantasmas: te persiguen si te ven iluminado */
        float luz = fw_light_level(px, py);
        for (int i = 0; i < FANTASMAS; i++) {
            bool te_ve = luz > 0.35f && fw_distance(fx[i], fy[i], px, py) < 220;
            float a = te_ve ? fw_angle_to(fx[i], fy[i], px, py) : fw_noise(t * 0.3f, (float)i * 10) * 720;
            float v = (te_ve ? 38 : 15) * dt, nx = fx[i] + fw_dir_x(a) * v, ny = fy[i] + fw_dir_y(a) * v;
            if (libre(nx, ny)) { fx[i] = nx; fy[i] = ny; }
        }

        /* Dibujo del mundo */
        fw_grid_draw(mapa);
        for (int i = 0; i < BRASEROS; i++) {
            fw_fill_circle(bx[i], by[i], 4, fw_rgb(60, 50, 40));
            fw_fill_circle(bx[i], by[i] - 2, 2.5f + fw_noise(t * 8, (float)i), bc[i]);
        }
        for (int i = 0; i < FANTASMAS; i++) {
            bool cerca = luz > 0.35f && fw_distance(fx[i], fy[i], px, py) < 220;
            fw_fill_circle(fx[i], fy[i], 6, cerca ? fw_rgb(255, 120, 120) : fw_rgb(200, 220, 255));
            fw_fill_rect(fx[i] - 6, fy[i], 12, 6, cerca ? fw_rgb(255, 120, 120) : fw_rgb(200, 220, 255));
        }
        fw_fill_circle(px, py, 5, fw_rgb(240, 210, 80));
        fw_light_draw();                                  /* oscurece todo lo dibujado */

        /* Interfaz: sin oscurecer */
        fw_camera_reset();
        snprintf(texto, sizeof texto, "Luz sobre vos %3.0f%%", luz * 100);
        fw_draw_debug_text(texto, 4, 4, FW_WHITE);
        fw_fill_rect(150, 5, 80 * luz, 6, luz > 0.35f ? fw_rgb(255, 120, 90) : fw_rgb(120, 200, 120));
        fw_draw_rect(150, 5, 80, 6, FW_WHITE);
        fw_draw_debug_text("WASD  F: linterna  L: luces  Q: sombras", 4, 260, fw_rgb(200, 200, 210));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
