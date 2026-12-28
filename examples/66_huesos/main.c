/*
 * Ejemplo 66 - Animacion por huesos
 *
 * El caballero viene de DragonBones (assets/caballero_ske.json + atlas):
 * huesos, piezas y tres animaciones. El motor interpola las llaves, mezcla
 * una animacion con la siguiente y avisa cuando pasa un "paso" o un
 * "golpe". El tentaculo de la derecha esta armado en codigo: siete huesos
 * encadenados y una animacion de llaves de giro. El casco mira al mouse
 * (un desvio sumado a la animacion) y el arma se cambia sin tocar la
 * animacion. assets/generar_caballero.py arma los archivos.
 *
 *   A / D        caminar
 *   J            atacar (si la punta del arma llega, el tentaculo se encoge)
 *   1 / 2        espada / hacha
 *   Tab          ver los huesos
 *   Esc          salir
 *
 * Novedades: fw_skeleton_load_dragonbones, fw_skeleton_create,
 * fw_skeleton_add_bone, fw_skeleton_add_part, fw_skeleton_key_turn,
 * fw_skeleton_key_scale, fw_skeleton_play, fw_skeleton_update,
 * fw_skeleton_draw, fw_skeleton_poll_event, fw_skeleton_bone_x,
 * fw_skeleton_bone_offset, fw_skeleton_set_display.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ANCHO         480
#define ALTO          270
#define PISO          214
#define ESCALA        3
#define VELOCIDAD     70
#define TENTACULO_X   400
#define SEGMENTOS     7
#define LARGO_SEGMENTO 13

static FwSkeleton caballero;
static FwSkeleton tentaculo;
static double     caballero_x = 150;   /* double: igual que en Python */
static bool       mirando_izquierda;
static bool       ver_huesos;
static int        pasos;
static int        golpes_dados;
static int        destello;                /* cuadros que queda la chispa */
static float      chispa_x, chispa_y;

/* El tentaculo en codigo: una cadena de huesos, cada uno con su pedazo */
static void armar_tentaculo(void)
{
    /* giro de cada llave; cada hueso arranca una llave mas adelante */
    static const float ondas[4] = { 0, 14, 0, -14 };
    FwTexture segmento = fw_texture_load("assets/segmento.png");
    char nombre[16];
    char padre[16] = "";
    tentaculo = fw_skeleton_create();
    for (int i = 0; i < SEGMENTOS; i++) {
        snprintf(nombre, sizeof nombre, "s%d", i);
        float largo = i == 0 ? 0 : LARGO_SEGMENTO;
        float giro = i == 0 ? -90 : 0;            /* el primero apunta arriba */
        fw_skeleton_add_bone(tentaculo, nombre, padre, largo, 0, giro, LARGO_SEGMENTO);
        fw_skeleton_add_part(tentaculo, nombre, nombre, segmento, 0, 0, 16, 10, 7, 0, 0);
        for (int llave = 0; llave <= 4; llave++) {
            float giro_llave = ondas[(llave + i) % 4];
            fw_skeleton_key_turn(tentaculo, "ondular", nombre, llave * 0.5f, giro_llave);
        }
        snprintf(padre, sizeof padre, "%s", nombre);
    }
    /* encogerse: la base se aplasta y vuelve */
    fw_skeleton_key_scale(tentaculo, "doler", "s0", 0, 1, 1);
    fw_skeleton_key_scale(tentaculo, "doler", "s0", 0.125f, 0.5f, 1.25f);
    fw_skeleton_key_scale(tentaculo, "doler", "s0", 0.5f, 1, 1);
    fw_skeleton_play(tentaculo, "ondular", FW_TRUE);
}

static bool atacando(void)
{
    bool es_ataque = strcmp(fw_skeleton_animation(caballero), "atacar") == 0;
    return es_ataque && !fw_skeleton_finished(caballero);
}

static void mover_caballero(float dt)
{
    if (fw_was_key_pressed(FW_KEY_J) && !atacando())
        fw_skeleton_play(caballero, "atacar", FW_FALSE);
    if (atacando())
        return;
    float eje = fw_axis_x();
    if (eje != 0) {
        caballero_x = fw_clamp(caballero_x + (double)eje * VELOCIDAD * dt, 40, ANCHO - 40);
        mirando_izquierda = eje < 0;
        fw_skeleton_play(caballero, "caminar", FW_TRUE);
    } else {
        fw_skeleton_play(caballero, "quieto", FW_TRUE);
    }
}

