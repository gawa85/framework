/*
 * Ejemplo 96 - Romper: armas_cosas, materiales y atributos
 *
 * Que se rompe y que no sale de los materiales, no de una tabla: el filo
 * corta lo mas blando que el (la enredadera, la caja) y contra la piedra se
 * mella; la maza rompe lo quebradizo (el vidrio de un golpe) y la piedra con
 * mucha fuerza; la reja oxidada cede antes que una nueva; con el puno el
 * vidrio se rompe, pero la mano sangra. La fuerza del golpe sale de los
 * atributos: fuerza por el peso del arma (y la destreza para el filo y la
 * punta). Los estados cambian los atributos: envenenado pierde fuerza; una
 * pocion la sube por unos segundos.
 *
 *   Izq Der    elegir el blanco
 *   1 a 5      puno, daga, espada, hacha, maza
 *   Espacio    golpear
 *   A          afilar el arma
 *   V          te pega un dardo envenenado
 *   P          tomar una pocion de fuerza (10 segundos)
 *   Esc        salir
 *
 * Novedades: fw_matter_strike, fw_matter_add_stat_effect, fw_matter_apply_stats.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO           320
#define ALTO            180
#define ZOOM            4
#define SE_VE_AVISO     90      /* cuadros que se ve lo que paso */
#define BLANCOS         6
#define ARMAS           5

static const char *NOMBRE_BLANCO[] = { "caja", "puerta de roble", "reja oxidada", "ventana",
                                       "muro", "enredadera" };
static const char *MATERIAL_BLANCO[] = { "wood", "oak", "iron", "glass", "stone", "vine" };
static const char *NOMBRE_ARMA[] = { "puno", "daga", "espada", "hacha", "maza" };
static const char *MATERIAL_ARMA[] = { "", "steel", "steel", "steel", "iron" };
static const int   GOLPE_ARMA[] = { FW_STRIKE_BLUNT, FW_STRIKE_PIERCE, FW_STRIKE_CUT, FW_STRIKE_CUT,
                                    FW_STRIKE_BLUNT };
static const int   PESO_ARMA[] = { 10, 5, 15, 25, 30 };            /* en decimas de kilo */
static const int   COLOR_BLANCO[][3] = { { 130, 95, 55 }, { 95, 65, 40 }, { 120, 70, 50 },
                                         { 150, 190, 210 }, { 110, 105, 100 }, { 50, 110, 60 } };

static FwMatter leyes;
static FwStats  atributos;        /* fuerza y destreza del heroe */
static int      heroe;
static int      blancos_cosas[BLANCOS];
static int      armas_cosas[ARMAS];     /* el puno es el heroe mismo */
static int      blanco;           /* indice en NOMBRE_BLANCO */
static int      arma = 4;         /* indice en NOMBRE_ARMA */
static int      aviso_tiempo;
static char     aviso[64];

static void avisar(const char *texto)
{
    snprintf(aviso, sizeof aviso, "%s", texto);
    aviso_tiempo = SE_VE_AVISO;
}

static int cuanto(int cosa, const char *estado)
{
    return (int)(fw_matter_state(leyes, cosa, estado) * 100.0);
}

static int atributo(const char *nombre)
{
    return (int)(fw_stats_get(atributos, nombre) + 0.5);
}

/* El roble: madera mas dura y pesada que la comun */
static void preparar(void)
{
    leyes = fw_matter_create();
    fw_matter_add_nature(leyes);
    fw_matter_set_property(leyes, "oak", "hardness", 0.6f);
    fw_matter_set_property(leyes, "oak", "density", 0.35f);
    fw_matter_set_property(leyes, "oak", "flammable", 0.5f);
    fw_matter_set_property(leyes, "oak", "brittle", 0.1f);
    for (int i = 0; i < BLANCOS; i++)
        blancos_cosas[i] = fw_matter_thing(leyes, MATERIAL_BLANCO[i]);
    fw_matter_set_state(leyes, blancos_cosas[2], "rust", 0.8f);
    heroe = fw_matter_thing(leyes, "flesh");
    armas_cosas[0] = heroe;
    for (int i = 1; i < ARMAS; i++)
        armas_cosas[i] = fw_matter_thing(leyes, MATERIAL_ARMA[i]);
    atributos = fw_stats_create();
    fw_stats_set_base(atributos, "strength", 10);
    fw_stats_set_base(atributos, "dexterity", 10);
}

/* Fuerza por peso; el filo y la punta tambien piden destreza */
static float fuerza_del_golpe(void)
{
    int fuerza = atributo("strength");
    if (GOLPE_ARMA[arma] != FW_STRIKE_BLUNT)
        fuerza = (fuerza + atributo("dexterity")) / 2;
    return fuerza * PESO_ARMA[arma] / 100.0f;
}

