/*
 * Ejemplo 38 - Hojas de sprites de Aseprite
 *
 * Un caballero camina y prueba la espada contra unos munecos de paja, en
 * una sala isometrica con antorchas. Todo el arte viene de Aseprite.
 *
 *   Flechas / WASD   caminar
 *   Espacio          atacar
 *   H                ver el origen y la zona de golpe
 *   Esc              salir
 *
 * assets/caballero.json es lo que exporta Aseprite (Archivo > Exportar hoja
 * de sprites, con "Etiquetas" y "Slices"). Cada etiqueta es una animacion
 * con sus tiempos por cuadro. Las que terminan en _S, _SO, _O, _NO o _N
 * forman una sola animacion de 5 direcciones: el lado derecho se espeja.
 * El slice "golpe" marca la punta de la espada solo en el cuadro que
 * lastima: el codigo no sabe nada de cuadros ni de pixeles de la hoja.
 * (assets/generar_assets.py dibuja las hojas en el mismo formato.)
 *
 * Novedades: fw_anim_load_aseprite, fw_anim_copy, fw_iso_draw_anim,
 * fw_anim_slice_has, fw_anim_slice_x, fw_anim_slice_y, fw_anim_slice_w,
 * fw_anim_slice_h, fw_anim_frame_changed, fw_anim_frame_index.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define LADO_SALA       10      /* casillas por lado */
#define NUM_MUNECOS     3
#define NUM_ANTORCHAS   4
#define VELOCIDAD       70      /* pixeles por segundo, en pantalla */
#define TIEMPO_SACUDIDA 0.3f    /* segundos que tiembla un muneco golpeado */
#define ANCHO_MUNECO    14      /* lo que ocupa en pantalla, en pixeles */
#define ALTO_MUNECO     26

typedef struct {
    float col, fila;
    float sacudida;            /* segundos que le quedan temblando */
    int   golpes;
} Muneco;

static FwAnimator caballero;
static float      caballero_x, caballero_y;   /* los pies, en pixeles del mundo */
static FwAnimator antorchas[NUM_ANTORCHAS];
static Muneco     munecos[NUM_MUNECOS];
static bool       ver_ayuda = false;          /* H: origen y zona de golpe */

/* Las antorchas son copias: comparten imagen y cuadros, cada una con su tiempo. */
static void crear_antorchas(FwAnimator antorcha)
{
    for (int i = 0; i < NUM_ANTORCHAS; i++) {
        antorchas[i] = fw_anim_copy(antorcha);
        fw_anim_play(antorchas[i], "arder");
        fw_anim_set_speed(antorchas[i], 0.8f + 0.15f * (float)i);   /* que no titilen juntas */
    }
}

static void crear_munecos(void)
{
    for (int i = 0; i < NUM_MUNECOS; i++) {
        munecos[i].col = 3.0f + 2.0f * (float)i;
        munecos[i].fila = 3.0f;
        munecos[i].sacudida = 0;
        munecos[i].golpes = 0;
    }
}

/* Un ataque empezado no se corta: hasta que termina, no camina. */
static bool esta_atacando(void)
{
    return strcmp(fw_anim_current(caballero), "atacar") == 0 && !fw_anim_finished(caballero);
}

/* Se mueve en pantalla y el animador elige la direccion (y el espejo). */
static void caminar(float dt)
{
    float eje_x = fw_axis_x();
    float eje_y = fw_axis_y();
    if (eje_x == 0 && eje_y == 0) {
        fw_anim_play(caballero, "quieto");
        return;
    }
    fw_anim_face(caballero, eje_x, eje_y);
    fw_anim_play(caballero, "caminar");
    float nueva_x = caballero_x + eje_x * VELOCIDAD * dt;
    float nueva_y = caballero_y + eje_y * VELOCIDAD * dt;
    float col = fw_iso_col_at(nueva_x, nueva_y);
    float fila = fw_iso_row_at(nueva_x, nueva_y);
    bool adentro = col > 0.3f && fila > 0.3f && col < LADO_SALA - 0.3f && fila < LADO_SALA - 0.3f;
    if (adentro) {
        caballero_x = nueva_x;
        caballero_y = nueva_y;
    }
}

/* El golpe cuenta una sola vez: cuando empieza el cuadro que tiene "golpe". */
static void revisar_golpe(void)
{
    if (!fw_anim_frame_changed(caballero) || !fw_anim_slice_has(caballero, "golpe"))
        return;
    float golpe_x = caballero_x + fw_anim_slice_x(caballero, "golpe");
    float golpe_y = caballero_y + fw_anim_slice_y(caballero, "golpe");
    float golpe_ancho = fw_anim_slice_w(caballero, "golpe");
    float golpe_alto = fw_anim_slice_h(caballero, "golpe");
    for (int i = 0; i < NUM_MUNECOS; i++) {
        Muneco *muneco = &munecos[i];
        float pies_x = fw_iso_to_world_x(muneco->col, muneco->fila, 0);
        float pies_y = fw_iso_to_world_y(muneco->col, muneco->fila, 0);
        bool toca = fw_rects_overlap(golpe_x, golpe_y, golpe_ancho, golpe_alto,
                                     pies_x - ANCHO_MUNECO / 2, pies_y - ALTO_MUNECO,
                                     ANCHO_MUNECO, ALTO_MUNECO);
        if (toca) {
            muneco->sacudida = TIEMPO_SACUDIDA;
            muneco->golpes++;
        }
    }
}

