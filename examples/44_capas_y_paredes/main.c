/*
 * Ejemplo 44 - Personajes por capas y paredes que se aclaran
 *
 * Un caballero camina por una cripta isometrica dibujada con arte de verdad
 * (de Flare, CC-BY-SA 3.0): baldosas de distintos tamanos y un personaje
 * armado con cuatro imagenes (piernas, pecho, cabeza, espada) que se mueven
 * juntas. Cuando pasa detras de una pared, la pared se vuelve transparente.
 *
 *   WASD / flechas   caminar
 *   Click            golpe
 *   T                tinte: normal, rojo, fantasma
 *   + / -            mas grande / mas chico
 *   V                paredes que se aclaran: si / no
 *   Esc              salir
 *
 * Las baldosas vienen en assets/mazmorra.json: cada una con su recorte y su
 * punto de apoyo (el piso es un rombo; una pared, mucho mas alta). Las capas
 * del personaje copian la animacion de la primera con fw_anim_sync; la
 * espada va detras del cuerpo cuando mira hacia arriba o a la izquierda.
 *
 * Novedades: fw_tileset_load, fw_tileset_set_variant_list,
 * fw_tileset_set_autotile_list, fw_anim_sync, fw_anim_set_tint,
 * fw_anim_set_scale, fw_anim_scale, fw_iso_set_reveal.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO_PANTALLA   1280
#define ALTO_PANTALLA    720
#define ANCHO_CASILLA    96      /* pixeles del rombo */
#define ALTO_CASILLA     48
#define VELOCIDAD        3.5f    /* casillas por segundo */
#define CANTIDAD_CAPAS            4
#define CAMINABLE        ".x"    /* piso y huesos */
#define ALTURA_REVELAR   45      /* pixeles: el pecho del personaje */
#define RADIO_REVELAR    70      /* pixeles alrededor de ese punto */
#define OPACIDAD_PARED   0.3f

/* N=1 E=2 S=4 O=8: que pieza de pared va segun sus vecinas (0 = columna suelta) */
#define PAREDES "110,66,66,66,66,64,66,64,66,64,65,65,66,64,65,66"

static const char *PLANO =
    "##############\n"
    "#............#\n"
    "#..x.........#\n"
    "#....#...#...#\n"
    "#............#\n"
    "#.........x..#\n"
    "#............#\n"
    "#....#...#...#\n"
    "#..x.........#\n"
    "#............#\n"
    "#............#\n"
    "##############";

/* De abajo hacia arriba; la espada es la ultima */
static const char *ARCHIVOS[CANTIDAD_CAPAS] = {
    "assets/heroe_leather_pants.json",
    "assets/heroe_leather_chest.json",
    "assets/heroe_head_short.json",
    "assets/heroe_longsword.json",
};
#define ESPADA 3

static FwGrid     sala;
static FwTileset  baldosas;
static FwAnimator capas[CANTIDAD_CAPAS];
static float      heroe_col = 6.5f;
static float      heroe_fila = 5.5f;
static bool       golpeando;
static int        tinte;            /* 0 normal, 1 rojo, 2 fantasma */
static float      escala = 1;
static bool       revelar = true;

static const char *NOMBRES_TINTE[] = { "normal", "rojo", "fantasma" };

static void preparar_sala(void)
{
    sala = fw_grid_from_text(PLANO);
    fw_grid_set_shape(sala, FW_GRID_ISO);
    fw_grid_set_cell_size(sala, ANCHO_CASILLA, ALTO_CASILLA);

    baldosas = fw_tileset_load("assets/mazmorra.json");
    fw_tileset_set_variant_list(baldosas, ".", "16,17,18,19,36,37,38");
    fw_tileset_set_variant_list(baldosas, "x", "176,177,178,179");
    fw_tileset_set_autotile_list(baldosas, "#", PAREDES, FW_AUTOTILE_EDGES, "#");
    fw_tileset_set_under(baldosas, "x#", '.');      /* piso abajo de huesos y paredes */
    fw_tileset_set_raised(baldosas, "#", FW_TRUE);  /* altas: se ordenan con el personaje */
}

static void preparar_heroe(void)
{
    for (int i = 0; i < CANTIDAD_CAPAS; i++)
        capas[i] = fw_anim_load_aseprite(ARCHIVOS[i]);
    fw_anim_play(capas[0], "quieto");
}

/* Mueve si la casilla de destino se camina: primero en columnas, despues en filas */
static void mover(float paso_col, float paso_fila)
{
    if (fw_grid_is(sala, (int)floorf(heroe_col + paso_col), (int)floorf(heroe_fila), CAMINABLE))
        heroe_col += paso_col;
    if (fw_grid_is(sala, (int)floorf(heroe_col), (int)floorf(heroe_fila + paso_fila), CAMINABLE))
        heroe_fila += paso_fila;
}

