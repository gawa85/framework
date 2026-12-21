/*
 * Ejemplo 09 - Mundo isometrico
 *
 * Un personaje camina por un mapa isometrico con arboles y bloques.
 *
 *   Flechas / WASD / stick   caminar
 *   Click                    ir hasta esa casilla
 *   Rueda del mouse          zoom
 *
 * El juego piensa en CASILLAS (columna, fila); fw hace la matematica:
 * donde dibujar, en que orden (lo de adelante tapa lo de atras) y que
 * casilla hay bajo el mouse, aunque la camara se mueva o haga zoom.
 *
 * Novedades: fw_iso_setup, fw_iso_draw_floor/block/sprite/frame/diamond,
 * fw_iso_mouse_col/row, fw_move_towards_x/y, fw_camera_follow.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define COLUMNAS   12
#define FILAS      12
#define VELOCIDAD  3.0f        /* casillas por segundo */
#define ZOOM_PASO  0.25f       /* cuanto acerca cada vuelta de la rueda */
#define ZOOM_MIN   1.0f
#define ZOOM_MAX   4.0f

/* '.' pasto  '-' camino  '#' bloque de piedra  'T' arbol */
static const char *MAPA[FILAS] = {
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

static FwTexture pasto;                 /* rombos 32x16 */
static FwTexture camino;
static FwTexture bloque;                /* cubo 32x32 */
static FwTexture arbol;
static FwTexture heroe;                 /* 4 cuadros 16x24 */

static float heroe_col = 5.5f;          /* pies del heroe, en casillas (con decimales) */
static float heroe_fila = 6.5f;
static float destino_col, destino_fila; /* adonde va despues de un click */
static int   flip = FW_FLIP_NONE;       /* hacia donde mira el heroe */

static char que_hay_en(int col, int fila)
{
    return MAPA[fila][col];
}

static bool se_puede_pisar(float col, float fila)
{
    int casilla_col = (int)floorf(col);
    int casilla_fila = (int)floorf(fila);
    if (casilla_col < 0 || casilla_fila < 0 || casilla_col >= COLUMNAS || casilla_fila >= FILAS)
        return false;
    char tipo = que_hay_en(casilla_col, casilla_fila);
    return tipo == '.' || tipo == '-';
}

static bool cargar_imagenes(void)
{
    pasto  = fw_texture_load("assets/pasto.png");
    camino = fw_texture_load("assets/tierra.png");
    bloque = fw_texture_load("assets/bloque.png");
    arbol  = fw_texture_load("assets/arbol.png");
    heroe  = fw_texture_load("assets/heroe.png");
    return pasto && camino && bloque && arbol && heroe;
}

/* Mira a la izquierda o a la derecha segun hacia donde se mueve en pantalla. */
static void mirar_hacia(float movimiento_x)
{
    if (movimiento_x < 0)
        flip = FW_FLIP_H;
    if (movimiento_x > 0)
        flip = FW_FLIP_NONE;
}

/* Teclado: las direcciones son de PANTALLA y se pasan a casillas.
 * Devuelve true si se esta usando. */
static bool caminar_con_teclado(void)
{
    float eje_x = fw_axis_x();
    float eje_y = fw_axis_y();
    if (eje_x == 0 && eje_y == 0)
        return false;

    /* derecha en pantalla = columna + 1, fila - 1 */
    float avance_col = eje_x + eje_y;
    float avance_fila = eje_y - eje_x;
    float largo = sqrtf(avance_col * avance_col + avance_fila * avance_fila);
    float paso = VELOCIDAD * fw_delta() / largo;

    /* cada eje por separado: asi se desliza por las paredes */
    if (se_puede_pisar(heroe_col + avance_col * paso, heroe_fila))
        heroe_col += avance_col * paso;
    if (se_puede_pisar(heroe_col, heroe_fila + avance_fila * paso))
        heroe_fila += avance_fila * paso;

    destino_col = heroe_col;
    destino_fila = heroe_fila;
    mirar_hacia(eje_x);
    return true;
}

/* Click en una casilla libre: ir hasta su centro. */
static void elegir_destino(int col_mouse, int fila_mouse)
{
    if (!se_puede_pisar((float)col_mouse, (float)fila_mouse))
        return;
    destino_col = (float)col_mouse + 0.5f;
    destino_fila = (float)fila_mouse + 0.5f;
}

static void ir_al_destino(void)
{
    float paso = VELOCIDAD * fw_delta();
    float nueva_col = fw_move_towards_x(heroe_col, heroe_fila, destino_col, destino_fila, paso);
    float nueva_fila = fw_move_towards_y(heroe_col, heroe_fila, destino_col, destino_fila, paso);

    if (!se_puede_pisar(nueva_col, nueva_fila)) {
        /* algo en el camino: frena */
        destino_col = heroe_col;
        destino_fila = heroe_fila;
        return;
    }

    /* en pantalla, subir de columna va a la derecha y subir de fila a la izquierda */
    float movimiento_x = (nueva_col - heroe_col) - (nueva_fila - heroe_fila);
    mirar_hacia(movimiento_x);
    heroe_col = nueva_col;
    heroe_fila = nueva_fila;
}

static bool llego_al_destino(void)
{
    return fabsf(heroe_col - destino_col) <= 0.01f && fabsf(heroe_fila - destino_fila) <= 0.01f;
}

static void mover_camara(void)
{
    float zoom = fw_camera_zoom() + fw_mouse_wheel() * ZOOM_PASO;
    zoom = fw_clamp(zoom, ZOOM_MIN, ZOOM_MAX);
    fw_camera_set(fw_camera_x(), fw_camera_y(), zoom, 0);

    /* la camara sigue al heroe, un poco arriba de los pies */
    float x = fw_iso_to_world_x(heroe_col, heroe_fila, 0);
    float y = fw_iso_to_world_y(heroe_col, heroe_fila, 0) - 12;
    fw_camera_follow(x, y, 5);
}

/* Se dibuja en cualquier orden: fw lo ordena para que lo de adelante tape. */
static void dibujar_mapa(void)
{
    for (int fila = 0; fila < FILAS; fila++) {
        for (int col = 0; col < COLUMNAS; col++) {
            char tipo = que_hay_en(col, fila);
            if (tipo == '-')
                fw_iso_draw_floor(camino, (float)col, (float)fila);
            else
                fw_iso_draw_floor(pasto, (float)col, (float)fila);
            if (tipo == '#')    /* z = 16: apoyado en el piso */
                fw_iso_draw_block(bloque, (float)col, (float)fila, 16);
            if (tipo == 'T')
                fw_iso_draw_sprite(arbol, (float)col, (float)fila, 0, FW_FLIP_NONE);
        }
    }
}

/* Rombo blanco si se puede ir, rojo si no. */
static void marcar_casilla_del_mouse(int col_mouse, int fila_mouse)
{
    if (col_mouse < 0 || fila_mouse < 0 || col_mouse >= COLUMNAS || fila_mouse >= FILAS)
        return;
    FwColor color = fw_rgba(255, 60, 60, 90);
    if (se_puede_pisar((float)col_mouse, (float)fila_mouse))
        color = fw_rgba(255, 255, 255, 90);
    fw_iso_draw_diamond((float)col_mouse, (float)fila_mouse, 0, color, FW_TRUE);
}

static void dibujar_heroe(bool caminando)
{
    int cuadro = 0;
    if (caminando)
        cuadro = (int)(fw_time() * 8) % 4;
    /* (heroe_col, heroe_fila) son los pies; draw_frame espera la casilla */
    fw_iso_draw_frame(heroe, 16, 24, cuadro, heroe_col - 0.5f, heroe_fila - 0.5f, 0, flip);
}

/* Sin camara: en coordenadas de pantalla. */
static void dibujar_interfaz(int col_mouse, int fila_mouse)
{
    char texto[64];
    snprintf(texto, sizeof texto, "Heroe en casilla %d,%d   mouse en %d,%d",
             (int)floorf(heroe_col), (int)floorf(heroe_fila), col_mouse, fila_mouse);
    fw_fill_rect(0, 0, 480, 14, fw_rgba(0, 0, 0, 140));
    fw_draw_debug_text(texto, 4, 3, FW_WHITE);
    fw_draw_debug_text("Flechas/click: caminar  Rueda: zoom", 4, 256, fw_rgb(200, 200, 220));
}

int main(void)
{
    if (!fw_init("09 - Isometrico", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(24, 26, 40));

    if (!cargar_imagenes()) {
        printf("Faltan imagenes: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    fw_iso_setup(32, 16);               /* tamano del rombo de cada casilla */
    destino_col = heroe_col;
    destino_fila = heroe_fila;
    float camara_x = fw_iso_to_world_x(heroe_col, heroe_fila, 0);
    float camara_y = fw_iso_to_world_y(heroe_col, heroe_fila, 0);
    fw_camera_set(camara_x, camara_y, 2.0f, 0);

    while (fw_frame()) {
        /* entrada y logica */
        bool con_teclado = caminar_con_teclado();
        int col_mouse = fw_iso_mouse_col();
        int fila_mouse = fw_iso_mouse_row();
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT))
            elegir_destino(col_mouse, fila_mouse);
        ir_al_destino();
        bool caminando = con_teclado || !llego_al_destino();
        mover_camara();

        /* dibujo */
        dibujar_mapa();
        marcar_casilla_del_mouse(col_mouse, fila_mouse);
        dibujar_heroe(caminando);

        /* interfaz */
        fw_camera_reset();
        dibujar_interfaz(col_mouse, fila_mouse);
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
