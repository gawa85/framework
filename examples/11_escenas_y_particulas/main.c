/*
 * Ejemplo 11 - Escenas y particulas
 * Un mini juego completo: MENU -> JUEGO -> (PAUSA) -> FIN -> MENU.
 * Esquiva los meteoros y junta monedas. P o Escape pausa.
 * Novedades: fw_scene_go / fw_scene_current / fw_scene_entered (pantallas
 * con fundido), fw_scene_push / fw_scene_pop / fw_scene_below (pausa encima
 * del juego congelado), fw_emitter_* (nieve, fuego, explosiones, brillos,
 * humo) y fw_set_time_scale(0) para congelar todo.
 */
#include <fw/fw.h>
#include <stdio.h>

enum { MENU, JUEGO, PAUSA, FIN };      /* las escenas son numeros; MENU = 0 es la inicial */
#define METEOROS 7

static struct { float x, y, vel, radio; } met[METEOROS];
static float jx, jy, mon_x, mon_y;     /* jugador y moneda */
static int   vidas, puntos, record_, flip;
static float invencible;               /* segundos sin recibir golpes tras un choque */

static FwTexture slime, moneda;
static FwFont    titulo, letra;
static FwEmitter nieve, fuego_izq, fuego_der, boom, brillos, humo, fuegos_art;

static void nuevo_meteoro(int i)
{
    met[i].radio = fw_random_float(5, 11);
    met[i].x = fw_random_float(10, 310);
    met[i].y = -met[i].radio - fw_random_float(0, 160);
    met[i].vel = fw_random_float(40, 90);
}

static void nueva_moneda(void) { mon_x = fw_random_float(16, 296); mon_y = fw_random_float(40, 150); }

static void empezar_partida(void)
{
    jx = 152; jy = 150; vidas = 3; puntos = 0; invencible = 0; flip = FW_FLIP_NONE;
    for (int i = 0; i < METEOROS; i++) nuevo_meteoro(i);
    nueva_moneda();
    fw_emitter_clear(boom); fw_emitter_clear(brillos); fw_emitter_clear(humo);
}

static void actualizar_juego(void)
{
    float dt = fw_delta();
    float ax = fw_axis_x();
    jx = fw_clamp(jx + ax * 120 * dt, 0, 304);
    jy = fw_clamp(jy + fw_axis_y() * 120 * dt, 20, 164);
    if (ax < 0) flip = FW_FLIP_H;
    if (ax > 0) flip = FW_FLIP_NONE;
    if (ax != 0 || fw_axis_y() != 0) {                 /* estela de brillos al moverse */
        fw_emitter_set_position(brillos, jx + 8, jy + 14);
        fw_emitter_burst(brillos, 1);
    }
    if (invencible > 0) invencible -= dt;

    for (int i = 0; i < METEOROS; i++) {
        met[i].y += met[i].vel * dt;
        if (fw_random_int(0, 2) == 0) {                /* un mismo emisor deja humo detras de todos */
            fw_emitter_set_position(humo, met[i].x, met[i].y - met[i].radio);
            fw_emitter_burst(humo, 1);
        }
        if (met[i].y - met[i].radio > 180) { nuevo_meteoro(i); puntos++; }
        if (invencible <= 0 && fw_circles_overlap(jx + 8, jy + 10, 6, met[i].x, met[i].y, met[i].radio)) {
            fw_emitter_set_position(boom, met[i].x, met[i].y);
            fw_emitter_burst(boom, 60);
            nuevo_meteoro(i);
            vidas--;
            invencible = 1.0f;
            if (vidas == 0) fw_scene_go(FIN);
        }
    }
    if (fw_circles_overlap(jx + 8, jy + 10, 8, mon_x + 8, mon_y + 8, 7)) {
        fw_emitter_set_position(brillos, mon_x + 8, mon_y + 8);
        fw_emitter_burst(brillos, 30);
        puntos += 5;
        nueva_moneda();
    }
}

static void dibujar_juego(void)
{
    char hud[48];
    fw_draw_texture(moneda, mon_x, mon_y);
    fw_emitter_draw(humo);
    for (int i = 0; i < METEOROS; i++) {
        fw_fill_circle(met[i].x, met[i].y, met[i].radio, fw_rgb(120, 80, 60));
        fw_fill_circle(met[i].x - met[i].radio * 0.3f, met[i].y - met[i].radio * 0.3f, met[i].radio * 0.4f, fw_rgb(150, 105, 80));
    }
    /* parpadea mientras es invencible */
    if (invencible <= 0 || (int)(fw_time() * 12) % 2 == 0)
        fw_draw_frame(slime, 16, 16, (int)(fw_time() * 8) % 4, jx, jy, flip);
    fw_emitter_draw(brillos);
    fw_emitter_draw(boom);
    snprintf(hud, sizeof hud, "Puntos: %d", puntos);
    fw_draw_text(letra, hud, 6, 4, FW_WHITE);
    for (int i = 0; i < vidas; i++) fw_fill_circle(306 - i * 12.0f, 11, 4, FW_RED);
}

