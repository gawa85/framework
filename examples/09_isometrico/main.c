/*
 * Ejemplo 09 - Mundo isometrico
 * Un personaje camina por un mapa isometrico con arboles y bloques.
 * El juego piensa en CASILLAS (columna, fila); fw hace la matematica:
 * donde dibujar, en que orden (lo de adelante tapa lo de atras) y que
 * casilla hay bajo el mouse, aunque la camara se mueva o haga zoom.
 * Novedades: fw_iso_setup, fw_iso_draw_floor/block/sprite/frame/diamond,
 * fw_iso_mouse_col/row, fw_move_towards_x/y, fw_camera_follow.
 * Controles: flechas/WASD o stick para caminar, click para ir a una casilla,
 * rueda del mouse para zoom.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define ANCHO 12
#define ALTO  12

/* '.' pasto  '-' camino  '#' bloque de piedra  'T' arbol */
static const char *MAPA[ALTO] = {
    "##########..",
    "#....T....T.",
    "#.--------..",
    "#.-..T..#-..",
    "#.-.....#-.T",
    "T.-..##.#-..",
    "..-......-..",
    ".T--------..",
    "....T.....T.",
    "..#....T....",
    ".T..........",
    "......T...T.",
};

static int libre(float col, float fila)          /* se puede pisar? */
{
    int c = (int)floorf(col), f = (int)floorf(fila);
    if (c < 0 || f < 0 || c >= ANCHO || f >= ALTO) return 0;
    return MAPA[f][c] == '.' || MAPA[f][c] == '-';
}

int main(void)
{
    if (!fw_init("09 - Isometrico", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(24, 26, 40));

    FwTexture pasto  = fw_texture_load("assets/pasto.png");   /* rombos 32x16 */
    FwTexture camino = fw_texture_load("assets/tierra.png");
    FwTexture bloque = fw_texture_load("assets/bloque.png");  /* cubo 32x32 */
    FwTexture arbol  = fw_texture_load("assets/arbol.png");
    FwTexture heroe  = fw_texture_load("assets/heroe.png");   /* 4 cuadros 16x24 */
    if (!pasto || !camino || !bloque || !arbol || !heroe) {
        printf("Faltan imagenes: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    fw_iso_setup(32, 16);                 /* tamano del rombo de cada casilla */

    float col = 5.5f, fila = 6.5f;        /* pies del heroe, en casillas (con decimales) */
    float destino_col = col, destino_fila = fila;
    int   flip = FW_FLIP_NONE;
    char  hud[64];

    fw_camera_set(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0), 2.0f, 0);

    while (fw_frame()) {
        /* --- Teclado: direcciones de PANTALLA convertidas a casillas --- */
        float ax = fw_axis_x(), ay = fw_axis_y();
        if (ax != 0 || ay != 0) {
            float dc = ax + ay, df = ay - ax;            /* derecha en pantalla = col+1, fila-1 */
            float largo = sqrtf(dc * dc + df * df);
            float paso = 3.0f * fw_delta() / largo;      /* 3 casillas por segundo */
            if (libre(col + dc * paso, fila)) col += dc * paso;   /* cada eje por separado: */
            if (libre(col, fila + df * paso)) fila += df * paso;  /* se desliza por las paredes */
            destino_col = col; destino_fila = fila;
            if (ax < 0) flip = FW_FLIP_H;
            if (ax > 0) flip = FW_FLIP_NONE;
        }

        /* --- Mouse: click en una casilla libre = ir hasta ahi --- */
        int mc = fw_iso_mouse_col(), mf = fw_iso_mouse_row();
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT) && libre((float)mc, (float)mf)) {
            destino_col = (float)mc + 0.5f;              /* centro de la casilla */
            destino_fila = (float)mf + 0.5f;
        }
        float nc = fw_move_towards_x(col, fila, destino_col, destino_fila, 3.0f * fw_delta());
        float nf = fw_move_towards_y(col, fila, destino_col, destino_fila, 3.0f * fw_delta());
        if (libre(nc, nf)) {
            float dx_pantalla = (nc - col) - (nf - fila);
            if (dx_pantalla < 0) flip = FW_FLIP_H;
            if (dx_pantalla > 0) flip = FW_FLIP_NONE;
            col = nc; fila = nf;
        } else {
            destino_col = col; destino_fila = fila;      /* algo en el camino: frena */
        }
        int caminando = fabsf(col - destino_col) > 0.01f || fabsf(fila - destino_fila) > 0.01f || ax != 0 || ay != 0;

        /* --- Zoom con la rueda --- */
        float zoom = fw_camera_zoom() + fw_mouse_wheel() * 0.25f;
        if (zoom < 1) zoom = 1;
        if (zoom > 4) zoom = 4;
        fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0);

        /* --- La camara sigue al heroe (un poco arriba de los pies) --- */
        fw_camera_follow(fw_iso_to_world_x(col, fila, 0), fw_iso_to_world_y(col, fila, 0) - 12, 5);

        /* --- Mundo: se dibuja en cualquier orden, fw lo ordena --- */
        for (int f = 0; f < ALTO; f++)
            for (int c = 0; c < ANCHO; c++) {
                char t = MAPA[f][c];
                fw_iso_draw_floor(t == '-' ? camino : pasto, (float)c, (float)f);
                if (t == '#') fw_iso_draw_block(bloque, (float)c, (float)f, 16);  /* z=16: apoyado en el piso */
                if (t == 'T') fw_iso_draw_sprite(arbol, (float)c, (float)f, 0, FW_FLIP_NONE);
            }
        if (mc >= 0 && mf >= 0 && mc < ANCHO && mf < ALTO)
            fw_iso_draw_diamond((float)mc, (float)mf, 0, libre((float)mc, (float)mf) ? fw_rgba(255, 255, 255, 90) : fw_rgba(255, 60, 60, 90), FW_TRUE);
        int cuadro = caminando ? (int)(fw_time() * 8) % 4 : 0;
        /* (col, fila) es la posicion de los pies; draw_frame espera la casilla */
        fw_iso_draw_frame(heroe, 16, 24, cuadro, col - 0.5f, fila - 0.5f, 0, flip);

        /* --- HUD: sin camara, en coordenadas de pantalla --- */
        fw_camera_reset();
        snprintf(hud, sizeof hud, "Heroe en casilla %d,%d   mouse en %d,%d", (int)floorf(col), (int)floorf(fila), mc, mf);
        fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140));
        fw_draw_debug_text(hud, 4, 3, FW_WHITE);
        fw_draw_debug_text("Flechas/click: caminar  Rueda: zoom", 4, 256, fw_rgb(200, 200, 220));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
