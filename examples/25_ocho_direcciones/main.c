/*
 * Ejemplo 25 - Animaciones en 8 direcciones (estilo rol de accion)
 *
 * Un heroe camina y ataca en 8 direcciones entre esqueletos que pasean.
 *
 *   Click (o mantener)   caminar hasta ahi
 *   WASD                 caminar
 *   Click derecho        atacar hacia el mouse
 *   Espacio              atacar hacia el mouse
 *
 * assets/heroe.png tiene una FILA POR DIRECCION (S, SO, O, NO, N, NE, E, SE);
 * columnas 0..3 caminar y 4..6 atacar (generada con generar_sprites.py).
 * assets/esqueleto.png tiene solo 5 filas (S, SO, O, NO, N): el lado derecho
 * se dibuja ESPEJANDO el izquierdo. Media hoja menos de dibujo. Se tapan
 * bien entre ellos porque se dibujan ordenados por los pies (fw_sort).
 *
 * Novedades: fw_anim_set_directions, fw_anim_add_directional, fw_anim_face,
 * fw_anim_direction, fw_anim_flip.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define NUM_ESQUELETOS 6
#define ANCHO_CUADRO   24      /* de cada cuadro de las hojas, en pixeles */
#define ALTO_CUADRO    32
#define VEL_HEROE      80      /* pixeles por segundo */
#define VEL_ESQUELETO  30
#define ANCHO_MUNDO    640     /* el piso, en pixeles */
#define ALTO_MUNDO     480

/* Como las numera fw_anim_direction: 0 = este y sigue cada 45 grados. */
static const char *NOMBRE_DIRECCION[8] = { "E", "SE", "S", "SO", "O", "NO", "N", "NE" };

typedef struct {
    float      x, y;
    float      destino_x, destino_y;
    float      espera;               /* segundos que le quedan de descanso */
    FwAnimator anim;
} Esqueleto;

static FwAnimator heroe;
static float      heroe_x = 320, heroe_y = 240;
static float      destino_x = 320, destino_y = 240;   /* a donde camina el heroe */
static Esqueleto  esqueletos[NUM_ESQUELETOS];
static FwGrid     piso;

static void crear_heroe(FwTexture hoja)
{
    heroe = fw_anim_create(hoja, ANCHO_CUADRO, ALTO_CUADRO);
    fw_anim_set_directions(heroe, "S,SO,O,NO,N,NE,E,SE");   /* una fila por direccion */
    fw_anim_add_directional(heroe, "quieto", 0, 0, 1, 1, FW_TRUE);
    fw_anim_add_directional(heroe, "caminar", 0, 0, 4, 9, FW_TRUE);
    fw_anim_add_directional(heroe, "atacar", 0, 4, 3, 14, FW_FALSE);
    fw_anim_play(heroe, "quieto");
}

static void crear_esqueletos(FwTexture hoja)
{
    for (int i = 0; i < NUM_ESQUELETOS; i++) {
        Esqueleto *esqueleto = &esqueletos[i];
        esqueleto->x = fw_random_float(60, 580);
        esqueleto->destino_x = esqueleto->x;
        esqueleto->y = fw_random_float(60, 420);
        esqueleto->destino_y = esqueleto->y;
        esqueleto->espera = fw_random_float(0, 2);
        esqueleto->anim = fw_anim_create(hoja, ANCHO_CUADRO, ALTO_CUADRO);
        fw_anim_set_directions(esqueleto->anim, "S,SO,O,NO,N");   /* el resto, espejado */
        fw_anim_add_directional(esqueleto->anim, "quieto", 0, 0, 1, 1, FW_TRUE);
        fw_anim_add_directional(esqueleto->anim, "caminar", 0, 0, 4, 6, FW_TRUE);
    }
}

/* Piso a cuadros con una grilla de dos colores. */
static void crear_piso(void)
{
    piso = fw_grid_create(40, 30, '.');
    fw_grid_set_cell_size(piso, 16, 16);
    for (int f = 0; f < 30; f++) {
        for (int c = 0; c < 40; c++) {
            if ((c + f) % 2)
                fw_grid_set(piso, c, f, ',');
        }
    }
    fw_grid_set_color(piso, ".", fw_rgb(86, 110, 70));
    fw_grid_set_color(piso, ",", fw_rgb(80, 102, 64));
}

/* Un ataque empezado no se corta: hasta que termina, no camina ni ataca. */
static bool esta_atacando(void)
{
    return strcmp(fw_anim_current(heroe), "atacar") == 0 && !fw_anim_finished(heroe);
}

static void atacar(float mouse_x, float mouse_y)
{
    fw_anim_face(heroe, mouse_x - heroe_x, mouse_y - heroe_y);   /* hacia el mouse */
    fw_anim_play(heroe, "atacar");
    fw_anim_restart(heroe);
    destino_x = heroe_x;                    /* al terminar, se queda donde esta */
    destino_y = heroe_y;
}

/* Con el mouse apretado va hacia el mouse; con WASD, hacia donde apunten las
 * teclas. Siempre mira hacia donde camina. */