static void actualizar_munecos(float dt)
{
    for (int i = 0; i < NUM_MUNECOS; i++) {
        if (munecos[i].sacudida > 0)
            munecos[i].sacudida -= dt;
    }
}

/* Piso a cuadros y paredes al fondo, con dos antorchas en cada pared. */
static void dibujar_sala(void)
{
    for (int fila = 0; fila < LADO_SALA; fila++) {
        for (int col = 0; col < LADO_SALA; col++) {
            FwColor color = fw_rgb(92, 84, 76);
            if ((col + fila) % 2)
                color = fw_rgb(84, 76, 70);
            fw_iso_draw_diamond((float)col, (float)fila, 0, color, FW_TRUE);
        }
    }
    for (int i = 0; i < LADO_SALA; i++) {
        fw_iso_draw_box((float)i, -1, 0, 1, 30, fw_rgb(70, 64, 80));
        fw_iso_draw_box(-1, (float)i, 0, 1, 30, fw_rgb(62, 56, 72));
    }
    fw_iso_draw_anim(antorchas[0], 3, 0, 12, FW_FLIP_NONE);
    fw_iso_draw_anim(antorchas[1], 7, 0, 12, FW_FLIP_NONE);
    fw_iso_draw_anim(antorchas[2], 0, 3, 12, FW_FLIP_NONE);
    fw_iso_draw_anim(antorchas[3], 0, 7, 12, FW_FLIP_NONE);
}

/* Los munecos son cajas de color; el golpeado tiembla y se pone rojo. */
static void dibujar_munecos(void)
{
    for (int i = 0; i < NUM_MUNECOS; i++) {
        Muneco *muneco = &munecos[i];
        float temblor = 0;
        FwColor color = fw_rgb(200, 170, 90);
        if (muneco->sacudida > 0) {
            temblor = fw_random_float(-0.05f, 0.05f);
            color = fw_rgb(230, 90, 70);
        }
        fw_iso_draw_box(muneco->col - 0.5f + temblor, muneco->fila - 0.5f, 0, 0.4f, 24, color);
    }
}

/* El caballero, ordenado con todo lo demas por la profundidad de sus pies. */
static void dibujar_caballero(void)
{
    float col = fw_iso_col_at(caballero_x, caballero_y);
    float fila = fw_iso_row_at(caballero_x, caballero_y);
    fw_iso_draw_anim(caballero, col - 0.5f, fila - 0.5f, 0, FW_FLIP_NONE);
}

static void dibujar_ayuda(void)
{
    fw_draw_circle(caballero_x, caballero_y, 2, fw_rgb(90, 200, 255));
    if (fw_anim_slice_has(caballero, "golpe")) {
        float x = caballero_x + fw_anim_slice_x(caballero, "golpe");
        float y = caballero_y + fw_anim_slice_y(caballero, "golpe");
        float ancho = fw_anim_slice_w(caballero, "golpe");
        float alto = fw_anim_slice_h(caballero, "golpe");
        fw_draw_rect(x, y, ancho, alto, fw_rgb(255, 60, 60));
    }
}

static void dibujar_interfaz(void)
{
    char texto[96];
    snprintf(texto, sizeof texto, "Animacion: %s  cuadro %d",
             fw_anim_current(caballero), fw_anim_frame_index(caballero));
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    for (int i = 0; i < NUM_MUNECOS; i++) {
        snprintf(texto, sizeof texto, "Muneco %d: %d golpes", i + 1, munecos[i].golpes);
        fw_draw_debug_text(texto, 4, 16 + 10 * (float)i, fw_rgb(230, 210, 150));
    }
    fw_draw_debug_text("Espacio: atacar  H: ver golpe", 4, 170, fw_rgb(220, 220, 230));
}

int main(void)
{
    if (!fw_init("38 - Hojas de Aseprite", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_iso_setup(32, 16);

    caballero = fw_anim_load_aseprite("assets/caballero.json");
    FwAnimator antorcha = fw_anim_load_aseprite("assets/antorcha.json");
    if (!caballero || !antorcha) {
        printf("Faltan las hojas: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    crear_antorchas(antorcha);
    crear_munecos();
    caballero_x = fw_iso_to_world_x(5, 7, 0);
    caballero_y = fw_iso_to_world_y(5, 7, 0);
    fw_anim_play(caballero, "quieto");

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_H))      ver_ayuda = !ver_ayuda;
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
        bool quiere_atacar = fw_was_key_pressed(FW_KEY_SPACE);

        /* logica */
        if (!esta_atacando()) {
            if (quiere_atacar) {
                fw_anim_play(caballero, "atacar");
                fw_anim_restart(caballero);
            } else {
                caminar(dt);
            }
        }
        revisar_golpe();
        actualizar_munecos(dt);

        /* dibujo */
        fw_clear(fw_rgb(24, 20, 28));
        fw_camera_follow(caballero_x, caballero_y - 16, 6);
        dibujar_sala();
        dibujar_munecos();
        dibujar_caballero();
        fw_iso_flush();
        if (ver_ayuda)
            dibujar_ayuda();

        /* interfaz */
        fw_camera_reset();
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
