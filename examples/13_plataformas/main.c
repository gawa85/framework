/*
 * Ejemplo 13 - Plataformas con un mapa de Tiled
 * El nivel (assets/nivel.tmx) es mucho mas grande que la pantalla: la camara
 * sigue al heroe y el mapa "corre", sin salirse de los bordes. Se puede
 * abrir y editar con Tiled (https://www.mapeditor.org).
 * Capas: "fondo" (decoracion), "suelo" (solido), "plataformas" (se suben
 * desde abajo); objetos: "inicio", monedas (tipo "moneda") y "meta".
 * Controles: flechas/WASD o stick, Espacio/Arriba para saltar,
 * Abajo + Espacio para bajar de una plataforma, R para reiniciar.
 * Novedades: fw_tilemap_* (Tiled), fw_body_* (gravedad, choques, plataformas),
 * fw_camera_set_bounds, fondo con paralaje y fw_tween para el cartel final.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MAX_MONEDAS 64

int main(void)
{
    if (!fw_init("13 - Plataformas", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(120, 180, 230));

    FwTilemap mapa  = fw_tilemap_load("assets/nivel.tmx");
    FwTexture heroe = fw_texture_load("assets/heroe.png");     /* 4 cuadros 16x24 */
    FwTexture moneda = fw_texture_load("assets/moneda.png");
    if (!mapa || !heroe || !moneda) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    int suelo = fw_tilemap_layer_find(mapa, "suelo");
    int plataformas = fw_tilemap_layer_find(mapa, "plataformas");
    float ancho = (float)fw_tilemap_width(mapa), alto = (float)fw_tilemap_height(mapa);

    /* Objetos del mapa */
    int ini = fw_tilemap_object_find(mapa, "inicio"), meta = fw_tilemap_object_find(mapa, "meta");
    float mon_x[MAX_MONEDAS], mon_y[MAX_MONEDAS];
    int   juntada[MAX_MONEDAS], total = 0;
    for (int i = 0; i < fw_tilemap_object_count(mapa) && total < MAX_MONEDAS; i++)
        if (strcmp(fw_tilemap_object_type(mapa, i), "moneda") == 0) {
            mon_x[total] = fw_tilemap_object_x(mapa, i);
            mon_y[total] = fw_tilemap_object_y(mapa, i);
            total++;
        }

    /* El heroe es un cuerpo de 10x20 que choca con "suelo" y "plataformas" */
    FwBody yo = fw_body_create(0, 0, 10, 20);
    fw_body_set_gravity(yo, 900, 400);
    fw_body_set_tilemap(yo, mapa, suelo, plataformas);

    FwEmitter brillos = fw_emitter_create(FW_PARTICLES_SPARKLE);
    FwTween cartel = fw_tween_create(-40, 70, 0.9f, FW_EASE_OUT_BOUNCE, FW_TWEEN_ONCE);

    fw_camera_set_bounds(0, 0, ancho, alto);     /* la camara no muestra fuera del mapa */
    int juntadas = 0, gano = 0, flip = FW_FLIP_NONE;
    int reiniciar = 1;
    char hud[48];

    while (fw_frame()) {
        if (reiniciar || fw_was_key_pressed(FW_KEY_R)) {
            reiniciar = 0;
            fw_body_set_position(yo, fw_tilemap_object_x(mapa, ini), fw_tilemap_object_y(mapa, ini));
            fw_body_set_velocity(yo, 0, 0);
            for (int i = 0; i < total; i++) juntada[i] = 0;
            juntadas = 0; gano = 0;
            fw_camera_set(fw_body_x(yo), fw_body_y(yo), 1, 0);
        }

        /* --- Control: fw se encarga de la gravedad y los choques --- */
        float ax = gano ? 0 : fw_axis_x();
        fw_body_set_velocity_x(yo, ax * 110);
        if (ax < 0) flip = FW_FLIP_H;
        if (ax > 0) flip = FW_FLIP_NONE;
        int saltar = fw_was_key_pressed(FW_KEY_SPACE) || fw_was_key_pressed(FW_KEY_UP) ||
                     fw_was_key_pressed(FW_KEY_W) || fw_was_pad_pressed(0, FW_PAD_A);
        if (saltar && fw_body_on_floor(yo) && !gano) {
            if (fw_axis_y() > 0.5f) fw_body_drop_through(yo);           /* abajo + saltar: bajar */
            else fw_body_set_velocity_y(yo, -330);
        }
        float x = fw_body_x(yo), y = fw_body_y(yo);
        if (y > alto) reiniciar = 1;                                      /* se cayo en un pozo */

        /* --- Monedas y meta --- */
        for (int i = 0; i < total; i++)
            if (!juntada[i] && fw_rects_overlap(x, y, 10, 20, mon_x[i] + 2, mon_y[i] + 2, 12, 12)) {
                juntada[i] = 1;
                juntadas++;
                fw_emitter_set_position(brillos, mon_x[i] + 8, mon_y[i] + 8);
                fw_emitter_burst(brillos, 25);
            }
        if (!gano && fw_rects_overlap(x, y, 10, 20, fw_tilemap_object_x(mapa, meta), fw_tilemap_object_y(mapa, meta),
                                      fw_tilemap_object_w(mapa, meta), fw_tilemap_object_h(mapa, meta))) {
            gano = 1;
            fw_tween_restart(cartel);
        }

        /* --- Camara: sigue al heroe; los limites los pone fw --- */
        fw_camera_follow(x + 5, y + 10, 8);

        /* --- Fondo con paralaje: colinas que se mueven mas lento que el mapa --- */
        float cam_x = fw_camera_x(), cam_y = fw_camera_y();
        fw_camera_reset();
        for (int capa = 0; capa < 2; capa++) {
            float vel = capa == 0 ? 0.2f : 0.45f;                         /* lejos = mas lento */
            FwColor color = capa == 0 ? fw_rgb(150, 190, 220) : fw_rgb(110, 170, 120);
            float base = 150 + capa * 20 - (cam_y - alto / 2) * vel * 0.3f;
            float desplaz = fmodf(cam_x * vel, 120.0f);
            for (int i = -1; i < 5; i++)
                fw_fill_circle(i * 120.0f - desplaz + capa * 50, base, 70 - capa * 20, color);
        }
        fw_camera_set(cam_x, cam_y, 1, 0);                                /* volver a la camara del mundo */

        /* --- Mundo --- */
        fw_tilemap_draw(mapa);                                            /* solo dibuja lo visible */
        for (int i = 0; i < total; i++)
            if (!juntada[i])
                fw_draw_texture(moneda, mon_x[i], mon_y[i] + sinf((float)fw_time() * 4 + (float)i) * 2);
        int cuadro = !fw_body_on_floor(yo) ? 1 : (ax != 0 ? (int)(fw_time() * 10) % 4 : 0);
        fw_draw_frame(heroe, 16, 24, cuadro, x - 3, y - 4, flip);
        fw_emitter_draw(brillos);

        /* --- HUD --- */
        fw_camera_reset();
        snprintf(hud, sizeof hud, "Monedas: %d/%d", juntadas, total);
        fw_fill_rect(0, 0, 320, 14, fw_rgba(0, 0, 0, 120));
        fw_draw_debug_text(hud, 4, 3, FW_WHITE);
        if (gano) {
            float cy = fw_tween_value(cartel);
            fw_fill_rect(60, cy, 200, 34, fw_rgba(0, 0, 0, 170));
            fw_draw_debug_text("LLEGASTE A LA META!", 84, cy + 8, FW_YELLOW);
            fw_draw_debug_text("R: jugar de nuevo", 92, cy + 20, FW_WHITE);
        }
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
