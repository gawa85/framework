/*
 * Ejemplo 24 - Luces y sombras (mazmorra estilo rol de accion)
 *
 * Una cueva generada (fw_grid_cave) a oscuras: solo se ve lo iluminado.
 * Tu antorcha titila (ruido) y la linterna apunta al mouse (luz en cono).
 * Las paredes se iluminan de frente y tiran sombra detras. Hay braseros de
 * colores por el mapa y fantasmas que te persiguen SOLO si estas iluminado
 * (fw_light_level): apaga la linterna para esconderte.
 *
 *   WASD   moverse
 *   Mouse  apuntar la linterna
 *   F      linterna si/no
 *   L      luces si/no
 *   Q      sombras si/no
 *   F1     depuracion
 *
 * Novedades: fw_light_set_ambient, fw_light_add, fw_light_add_cone,
 * fw_light_add_occluder_grid, fw_light_draw, fw_light_level, fw_noise.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define CASILLA       16                   /* pixeles */
#define COLUMNAS      60
#define FILAS         40
#define NUM_BRASEROS  10
#define NUM_FANTASMAS 6
#define VEL_JUGADOR   70                   /* pixeles por segundo */
#define VEL_PERSIGUE  38                   /* fantasma que te vio */
#define VEL_PASEO     15                   /* fantasma que da vueltas */
#define LUZ_DELATA    0.35f                /* con mas luz que esta, te ven */
#define VISTA         220                  /* hasta donde ven los fantasmas, en pixeles */
#define NOCHE         fw_rgb(18, 18, 32)   /* la luz de ambiente */

typedef struct {
    float   x, y;
    FwColor color;
} Brasero;

typedef struct {
    float x, y;
} Fantasma;

static FwGrid   mapa;
static float    jugador_x, jugador_y;
static Brasero  braseros[NUM_BRASEROS];
static Fantasma fantasmas[NUM_FANTASMAS];
static bool     linterna = true;
static bool     luces = true;            /* false: todo iluminado, como de dia */
static bool     sombras = true;

static bool libre(float x, float y)
{
    return fw_grid_is(mapa, (int)floorf(x / CASILLA), (int)floorf(y / CASILLA), ".");
}

/* Un lugar al azar sin pared: el centro de una casilla libre. */
static void lugar_libre(float *x, float *y)
{
    do {
        *x = fw_random_float(0, COLUMNAS * CASILLA);
        *y = fw_random_float(0, FILAS * CASILLA);
    } while (!libre(*x, *y));
    *x = (floorf(*x / CASILLA) + 0.5f) * CASILLA;
    *y = (floorf(*y / CASILLA) + 0.5f) * CASILLA;
}

static void crear_cueva(void)
{
    mapa = fw_grid_create(COLUMNAS, FILAS, '#');
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
    fw_grid_cave(mapa, 11, 0.44f, "#", ".", 5);   /* 44% de pared al empezar, 5 pasadas */
    fw_grid_set_color(mapa, "#", fw_rgb(95, 85, 80));
    fw_grid_set_color(mapa, ".", fw_rgb(150, 135, 110));
}

/* El jugador, los braseros (de un color al azar) y los fantasmas. */
static void repartir_todo(void)
{
    fw_random_seed(5);                           /* siempre el mismo reparto */
    lugar_libre(&jugador_x, &jugador_y);
    for (int i = 0; i < NUM_BRASEROS; i++) {
        lugar_libre(&braseros[i].x, &braseros[i].y);
        braseros[i].color = fw_hsv(fw_random_float(0, 360), 0.6f, 1, 1);
    }
    for (int i = 0; i < NUM_FANTASMAS; i++)
        lugar_libre(&fantasmas[i].x, &fantasmas[i].y);
}

static void cambiar_luces(void)
{
    luces = !luces;
    if (luces)
        fw_light_set_ambient(NOCHE);
    else
        fw_light_set_ambient(FW_WHITE);
}

static void cambiar_sombras(void)
{
    sombras = !sombras;
    fw_light_set_shadows(sombras);
}

/* Sin atravesar paredes: cada eje por separado, para deslizarse por ellas. */
static void mover_jugador(float dt)
{
    float paso_x = fw_axis_x() * VEL_JUGADOR * dt;
    float paso_y = fw_axis_y() * VEL_JUGADOR * dt;
    if (libre(jugador_x + paso_x, jugador_y))
        jugador_x += paso_x;
    if (libre(jugador_x, jugador_y + paso_y))
        jugador_y += paso_y;
}