static void caminar_heroe(float mouse_x, float mouse_y, float dt)
{
    if (fw_is_mouse_down(FW_MOUSE_LEFT)) {
        destino_x = mouse_x;
        destino_y = mouse_y;
    }
    float eje_x = fw_axis_x();
    float eje_y = fw_axis_y();
    if (eje_x != 0 || eje_y != 0) {
        destino_x = heroe_x + eje_x * 20;
        destino_y = heroe_y + eje_y * 20;
    }

    float paso = VEL_HEROE * dt;
    float nueva_x = fw_move_towards_x(heroe_x, heroe_y, destino_x, destino_y, paso);
    float nueva_y = fw_move_towards_y(heroe_x, heroe_y, destino_x, destino_y, paso);
    fw_anim_face(heroe, nueva_x - heroe_x, nueva_y - heroe_y);
    if (nueva_x != heroe_x || nueva_y != heroe_y)
        fw_anim_play(heroe, "caminar");
    else
        fw_anim_play(heroe, "quieto");
    heroe_x = fw_clamp(nueva_x, 12, 628);   /* sin salirse del piso */
    heroe_y = fw_clamp(nueva_y, 30, 476);
}

/* Descansa un rato, camina hasta su destino y elige otro lugar cerca. */
static void mover_esqueleto(Esqueleto *esqueleto, float dt)
{
    esqueleto->espera -= dt;
    if (esqueleto->espera > 0) {
        fw_anim_play(esqueleto->anim, "quieto");
        return;
    }
    float x = esqueleto->x;
    float y = esqueleto->y;
    float paso = VEL_ESQUELETO * dt;
    float nueva_x = fw_move_towards_x(x, y, esqueleto->destino_x, esqueleto->destino_y, paso);
    float nueva_y = fw_move_towards_y(x, y, esqueleto->destino_x, esqueleto->destino_y, paso);
    fw_anim_face(esqueleto->anim, nueva_x - x, nueva_y - y);
    fw_anim_play(esqueleto->anim, "caminar");
    esqueleto->x = nueva_x;
    esqueleto->y = nueva_y;

    bool llego = nueva_x == esqueleto->destino_x && nueva_y == esqueleto->destino_y;
    if (llego) {
        esqueleto->espera = fw_random_float(0.5f, 2.5f);
        esqueleto->destino_x = fw_clamp(nueva_x + fw_random_float(-120, 120), 20, 620);
        esqueleto->destino_y = fw_clamp(nueva_y + fw_random_float(-90, 90), 40, 470);
    }
}

/* Ordenados por los pies (la y): el que esta mas abajo tapa al de arriba. */
static void dibujar_personajes(void)
{
    fw_sort_begin();
    for (int i = 0; i < NUM_ESQUELETOS; i++) {
        float x = esqueletos[i].x;
        float y = esqueletos[i].y;
        fw_sort_depth(y);
        /* sin FW_FLIP: el espejo de los esqueletos lo pone el animador */
        fw_anim_draw(esqueletos[i].anim, x - 12, y - 29, FW_FLIP_NONE);
    }
    fw_sort_depth(heroe_y);
    fw_anim_draw(heroe, heroe_x - 12, heroe_y - 29, FW_FLIP_NONE);
    fw_sort_end();
}

/* Las 8 direcciones, con la que mira el heroe resaltada. */
static void dibujar_brujula(void)
{
    fw_fill_circle(290, 150, 22, fw_rgba(0, 0, 0, 120));
    for (int d = 0; d < 8; d++) {
        float angulo = (float)d * 45;
        float punta_x = 290 + fw_dir_x(angulo) * 18;
        float punta_y = 150 + fw_dir_y(angulo) * 18;
        FwColor color = fw_rgba(255, 255, 255, 70);
        if (d == fw_anim_direction(heroe))
            color = fw_rgb(255, 220, 90);
        fw_draw_line(290, 150, punta_x, punta_y, color);
    }
}

static void dibujar_interfaz(void)
{
    dibujar_brujula();

    char texto[96];
    snprintf(texto, sizeof texto, "Heroe mira %s", NOMBRE_DIRECCION[fw_anim_direction(heroe)]);
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);

    FwAnimator primero = esqueletos[0].anim;
    const char *espejo = "";
    if (fw_anim_flip(primero))
        espejo = " (espejado)";
    snprintf(texto, sizeof texto, "Esqueleto: %s%s",
             NOMBRE_DIRECCION[fw_anim_direction(primero)], espejo);
    fw_draw_debug_text(texto, 4, 14, fw_rgb(230, 225, 200));
    fw_draw_debug_text("Click: ir  Der/Espacio: atacar", 4, 170, fw_rgb(220, 230, 210));
}

int main(void)
{
    if (!fw_init("25 - Ocho direcciones", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);

    FwTexture hoja_heroe = fw_texture_load("assets/heroe.png");
    FwTexture hoja_esqueleto = fw_texture_load("assets/esqueleto.png");
    if (!hoja_heroe || !hoja_esqueleto) {
        printf("Faltan imagenes: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    crear_heroe(hoja_heroe);
    crear_esqueletos(hoja_esqueleto);
    crear_piso();
    fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);

    while (fw_frame()) {
        float dt = fw_delta();
        float mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
        float mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());

        /* entrada */
        bool quiere_atacar = fw_was_mouse_pressed(FW_MOUSE_RIGHT)
                          || fw_was_key_pressed(FW_KEY_SPACE);
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();

        /* logica */
        if (!esta_atacando()) {
            if (quiere_atacar)
                atacar(mouse_x, mouse_y);
            else
                caminar_heroe(mouse_x, mouse_y, dt);
        }
        for (int i = 0; i < NUM_ESQUELETOS; i++)
            mover_esqueleto(&esqueletos[i], dt);

        /* dibujo */
        fw_camera_follow(heroe_x, heroe_y - 12, 6);
        fw_grid_draw(piso);
        if (fw_is_mouse_down(FW_MOUSE_LEFT))
            fw_draw_circle(destino_x, destino_y, 4, fw_rgba(255, 255, 255, 120));
        dibujar_personajes();

        /* interfaz */
        fw_camera_reset();
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