static void golpear(void)
{
    char texto[64];
    int cosa = blancos_cosas[blanco];
    if (cuanto(cosa, "broken") >= 100) {
        avisar("Ya esta roto");
        return;
    }
    int mellado = cuanto(armas_cosas[arma], "dull");
    int sangre = cuanto(heroe, "bleeding");
    float rompio = fw_matter_strike(leyes, cosa, armas_cosas[arma], fuerza_del_golpe(),
                                    GOLPE_ARMA[arma]);
    if (cuanto(cosa, "broken") >= 100)
        snprintf(texto, sizeof texto, "Rompiste %s", NOMBRE_BLANCO[blanco]);
    else if (arma == 0 && cuanto(heroe, "bleeding") > sangre)
        snprintf(texto, sizeof texto, "Te sangra la mano");
    else if (cuanto(armas_cosas[arma], "dull") > mellado + 2)
        snprintf(texto, sizeof texto, "La %s se mella contra %s", NOMBRE_ARMA[arma],
                 NOMBRE_BLANCO[blanco]);
    else if ((int)(rompio * 1000.0) < 20)
        snprintf(texto, sizeof texto, "Casi nada");
    else
        snprintf(texto, sizeof texto, "Golpe: %d%% roto", cuanto(cosa, "broken"));
    avisar(texto);
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    if (fw_was_key_pressed(FW_KEY_LEFT))   blanco = (blanco + BLANCOS - 1) % BLANCOS;
    if (fw_was_key_pressed(FW_KEY_RIGHT))  blanco = (blanco + 1) % BLANCOS;
    if (fw_was_key_pressed(FW_KEY_1))      arma = 0;
    if (fw_was_key_pressed(FW_KEY_2))      arma = 1;
    if (fw_was_key_pressed(FW_KEY_3))      arma = 2;
    if (fw_was_key_pressed(FW_KEY_4))      arma = 3;
    if (fw_was_key_pressed(FW_KEY_5))      arma = 4;
    if (fw_was_key_pressed(FW_KEY_SPACE))  golpear();
    if (fw_was_key_pressed(FW_KEY_A) && arma > 0) {
        fw_matter_hit(leyes, armas_cosas[arma], "whetstone", 1);
        avisar("Afilada");
    }
    if (fw_was_key_pressed(FW_KEY_V)) {
        fw_matter_hit(leyes, heroe, "poison", 1);
        avisar("Un dardo envenenado: menos fuerza");
    }
    if (fw_was_key_pressed(FW_KEY_P)) {
        fw_stats_add(atributos, "pocion", "strength", 10, 0, 10);
        avisar("Pocion de fuerza");
    }
}

static void actualizar(void)
{
    fw_matter_update(leyes, fw_delta());
    fw_matter_apply_stats(leyes, heroe, atributos);
    if (aviso_tiempo > 0)
        aviso_tiempo--;
}

/* Cada blanco con su color; las grietas crecen con lo roto, y roto es escombro */
static void dibujar_blancos(void)
{
    for (int i = 0; i < BLANCOS; i++) {
        int x = 12 + i * 50;
        int roto = cuanto(blancos_cosas[i], "broken");
        FwColor color = fw_rgb(COLOR_BLANCO[i][0], COLOR_BLANCO[i][1], COLOR_BLANCO[i][2]);
        if (roto >= 100) {
            for (int k = 0; k < 6; k++)
                fw_fill_rect(x + k * 7, 100 + (k * 5) % 8, 6, 4, color);
        } else {
            fw_fill_rect(x, 40, 40, 64, color);
            for (int k = 0; k < roto / 15; k++)
                fw_draw_line(x + 6 + k * 5, 44 + k * 7, x + 20 + k * 3, 60 + k * 6,
                             fw_rgb(20, 16, 14));
        }
        if (i == blanco)
            fw_draw_line(x, 110, x + 40, 110, fw_rgb(240, 240, 240));
    }
}

static void dibujar_interfaz(void)
{
    char texto[96];
    snprintf(texto, sizeof texto, "%s, roto %d%%", NOMBRE_BLANCO[blanco],
             cuanto(blancos_cosas[blanco], "broken"));
    fw_draw_debug_text(texto, 4, 4, fw_rgb(220, 220, 230));
    snprintf(texto, sizeof texto, "fuerza %d  destreza %d  veneno %d", atributo("strength"),
             atributo("dexterity"), cuanto(heroe, "poisoned"));
    fw_draw_debug_text(texto, 4, 14, fw_rgb(220, 220, 230));
    if (arma == 0)
        snprintf(texto, sizeof texto, "puno, la mano sangra %d", cuanto(heroe, "bleeding"));
    else
        snprintf(texto, sizeof texto, "%s, mellada %d", NOMBRE_ARMA[arma],
                 cuanto(armas_cosas[arma], "dull"));
    fw_draw_debug_text(texto, 4, 124, fw_rgb(220, 220, 230));
    if (aviso_tiempo > 0)
        fw_draw_debug_text(aviso, 4, 140, fw_rgb(240, 200, 120));
}

int main(void)
{
    if (!fw_init("96 - Romper", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    preparar();

    while (fw_frame()) {
        /* entrada */
        teclas();

        /* logica */
        actualizar();

        /* dibujo */
        fw_clear(fw_rgb(18, 16, 20));
        dibujar_blancos();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_stats_free(atributos);
    fw_matter_free(leyes);
    fw_shutdown();
    return 0;
}
