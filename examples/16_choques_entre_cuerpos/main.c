/*
 * Ejemplo 16 - Choques entre cuerpos
 *
 * Un nivel hecho solo con cuerpos (sin mapa de Tiled) para ver el modulo solo.
 *
 *   Flechas / A D / stick    caminar
 *   Espacio                  saltar (tambien el boton A del mando)
 *   F1                       ver las cajas de colision
 *
 *  - SOLIDOS: piso, escalon, cajas apiladas con gravedad, una plataforma
 *    que se mueve con un tween y un ascensor "solo desde arriba" con velocidad.
 *    Parado encima de algo que se mueve, viajas con el.
 *  - CONTACTOS con etiqueta: monedas (se juntan) y un enemigo (pisalo desde
 *    arriba; si te toca de costado volves al inicio).
 *  - CAPAS: el enemigo es un fantasma para las cajas (las atraviesa), pero no
 *    para el piso ni para vos.
 *
 * Novedades: fw_body_set_solid, fw_body_set_layers, fw_body_set_tag,
 * fw_body_ground, fw_body_contact_*, fw_body_find_contact.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO_VISTA    320     /* pixeles del mundo que entran en la pantalla */
#define ALTO_VISTA     180

/* Etiquetas: numeros del juego, el motor no les da significado */
#define TAG_JUGADOR    1
#define TAG_ENEMIGO    2
#define TAG_MONEDA     3
#define TAG_MUNDO      4
#define TAG_CAJA       5
#define TAG_PLATAFORMA 6

/* Capas: un bit cada una. Un cuerpo esta en una capa y choca con otras. */
#define CAPA_MUNDO     1u
#define CAPA_CAJAS     2u
#define CAPA_JUGADOR   4u
#define CAPA_ENEMIGOS  8u
#define CAPA_ITEMS     16u
#define TODAS          0xFFFFFFFFu

#define TOTAL_CAJAS    3
#define TOTAL_MONEDAS  6
#define GRAVEDAD       900     /* pixeles por segundo, cada segundo */
#define CAIDA_MAXIMA   400     /* pixeles por segundo */
#define VELOCIDAD      100     /* del jugador, pixeles por segundo */
#define SALTO          300     /* pixeles por segundo, hacia arriba */
#define REBOTE         220     /* el salto que da al pisar al enemigo */
#define COYOTE         0.1f    /* segundos para saltar despues de dejar el borde */
#define BUFFER         0.12f   /* segundos que se recuerda un salto apretado antes de caer */
#define SALTO_CORTO    0.45f   /* al soltar, la subida queda en esta parte */
#define INICIO_X       180     /* donde aparece el jugador */
#define INICIO_Y       140
#define ALTO_JUGADOR   14
#define ALTO_ENEMIGO   12
#define VELOCIDAD_ENEMIGO  40
#define VELOCIDAD_ASCENSOR 30
#define ASCENSOR_ARRIBA    60  /* el ascensor va y viene entre estas alturas */
#define ASCENSOR_ABAJO     128
#define ALTURA_PLATAFORMA  112

static FwBody  piso;
static FwBody  escalon;
static FwBody  plataforma;                /* se mueve por posicion, con un tween */
static FwTween ida_y_vuelta;              /* la x de la plataforma */
static FwBody  ascensor;                  /* se mueve por velocidad */
static FwBody  cajas[TOTAL_CAJAS];
static FwBody  monedas[TOTAL_MONEDAS];    /* 0 = ya juntada */
static FwBody  enemigo;                   /* 0 = ya pisado */
static float   direccion_enemigo = -1;    /* -1 izquierda, 1 derecha */
static FwBody  jugador;
static int     juntadas;

static FwBody crear_solido(float x, float y, float ancho, float alto, int modo, int etiqueta)
{
    FwBody cuerpo = fw_body_create(x, y, ancho, alto);
    fw_body_set_solid(cuerpo, modo);
    fw_body_set_tag(cuerpo, etiqueta);
    fw_body_set_layers(cuerpo, CAPA_MUNDO, TODAS);
    return cuerpo;
}

