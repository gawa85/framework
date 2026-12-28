/*
 * Ejemplo 56 - Pantalla dividida y varias camaras
 *
 * Dos jugadores en el mismo mundo, cada uno con su mitad de pantalla y su
 * camara. Arriba a la derecha, una tercera vista con el mapa entero (otra
 * camara, con zoom chico). Un click en cualquier vista pone una bandera
 * en ese punto del mundo: el motor sabe que vista hay debajo del mouse.
 *
 *   WASD           jugador 1           flechas     jugador 2
 *   V              mitades al lado / una arriba de otra
 *   M              mostrar / ocultar el mapa
 *   click          bandera
 *   Esc            salir
 *
 * Novedades: fw_view_set, fw_view_split, fw_view_clear, fw_view_count,
 * fw_view_begin, fw_view_end, fw_view_current, fw_view_at, fw_view_x,
 * fw_view_y, fw_view_width, fw_view_height.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO_PANTALLA  640
#define ALTO_PANTALLA   360
#define ANCHO_MUNDO     1200
#define ALTO_MUNDO      800
#define BALDOSA         50
#define VELOCIDAD       160.0f
#define VISTA_MAPA      2
#define MAX_BANDERAS    16

typedef struct {
    float     x, y;
    FwTexture hoja;
    int       alto;                 /* alto del cuadro (16 o 28) */
    int       arriba, abajo, izquierda, derecha;
} Jugador;

static FwFont  letra;
static Jugador jugadores[2];
static bool    apiladas;
static bool    con_mapa = true;
static float   bandera_x[MAX_BANDERAS], bandera_y[MAX_BANDERAS];
static int     banderas;

static void armar_vistas(void)
{
    fw_view_split(2, apiladas);
    if (con_mapa)
        fw_view_set(VISTA_MAPA, ANCHO_PANTALLA - 170, 10, 160, 107);
}

static void mover(Jugador *j, float dt)
{
    float dx = 0;
    float dy = 0;
    if (fw_is_key_down(j->izquierda)) dx -= 1;
    if (fw_is_key_down(j->derecha)) dx += 1;
    if (fw_is_key_down(j->arriba)) dy -= 1;
    if (fw_is_key_down(j->abajo)) dy += 1;
    j->x = fw_clamp(j->x + dx * VELOCIDAD * dt, 20, ANCHO_MUNDO - 20);
    j->y = fw_clamp(j->y + dy * VELOCIDAD * dt, 40, ALTO_MUNDO - 10);
}

/* El click cae en una vista: con su camara se sabe que punto del mundo es */
static void poner_bandera(void)
{
    int vista = fw_view_at(fw_mouse_x(), fw_mouse_y());
    if (vista < 0 || banderas == MAX_BANDERAS)
        return;
    fw_view_begin(vista);
    bandera_x[banderas] = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
    bandera_y[banderas] = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    fw_view_end();
    banderas++;
}

static void dibujar_mundo(void)
{
    for (int fila = 0; fila < ALTO_MUNDO / BALDOSA; fila++) {
        for (int col = 0; col < ANCHO_MUNDO / BALDOSA; col++) {
            int tono = (fila + col) % 2 == 0 ? 60 : 50;
            FwColor color = fw_rgb(tono - 10, tono, tono - 20);
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color);
        }
    }
    fw_fill_rect(500, 300, 200, 200, fw_rgb(40, 70, 120));               /* un lago */
    fw_draw_rect(0, 0, ANCHO_MUNDO, ALTO_MUNDO, fw_rgb(200, 180, 120));
    for (int i = 0; i < banderas; i++) {
        fw_fill_rect(bandera_x[i], bandera_y[i] - 30, 3, 30, fw_rgb(220, 220, 220));
        fw_fill_triangle(bandera_x[i] + 3, bandera_y[i] - 30, bandera_x[i] + 21, bandera_y[i] - 24,
                         bandera_x[i] + 3, bandera_y[i] - 18, fw_rgb(220, 60, 60));
    }
    for (int i = 0; i < 2; i++) {
        Jugador *j = &jugadores[i];
        float alto = j->alto * 3;
        fw_draw_texture_ex(j->hoja, 0, 0, 16, (float)j->alto, j->x - 24, j->y - alto, 48, alto,
                           0, 0, 0, FW_FLIP_NONE, FW_WHITE);
    }
}

/* Cada jugador en su vista, y el mapa con el mundo entero */
static void dibujar_vistas(void)
{
    for (int i = 0; i < 2; i++) {
        fw_view_begin(i);
        fw_camera_follow(jugadores[i].x, jugadores[i].y - 40, 6);
        dibujar_mundo();
        fw_view_end();
    }
    if (!con_mapa)
        return;
    fw_view_begin(VISTA_MAPA);
    float zoom = fw_view_width(VISTA_MAPA) / ANCHO_MUNDO;
    fw_camera_set(ANCHO_MUNDO / 2.0f, ALTO_MUNDO / 2.0f, zoom, 0);
    dibujar_mundo();
    fw_view_end();
}

/* En pantalla (sin camara): el borde de cada vista y su nombre */
static void dibujar_marcos(void)
{
    static const char *NOMBRES[] = { "Jugador 1", "Jugador 2", "Mapa" };
    for (int i = 0; i < 3; i++) {
        if (i == VISTA_MAPA && !con_mapa)
            continue;
        float x = fw_view_x(i);
        float y = fw_view_y(i);
        fw_draw_rect(x, y, fw_view_width(i), fw_view_height(i), fw_rgb(20, 20, 24));
        fw_draw_text(letra, NOMBRES[i], x + 6, y + 4, FW_WHITE);
    }
    char linea[64];
    snprintf(linea, sizeof linea, "vistas: %d   banderas: %d", fw_view_count(), banderas);
    fw_draw_text(letra, linea, 10, ALTO_PANTALLA - 22, fw_rgb(230, 230, 200));
}

int main(void)
{
    if (!fw_init("56 - Pantalla dividida", ANCHO_PANTALLA, ALTO_PANTALLA, 0))
        return 1;
    letra = fw_font_load("assets/DejaVuSans.ttf", 14);
    jugadores[0] = (Jugador){ 300, 400, fw_texture_load("assets/caballero.png"), 28,
                              FW_KEY_W, FW_KEY_S, FW_KEY_A, FW_KEY_D };
    jugadores[1] = (Jugador){ 900, 400, fw_texture_load("assets/esqueleto.png"), 16,
                              FW_KEY_UP, FW_KEY_DOWN, FW_KEY_LEFT, FW_KEY_RIGHT };
    fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);   /* las vistas la heredan */
    armar_vistas();

    while (fw_frame()) {
        float dt = fw_delta();
        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_V)) {
            apiladas = !apiladas;
            armar_vistas();
        }
        if (fw_was_key_pressed(FW_KEY_M)) {
            con_mapa = !con_mapa;
            armar_vistas();
        }
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT))
            poner_bandera();
        for (int i = 0; i < 2; i++)
            mover(&jugadores[i], dt);

        /* dibujo */
        fw_clear(FW_BLACK);
        dibujar_vistas();
        dibujar_marcos();
    }

    fw_shutdown();
    return 0;
}
