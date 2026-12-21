/*
 * Ejemplo 16 - Choques entre cuerpos
 * Un nivel hecho solo con cuerpos (sin mapa de Tiled) para ver el modulo solo:
 *  - SOLIDOS: piso, escalon, cajas apiladas con gravedad, una plataforma
 *    que se mueve con un tween y un ascensor "solo desde arriba" con velocidad.
 *    Parado encima de algo que se mueve, viajas con el.
 *  - CONTACTOS con etiqueta: monedas (se juntan) y un enemigo (pisalo desde
 *    arriba; si te toca de costado volves al inicio).
 *  - CAPAS: el enemigo es un fantasma para las cajas (las atraviesa), pero no
 *    para el piso ni para vos.
 * F1 muestra las cajas de colision. Novedades: fw_body_set_solid,
 * fw_body_set_layers, fw_body_set_tag, fw_body_ground, fw_body_contact_*,
 * fw_body_find_contact.
 */
#include <fw/fw.h>
#include <stdio.h>

/* Etiquetas (numeros del juego, el motor no les da significado) */
enum { JUGADOR = 1, ENEMIGO, MONEDA, MUNDO, CAJA, PLATAFORMA };
/* Capas (bits) */
#define CAPA_MUNDO     1u
#define CAPA_CAJAS     2u
#define CAPA_JUGADOR   4u
#define CAPA_ENEMIGOS  8u
#define CAPA_ITEMS    16u
#define MONEDAS 6

static FwBody solido(float x, float y, float w, float h, int modo, int tag)
{
    FwBody b = fw_body_create(x, y, w, h);
    fw_body_set_solid(b, modo);
    fw_body_set_tag(b, tag);
    fw_body_set_layers(b, CAPA_MUNDO, 0xFFFFFFFFu);
    return b;
}

static void dibujar(FwBody b, FwColor c)
{
    if (b) fw_fill_rect(fw_body_x(b), fw_body_y(b), fw_body_w(b), fw_body_h(b), c);
}

static const char *nombre(int tag)
{
    switch (tag) {
    case MUNDO: return "piso";
    case CAJA: return "una caja";
    case PLATAFORMA: return "una plataforma";
    default: return "nada";
    }
}