/* Solidos quietos, la plataforma y el ascensor (que solo frena desde arriba). */
static void crear_mundo(void)
{
    piso = crear_solido(0, 164, 320, 16, FW_SOLID_FULL, TAG_MUNDO);
    escalon = crear_solido(230, 132, 90, 32, FW_SOLID_FULL, TAG_MUNDO);
    crear_solido(-10, -100, 10, 280, FW_SOLID_FULL, TAG_MUNDO);    /* paredes invisibles */
    crear_solido(320, -100, 10, 280, FW_SOLID_FULL, TAG_MUNDO);

    plataforma = crear_solido(60, ALTURA_PLATAFORMA, 48, 6, FW_SOLID_FULL, TAG_PLATAFORMA);
    ida_y_vuelta = fw_tween_create(50, 160, 3, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);
    ascensor = crear_solido(185, ASCENSOR_ARRIBA, 36, 4, FW_SOLID_TOP, TAG_PLATAFORMA);
    fw_body_set_velocity_y(ascensor, VELOCIDAD_ASCENSOR);
}

/* Solidas y con gravedad: se apilan solas. */
static void crear_cajas(void)
{
    for (int i = 0; i < TOTAL_CAJAS; i++) {
        cajas[i] = fw_body_create(20 + i * 3, 60 + i * 30, 14, 14);
        fw_body_set_solid(cajas[i], FW_SOLID_FULL);
        fw_body_set_gravity(cajas[i], GRAVEDAD, CAIDA_MAXIMA);
        fw_body_set_tag(cajas[i], TAG_CAJA);
        fw_body_set_layers(cajas[i], CAPA_CAJAS, CAPA_MUNDO | CAPA_CAJAS);
    }
}

/* No son solidas: solo se detecta cuando el jugador las toca. */
static void crear_monedas(void)
{
    const float lugares[TOTAL_MONEDAS][2] = {
        {24, 30}, {80, 95}, {130, 95}, {200, 40}, {270, 110}, {300, 110},
    };
    for (int i = 0; i < TOTAL_MONEDAS; i++) {
        monedas[i] = fw_body_create(lugares[i][0], lugares[i][1], 6, 6);
        fw_body_set_tag(monedas[i], TAG_MONEDA);
        fw_body_set_layers(monedas[i], CAPA_ITEMS, CAPA_JUGADOR);
    }
}

/* Choca con el mundo y con el jugador, pero atraviesa las cajas. */
static void crear_enemigo(void)
{
    enemigo = fw_body_create(150, 140, 12, ALTO_ENEMIGO);
    fw_body_set_gravity(enemigo, GRAVEDAD, CAIDA_MAXIMA);
    fw_body_set_tag(enemigo, TAG_ENEMIGO);
    fw_body_set_layers(enemigo, CAPA_ENEMIGOS, CAPA_MUNDO | CAPA_JUGADOR);
}

static void crear_jugador(void)
{
    jugador = fw_body_create(INICIO_X, INICIO_Y, 10, ALTO_JUGADOR);
    fw_body_set_gravity(jugador, GRAVEDAD, CAIDA_MAXIMA);
    fw_body_set_tag(jugador, TAG_JUGADOR);
    fw_body_set_layers(jugador, CAPA_JUGADOR, TODAS);
    fw_body_set_jump_assist(jugador, COYOTE, BUFFER);
}

static void definir_acciones(void)
{
    fw_action_bind_key("izquierda", FW_KEY_LEFT);
    fw_action_bind_key("izquierda", FW_KEY_A);
    fw_action_bind_axis("izquierda", FW_AXIS_LEFT_X, -1);

    fw_action_bind_key("derecha", FW_KEY_RIGHT);
    fw_action_bind_key("derecha", FW_KEY_D);
    fw_action_bind_axis("derecha", FW_AXIS_LEFT_X, +1);

    fw_action_bind_key("saltar", FW_KEY_SPACE);
    fw_action_bind_pad("saltar", FW_PAD_A);
}

/* La plataforma se pone en su lugar; al ascensor se le da vuelta la velocidad. */
static void mover_plataformas(void)
{
    fw_body_set_position(plataforma, fw_tween_value(ida_y_vuelta), ALTURA_PLATAFORMA);
    if (fw_body_y(ascensor) < ASCENSOR_ARRIBA)
        fw_body_set_velocity_y(ascensor, VELOCIDAD_ASCENSOR);
    if (fw_body_y(ascensor) > ASCENSOR_ABAJO)
        fw_body_set_velocity_y(ascensor, -VELOCIDAD_ASCENSOR);
}

static void mover_jugador(void)
{
    fw_body_set_velocity_x(jugador, fw_action_axis("izquierda", "derecha") * VELOCIDAD);
    if (fw_action_pressed("saltar"))
        fw_body_jump(jugador, SALTO);
    if (fw_action_released("saltar"))
        fw_body_cut_jump(jugador, SALTO_CORTO);
}