int main(void)
{
    if (!fw_init("11 - Escenas y particulas", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(16, 18, 36));

    slime  = fw_texture_load("assets/slime.png");
    moneda = fw_texture_load("assets/moneda.png");
    titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 26);
    letra  = fw_font_load("assets/DejaVuSans.ttf", 11);
    if (!slime || !moneda || !titulo || !letra) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    /* Particulas: un preset y, si hace falta, ajustes */
    nieve = fw_emitter_create(FW_PARTICLES_SNOW);
    fw_emitter_set_position(nieve, 160, -5);
    fuego_izq = fw_emitter_create(FW_PARTICLES_FIRE);
    fw_emitter_set_position(fuego_izq, 40, 120);
    fuego_der = fw_emitter_create(FW_PARTICLES_FIRE);
    fw_emitter_set_position(fuego_der, 280, 120);
    boom = fw_emitter_create(FW_PARTICLES_EXPLOSION);
    brillos = fw_emitter_create(FW_PARTICLES_SPARKLE);
    humo = fw_emitter_create(FW_PARTICLES_SMOKE);
    fw_emitter_set_rate(humo, 0);                     /* sin emision propia: lo manejamos a mano */
    fw_emitter_set_life(humo, 0.4f, 0.8f);
    fuegos_art = fw_emitter_create(FW_PARTICLES_EXPLOSION);
    fw_emitter_set_gravity(fuegos_art, 0, 40);
    fw_emitter_set_life(fuegos_art, 0.8f, 1.4f);

    float proximo_fuego = 0;

    while (fw_frame()) {
        switch (fw_scene_current()) {

        case MENU:
            fw_emitter_draw(nieve);
            fw_fill_rect(36, 120, 8, 30, fw_rgb(90, 60, 40));      /* antorchas */
            fw_fill_rect(276, 120, 8, 30, fw_rgb(90, 60, 40));
            fw_emitter_draw(fuego_izq);
            fw_emitter_draw(fuego_der);
            fw_draw_text_aligned(titulo, "METEOROS", 160, 40, FW_ALIGN_CENTER, FW_YELLOW);
            if ((int)(fw_scene_time() * 2) % 2 == 0)
                fw_draw_text_aligned(letra, "Enter para jugar", 160, 100, FW_ALIGN_CENTER, FW_WHITE);
            if (record_ > 0) {
                char r[32];
                snprintf(r, sizeof r, "Record: %d", record_);
                fw_draw_text_aligned(letra, r, 160, 150, FW_ALIGN_CENTER, FW_GRAY);
            }
            if (fw_was_key_pressed(FW_KEY_ENTER)) fw_scene_go(JUEGO);
            if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
            break;

        case JUEGO:
            if (fw_scene_entered()) empezar_partida();       /* solo al llegar desde el menu/fin */
            actualizar_juego();
            dibujar_juego();
            if (fw_was_key_pressed(FW_KEY_P) || fw_was_key_pressed(FW_KEY_ESCAPE)) {
                fw_set_time_scale(0);                        /* congela movimiento y particulas */
                fw_scene_push(PAUSA);
            }
            break;

        case PAUSA:
            dibujar_juego();                                 /* el juego de abajo, quieto */
            fw_fill_rect(0, 0, 320, 180, fw_rgba(0, 0, 0, 150));
            fw_draw_text_aligned(titulo, "PAUSA", 160, 60, FW_ALIGN_CENTER, FW_WHITE);
            fw_draw_text_aligned(letra, "P: seguir   Q: salir al menu", 160, 105, FW_ALIGN_CENTER, FW_GRAY);
            if (fw_was_key_pressed(FW_KEY_P) || fw_was_key_pressed(FW_KEY_ESCAPE)) {
                fw_set_time_scale(1);
                fw_scene_pop();
            } else if (fw_was_key_pressed(FW_KEY_Q)) {
                fw_set_time_scale(1);
                fw_scene_go(MENU);
            }
            break;

        case FIN:
            if (fw_scene_entered() && puntos > record_) record_ = puntos;
            proximo_fuego -= fw_delta();
            if (proximo_fuego <= 0) {                        /* fuegos artificiales de colores */
                proximo_fuego = 0.4f;
                FwColor c = fw_hsv(fw_random_float(0, 360), 0.7f, 1, 1);
                fw_emitter_set_colors(fuegos_art, c, c & 0xFFFFFF00u);
                fw_emitter_set_position(fuegos_art, fw_random_float(40, 280), fw_random_float(30, 90));
                fw_emitter_burst(fuegos_art, 50);
            }
            fw_emitter_draw(fuegos_art);
            {
                char r[48];
                fw_draw_text_aligned(titulo, "FIN", 160, 50, FW_ALIGN_CENTER, FW_RED);
                snprintf(r, sizeof r, "Puntos: %d   Record: %d", puntos, record_);
                fw_draw_text_aligned(letra, r, 160, 100, FW_ALIGN_CENTER, FW_WHITE);
                fw_draw_text_aligned(letra, "Enter: volver al menu", 160, 130, FW_ALIGN_CENTER, FW_GRAY);
            }
            if (fw_was_key_pressed(FW_KEY_ENTER)) fw_scene_go(MENU);
            break;
        }
    }

    fw_shutdown();
    return 0;
}
