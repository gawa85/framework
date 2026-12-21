/*
 * Ejemplo 11 - Escenas y particulas
 *
 * Un mini juego completo: MENU -> JUEGO -> (PAUSA) -> FIN -> MENU.
 * Esquiva los meteoros y junta monedas.
 *
 *   Flechas / WASD / stick   mover al slime
 *   Enter                    jugar / volver al menu
 *   P o Escape               pausa
 *   Q (en pausa)             salir al menu
 *
 * Novedades: fw_scene_go / fw_scene_current / fw_scene_entered (pantallas
 * con fundido), fw_scene_push / fw_scene_pop / fw_scene_below (pausa encima
 * del juego congelado), fw_emitter_* (nieve, fuego, explosiones, brillos,
 * humo) y fw_set_time_scale(0) para congelar todo.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

/* las escenas son numeros; MENU = 0 es la inicial */
enum { MENU, JUEGO, PAUSA, FIN };

#define ANCHO               320     /* pantalla logica */
#define ALTO                180
#define CANTIDAD_METEOROS   7
#define VELOCIDAD           120     /* del jugador, en pixeles por segundo */
#define VIDAS_INICIALES     3
#define PUNTOS_MONEDA       5
#define TIEMPO_INVENCIBLE   1.0f    /* segundos sin recibir golpes tras un choque */
#define ESPERA_ENTRE_FUEGOS 0.4f    /* segundos entre fuegos artificiales */

typedef struct {
    float x, y;
    float velocidad;            /* pixeles por segundo, hacia abajo */
    float radio;
} Meteoro;

static Meteoro meteoros[CANTIDAD_METEOROS];
static float   jugador_x, jugador_y;  /* esquina del slime */
static int     flip;                  /* hacia donde mira el slime */
static float   moneda_x, moneda_y;
static int     vidas;
static int     puntos;
static int     mejor_puntaje;
static float   invencible;            /* segundos que le quedan sin recibir golpes */
static float   espera_fuegos;         /* segundos hasta el proximo fuego artificial */

static FwTexture slime;
static FwTexture moneda;
static FwFont    titulo;
static FwFont    letra;

static FwEmitter nieve;
static FwEmitter fuego_izquierdo;
static FwEmitter fuego_derecho;
static FwEmitter explosion;
static FwEmitter brillos;
static FwEmitter humo;
static FwEmitter fuegos_artificiales;

/* Arriba de la pantalla, a una altura al azar para que no caigan todos juntos. */
static void nuevo_meteoro(Meteoro *meteoro)
{
    meteoro->radio = fw_random_float(5, 11);
    meteoro->x = fw_random_float(10, 310);
    meteoro->y = -meteoro->radio - fw_random_float(0, 160);
    meteoro->velocidad = fw_random_float(40, 90);
}

static void nueva_moneda(void)
{
    moneda_x = fw_random_float(16, 296);
    moneda_y = fw_random_float(40, 150);
}

static bool cargar_archivos(void)
{
    slime  = fw_texture_load("assets/slime.png");
    moneda = fw_texture_load("assets/moneda.png");
    titulo = fw_font_load("assets/DejaVuSans-Bold.ttf", 26);
    letra  = fw_font_load("assets/DejaVuSans.ttf", 11);
    return slime && moneda && titulo && letra;
}

/* Cada emisor sale de un preset y, si hace falta, se ajusta. */
static void crear_particulas(void)
{
    nieve = fw_emitter_create(FW_PARTICLES_SNOW);
    fw_emitter_set_position(nieve, 160, -5);
    fuego_izquierdo = fw_emitter_create(FW_PARTICLES_FIRE);
    fw_emitter_set_position(fuego_izquierdo, 40, 120);
    fuego_derecho = fw_emitter_create(FW_PARTICLES_FIRE);
    fw_emitter_set_position(fuego_derecho, 280, 120);
    explosion = fw_emitter_create(FW_PARTICLES_EXPLOSION);
    brillos = fw_emitter_create(FW_PARTICLES_SPARKLE);

    humo = fw_emitter_create(FW_PARTICLES_SMOKE);
    fw_emitter_set_rate(humo, 0);         /* sin emision propia: lo manejamos a mano */
    fw_emitter_set_life(humo, 0.4f, 0.8f);

    fuegos_artificiales = fw_emitter_create(FW_PARTICLES_EXPLOSION);
    fw_emitter_set_gravity(fuegos_artificiales, 0, 40);
    fw_emitter_set_life(fuegos_artificiales, 0.8f, 1.4f);
}