/* Solo cuentan las monedas que el jugador empezo a tocar en este frame. */
static void juntar_monedas(void)
{
    for (int i = 0; i < fw_body_contact_count(jugador); i++) {
        FwBody otro = fw_body_contact(jugador, i);
        if (!fw_body_contact_began(jugador, i) || fw_body_tag(otro) != TAG_MONEDA)
            continue;
        for (int k = 0; k < TOTAL_MONEDAS; k++) {
            if (monedas[k] == otro)
                monedas[k] = 0;
        }
        fw_body_free(otro);
        juntadas++;
    }
}

/* Patrulla y se da vuelta contra las paredes. Pisado desde arriba, se va;
 * si toca al jugador de costado, el jugador vuelve al inicio. */
static void mover_enemigo(void)
{
    if (!enemigo)
        return;
    if (fw_body_on_wall(enemigo))
        direccion_enemigo = -direccion_enemigo;
    fw_body_set_velocity_x(enemigo, direccion_enemigo * VELOCIDAD_ENEMIGO);
    if (!fw_body_find_contact(jugador, TAG_ENEMIGO))
        return;

    bool cayendo = fw_body_vy(jugador) > 0;
    float pies = fw_body_y(jugador) + ALTO_JUGADOR;
    float mitad_enemigo = fw_body_y(enemigo) + ALTO_ENEMIGO / 2;
    if (cayendo && pies <= mitad_enemigo) {
        fw_body_free(enemigo);                         /* pisado */
        enemigo = 0;
        fw_body_set_velocity_y(jugador, -REBOTE);
    } else {
        fw_body_set_position(jugador, INICIO_X, INICIO_Y);
        fw_body_set_velocity(jugador, 0, 0);
    }
}

static void dibujar_cuerpo(FwBody cuerpo, FwColor color)
{
    if (!cuerpo)
        return;
    fw_fill_rect(fw_body_x(cuerpo), fw_body_y(cuerpo), fw_body_w(cuerpo), fw_body_h(cuerpo), color);
}

static void dibujar_mundo(void)
{
    dibujar_cuerpo(piso, fw_rgb(70, 80, 110));
    dibujar_cuerpo(escalon, fw_rgb(70, 80, 110));
    dibujar_cuerpo(plataforma, fw_rgb(120, 200, 255));
    dibujar_cuerpo(ascensor, fw_rgb(255, 200, 90));
    for (int i = 0; i < TOTAL_CAJAS; i++)
        dibujar_cuerpo(cajas[i], fw_rgb(170, 110, 60));
    for (int i = 0; i < TOTAL_MONEDAS; i++)
        dibujar_cuerpo(monedas[i], fw_rgb(255, 220, 40));
    dibujar_cuerpo(enemigo, fw_rgba(230, 80, 90, 200));
    dibujar_cuerpo(jugador, fw_rgb(120, 240, 140));
}

static const char *nombre_de(int etiqueta)
{
    switch (etiqueta) {
    case TAG_MUNDO:      return "piso";
    case TAG_CAJA:       return "una caja";
    case TAG_PLATAFORMA: return "una plataforma";
    default:             return "nada";
    }
}

/* fw_body_ground dice sobre que cuerpo esta parado; "?" si esta en el piso
 * pero no sobre un cuerpo. */
static const char *que_pisa(void)
{
    FwBody pisando = fw_body_ground(jugador);
    if (pisando)
        return nombre_de(fw_body_tag(pisando));
    if (fw_body_on_floor(jugador))
        return "?";
    return "nada";
}

static void dibujar_interfaz(void)
{
    char texto[96];
    snprintf(texto, sizeof texto, "Monedas %d/%d   pisando: %s",
             juntadas, TOTAL_MONEDAS, que_pisa());
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    fw_draw_debug_text("F1: cajas de colision", 4, 170, fw_rgb(150, 150, 170));
}

int main(void)
{
    if (!fw_init("16 - Choques entre cuerpos", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO_VISTA, ALTO_VISTA, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(30, 34, 52));

    crear_mundo();
    crear_cajas();
    crear_monedas();
    crear_enemigo();
    crear_jugador();
    definir_acciones();

    while (fw_frame()) {
        /* logica */
        mover_plataformas();
        mover_jugador();
        juntar_monedas();
        mover_enemigo();

        /* dibujo */
        dibujar_mundo();

        /* interfaz */
        dibujar_interfaz();
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
    }

    fw_shutdown();
    return 0;
}
