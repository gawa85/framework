/*
 * Ejemplo 80 - Relieve: luces con mapas de normales
 *
 * Una pared de ladrillos y unas piedras, dibujadas con rectangulos y
 * circulos en una textura. El motor saca de su brillo el relieve (un mapa
 * de normales): la antorcha ilumina el lado de cada ladrillo que la mira y
 * deja en sombra el otro. Una luz azul va y viene sola.
 *
 *   Mouse        mover la antorcha
 *   R            relieve si / no
 *   Arriba/Abajo altura de las luces (bajas = el relieve se marca mas)
 *   N            ver las normales (lo que lee la luz)
 *   Esc          salir
 *
 * Novedades: fw_texture_normal_map, fw_light_normals_begin,
 * fw_light_normals_end, fw_light_set_height, fw_light_set_relief,
 * fw_light_relief_supported.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO        320
#define ALTO         180
#define LADRILLO_W   32
#define LADRILLO_H   16
#define PIEDRAS      5

static FwTexture pared;
static FwTexture pared_normales;
static bool      con_relieve = true;
static bool      ver_normales;
static int       altura = 40;
static int       orbe_x = 40;
static int       orbe_paso = 2;

/* Tres rectangulos, del borde oscuro al centro claro: lo claro sobresale */
static void dibujar_ladrillo(float x, float y, int brillo)
{
    FwColor borde = fw_rgb(brillo / 2, brillo / 4, brillo / 5);
    FwColor medio = fw_rgb(brillo, brillo / 2, brillo * 2 / 5);
    FwColor centro = fw_rgb(brillo, brillo * 3 / 5, brillo / 2);
    fw_fill_rect(x + 1, y + 1, LADRILLO_W - 2, LADRILLO_H - 2, borde);
    fw_fill_rect(x + 3, y + 3, LADRILLO_W - 6, LADRILLO_H - 6, medio);
    fw_fill_rect(x + 6, y + 5, LADRILLO_W - 12, LADRILLO_H - 10, centro);
}

static void dibujar_piedra(float x, float y, float radio)
{
    for (int paso = 0; paso < 8; paso++) {
        int gris = 50 + paso * 22;
        fw_fill_circle(x, y, radio * (float)(8 - paso) / 8, fw_rgb(gris, gris, gris - 10));
    }
}

/* La pared se dibuja una sola vez en una textura; de ahi sale el relieve */
static void armar_pared(void)
{
    pared = fw_texture_create(ANCHO, ALTO);
    fw_target_set(pared);
    fw_clear(fw_rgb(28, 24, 22));
    for (int fila = 0; fila * LADRILLO_H < ALTO; fila++) {
        int corrido = (fila % 2) * (LADRILLO_W / 2);
        for (int x = -corrido; x < ANCHO; x += LADRILLO_W) {
            int brillo = 150 + (fila * 37 + (x + LADRILLO_W) * 13) % 60;
            dibujar_ladrillo((float)x, (float)(fila * LADRILLO_H), brillo);
        }
    }
    for (int i = 0; i < PIEDRAS; i++)
        dibujar_piedra(40.0f + (float)i * 60, 150, 14);
    fw_target_set(FW_NONE);
    pared_normales = fw_texture_normal_map(pared, 3);
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    if (fw_was_key_pressed(FW_KEY_R)) {
        con_relieve = !con_relieve;
        fw_light_set_relief(con_relieve ? 1.0f : 0.0f);
    }
    if (fw_was_key_pressed(FW_KEY_N))
        ver_normales = !ver_normales;
    if (fw_was_key_pressed(FW_KEY_UP) && altura < 120)
        altura += 8;
    if (fw_was_key_pressed(FW_KEY_DOWN) && altura > 8)
        altura -= 8;
    fw_light_set_height((float)altura);
}

static void mover_orbe(void)
{
    orbe_x += orbe_paso;
    if (orbe_x <= 40 || orbe_x >= 280)
        orbe_paso = -orbe_paso;
}

static void dibujar_escena(void)
{
    fw_draw_texture(pared, 0, 0);
    fw_light_normals_begin();
    fw_draw_texture(pared_normales, 0, 0);
    fw_light_normals_end();
    fw_light_add(fw_mouse_x(), fw_mouse_y(), 130, fw_rgb(255, 190, 120));
    fw_light_add((float)orbe_x, 60, 90, fw_rgb(90, 140, 255));
    fw_light_draw();
    fw_fill_circle(fw_mouse_x(), fw_mouse_y(), 3, fw_rgb(255, 230, 160));
    fw_fill_circle((float)orbe_x, 60, 3, fw_rgb(180, 210, 255));
}

static void dibujar_textos(void)
{
    char linea[96];
    snprintf(linea, sizeof linea, "relieve %s (R)  altura %d  N normales",
             con_relieve ? "si" : "no", altura);
    fw_fill_rect(0, 0, ANCHO, 12, fw_rgba(0, 0, 0, 160));
    fw_draw_debug_text(linea, 4, 2, FW_WHITE);
    if (!fw_light_relief_supported())
        fw_draw_debug_text("esta PC no tiene shaders: sin relieve", 4, 168, fw_rgb(250, 160, 120));
}

int main(void)
{
    if (!fw_init("80 - Relieve", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE | FW_INIT_SHADERS))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    fw_light_set_ambient(fw_rgb(30, 28, 40));
    armar_pared();

    while (fw_frame()) {
        teclas();
        mover_orbe();
        fw_clear(FW_BLACK);
        if (ver_normales)
            fw_draw_texture(pared_normales, 0, 0);
        else
            dibujar_escena();
        dibujar_textos();
    }

    fw_shutdown();
    return 0;
}