static void empezar_partida(void)
{
    jugador_x = 152;
    jugador_y = 150;
    vidas = VIDAS_INICIALES;
    puntos = 0;
    invencible = 0;
    flip = FW_FLIP_NONE;
    for (int i = 0; i < CANTIDAD_METEOROS; i++)
        nuevo_meteoro(&meteoros[i]);
    nueva_moneda();
    fw_emitter_clear(explosion);
    fw_emitter_clear(brillos);
    fw_emitter_clear(humo);
}

static void mover_jugador(void)
{
    float eje_x = fw_axis_x();
    float eje_y = fw_axis_y();
    float paso = VELOCIDAD * fw_delta();
    jugador_x = fw_clamp(jugador_x + eje_x * paso, 0, 304);
    jugador_y = fw_clamp(jugador_y + eje_y * paso, 20, 164);
    if (eje_x < 0)
        flip = FW_FLIP_H;
    if (eje_x > 0)
        flip = FW_FLIP_NONE;

    /* estela de brillos al moverse */
    if (eje_x != 0 || eje_y != 0) {
        fw_emitter_set_position(brillos, jugador_x + 8, jugador_y + 14);
        fw_emitter_burst(brillos, 1);
    }
    if (invencible > 0)
        invencible -= fw_delta();
}

static void mover_meteoros(void)
{
    for (int i = 0; i < CANTIDAD_METEOROS; i++) {
        Meteoro *meteoro = &meteoros[i];
        meteoro->y += meteoro->velocidad * fw_delta();

        /* un mismo emisor deja humo detras de todos */
        if (fw_random_int(0, 2) == 0) {
            fw_emitter_set_position(humo, meteoro->x, meteoro->y - meteoro->radio);
            fw_emitter_burst(humo, 1);
        }

        /* el que sale por abajo vuelve a caer y da un punto */
        if (meteoro->y - meteoro->radio > ALTO) {
            nuevo_meteoro(meteoro);
            puntos++;
        }

        bool choca = fw_circles_overlap(jugador_x + 8, jugador_y + 10, 6,
                                        meteoro->x, meteoro->y, meteoro->radio);
        if (invencible <= 0 && choca) {
            fw_emitter_set_position(explosion, meteoro->x, meteoro->y);
            fw_emitter_burst(explosion, 60);
            nuevo_meteoro(meteoro);
            vidas--;
            invencible = TIEMPO_INVENCIBLE;
            if (vidas == 0)
                fw_scene_go(FIN);
        }
    }
}

static void juntar_moneda(void)
{
    float centro_x = moneda_x + 8;
    float centro_y = moneda_y + 8;
    if (!fw_circles_overlap(jugador_x + 8, jugador_y + 10, 8, centro_x, centro_y, 7))
        return;
    fw_emitter_set_position(brillos, centro_x, centro_y);
    fw_emitter_burst(brillos, 30);
    puntos += PUNTOS_MONEDA;
    nueva_moneda();
}

static void dibujar_juego(void)
{
    fw_draw_texture(moneda, moneda_x, moneda_y);
    fw_emitter_draw(humo);
    for (int i = 0; i < CANTIDAD_METEOROS; i++) {
        Meteoro *meteoro = &meteoros[i];
        float radio = meteoro->radio;
        fw_fill_circle(meteoro->x, meteoro->y, radio, fw_rgb(120, 80, 60));
        /* un reflejo mas claro arriba a la izquierda */
        float reflejo_x = meteoro->x - radio * 0.3f;
        float reflejo_y = meteoro->y - radio * 0.3f;
        fw_fill_circle(reflejo_x, reflejo_y, radio * 0.4f, fw_rgb(150, 105, 80));
    }

    /* parpadea mientras es invencible */
    bool visible = invencible <= 0 || (int)(fw_time() * 12) % 2 == 0;
    if (visible) {
        int cuadro = (int)(fw_time() * 8) % 4;
        fw_draw_frame(slime, 16, 16, cuadro, jugador_x, jugador_y, flip);
    }
    fw_emitter_draw(brillos);
    fw_emitter_draw(explosion);

    char texto[48];
    snprintf(texto, sizeof texto, "Puntos: %d", puntos);
    fw_draw_text(letra, texto, 6, 4, FW_WHITE);
    for (int i = 0; i < vidas; i++)
        fw_fill_circle(306 - i * 12.0f, 11, 4, FW_RED);
}

