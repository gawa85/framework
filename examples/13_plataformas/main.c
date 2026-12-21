/*
 * Ejemplo 13 - Plataformas con un mapa de Tiled
 *
 * El nivel (assets/nivel.tmx) es mucho mas grande que la pantalla: la camara
 * sigue al heroe y el mapa "corre", sin salirse de los bordes.
 *
 *   Flechas / WASD / stick    caminar
 *   Espacio / Arriba / W      saltar (tambien el boton A del mando)
 *   Abajo + Espacio           bajar de una plataforma
 *   R                         reiniciar
 *
 * El mapa se abre y se edita con Tiled (https://www.mapeditor.org).
 * Capas: "fondo" (decoracion), "suelo" (solido), "plataformas" (se suben
 * desde abajo); objetos: "inicio", monedas (tipo "moneda") y "meta".
 *
 * Novedades: fw_tilemap_* (Tiled), fw_body_* (gravedad, choques, plataformas),
 * fw_camera_set_bounds, fondo con paralaje y fw_tween_* para el cartel final.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ANCHO_VISTA  320     /* pixeles del mundo que entran en la pantalla */
#define ALTO_VISTA   180
#define ANCHO_HEROE  10      /* el cuerpo que choca, mas chico que el dibujo */
#define ALTO_HEROE   20
#define ANCHO_CUADRO 16      /* cada cuadro de heroe.png */
#define ALTO_CUADRO  24
#define GRAVEDAD     900     /* pixeles por segundo, cada segundo */
#define CAIDA_MAXIMA 400     /* pixeles por segundo */
#define VELOCIDAD    110     /* pixeles por segundo */
#define SALTO        330     /* pixeles por segundo, hacia arriba */
#define MAX_MONEDAS  64

static FwTilemap mapa;
static FwTexture imagen_heroe;            /* 4 cuadros de 16x24 */
static FwTexture imagen_moneda;
static FwBody    heroe;                   /* el cuerpo: gravedad y choques */
static FwEmitter brillos;                 /* chispas al juntar una moneda */
static FwTween   cartel;                  /* altura del cartel de la meta */
static float     alto_mapa;               /* en pixeles */
static int       inicio;                  /* objeto "inicio" del mapa */
static int       meta;                    /* objeto "meta" del mapa */
static float     moneda_x[MAX_MONEDAS], moneda_y[MAX_MONEDAS];
static bool      juntada[MAX_MONEDAS];
static int       total_monedas;
static int       juntadas;
static bool      gano;
static float     direccion;               /* -1 izquierda, 1 derecha, 0 quieto */
static int       espejo = FW_FLIP_NONE;   /* el dibujo mira a la derecha */

static void buscar_monedas(void)
{
    total_monedas = 0;
    for (int i = 0; i < fw_tilemap_object_count(mapa) && total_monedas < MAX_MONEDAS; i++) {
        if (strcmp(fw_tilemap_object_type(mapa, i), "moneda") != 0)
            continue;
        moneda_x[total_monedas] = fw_tilemap_object_x(mapa, i);
        moneda_y[total_monedas] = fw_tilemap_object_y(mapa, i);
        total_monedas++;
    }
}

static void reiniciar_nivel(void)
{
    float inicio_x = fw_tilemap_object_x(mapa, inicio);
    float inicio_y = fw_tilemap_object_y(mapa, inicio);
    fw_body_set_position(heroe, inicio_x, inicio_y);
    fw_body_set_velocity(heroe, 0, 0);
    for (int i = 0; i < total_monedas; i++)
        juntada[i] = false;
    juntadas = 0;
    gano = false;
    fw_camera_set(fw_body_x(heroe), fw_body_y(heroe), 1, 0);
}

/* fw se encarga de la gravedad y los choques: aca solo se da la velocidad */
static void mover_heroe(void)
{
    direccion = gano ? 0 : fw_axis_x();
    fw_body_set_velocity_x(heroe, direccion * VELOCIDAD);
    if (direccion < 0)
        espejo = FW_FLIP_H;
    if (direccion > 0)
        espejo = FW_FLIP_NONE;

    bool saltar = fw_was_key_pressed(FW_KEY_SPACE) || fw_was_key_pressed(FW_KEY_UP) ||
                  fw_was_key_pressed(FW_KEY_W) || fw_was_pad_pressed(0, FW_PAD_A);
    if (!saltar || !fw_body_on_floor(heroe) || gano)
        return;
    if (fw_axis_y() > 0.5f)
        fw_body_drop_through(heroe);          /* abajo + saltar: bajar */
    else
        fw_body_set_velocity_y(heroe, -SALTO);
}

/* Las monedas son de 16x16; se toca solo el centro, de 12x12. */
static void juntar_monedas(void)
{
    float x = fw_body_x(heroe);
    float y = fw_body_y(heroe);
    for (int i = 0; i < total_monedas; i++) {
        if (juntada[i])
            continue;
        float centro_x = moneda_x[i] + 2;
        float centro_y = moneda_y[i] + 2;
        if (!fw_rects_overlap(x, y, ANCHO_HEROE, ALTO_HEROE, centro_x, centro_y, 12, 12))
            continue;
        juntada[i] = true;
        juntadas++;
        fw_emitter_set_position(brillos, moneda_x[i] + 8, moneda_y[i] + 8);
        fw_emitter_burst(brillos, 25);
    }
}

