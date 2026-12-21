/*
 * Ejemplo 14 - Mapa isometrico de Tiled
 * Un mapa isometrico de 40x40 casillas (assets/mapa.tmx, editable con Tiled)
 * mucho mas grande que la pantalla: la camara sigue al heroe y el mapa corre.
 * fw dibuja solo lo que se ve y ordena los arboles/ruinas del mapa con el
 * heroe (pasa por detras de un arbol y queda tapado).
 * Click: caminar hasta ahi esquivando arboles, ruinas y agua (A*).
 * Rueda: zoom.
 * Novedades: fw_tilemap_load con mapas isometricos, fw_tilemap_draw (1a capa
 * piso, el resto ordenado), fw_tilemap_layer_to_grid, fw_tilemap_object_col/row,
 * fw_camera_set_bounds con el rombo del mapa.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define AGUA 3                  /* numero del tile de agua en el tileset */
#define MAX_PASOS 512

int main(void)
{
    if (!fw_init("14 - Isometrico con Tiled", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(24, 26, 40));

    FwTilemap mapa = fw_tilemap_load("assets/mapa.tmx");     /* tambien configura fw_iso */
    FwTexture heroe = fw_texture_load("assets/heroe.png");   /* 4 cuadros 16x24 */
    if (!mapa || !heroe) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    int suelo = fw_tilemap_layer_find(mapa, "suelo"), objetos = fw_tilemap_layer_find(mapa, "objetos");

    /* Donde se puede caminar: sin objetos ('#') y sin agua */
    FwGrid paso = fw_tilemap_layer_to_grid(mapa, objetos);
    for (int f = 0; f < fw_tilemap_rows(mapa); f++)
        for (int c = 0; c < fw_tilemap_cols(mapa); c++)
            if (fw_tilemap_get(mapa, suelo, c, f) == AGUA) fw_grid_set(paso, c, f, '#');

    int ini = fw_tilemap_object_find(mapa, "inicio");
    float col = fw_tilemap_object_col(mapa, ini), fila = fw_tilemap_object_row(mapa, ini);
    int camino_c[MAX_PASOS], camino_f[MAX_PASOS], pasos = 0, actual = 0, flip = FW_FLIP_NONE;
    char hud[64];

    fw_camera_set_bounds(0, 0, (float)fw_tilemap_width(mapa), (float)fw_tilemap_height(mapa));
    fw_camera_set(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0), 1.5f, 0);

    while (fw_frame()) {
        /* --- Click: buscar camino --- */
        int mc = fw_iso_mouse_col(), mf = fw_iso_mouse_row();
        int n = fw_grid_find_path(paso, (int)floorf(col), (int)floorf(fila), mc, mf, ".", FW_TRUE);
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT) && n > 0) {
            pasos = n < MAX_PASOS ? n : MAX_PASOS;
            for (int i = 0; i < pasos; i++) { camino_c[i] = fw_path_col(i); camino_f[i] = fw_path_row(i); }
            actual = 0;
        }

        /* --- Caminar hacia el centro de la proxima casilla --- */
        int camina = actual < pasos;
        if (camina) {
            float tc = camino_c[actual] + 0.5f, tf = camino_f[actual] + 0.5f;
            float nc = fw_move_towards_x(col, fila, tc, tf, 4 * fw_delta());
            float nf = fw_move_towards_y(col, fila, tc, tf, 4 * fw_delta());
            float dx_pantalla = (nc - col) - (nf - fila);
            if (dx_pantalla < -0.001f) flip = FW_FLIP_H;
            if (dx_pantalla > 0.001f) flip = FW_FLIP_NONE;
            col = nc; fila = nf;
            if (col == tc && fila == tf) actual++;
        }

        /* --- Camara: sigue al heroe, sin salirse del mapa; rueda = zoom --- */
        float zoom = fw_clamp(fw_camera_zoom() + fw_mouse_wheel() * 0.25f, 1, 4);
        fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0);
        fw_camera_follow(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0) - 12, 6);

        /* --- Mundo: el mapa (piso + objetos ordenados) y el heroe --- */
        fw_tilemap_draw(mapa);
        for (int i = 0; i < n; i++)
            fw_iso_draw_diamond((float)fw_path_col(i), (float)fw_path_row(i), 0, fw_rgba(255, 255, 120, 90), FW_TRUE);
        if (fw_grid_inside(paso, mc, mf))
            fw_iso_draw_diamond((float)mc, (float)mf, 0, n ? FW_WHITE : fw_rgb(255, 60, 60), FW_FALSE);
        fw_iso_draw_frame(heroe, 16, 24, camina ? (int)(fw_time() * 8) % 4 : 0, col - 0.5f, fila - 0.5f, 0, flip);

        /* --- HUD --- */
        fw_camera_reset();
        snprintf(hud, sizeof hud, "Casilla %d,%d   zoom %.2f   FPS %d", (int)floorf(col), (int)floorf(fila), zoom, (int)fw_fps());
        fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140));
        fw_draw_debug_text(hud, 4, 3, FW_WHITE);
        fw_draw_debug_text("Click: caminar   Rueda: zoom", 4, 256, fw_rgb(200, 200, 220));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
