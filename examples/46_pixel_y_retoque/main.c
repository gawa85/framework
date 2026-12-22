/*
 * Ejemplo 46 - Pixel art de verdad y retoque final
 *
 * Un caballero en un sotano oscuro, con una espada que le gira alrededor.
 * Con FW_SCALE_PIXEL todo se dibuja en un lienzo chico (320x180) y se
 * agranda entero al final: la espada girada y la luz quedan en pixeles
 * gruesos, como en los juegos de pixel art. Con P se compara contra
 * FW_SCALE_INTEGER, que agranda igual pero dibuja a la resolucion de la
 * ventana (los giros salen finos). El retoque (fw_post) le da el clima:
 * vineta en escalones tramados, grano, un tinte y destellos.
 *
 *   Flechas / WASD   mover al caballero
 *   P                lienzo pixel si / no
 *   V                vineta si / no
 *   G                grano si / no
 *   T                tinte calido si / no
 *   F                destello (como un golpe)
 *   Esc              salir
 *
 * Arte: 0x72, "16x16 DungeonTileset II" (CC0).
 *
 * Novedades: FW_SCALE_PIXEL, fw_post_set_vignette, fw_post_set_grain,
 * fw_post_set_tint, fw_post_flash, fw_post_draw.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO_PANTALLA  320     /* el lienzo */
#define ALTO_PANTALLA   180
#define ZOOM_VENTANA    4
#define BALDOSA         16
#define VELOCIDAD       60      /* pixeles por segundo */
#define RADIO_ESPADA    20
#define GIRO_ESPADA     140     /* grados por segundo */

static FwTexture  espada;
static FwAnimator caballero;
static float      caballero_x = ANCHO_PANTALLA / 2.0f, caballero_y = ALTO_PANTALLA / 2.0f;
static float      angulo_espada;
static bool       pixel = true;
static bool       vineta = true;
static bool       grano = true;
static bool       tinte = true;

/* Lo que se puede prender y apagar: se aplica cada vez que cambia algo */
static void aplicar_ajustes(void)
{
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, pixel ? FW_SCALE_PIXEL : FW_SCALE_INTEGER);
    fw_post_set_vignette(vineta ? 0.9f : 0, fw_rgb(6, 2, 10));
    fw_post_set_grain(grano ? 0.08f : 0);
    fw_post_set_tint(tinte ? fw_rgb(255, 225, 190) : FW_WHITE);
}

static void mover_caballero(float dt)
{
    caballero_x += fw_axis_x() * VELOCIDAD * dt;
    caballero_y += fw_axis_y() * VELOCIDAD * dt;
    caballero_x = fw_clamp(caballero_x, BALDOSA, ANCHO_PANTALLA - BALDOSA);
    caballero_y = fw_clamp(caballero_y, BALDOSA * 2, ALTO_PANTALLA - BALDOSA);
    fw_anim_play(caballero, fw_axis_x() != 0 || fw_axis_y() != 0 ? "correr" : "quieto");
}

/* Un piso de piedras: dos tonos alternados */
static void dibujar_piso(void)
{
    for (int fila = 0; fila < ALTO_PANTALLA / BALDOSA + 1; fila++) {
        for (int col = 0; col < ANCHO_PANTALLA / BALDOSA; col++) {
            FwColor color = (col + fila) % 2 ? fw_rgb(70, 58, 52) : fw_rgb(60, 50, 46);
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA - 1, BALDOSA - 1, color);
        }
    }
}

/* La espada gira alrededor del caballero, apuntando hacia afuera */
static void dibujar_espada(void)
{
    float x = caballero_x + fw_dir_x(angulo_espada) * RADIO_ESPADA;
    float y = caballero_y - 12 + fw_dir_y(angulo_espada) * RADIO_ESPADA;
    float ancho = fw_texture_width(espada);
    float alto = fw_texture_height(espada);
    float izquierda = floorf(x - ancho / 2);          /* en pixeles enteros */
    float arriba = floorf(y - alto / 2);
    fw_draw_texture_ex(espada, 0, 0, ancho, alto, izquierda, arriba, ancho, alto,
                       ancho / 2, alto / 2, angulo_espada + 90, FW_FLIP_NONE, FW_WHITE);
}

static void dibujar_luces(void)
{
    fw_light_add(caballero_x, caballero_y - 10, 90, fw_rgba(255, 200, 140, 255));
    fw_light_add(40, 40, 50, fw_rgba(90, 120, 255, 200));
    fw_light_draw();
}

static void dibujar_interfaz(void)
{
    char texto[64];
    snprintf(texto, sizeof texto, "P lienzo pixel: %s", pixel ? "si" : "no");
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    fw_draw_debug_text("V vineta  G grano  T tinte  F destello", 4, ALTO_PANTALLA - 12,
                       fw_rgb(170, 170, 180));
}

int main(void)
{
    int ancho_ventana = ANCHO_PANTALLA * ZOOM_VENTANA;
    int alto_ventana = ALTO_PANTALLA * ZOOM_VENTANA;
    if (!fw_init("46 - Pixel art y retoque", ancho_ventana, alto_ventana, 0))
        return 1;
    espada = fw_texture_load("assets/espada.png");
    caballero = fw_anim_create(fw_texture_load("assets/caballero.png"), 16, 28);
    fw_anim_add(caballero, "quieto", 0, 4, 6, FW_TRUE);
    fw_anim_add(caballero, "correr", 4, 4, 12, FW_TRUE);
    fw_anim_set_origin(caballero, 8, 28);
    fw_light_set_ambient(fw_rgb(20, 16, 30));
    aplicar_ajustes();

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_P)) { pixel = !pixel; aplicar_ajustes(); }
        if (fw_was_key_pressed(FW_KEY_V)) { vineta = !vineta; aplicar_ajustes(); }
        if (fw_was_key_pressed(FW_KEY_G)) { grano = !grano; aplicar_ajustes(); }
        if (fw_was_key_pressed(FW_KEY_T)) { tinte = !tinte; aplicar_ajustes(); }
        if (fw_was_key_pressed(FW_KEY_F))
            fw_post_flash(fw_rgba(200, 30, 30, 140), 0.3f);

        /* logica */
        mover_caballero(dt);
        angulo_espada = (float)round(fw_time() * GIRO_ESPADA);   /* grados enteros, del reloj */

        /* dibujo */
        fw_clear(FW_BLACK);
        dibujar_piso();
        fw_anim_draw(caballero, caballero_x, caballero_y, FW_FLIP_NONE);
        dibujar_espada();
        dibujar_luces();
        fw_post_draw();                 /* el retoque, antes de la interfaz */

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
