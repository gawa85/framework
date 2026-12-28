/*
 * Ejemplo 61 - Atlas de texturas
 *
 * Miles de sprites de 8 imagenes distintas, mezclados: cada dibujo usa otra
 * imagen que el anterior. Con las imagenes sueltas la placa de video tiene
 * que cambiar de textura todo el tiempo; con el atlas las 8 estan en una
 * sola textura grande y los dibujos van en tandas. El juego usa los mismos
 * handles en los dos casos.
 *
 *   A           sueltas / atlas
 *   + y -       mas o menos sprites
 *   P           ver la pagina del atlas
 *   Esc         salir
 *
 * Novedades: fw_atlas_begin, fw_atlas_add, fw_atlas_add_texture,
 * fw_atlas_end, fw_atlas_page_count, fw_atlas_page, fw_texture_page.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO 800
#define ALTO  450
#define IMAGENES 8
#define MAX_SPRITES 20000

static const char *RUTAS[IMAGENES] = {
    "assets/caballero.png", "assets/esqueleto.png", "assets/slime.png", "assets/moneda.png",
    "assets/arbol.png", "assets/bloque.png", "assets/pasto.png", "assets/heroe.png",
};
static const float ANCHO_CUADRO[IMAGENES] = { 16, 16, 16, 16, 24, 32, 32, 16 };

typedef struct {
    double x, y, vx, vy;           /* double: mismas cuentas que en Python */
    int   imagen;
} Sprite;

static FwFont    letra;
static FwTexture sueltas[IMAGENES];
static FwTexture del_atlas[IMAGENES];
static Sprite    sprites[MAX_SPRITES];
static int       cantidad = 5000;
static bool      con_atlas = true;
static bool      ver_pagina;

/* Las mismas imagenes dos veces: sueltas y en un atlas */
static void cargar(void)
{
    for (int i = 0; i < IMAGENES; i++)
        sueltas[i] = fw_texture_load(RUTAS[i]);
    fw_atlas_begin(256);
    for (int i = 0; i < IMAGENES; i++)
        del_atlas[i] = fw_atlas_add(RUTAS[i]);
    fw_atlas_end();
}

static void preparar_sprites(void)
{
    for (int i = 0; i < MAX_SPRITES; i++) {
        sprites[i].x = fw_random_float(0, ANCHO - 32);
        sprites[i].y = fw_random_float(0, ALTO - 40);
        sprites[i].vx = fw_random_float(-60, 60);
        sprites[i].vy = fw_random_float(-60, 60);
        sprites[i].imagen = i % IMAGENES;          /* mezclados: siempre cambia */
    }
}

static void mover(float dt)
{
    for (int i = 0; i < cantidad; i++) {
        Sprite *s = &sprites[i];
        s->x += s->vx * dt;
        s->y += s->vy * dt;
        if (s->x < 0 || s->x > ANCHO - 32)
            s->vx = -s->vx;
        if (s->y < 0 || s->y > ALTO - 40)
            s->vy = -s->vy;
    }
}

static void dibujar_sprites(void)
{
    FwTexture *imagenes = con_atlas ? del_atlas : sueltas;
    for (int i = 0; i < cantidad; i++) {
        const Sprite *s = &sprites[i];
        FwTexture imagen = imagenes[s->imagen];
        float alto_imagen = (float)fw_texture_height(imagen);
        float ancho_imagen = ANCHO_CUADRO[s->imagen];
        fw_draw_texture_ex(imagen, 0, 0, ancho_imagen, alto_imagen, (float)s->x, (float)s->y,
                           ancho_imagen, alto_imagen, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
    }
}

static void dibujar_datos(void)
{
    char linea[128];
    fw_fill_rect(0, 0, ANCHO, 52, fw_rgba(0, 0, 0, 200));
    snprintf(linea, sizeof linea, "%d sprites   %s   paginas del atlas: %d", cantidad,
             con_atlas ? "ATLAS" : "sueltas", fw_atlas_page_count());
    fw_draw_text(letra, linea, 10, 6, FW_WHITE);
    if (!fw_replay_is_active()) {                /* cambia en cada maquina: no en la repeticion */
        snprintf(linea, sizeof linea, "%d cuadros por segundo", fw_fps());
        fw_draw_text(letra, linea, 10, 28, fw_rgb(240, 220, 120));
    }
    fw_draw_text(letra, "A: sueltas/atlas   + -: cantidad   P: ver pagina", 440, 28,
                 fw_rgb(180, 180, 180));
}

static void dibujar_pagina(void)
{
    FwTexture pagina = fw_texture_page(del_atlas[0]);
    fw_fill_rect(ANCHO - 280, 60, 272, 272, fw_rgb(60, 20, 60));
    fw_draw_texture(pagina, ANCHO - 272, 68);
}

int main(void)
{
    if (!fw_init("61 - Atlas", ANCHO, ALTO, FW_INIT_NO_VSYNC))
        return 1;
    letra = fw_font_load("assets/DejaVuSans.ttf", 15);
    cargar();
    preparar_sprites();

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_A))
            con_atlas = !con_atlas;
        if (fw_was_key_pressed(FW_KEY_P))
            ver_pagina = !ver_pagina;
        if (fw_was_key_pressed(FW_KEY_EQUALS) || fw_was_key_pressed(FW_KEY_KP_PLUS))
            cantidad = cantidad + 2500 > MAX_SPRITES ? MAX_SPRITES : cantidad + 2500;
        if (fw_was_key_pressed(FW_KEY_MINUS) || fw_was_key_pressed(FW_KEY_KP_MINUS))
            cantidad = cantidad - 2500 < 0 ? 0 : cantidad - 2500;
        mover(fw_delta());

        fw_clear(fw_rgb(30, 30, 38));
        dibujar_sprites();
        if (ver_pagina)
            dibujar_pagina();
        dibujar_datos();
    }

    fw_shutdown();
    return 0;
}