/* Las luces se ponen de nuevo en cada frame, con lo que las tapa. */
static void poner_luces(float t)
{
    float mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
    float mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    float apunta = fw_angle_to(jugador_x, jugador_y, mouse_x, mouse_y);

    fw_light_add_occluder_grid(mapa, "#");
    float titila = 0.85f + 0.3f * fw_noise(t * 4, 0);
    fw_light_add(jugador_x, jugador_y, 90 * titila, fw_rgba(255, 190, 120, 230));
    if (linterna)
        fw_light_add_cone(jugador_x, jugador_y, 230, fw_rgba(255, 255, 230, 255), apunta, 22);
    for (int i = 0; i < NUM_BRASEROS; i++) {
        float radio = 70 + 6 * fw_noise(t * 3, (float)i);
        fw_light_add(braseros[i].x, braseros[i].y, radio, braseros[i].color);
    }
}

/* Te ve si estas iluminado y cerca. */
static bool te_ve(const Fantasma *fantasma, float luz)
{
    float distancia = fw_distance(fantasma->x, fantasma->y, jugador_x, jugador_y);
    return luz > LUZ_DELATA && distancia < VISTA;
}

static void mover_fantasmas(float luz, float t, float dt)
{
    for (int i = 0; i < NUM_FANTASMAS; i++) {
        Fantasma *fantasma = &fantasmas[i];
        float angulo;
        float velocidad;
        if (te_ve(fantasma, luz)) {
            angulo = fw_angle_to(fantasma->x, fantasma->y, jugador_x, jugador_y);
            velocidad = VEL_PERSIGUE * dt;
        } else {
            angulo = fw_noise(t * 0.3f, (float)i * 10) * 720;   /* vueltas suaves al azar */
            velocidad = VEL_PASEO * dt;
        }
        float nueva_x = fantasma->x + fw_dir_x(angulo) * velocidad;
        float nueva_y = fantasma->y + fw_dir_y(angulo) * velocidad;
        if (libre(nueva_x, nueva_y)) {
            fantasma->x = nueva_x;
            fantasma->y = nueva_y;
        }
    }
}

static void dibujar_braseros(float t)
{
    for (int i = 0; i < NUM_BRASEROS; i++) {
        float x = braseros[i].x;
        float y = braseros[i].y;
        float llama = 2.5f + fw_noise(t * 8, (float)i);
        fw_fill_circle(x, y, 4, fw_rgb(60, 50, 40));
        fw_fill_circle(x, y - 2, llama, braseros[i].color);
    }
}

/* Rojos si te estan viendo. */
static void dibujar_fantasmas(float luz)
{
    for (int i = 0; i < NUM_FANTASMAS; i++) {
        FwColor color = fw_rgb(200, 220, 255);
        if (te_ve(&fantasmas[i], luz))
            color = fw_rgb(255, 120, 120);
        float x = fantasmas[i].x;
        float y = fantasmas[i].y;
        fw_fill_circle(x, y, 6, color);
        fw_fill_rect(x - 6, y, 12, 6, color);
    }
}

/* Cuanta luz te da, con una barra que se pone roja cuando te pueden ver. */
static void dibujar_interfaz(float luz)
{
    char texto[96];
    snprintf(texto, sizeof texto, "Luz sobre vos %3.0f%%", luz * 100);
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    FwColor color = fw_rgb(120, 200, 120);
    if (luz > LUZ_DELATA)
        color = fw_rgb(255, 120, 90);
    fw_fill_rect(150, 5, 80 * luz, 6, color);
    fw_draw_rect(150, 5, 80, 6, FW_WHITE);
    fw_draw_debug_text("WASD  F: linterna  L: luces  Q: sombras", 4, 260, fw_rgb(200, 200, 210));
}

int main(void)
{
    if (!fw_init("24 - Luces y sombras", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(0, 0, 0));
    crear_cueva();
    repartir_todo();
    fw_camera_set_bounds(0, 0, COLUMNAS * CASILLA, FILAS * CASILLA);
    fw_light_set_ambient(NOCHE);

    while (fw_frame()) {
        float dt = fw_delta();
        float t = (float)fw_time();

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_F))      linterna = !linterna;
        if (fw_was_key_pressed(FW_KEY_L))      cambiar_luces();
        if (fw_was_key_pressed(FW_KEY_Q))      cambiar_sombras();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();

        /* logica */
        mover_jugador(dt);
        fw_camera_follow(jugador_x, jugador_y, 8);
        poner_luces(t);
        float luz = fw_light_level(jugador_x, jugador_y);
        mover_fantasmas(luz, t, dt);

        /* dibujo */
        fw_grid_draw(mapa);
        dibujar_braseros(t);
        dibujar_fantasmas(luz);
        fw_fill_circle(jugador_x, jugador_y, 5, fw_rgb(240, 210, 80));
        fw_light_draw();                 /* oscurece todo lo dibujado hasta aca */

        /* interfaz: sin oscurecer y sin camara */
        fw_camera_reset();
        dibujar_interfaz(luz);
    }

    fw_shutdown();
    return 0;
}