/* El casco mira al mouse: un giro que se suma a lo que haga la animacion */
static void mirar_al_mouse(void)
{
    float casco_x = fw_skeleton_bone_x(caballero, "cabeza", 0);
    float casco_y = fw_skeleton_bone_y(caballero, "cabeza", 0);
    float angulo = fw_angle_to(casco_x, casco_y, fw_mouse_x(), fw_mouse_y());
    if (mirando_izquierda)
        angulo = 180 - angulo;
    float giro = fw_clamp(fw_angle_difference(0, angulo), -25, 25);
    fw_skeleton_bone_offset(caballero, "cabeza", 0, 0, giro);
}

/* Los avisos de la animacion: pasos y el momento del golpe */
static void leer_avisos(void)
{
    const char *aviso = fw_skeleton_poll_event(caballero);
    while (aviso[0]) {
        if (strcmp(aviso, "paso") == 0)
            pasos++;
        if (strcmp(aviso, "golpe") == 0) {
            chispa_x = fw_skeleton_bone_x(caballero, "arma", 1);
            chispa_y = fw_skeleton_bone_y(caballero, "arma", 1);
            destello = 12;
            float distancia = chispa_x - TENTACULO_X;
            if (distancia > -50 && distancia < 50) {
                golpes_dados++;
                fw_skeleton_play(tentaculo, "doler", FW_FALSE);
            }
        }
        aviso = fw_skeleton_poll_event(caballero);
    }
    if (strcmp(fw_skeleton_animation(tentaculo), "doler") == 0 && fw_skeleton_finished(tentaculo))
        fw_skeleton_play(tentaculo, "ondular", FW_TRUE);
}

static void dibujar(void)
{
    fw_clear(fw_rgb(26, 22, 30));
    fw_fill_rect(0, PISO, ANCHO, ALTO - PISO, fw_rgb(44, 36, 40));
    fw_draw_line(0, PISO, ANCHO, PISO, fw_rgb(80, 64, 66));
    fw_skeleton_draw(tentaculo, TENTACULO_X, PISO, ESCALA - 1, FW_FALSE);
    fw_skeleton_draw(caballero, (float)caballero_x, PISO, ESCALA, mirando_izquierda);
    if (ver_huesos) {
        fw_skeleton_draw_bones(caballero, fw_rgb(255, 230, 60));
        fw_skeleton_draw_bones(tentaculo, fw_rgb(120, 255, 120));
    }
    if (destello > 0)
        fw_fill_circle(chispa_x, chispa_y, destello * 0.5f, fw_rgb(255, 240, 160));

    char linea[96];
    snprintf(linea, sizeof linea, "animacion %-8s  pasos %d  golpes %d",
             fw_skeleton_animation(caballero), pasos, golpes_dados);
    fw_draw_debug_text(linea, 6, 6, fw_rgb(230, 220, 200));
    fw_draw_debug_text("A/D caminar  J atacar  1/2 arma  Tab huesos", 6, ALTO - 14,
                       fw_rgb(150, 140, 130));
}

int main(void)
{
    if (!fw_init("66 - Animacion por huesos", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
    caballero = fw_skeleton_load_dragonbones("assets/caballero_ske.json", "");
    if (!caballero) {
        printf("No se pudo cargar el caballero: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    armar_tentaculo();

    while (fw_frame()) {
        float dt = fw_delta();
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_TAB))
            ver_huesos = !ver_huesos;
        if (fw_was_key_pressed(FW_KEY_1))
            fw_skeleton_set_display(caballero, "arma", 0);
        if (fw_was_key_pressed(FW_KEY_2))
            fw_skeleton_set_display(caballero, "arma", 1);
        mover_caballero(dt);
        fw_skeleton_update(caballero, dt);
        fw_skeleton_update(tentaculo, dt);
        mirar_al_mouse();
        leer_avisos();
        if (destello > 0)
            destello--;
        dibujar();
    }

    fw_shutdown();
    return 0;
}