/* Solo se mueve la primera capa: las demas la copian */
static void mover_heroe(float dt)
{
    FwAnimator lider = capas[0];
    if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
        fw_anim_play(lider, "golpe");
        fw_anim_restart(lider);
        golpeando = true;
    }
    if (golpeando && fw_anim_finished(lider))
        golpeando = false;
    if (golpeando)
        return;
    float derecha = fw_axis_x();
    float abajo = fw_axis_y();
    if (derecha == 0 && abajo == 0) {
        fw_anim_play(lider, "quieto");
        return;
    }
    fw_anim_play(lider, "correr");
    fw_anim_face(lider, derecha, abajo);            /* hacia donde va en la pantalla */

    /* las flechas mueven en la pantalla: hay que pasarlas a la grilla */
    float paso_col = derecha + abajo;
    float paso_fila = abajo - derecha;
    float largo = sqrtf(paso_col * paso_col + paso_fila * paso_fila);
    mover(paso_col / largo * VELOCIDAD * dt, paso_fila / largo * VELOCIDAD * dt);
}

static FwColor color_del_tinte(void)
{
    if (tinte == 1)
        return fw_rgb(255, 110, 110);
    if (tinte == 2)
        return fw_rgba(170, 200, 255, 120);         /* el alfa lo hace transparente */
    return FW_WHITE;
}

static void cambiar_escala(float cambio)
{
    escala += cambio;
    if (escala < 0.5f)
        escala = 0.5f;
    if (escala > 2)
        escala = 2;
}

static void vestir_capas(void)
{
    for (int i = 0; i < CANTIDAD_CAPAS; i++) {
        if (i > 0)
            fw_anim_sync(capas[i], capas[0]);       /* misma animacion, momento y direccion */
        fw_anim_set_tint(capas[i], color_del_tinte());
        fw_anim_set_scale(capas[i], escala);
    }
}

/* Mirando hacia arriba o a la izquierda, la espada queda detras del cuerpo */
static bool espada_atras(void)
{
    int direccion = fw_anim_direction(capas[0]);
    return direccion >= FW_DIR_SOUTHWEST && direccion <= FW_DIR_NORTH;
}

static void dibujar_heroe(void)
{
    /* todas en el mismo lugar: se dibujan en el orden en que se piden */
    float col = heroe_col - 0.5f;
    float fila = heroe_fila - 0.5f;
    if (espada_atras())
        fw_iso_draw_anim(capas[ESPADA], col, fila, 0, FW_FLIP_NONE);
    for (int i = 0; i < CANTIDAD_CAPAS; i++) {
        if (i != ESPADA)
            fw_iso_draw_anim(capas[i], col, fila, 0, FW_FLIP_NONE);
    }
    if (!espada_atras())
        fw_iso_draw_anim(capas[ESPADA], col, fila, 0, FW_FLIP_NONE);
}

static void dibujar_sala(void)
{
    fw_clear(fw_rgb(12, 10, 16));
    fw_tileset_draw(baldosas, sala);
    dibujar_heroe();
    /* las paredes delante del pecho del personaje se dibujan transparentes */
    if (revelar) {
        fw_iso_set_reveal(heroe_col - 0.5f, heroe_fila - 0.5f, ALTURA_REVELAR * escala,
                          RADIO_REVELAR * escala, OPACIDAD_PARED);
    } else {
        fw_iso_set_reveal(0, 0, 0, 0, 1);           /* radio 0: apagado */
    }
}

static void dibujar_interfaz(void)
{
    char texto[96];
    fw_camera_reset();
    fw_fill_rect(0, 0, ANCHO_PANTALLA, 26, fw_rgba(0, 0, 0, 170));
    snprintf(texto, sizeof texto, "Tinte (T): %s   Escala (+/-): %.2f   Paredes (V): %s",
             NOMBRES_TINTE[tinte], fw_anim_scale(capas[0]), revelar ? "se aclaran" : "normales");
    fw_draw_debug_text(texto, 8, 9, FW_WHITE);
    fw_draw_debug_text("WASD caminar   Click golpe", 8, ALTO_PANTALLA - 16, fw_rgb(200, 200, 210));
}

int main(void)
{
    if (!fw_init("44 - Personajes por capas y paredes que se aclaran", ANCHO_PANTALLA,
                 ALTO_PANTALLA, 0))
        return 1;
    fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA);      /* el mismo rombo que la grilla */
    preparar_sala();
    preparar_heroe();
    if (!baldosas || !capas[0]) {
        printf("Faltan imagenes: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_T))
            tinte = (tinte + 1) % 3;
        if (fw_was_key_pressed(FW_KEY_V))
            revelar = !revelar;
        if (fw_was_key_pressed(FW_KEY_EQUALS) || fw_was_key_pressed(FW_KEY_KP_PLUS))
            cambiar_escala(0.25f);
        if (fw_was_key_pressed(FW_KEY_MINUS) || fw_was_key_pressed(FW_KEY_KP_MINUS))
            cambiar_escala(-0.25f);

        /* logica */
        mover_heroe(dt);
        vestir_capas();
        float x = fw_iso_to_world_x(heroe_col, heroe_fila, 0);
        float y = fw_iso_to_world_y(heroe_col, heroe_fila, 0);
        fw_camera_set(x, y - 40, 1, 0);

        /* dibujo */
        dibujar_sala();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