static void escena_menu(void)
{
    fw_emitter_draw(nieve);
    fw_fill_rect(36, 120, 8, 30, fw_rgb(90, 60, 40));      /* antorchas */
    fw_fill_rect(276, 120, 8, 30, fw_rgb(90, 60, 40));
    fw_emitter_draw(fuego_izquierdo);
    fw_emitter_draw(fuego_derecho);
    fw_draw_text_aligned(titulo, "METEOROS", 160, 40, FW_ALIGN_CENTER, FW_YELLOW);

    /* parpadea: medio segundo si, medio segundo no */
    if ((int)(fw_scene_time() * 2) % 2 == 0)
        fw_draw_text_aligned(letra, "Enter para jugar", 160, 100, FW_ALIGN_CENTER, FW_WHITE);
    if (mejor_puntaje > 0) {
        char texto[32];
        snprintf(texto, sizeof texto, "Record: %d", mejor_puntaje);
        fw_draw_text_aligned(letra, texto, 160, 150, FW_ALIGN_CENTER, FW_GRAY);
    }

    if (fw_was_key_pressed(FW_KEY_ENTER))  fw_scene_go(JUEGO);
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
}

static void escena_juego(void)
{
    /* solo al llegar desde el menu o el fin, no al volver de la pausa */
    if (fw_scene_entered())
        empezar_partida();
    mover_jugador();
    mover_meteoros();
    juntar_moneda();
    dibujar_juego();

    if (fw_was_key_pressed(FW_KEY_P) || fw_was_key_pressed(FW_KEY_ESCAPE)) {
        fw_set_time_scale(0);           /* congela movimiento y particulas */
        fw_scene_push(PAUSA);
    }
}

static void escena_pausa(void)
{
    if (fw_scene_below() == JUEGO)      /* la escena que quedo abajo de la pausa */
        dibujar_juego();                /* congelada: fw_set_time_scale(0) */
    fw_fill_rect(0, 0, ANCHO, ALTO, fw_rgba(0, 0, 0, 150));
    fw_draw_text_aligned(titulo, "PAUSA", 160, 60, FW_ALIGN_CENTER, FW_WHITE);
    fw_draw_text_aligned(letra, "P: seguir   Q: salir al menu", 160, 105, FW_ALIGN_CENTER, FW_GRAY);

    if (fw_was_key_pressed(FW_KEY_P) || fw_was_key_pressed(FW_KEY_ESCAPE)) {
        fw_set_time_scale(1);
        fw_scene_pop();
    } else if (fw_was_key_pressed(FW_KEY_Q)) {
        fw_set_time_scale(1);
        fw_scene_go(MENU);
    }
}

/* Un fuego artificial de un color al azar, en un lugar al azar. */
static void lanzar_fuego_artificial(void)
{
    FwColor color = fw_hsv(fw_random_float(0, 360), 0.7f, 1, 1);
    FwColor apagado = color & 0xFFFFFF00u;          /* el mismo color, transparente */
    fw_emitter_set_colors(fuegos_artificiales, color, apagado);
    fw_emitter_set_position(fuegos_artificiales, fw_random_float(40, 280), fw_random_float(30, 90));
    fw_emitter_burst(fuegos_artificiales, 50);
}

static void escena_fin(void)
{
    if (fw_scene_entered() && puntos > mejor_puntaje)
        mejor_puntaje = puntos;

    espera_fuegos -= fw_delta();
    if (espera_fuegos <= 0) {
        espera_fuegos = ESPERA_ENTRE_FUEGOS;
        lanzar_fuego_artificial();
    }
    fw_emitter_draw(fuegos_artificiales);

    char texto[48];
    snprintf(texto, sizeof texto, "Puntos: %d   Record: %d", puntos, mejor_puntaje);
    fw_draw_text_aligned(titulo, "FIN", 160, 50, FW_ALIGN_CENTER, FW_RED);
    fw_draw_text_aligned(letra, texto, 160, 100, FW_ALIGN_CENTER, FW_WHITE);
    fw_draw_text_aligned(letra, "Enter: volver al menu", 160, 130, FW_ALIGN_CENTER, FW_GRAY);

    if (fw_was_key_pressed(FW_KEY_ENTER)) fw_scene_go(MENU);
}

int main(void)
{
    if (!fw_init("11 - Escenas y particulas", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(16, 18, 36));

    if (!cargar_archivos()) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    crear_particulas();

    /* cada frame corre solo la escena actual */
    while (fw_frame()) {
        switch (fw_scene_current()) {
        case MENU:
            escena_menu();
            break;
        case JUEGO:
            escena_juego();
            break;
        case PAUSA:
            escena_pausa();
            break;
        case FIN:
            escena_fin();
            break;
        }
    }

    fw_shutdown();
    return 0;
}
