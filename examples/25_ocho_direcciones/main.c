/*
 * Ejemplo 25 - Animaciones en 8 direcciones (estilo rol de accion)
 *  - assets/heroe.png: una FILA POR DIRECCION (S, SO, O, NO, N, NE, E, SE);
 *    columnas 0..3 caminar y 4..6 atacar (generada con generar_sprites.py).
 *  - assets/esqueleto.png tiene solo 5 filas (S, SO, O, NO, N): el lado
 *    derecho se dibuja ESPEJANDO el izquierdo. Media hoja menos de dibujo.
 *  - Click (o mantener) para caminar hasta ahi; WASD tambien. Click
 *    derecho o Espacio: atacar hacia el mouse. Se tapan bien (fw_sort).
 * Novedades: fw_anim_set_directions, fw_anim_add_directional, fw_anim_face,
 * fw_anim_direction, fw_anim_flip.
 */
#include <fw/fw.h>
#include <stdio.h>
#include <string.h>

#define ESQUELETOS 6
static const char *k_dir[8] = { "E", "SE", "S", "SO", "O", "NO", "N", "NE" };

typedef struct { float x, y, tx, ty, espera; FwAnimator anim; } Esqueleto;

int main(void)
{
    if (!fw_init("25 - Ocho direcciones", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);

    FwTexture hoja_heroe = fw_texture_load("assets/heroe.png");
    FwTexture hoja_esq = fw_texture_load("assets/esqueleto.png");
    if (!hoja_heroe || !hoja_esq) { printf("Faltan imagenes: %s\n", fw_last_error()); fw_shutdown(); return 1; }

    FwAnimator heroe = fw_anim_create(hoja_heroe, 24, 32);
    fw_anim_set_directions(heroe, "S,SO,O,NO,N,NE,E,SE");
    fw_anim_add_directional(heroe, "quieto", 0, 0, 1, 1, FW_TRUE);
    fw_anim_add_directional(heroe, "caminar", 0, 0, 4, 9, FW_TRUE);
    fw_anim_add_directional(heroe, "atacar", 0, 4, 3, 14, FW_FALSE);
    fw_anim_play(heroe, "quieto");

    Esqueleto esq[ESQUELETOS];
    for (int i = 0; i < ESQUELETOS; i++) {
        esq[i].x = esq[i].tx = fw_random_float(60, 580);
        esq[i].y = esq[i].ty = fw_random_float(60, 420);
        esq[i].espera = fw_random_float(0, 2);
        esq[i].anim = fw_anim_create(hoja_esq, 24, 32);
        fw_anim_set_directions(esq[i].anim, "S,SO,O,NO,N");    /* el resto, espejado */
        fw_anim_add_directional(esq[i].anim, "quieto", 0, 0, 1, 1, FW_TRUE);
        fw_anim_add_directional(esq[i].anim, "caminar", 0, 0, 4, 6, FW_TRUE);
    }

    /* Piso a cuadros con una grilla de colores */
    FwGrid piso = fw_grid_create(40, 30, '.');
    fw_grid_set_cell_size(piso, 16, 16);
    for (int f = 0; f < 30; f++) for (int c = 0; c < 40; c++) if ((c + f) % 2) fw_grid_set(piso, c, f, ',');
    fw_grid_set_color(piso, ".", fw_rgb(86, 110, 70));
    fw_grid_set_color(piso, ",", fw_rgb(80, 102, 64));
    fw_camera_set_bounds(0, 0, 640, 480);

    float x = 320, y = 240, tx = x, ty = y;
    char texto[96];

    while (fw_frame()) {
        float dt = fw_delta();
        float mx = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y()), my = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
        bool atacando = !strcmp(fw_anim_current(heroe), "atacar") && !fw_anim_finished(heroe);

        if (!atacando && (fw_was_mouse_pressed(FW_MOUSE_RIGHT) || fw_was_key_pressed(FW_KEY_SPACE))) {
            fw_anim_face(heroe, mx - x, my - y);                  /* atacar hacia el mouse */
            fw_anim_play(heroe, "atacar");
            fw_anim_restart(heroe);
            tx = x; ty = y;
            atacando = true;
        }
        if (!atacando) {
            if (fw_is_mouse_down(FW_MOUSE_LEFT)) { tx = mx; ty = my; }
            float vx = fw_axis_x(), vy = fw_axis_y();
            if (vx != 0 || vy != 0) { tx = x + vx * 20; ty = y + vy * 20; }
            float nx = fw_move_towards_x(x, y, tx, ty, 80 * dt), ny = fw_move_towards_y(x, y, tx, ty, 80 * dt);
            fw_anim_face(heroe, nx - x, ny - y);                  /* mira hacia donde camina */
            fw_anim_play(heroe, (nx != x || ny != y) ? "caminar" : "quieto");
            x = fw_clamp(nx, 12, 628); y = fw_clamp(ny, 30, 476);
        }

        for (int i = 0; i < ESQUELETOS; i++) {
            Esqueleto *e = &esq[i];
            if ((e->espera -= dt) > 0) { fw_anim_play(e->anim, "quieto"); continue; }
            float nx = fw_move_towards_x(e->x, e->y, e->tx, e->ty, 30 * dt), ny = fw_move_towards_y(e->x, e->y, e->tx, e->ty, 30 * dt);
            fw_anim_face(e->anim, nx - e->x, ny - e->y);
            fw_anim_play(e->anim, "caminar");
            e->x = nx; e->y = ny;
            if (nx == e->tx && ny == e->ty) {                     /* llego: descansa y elige otro lugar */
                e->espera = fw_random_float(0.5f, 2.5f);
                e->tx = fw_clamp(e->x + fw_random_float(-120, 120), 20, 620);
                e->ty = fw_clamp(e->y + fw_random_float(-90, 90), 40, 470);
            }
        }

        fw_camera_follow(x, y - 12, 6);
        fw_grid_draw(piso);
        if (fw_is_mouse_down(FW_MOUSE_LEFT)) fw_draw_circle(tx, ty, 4, fw_rgba(255, 255, 255, 120));
        fw_sort_begin();                                          /* los pies mandan */
        for (int i = 0; i < ESQUELETOS; i++) {
            fw_sort_depth(esq[i].y);
            fw_anim_draw(esq[i].anim, esq[i].x - 12, esq[i].y - 29, FW_FLIP_NONE);   /* el espejo lo pone el animador */
        }
        fw_sort_depth(y);
        fw_anim_draw(heroe, x - 12, y - 29, FW_FLIP_NONE);
        fw_sort_end();

        /* Brujula: hacia donde mira el heroe */
        fw_camera_reset();
        fw_fill_circle(290, 150, 22, fw_rgba(0, 0, 0, 120));
        for (int d = 0; d < 8; d++) {
            float a = (float)d * 45;
            fw_draw_line(290, 150, 290 + fw_dir_x(a) * 18, 150 + fw_dir_y(a) * 18,
                         d == fw_anim_direction(heroe) ? fw_rgb(255, 220, 90) : fw_rgba(255, 255, 255, 70));
        }
        snprintf(texto, sizeof texto, "Heroe mira %s", k_dir[fw_anim_direction(heroe)]);
        fw_draw_debug_text(texto, 4, 4, FW_WHITE);
        snprintf(texto, sizeof texto, "Esqueleto: %s%s", k_dir[fw_anim_direction(esq[0].anim)],
                 fw_anim_flip(esq[0].anim) ? " (espejado)" : "");
        fw_draw_debug_text(texto, 4, 14, fw_rgb(230, 225, 200));
        fw_draw_debug_text("Click: ir  Der/Espacio: atacar", 4, 170, fw_rgb(220, 230, 210));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