int main(void)
{
    if (!fw_init("16 - Choques entre cuerpos", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(30, 34, 52));

    /* Mundo: solidos quietos */
    FwBody piso    = solido(0, 164, 320, 16, FW_SOLID_FULL, MUNDO);
    FwBody escalon = solido(230, 132, 90, 32, FW_SOLID_FULL, MUNDO);
    solido(-10, -100, 10, 280, FW_SOLID_FULL, MUNDO);           /* paredes invisibles */
    solido(320, -100, 10, 280, FW_SOLID_FULL, MUNDO);

    /* Plataforma movida con un tween (por posicion) y ascensor por velocidad */
    FwBody plataforma = solido(60, 112, 48, 6, FW_SOLID_FULL, PLATAFORMA);
    FwTween ida_vuelta = fw_tween_create(50, 160, 3, FW_EASE_IN_OUT_SINE, FW_TWEEN_PINGPONG);
    FwBody ascensor = solido(185, 60, 36, 4, FW_SOLID_TOP, PLATAFORMA);
    fw_body_set_velocity_y(ascensor, 30);

    /* Cajas: solidas y con gravedad, se apilan solas */
    FwBody cajas[3];
    for (int i = 0; i < 3; i++) {
        cajas[i] = fw_body_create(20 + i * 3, 60 + i * 30, 14, 14);
        fw_body_set_solid(cajas[i], FW_SOLID_FULL);
        fw_body_set_gravity(cajas[i], 900, 400);
        fw_body_set_tag(cajas[i], CAJA);
        fw_body_set_layers(cajas[i], CAPA_CAJAS, CAPA_MUNDO | CAPA_CAJAS);
    }

    /* Monedas: no solidas, solo se detectan */
    float pos[MONEDAS][2] = { {24, 30}, {80, 95}, {130, 95}, {200, 40}, {270, 110}, {300, 110} };
    FwBody monedas[MONEDAS];
    for (int i = 0; i < MONEDAS; i++) {
        monedas[i] = fw_body_create(pos[i][0], pos[i][1], 6, 6);
        fw_body_set_tag(monedas[i], MONEDA);
        fw_body_set_layers(monedas[i], CAPA_ITEMS, CAPA_JUGADOR);
    }

    /* Enemigo: choca con el mundo, atraviesa las cajas */
    FwBody enemigo = fw_body_create(150, 140, 12, 12);
    fw_body_set_gravity(enemigo, 900, 400);
    fw_body_set_tag(enemigo, ENEMIGO);
    fw_body_set_layers(enemigo, CAPA_ENEMIGOS, CAPA_MUNDO | CAPA_JUGADOR);
    float dir = -1;

    /* Jugador */
    FwBody yo = fw_body_create(180, 140, 10, 14);
    fw_body_set_gravity(yo, 900, 400);
    fw_body_set_tag(yo, JUGADOR);
    fw_body_set_layers(yo, CAPA_JUGADOR, 0xFFFFFFFFu);
    fw_body_set_jump_assist(yo, 0.1f, 0.12f);
    fw_action_bind_key("izquierda", FW_KEY_LEFT);
    fw_action_bind_key("izquierda", FW_KEY_A);
    fw_action_bind_axis("izquierda", FW_AXIS_LEFT_X, -1);
    fw_action_bind_key("derecha", FW_KEY_RIGHT);
    fw_action_bind_key("derecha", FW_KEY_D);
    fw_action_bind_axis("derecha", FW_AXIS_LEFT_X, +1);
    fw_action_bind_key("saltar", FW_KEY_SPACE);
    fw_action_bind_pad("saltar", FW_PAD_A);

    int juntadas = 0;
    char texto[96];
    (void)piso; (void)escalon;

    while (fw_frame()) {
        /* Mover las plataformas */
        fw_body_set_position(plataforma, fw_tween_value(ida_vuelta), 112);
        if (fw_body_y(ascensor) < 60)  fw_body_set_velocity_y(ascensor, 30);
        if (fw_body_y(ascensor) > 128) fw_body_set_velocity_y(ascensor, -30);

        /* Jugador */
        fw_body_set_velocity_x(yo, fw_action_axis("izquierda", "derecha") * 100);
        if (fw_action_pressed("saltar")) fw_body_jump(yo, 300);
        if (fw_action_released("saltar")) fw_body_cut_jump(yo, 0.45f);

        /* Monedas: las que empezamos a tocar este frame */
        for (int i = 0; i < fw_body_contact_count(yo); i++) {
            FwBody otro = fw_body_contact(yo, i);
            if (fw_body_contact_began(yo, i) && fw_body_tag(otro) == MONEDA) {
                for (int k = 0; k < MONEDAS; k++) if (monedas[k] == otro) monedas[k] = 0;
                fw_body_free(otro);
                juntadas++;
            }
        }

        /* Enemigo: patrulla y se da vuelta contra las paredes */
        if (enemigo) {
            if (fw_body_on_wall(enemigo)) dir = -dir;
            fw_body_set_velocity_x(enemigo, dir * 40);
            if (fw_body_find_contact(yo, ENEMIGO)) {
                if (fw_body_vy(yo) > 0 && fw_body_y(yo) + 14 <= fw_body_y(enemigo) + 6) {
                    fw_body_free(enemigo);                /* pisado */
                    enemigo = 0;
                    fw_body_set_velocity_y(yo, -220);
                } else {
                    fw_body_set_position(yo, 180, 140);   /* tocado: al inicio */
                    fw_body_set_velocity(yo, 0, 0);
                }
            }
        }

        /* Dibujar */
        dibujar(piso, fw_rgb(70, 80, 110));
        dibujar(escalon, fw_rgb(70, 80, 110));
        dibujar(plataforma, fw_rgb(120, 200, 255));
        dibujar(ascensor, fw_rgb(255, 200, 90));
        for (int i = 0; i < 3; i++) dibujar(cajas[i], fw_rgb(170, 110, 60));
        for (int i = 0; i < MONEDAS; i++) dibujar(monedas[i], fw_rgb(255, 220, 40));
        dibujar(enemigo, fw_rgba(230, 80, 90, 200));
        dibujar(yo, fw_rgb(120, 240, 140));

        FwBody pisando = fw_body_ground(yo);
        snprintf(texto, sizeof texto, "Monedas %d/%d   pisando: %s", juntadas, MONEDAS,
                 pisando ? nombre(fw_body_tag(pisando)) : (fw_body_on_floor(yo) ? "?" : "nada"));
        fw_draw_debug_text(texto, 4, 4, FW_WHITE);
        fw_draw_debug_text("F1: cajas de colision", 4, 170, fw_rgb(150, 150, 170));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
