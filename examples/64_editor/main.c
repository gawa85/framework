/*
 * Ejemplo 64 - Editor de niveles dentro del juego
 *
 * El nivel es un archivo de texto (assets/nivel.txt). Se juega caminando
 * por la isla y con F2 se abre el editor encima del mismo mapa: paleta con
 * las imagenes del tileset, lapiz, rectangulo, balde, gotero, deshacer y
 * guardar. Al cerrar el editor se sigue jugando en el nivel cambiado; al
 * guardar, el archivo queda listo para la proxima vez que arranque.
 *
 *   Flechas / WASD   caminar (en el editor: mover la camara)
 *   F2               abrir / cerrar el editor
 *   En el editor     1..5 pincel, B lapiz, R rectangulo, F balde,
 *                    click izq. pintar, click der. gotero, rueda acercar,
 *                    Ctrl+Z / Ctrl+Y deshacer y rehacer, Ctrl+S guardar,
 *                    G grilla
 *   Esc              salir
 *
 * Novedades: fw_editor_open, fw_editor_close, fw_editor_active,
 * fw_editor_add_brush, fw_editor_set_tilesets, fw_editor_update,
 * fw_editor_draw, fw_editor_changed, fw_tileset_draw_value, fw_grid_save.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO        480
#define ALTO         270
#define CASILLA      16
#define VELOCIDAD    80
#define PRIMER_PASTO 16          /* cuadros de la hoja de suelo (ejemplo 39) */
#define PRIMER_AGUA  64
#define NIVEL        "assets/nivel.txt"

static FwGrid    mapa;
static FwTileset suelo;
static FwTileset objetos;
static FwTexture hoja_heroe;
static float     heroe_x, heroe_y;
static bool      mirando_izquierda;

static void preparar_tilesets(void)
{
    suelo = fw_tileset_create(fw_texture_load("assets/suelo.png"), CASILLA, CASILLA);
    fw_tileset_set_variants(suelo, ":", 0, 4);
    fw_tileset_set_autotile(suelo, ".T^", PRIMER_PASTO, FW_AUTOTILE_BLOB, ".T^");
    fw_tileset_set_autotile(suelo, "~", PRIMER_AGUA, FW_AUTOTILE_EDGES, "~");
    fw_tileset_set_animation(suelo, "~", 2, 2, 16);
    objetos = fw_tileset_create(fw_texture_load("assets/objetos.png"), CASILLA, 24);
    fw_tileset_set_variants(objetos, "T", 0, 3);
    fw_tileset_set_variants(objetos, "^", 3, 2);
    fw_tileset_set_under(objetos, "T^", '.');      /* en la paleta: con pasto abajo */
}

/* La paleta del editor: que valor pone cada pincel */
static void preparar_editor(void)
{
    fw_editor_add_brush('.', "pasto");
    fw_editor_add_brush(':', "arena");
    fw_editor_add_brush('~', "agua");
    fw_editor_add_brush('T', "arbol");
    fw_editor_add_brush('^', "monte");
    fw_editor_set_tilesets(suelo, objetos);
}

static bool se_puede_pisar(float x, float y)
{
    int col = fw_grid_col_at(mapa, x, y);
    int fila = fw_grid_row_at(mapa, x, y);
    return fw_grid_inside(mapa, col, fila) && !fw_grid_is(mapa, col, fila, "~^T");
}

static void mover_heroe(float dt)
{
    float nuevo_x = heroe_x + fw_axis_x() * VELOCIDAD * dt;
    float nuevo_y = heroe_y + fw_axis_y() * VELOCIDAD * dt;
    if (se_puede_pisar(nuevo_x, heroe_y))
        heroe_x = nuevo_x;
    if (se_puede_pisar(heroe_x, nuevo_y))
        heroe_y = nuevo_y;
    if (fw_axis_x() < 0)
        mirando_izquierda = true;
    if (fw_axis_x() > 0)
        mirando_izquierda = false;
    fw_camera_set(heroe_x, heroe_y, 1, 0);
}

static void abrir_o_cerrar_editor(void)
{
    if (fw_editor_active()) {
        fw_editor_close();
        return;
    }
    fw_editor_open(mapa, NIVEL);
}

static void dibujar_heroe(void)
{
    int cuadro = 0;
    if (!fw_editor_active() && (fw_axis_x() != 0 || fw_axis_y() != 0))
        cuadro = (int)(fw_time() * 8) % 4;
    int giro = FW_FLIP_NONE;
    if (mirando_izquierda)
        giro = FW_FLIP_H;
    fw_draw_frame(hoja_heroe, 16, 24, cuadro, heroe_x - 8, heroe_y - 22, giro);
}

static void dibujar_ayuda(void)
{
    if (fw_editor_active())
        return;
    fw_camera_reset();
    fw_fill_rect(0, ALTO - 14, ANCHO, 14, fw_rgba(0, 0, 0, 150));
    const char *texto = "WASD caminar   F2 editor";
    fw_draw_debug_text(texto, 4, ALTO - 11, fw_rgb(220, 220, 230));
}

int main(void)
{
    if (!fw_init("64 - Editor de niveles", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
    preparar_tilesets();
    preparar_editor();
    hoja_heroe = fw_texture_load("assets/heroe.png");
    mapa = fw_grid_load(NIVEL);
    if (!mapa) {
        printf("No se pudo leer el nivel: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
    heroe_x = fw_grid_cell_x(mapa, 20, 12);
    heroe_y = fw_grid_cell_y(mapa, 20, 12);

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_F2))
            abrir_o_cerrar_editor();
        if (fw_editor_active())
            fw_editor_update();                      /* el editor maneja todo */
        else
            mover_heroe(fw_delta());

        fw_clear(fw_rgb(20, 30, 50));
        fw_tileset_draw(suelo, mapa);
        fw_tileset_draw(objetos, mapa);
        dibujar_heroe();
        fw_editor_draw();                            /* si esta abierto: arriba de todo */
        dibujar_ayuda();
    }

    fw_shutdown();
    return 0;
}