static void revisar_meta(void)
{
    if (gano)
        return;
    float meta_x = fw_tilemap_object_x(mapa, meta);
    float meta_y = fw_tilemap_object_y(mapa, meta);
    float meta_ancho = fw_tilemap_object_w(mapa, meta);
    float meta_alto = fw_tilemap_object_h(mapa, meta);
    if (fw_rects_overlap(fw_body_x(heroe), fw_body_y(heroe), ANCHO_HEROE, ALTO_HEROE,
                         meta_x, meta_y, meta_ancho, meta_alto)) {
        gano = true;
        fw_tween_restart(cartel);
    }
}

/* Dos filas de colinas que se mueven mas lento que el mapa: parecen lejos.
 * Se dibujan en coordenadas de pantalla y despues se vuelve a la camara. */
static void dibujar_fondo(void)
{
    float cam_x = fw_camera_x();
    float cam_y = fw_camera_y();
    fw_camera_reset();
    for (int capa = 0; capa < 2; capa++) {
        float lentitud = capa == 0 ? 0.2f : 0.45f;      /* lejos = mas lento */
        FwColor color = capa == 0 ? fw_rgb(150, 190, 220) : fw_rgb(110, 170, 120);
        float base = 150 + capa * 20 - (cam_y - alto_mapa / 2) * lentitud * 0.3f;
        float corrimiento = fmodf(cam_x * lentitud, 120.0f);
        for (int i = -1; i < 5; i++)
            fw_fill_circle(i * 120.0f - corrimiento + capa * 50, base, 70 - capa * 20, color);
    }
    fw_camera_set(cam_x, cam_y, 1, 0);
}

static int elegir_cuadro(void)
{
    if (!fw_body_on_floor(heroe))
        return 1;                             /* en el aire */
    if (direccion == 0)
        return 0;                             /* quieto */
    return (int)(fw_time() * 10) % 4;         /* caminando: 10 cuadros por segundo */
}

static void dibujar_mundo(void)
{
    fw_tilemap_draw(mapa);                    /* solo dibuja lo visible */
    for (int i = 0; i < total_monedas; i++) {
        if (juntada[i])
            continue;
        float flotar = sinf((float)fw_time() * 4 + (float)i) * 2;
        fw_draw_texture(imagen_moneda, moneda_x[i], moneda_y[i] + flotar);
    }
    /* el dibujo es mas grande que el cuerpo: se corre para que quede centrado */
    float x = fw_body_x(heroe) - 3;
    float y = fw_body_y(heroe) - 4;
    fw_draw_frame(imagen_heroe, ANCHO_CUADRO, ALTO_CUADRO, elegir_cuadro(), x, y, espejo);
    fw_emitter_draw(brillos);
}

static void dibujar_interfaz(void)
{
    fw_camera_reset();
    char texto[48];
    snprintf(texto, sizeof texto, "Monedas: %d/%d", juntadas, total_monedas);
    fw_fill_rect(0, 0, ANCHO_VISTA, 14, fw_rgba(0, 0, 0, 120));
    fw_draw_debug_text(texto, 4, 3, FW_WHITE);
    if (!gano)
        return;
    float cartel_y = fw_tween_value(cartel);
    fw_fill_rect(60, cartel_y, 200, 34, fw_rgba(0, 0, 0, 170));
    fw_draw_debug_text("LLEGASTE A LA META!", 84, cartel_y + 8, FW_YELLOW);
    fw_draw_debug_text("R: jugar de nuevo", 92, cartel_y + 20, FW_WHITE);
}

int main(void)
{
    if (!fw_init("13 - Plataformas", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(120, 180, 230));

    mapa = fw_tilemap_load("assets/nivel.tmx");
    imagen_heroe = fw_texture_load("assets/heroe.png");
    imagen_moneda = fw_texture_load("assets/moneda.png");
    if (!mapa || !imagen_heroe || !imagen_moneda) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    alto_mapa = (float)fw_tilemap_height(mapa);
    inicio = fw_tilemap_object_find(mapa, "inicio");
    meta = fw_tilemap_object_find(mapa, "meta");
    buscar_monedas();

    /* el heroe choca con la capa "suelo" y se sube a "plataformas" desde abajo */
    heroe = fw_body_create(0, 0, ANCHO_HEROE, ALTO_HEROE);
    fw_body_set_gravity(heroe, GRAVEDAD, CAIDA_MAXIMA);
    int suelo = fw_tilemap_layer_find(mapa, "suelo");
    int plataformas = fw_tilemap_layer_find(mapa, "plataformas");
    fw_body_set_tilemap(heroe, mapa, suelo, plataformas);

    brillos = fw_emitter_create(FW_PARTICLES_SPARKLE);
    cartel = fw_tween_create(-40, 70, 0.9f, FW_EASE_OUT_BOUNCE, FW_TWEEN_ONCE);

    /* la camara no muestra nada fuera del mapa */
    fw_camera_set_bounds(0, 0, (float)fw_tilemap_width(mapa), alto_mapa);
    bool hay_que_reiniciar = true;

    while (fw_frame()) {
        /* entrada */
        if (hay_que_reiniciar || fw_was_key_pressed(FW_KEY_R)) {
            hay_que_reiniciar = false;
            reiniciar_nivel();
        }
        mover_heroe();

        /* logica */
        if (fw_body_y(heroe) > alto_mapa)
            hay_que_reiniciar = true;         /* se cayo en un pozo */
        juntar_monedas();
        revisar_meta();
        fw_camera_follow(fw_body_x(heroe) + ANCHO_HEROE / 2, fw_body_y(heroe) + ALTO_HEROE / 2, 8);

        /* dibujo */
        dibujar_fondo();
        dibujar_mundo();

        /* interfaz */
        dibujar_interfaz();
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
    }

    fw_shutdown();
    return 0;
}
