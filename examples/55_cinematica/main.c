/*
 * Ejemplo 55 - Una escena de cine
 *
 * Al empezar, la intro: franjas negras, la camara va hasta el rey, tiembla,
 * el rey camina hasta el caballero y habla. El guion esta en
 * assets/intro.txt (un paso por linea): se cambia sin recompilar. El juego
 * solo hace lo suyo cuando la escena se lo pide (eventos) y le avisa cuando
 * termino (senales). Despues se juega: la camara vuelve a seguir al heroe.
 *
 *   Espacio / click    saltar la escena
 *   R                  verla de nuevo
 *   WASD               caminar (cuando termino)
 *   Esc                salir
 *
 * Novedades: fw_cutscene_create, fw_cutscene_load, fw_cutscene_free,
 * fw_cutscene_play, fw_cutscene_stop, fw_cutscene_skip,
 * fw_cutscene_playing, fw_cutscene_finished, fw_cutscene_step,
 * fw_cutscene_step_count, fw_cutscene_time, fw_cutscene_signal,
 * fw_cutscene_event, fw_cutscene_camera, fw_cutscene_set_font,
 * fw_cutscene_draw, fw_cutscene_text.
 */
#include <fw/fw.h>
#include <stdio.h>
#include <string.h>

#define ANCHO_PANTALLA  640
#define ALTO_PANTALLA   360
#define ANCHO_MUNDO     960
#define ALTO_MUNDO      540
#define BALDOSA         60
#define VELOCIDAD       150.0f

static FwFont     letra;
static FwTexture  caballero;
static FwTexture  esqueleto;
static FwCutscene intro;
static float      heroe_x = 200, heroe_y = 300;
static float      rey_x, rey_y;
static bool       rey_despierto;
static bool       rey_caminando;

static void poner_rey_en_su_trono(void)
{
    rey_x = 760;
    rey_y = 210;
    rey_despierto = false;
    rey_caminando = false;
}

/* Lo que la escena le pide al juego */
static void atender_eventos(void)
{
    const char *evento = fw_cutscene_event(intro);
    while (evento[0] != 0) {
        if (strcmp(evento, "rey_despierta") == 0)
            rey_despierto = true;
        if (strcmp(evento, "rey_camina") == 0)
            rey_caminando = true;
        if (strcmp(evento, "rey_vuelve") == 0)
            poner_rey_en_su_trono();
        evento = fw_cutscene_event(intro);
    }
}

/* El rey camina hasta el caballero; al llegar, se lo dice a la escena */
static void mover_rey(float dt)
{
    if (!rey_caminando)
        return;
    float distancia = fw_distance(rey_x, rey_y, heroe_x + 60, heroe_y);
    if (distancia < 4) {
        rey_caminando = false;
        fw_cutscene_signal(intro, "rey_llego");
        return;
    }
    float paso = fw_clamp(90 * dt, 0, distancia);
    rey_x += (heroe_x + 60 - rey_x) / distancia * paso;
    rey_y += (heroe_y - rey_y) / distancia * paso;
}

static void mover_heroe(float dt)
{
    float dx = 0;
    float dy = 0;
    if (fw_is_key_down(FW_KEY_A)) dx -= 1;
    if (fw_is_key_down(FW_KEY_D)) dx += 1;
    if (fw_is_key_down(FW_KEY_W)) dy -= 1;
    if (fw_is_key_down(FW_KEY_S)) dy += 1;
    heroe_x = fw_clamp(heroe_x + dx * VELOCIDAD * dt, 20, ANCHO_MUNDO - 20);
    heroe_y = fw_clamp(heroe_y + dy * VELOCIDAD * dt, 40, ALTO_MUNDO - 10);
}

static void dibujar_mundo(void)
{
    for (int fila = 0; fila < ALTO_MUNDO / BALDOSA; fila++) {
        for (int col = 0; col < ANCHO_MUNDO / BALDOSA; col++) {
            int tono = (fila + col) % 2 == 0 ? 46 : 40;
            FwColor color = fw_rgb(tono, tono, tono + 8);
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color);
        }
    }
    fw_fill_rect(720, 150, 80, 40, fw_rgb(90, 60, 40));                 /* el trono */
    /* figuras al triple, con los pies en (x, y): el rey 16x16, el caballero 16x28 */
    FwColor tinte = rey_despierto ? FW_WHITE : fw_rgb(110, 110, 130);
    fw_draw_texture_ex(esqueleto, 0, 0, 16, 16, rey_x - 24, rey_y - 48, 48, 48, 0, 0, 0,
                       FW_FLIP_H, tinte);
    fw_draw_texture_ex(caballero, 0, 0, 16, 28, heroe_x - 24, heroe_y - 84, 48, 84, 0, 0, 0,
                       FW_FLIP_NONE, FW_WHITE);
}

static void dibujar_estado(void)
{
    char linea[64];
    if (fw_cutscene_playing(intro))
        snprintf(linea, sizeof linea, "escena: paso %d de %d   %.1f s   (Espacio: saltar)",
                 fw_cutscene_step(intro) + 1, fw_cutscene_step_count(intro),
                 fw_cutscene_time(intro));
    else
        snprintf(linea, sizeof linea, "jugando   (R: ver la escena de nuevo)");
    fw_draw_text(letra, linea, 10, 8, fw_rgb(150, 150, 160));
}

int main(void)
{
    if (!fw_init("55 - Escena de cine", ANCHO_PANTALLA, ALTO_PANTALLA, 0))
        return 1;
    letra = fw_font_load("assets/DejaVuSans.ttf", 16);
    caballero = fw_texture_load("assets/caballero.png");
    esqueleto = fw_texture_load("assets/esqueleto.png");
    intro = fw_cutscene_load("assets/intro.txt");
    if (!intro) {
        fw_log(FW_LOG_ERROR, fw_last_error());   /* dice en que linea esta el error */
        fw_shutdown();
        return 1;
    }
    fw_cutscene_set_font(intro, letra);
    poner_rey_en_su_trono();
    fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);
    fw_cutscene_play(intro);

    while (fw_frame()) {
        float dt = fw_delta();
        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        bool saltar = fw_was_key_pressed(FW_KEY_SPACE) || fw_was_mouse_pressed(FW_MOUSE_LEFT);
        if (saltar && fw_cutscene_playing(intro))
            fw_cutscene_skip(intro);
        if (fw_was_key_pressed(FW_KEY_R)) {
            fw_cutscene_stop(intro);
            heroe_x = 200;
            heroe_y = 300;
            poner_rey_en_su_trono();
            fw_cutscene_play(intro);
        }

        /* logica: durante la escena, el juego solo hace lo que ella pide */
        atender_eventos();
        mover_rey(dt);
        if (!fw_cutscene_playing(intro))
            mover_heroe(dt);

        /* dibujo */
        fw_clear(FW_BLACK);
        if (!fw_cutscene_camera(intro))
            fw_camera_follow(heroe_x, heroe_y - 40, 6);
        dibujar_mundo();
        fw_camera_reset();
        fw_cutscene_draw(intro);
        dibujar_estado();
    }

    fw_cutscene_free(intro);
    fw_shutdown();
    return 0;
}
