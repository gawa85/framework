/*
 * La cripta - prueba de concepto de un juego de accion en una mazmorra
 *
 * Bajas a una cripta llena de muertos que se levantan. Se juega como un
 * clasico de mazmorras con click (la camara arriba, isometrica) pero el
 * combate es exigente: cada golpe cuesta aguante, los enemigos avisan antes
 * de pegar y morir tiene precio.
 *
 *   Click izquierdo     caminar / atacar al enemigo marcado
 *   Shift + click       atacar ahi mismo, hacia el mouse
 *   WASD                caminar (tambien)
 *   Click derecho       guardia (mantener)
 *   Q                   desviar justo antes del golpe (lo deja aturdido)
 *   Espacio             rodar hacia el mouse (nada te toca)
 *   R                   golpe fuerte (rompe el equilibrio)
 *   1                   tomar un frasco
 *   E                   descansar en el altar (cura y revive a los muertos)
 *   U                   en el altar: subir de nivel con ecos
 *   Enter               empezar de nuevo (al final)
 *
 * Al morir dejas tus ecos en el piso y volves al ultimo altar: si llegas de
 * nuevo hasta la mancha, los recuperas; si moris antes, se pierden. Los
 * enemigos se iluminan antes de atacar: amarillo se bloquea o se desvia,
 * rojo hay que esquivarlo. Por la espalda, el dano es doble.
 *
 * Usa del motor: fw_tileset_load, fw_tileset_set_variant_list,
 * fw_tileset_set_autotile_list, fw_anim_sync, fw_anim_set_tint,
 * fw_anim_set_scale, fw_iso_set_reveal, fw_fighter_*, fw_light_*,
 * fw_grid_find_path, fw_popup_*, fw_camera_follow.
 *
 * Arte: Flare (flarerpg.org), CC-BY-SA 3.0. Ver CREDITOS.txt.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ANCHO_PANTALLA     1280
#define ALTO_PANTALLA      720
#define ANCHO_CASILLA      96      /* pixeles del rombo */
#define ALTO_CASILLA       48
#define CAMINABLE          ".xP"   /* piso, huesos y la salida */
#define VELOCIDAD_HEROE    3.6f    /* casillas por segundo */
#define VELOCIDAD_GUARDIA  1.6f
#define VELOCIDAD_RODANDO  7.5f
#define ALCANCE_HEROE      1.35f   /* casillas */
#define FRENTE             70      /* grados a cada lado: lo que alcanza un golpe */
#define SEPARACION         0.7f    /* casillas: nadie se pisa */
#define FRASCOS            4
#define CURA_FRASCO        45
#define VISTA_ENEMIGO      6.5f    /* casillas: a esta distancia se despiertan */
#define MAX_ENEMIGOS       16
#define MAX_PASOS          64
#define MAX_BRASEROS       16
#define CAPAS_HEROE        7
#define ESCALA_GUARDIAN    1.45f
#define DURACION_GOLPE     0.4f    /* segundos que dura la animacion de golpe del arte */
#define TIEMPO_CAIDO       3.0f    /* segundos de "has caido" antes de volver al altar */
#define DESTELLO           0.12f   /* segundos que brilla alguien al recibir un golpe */
#define COSTO_NIVEL        150     /* ecos por nivel, por el nivel que se tiene */

/* Movimientos: el numero es del juego, de 0 a 63 */
enum {
    TAJO, FUERTE, RODAR, DESVIAR,                           /* del heroe */
    ZOMBI_GOLPE, ESQUELETO_GOLPE, GUARDIAN_TAJO, GUARDIAN_MAZAZO
};

enum { ZOMBI, ESQUELETO, GUARDIAN };
enum { JUGANDO, CAIDO, VICTORIA };

typedef struct {
    int       tipo;
    FwAnimator anim;
    FwFighter luchador;
    float     col, fila;
    float     inicio_col, inicio_fila;
    bool      despierto;
    bool      dio_ecos;
    float     pausa;           /* segundos hasta su proximo ataque */
    float     destello;
    float     buscar;          /* segundos hasta volver a buscar camino */
    int       paso_col, paso_fila;
} Enemigo;

typedef struct {
    const char *nombre;
    float vida, velocidad, alcance;
    int   ecos;
} TipoEnemigo;

static const TipoEnemigo TIPOS[] = {
    /* nombre                     vida  velocidad alcance ecos */
    { "Muerto que camina",        70,   1.3f,     1.3f,   40 },
    { "Esqueleto de la guardia",  50,   2.3f,     1.4f,   60 },
    { "El Guardian de la cripta", 420,  1.7f,     2.0f,   600 },
};

static const char *MAPA[] = {
    "##################################",
    "#........####..............#######",
    "#......B.####............Z.#######",
    "#.................Z........#######",
    "#...A...........#......#...#######",
    "#..H.....####.......B......#######",
    "#........####..............#######",
    "#.x......####...#......#...#######",
    "#############........Z.....#######",
    "#############.x.........x..#######",
    "#############..............#######",
    "###################..#############",
    "###################..#############",
    "###################..#############",
    "###################..#############",
    "###################..#############",
    "############..................####",
    "############.B......B.......Z.####",
    "############...#..........#...####",
    "############.....E............####",
    "############............E.....####",
    "############...#..........#...####",
    "############.........E........####",
    "############.................x####",
    "#############..###################",
    "#############..###################",
    "#############..###################",
    "###....................###########",
    "###.B................B.###########",
    "###......x.............###########",
    "###P........G..........###########",
    "###..............x.....###########",
    "###.B................B.###########",
    "##################################",
};

/* Capas del heroe: 0 botas, 1 pantalon, 2 guantes, 3 pecho, 4 cabeza, 5 escudo, 6 espada */
static const char *ARCHIVOS_CAPAS[CAPAS_HEROE] = {
    "leather_boots", "leather_pants", "leather_gloves", "leather_chest",
    "head_short", "kite_shield", "longsword"
};
/* Que capa va primero segun hacia donde mira (la espada atras o adelante):
 * una fila por direccion, desde el este en sentido horario */
static const int ORDEN_CAPAS[8][CAPAS_HEROE] = {
    { 0, 1, 2, 3, 5, 4, 6 },   /* este */
    { 0, 1, 2, 3, 5, 4, 6 },   /* sureste */
    { 0, 1, 2, 6, 3, 4, 5 },   /* sur */
    { 6, 0, 1, 2, 3, 4, 5 },   /* suroeste */
    { 6, 0, 1, 2, 3, 5, 4 },   /* oeste */
    { 6, 0, 1, 2, 3, 5, 4 },   /* noroeste */
    { 6, 0, 1, 2, 3, 5, 4 },   /* norte */
    { 0, 1, 2, 3, 5, 4, 6 },   /* noreste */
};

static FwGrid     mapa;
static FwTileset  baldosas;
static FwFont     letra;
static FwFont     letra_grande;
static FwAnimator capas[CAPAS_HEROE];
static FwFighter  heroe;
static float      heroe_col, heroe_fila;
static float      rodar_col, rodar_fila;
static float      heroe_destello;
static int        camino_col[MAX_PASOS], camino_fila[MAX_PASOS];
static int        camino_largo, camino_paso;
static int        objetivo = -1;             /* enemigo al que va a atacar */
static Enemigo    enemigos[MAX_ENEMIGOS];
static int        cantidad_enemigos;
static int        braseros_col[MAX_BRASEROS], braseros_fila[MAX_BRASEROS];
static int        cantidad_braseros;
static int        altar_col, altar_fila;
static int        salida_col, salida_fila;
static int        inicio_col, inicio_fila;
static int        frascos;
static int        ecos;
static int        nivel;
static bool       hay_mancha;
static float      mancha_col, mancha_fila;
static int        mancha_ecos;
static int        estado;
static float      tiempo_caido;
static char       aviso[64];
static float      aviso_tiempo;

/* ---- Preparar --------------------------------------------------------------------- */

static void preparar_movimientos(void)
{
    /*                         tipo            prepara activo recupera (segundos) */
    fw_move_set(TAJO,          FW_MOVE_ATTACK, 0.15f, 0.12f, 0.28f);
    fw_move_set(FUERTE,        FW_MOVE_ATTACK, 0.45f, 0.15f, 0.45f);
    fw_move_set(RODAR,         FW_MOVE_DODGE,  0.00f, 0.35f, 0.15f);
    fw_move_set(DESVIAR,       FW_MOVE_PARRY,  0.03f, 0.22f, 0.40f);
    fw_move_set_cost(TAJO, FW_RES_STAMINA, 16);
    fw_move_set_cost(FUERTE, FW_RES_STAMINA, 38);
    fw_move_set_cost(RODAR, FW_RES_STAMINA, 22);
    fw_move_set_cost(DESVIAR, FW_RES_STAMINA, 10);
    fw_move_set_damage(TAJO, 18, 15);          /* dano y dano al equilibrio */
    fw_move_set_damage(FUERTE, 40, 50);

    fw_move_set(ZOMBI_GOLPE,     FW_MOVE_ATTACK, 0.70f, 0.15f, 0.70f);
    fw_move_set(ESQUELETO_GOLPE, FW_MOVE_ATTACK, 0.45f, 0.12f, 0.50f);
    fw_move_set(GUARDIAN_TAJO,   FW_MOVE_ATTACK, 0.60f, 0.15f, 0.55f);
    fw_move_set(GUARDIAN_MAZAZO, FW_MOVE_ATTACK, 1.00f, 0.20f, 0.90f);
    fw_move_set_damage(ZOMBI_GOLPE, 16, 20);
    fw_move_set_damage(ESQUELETO_GOLPE, 13, 15);
    fw_move_set_damage(GUARDIAN_TAJO, 24, 25);
    fw_move_set_damage(GUARDIAN_MAZAZO, 42, 45);
    fw_move_set_unblockable(GUARDIAN_MAZAZO, FW_TRUE);
}

/* Las baldosas de Flare, recortadas y con su punto de apoyo (ver herramientas/) */
static void preparar_baldosas(void)
{
    baldosas = fw_tileset_load("assets/mazmorra.json");
    fw_tileset_set_variant_list(baldosas, ".AEBHZG", "16,17,18,19,36,37,38");
    fw_tileset_set_variant_list(baldosas, "x", "176,177,178,179,180,181,182,183");
    fw_tileset_set_under(baldosas, "x", '.');
    /* las paredes cambian segun sus vecinas: 16 piezas, N=1 E=2 S=4 O=8 */
    fw_tileset_set_autotile_list(baldosas, "#", "110,66,66,66,66,64,66,64,66,64,65,65,66,64,65,66",
                                 FW_AUTOTILE_EDGES, "# ");
    fw_tileset_set_raised(baldosas, "#", FW_TRUE);
    fw_tileset_set_under(baldosas, "#", '.');       /* piso abajo: se ve si la pared se aclara */
    fw_tileset_set_tile(baldosas, "b", 151);        /* brasero */
    fw_tileset_set_tile(baldosas, "a", 264);        /* altar */
    fw_tileset_set_tile(baldosas, "P", 286);        /* escalera de salida */
    fw_tileset_set_under(baldosas, "baP", '.');
    fw_tileset_set_raised(baldosas, "ba", FW_TRUE);
}

/* Las paredes que no tocan piso no se ven: quedan vacias (' ') */
static void vaciar_relleno(void)
{
    int columnas = fw_grid_cols(mapa);
    int filas = fw_grid_rows(mapa);
    for (int fila = 0; fila < filas; fila++) {
        for (int col = 0; col < columnas; col++) {
            if (!fw_grid_is(mapa, col, fila, "#"))
                continue;
            bool toca_piso = false;
            for (int df = -1; df <= 1; df++) {
                for (int dc = -1; dc <= 1; dc++) {
                    if (fw_grid_inside(mapa, col + dc, fila + df) &&
                        !fw_grid_is(mapa, col + dc, fila + df, "# "))
                        toca_piso = true;
                }
            }
            if (!toca_piso)
                fw_grid_set(mapa, col, fila, ' ');
        }
    }
}

static void agregar_enemigo(int tipo, int col, int fila)
{
    if (cantidad_enemigos == MAX_ENEMIGOS)
        return;
    Enemigo *e = &enemigos[cantidad_enemigos++];
    memset(e, 0, sizeof *e);
    e->tipo = tipo;
    e->inicio_col = col + 0.5f;
    e->inicio_fila = fila + 0.5f;
    if (tipo == ZOMBI)
        e->anim = fw_anim_load_aseprite("assets/zombi.json");
    else
        e->anim = fw_anim_load_aseprite("assets/esqueleto.json");
    if (tipo == GUARDIAN)
        fw_anim_set_scale(e->anim, ESCALA_GUARDIAN);
}

/* Lee el mapa: las letras de cosas se cambian por lo que va en la casilla */
static void preparar_mapa(void)
{
    int filas = (int)(sizeof MAPA / sizeof MAPA[0]);
    int columnas = (int)strlen(MAPA[0]);
    mapa = fw_grid_create(columnas, filas, '#');
    fw_grid_set_shape(mapa, FW_GRID_ISO);
    fw_grid_set_cell_size(mapa, ANCHO_CASILLA, ALTO_CASILLA);
    for (int fila = 0; fila < filas; fila++) {
        for (int col = 0; col < columnas; col++) {
            char letra_mapa = MAPA[fila][col];
            char casilla = letra_mapa;
            if (letra_mapa == 'H') { inicio_col = col; inicio_fila = fila; casilla = '.'; }
            if (letra_mapa == 'Z') { agregar_enemigo(ZOMBI, col, fila); casilla = '.'; }
            if (letra_mapa == 'E') { agregar_enemigo(ESQUELETO, col, fila); casilla = '.'; }
            if (letra_mapa == 'G') { agregar_enemigo(GUARDIAN, col, fila); casilla = '.'; }
            if (letra_mapa == 'A') { altar_col = col; altar_fila = fila; casilla = 'a'; }
            if (letra_mapa == 'P') { salida_col = col; salida_fila = fila; }
            if (letra_mapa == 'B') {
                braseros_col[cantidad_braseros] = col;
                braseros_fila[cantidad_braseros] = fila;
                cantidad_braseros++;
                casilla = 'b';
            }
            fw_grid_set(mapa, col, fila, casilla);
        }
    }
    vaciar_relleno();
}

static void preparar_heroe(void)
{
    for (int i = 0; i < CAPAS_HEROE; i++) {
        char archivo[96];
        snprintf(archivo, sizeof archivo, "assets/heroe_%s.json", ARCHIVOS_CAPAS[i]);
        capas[i] = fw_anim_load_aseprite(archivo);
    }
    heroe = fw_fighter_create(100);
    fw_fighter_set_resource(heroe, FW_RES_POISE, 30, 20, 1);
    fw_fighter_set_stagger(heroe, 0.7f, 1.5f);
    fw_fighter_set_guard(heroe, 140, 0.15f);       /* arco de la guardia y cuanto dano pasa */
}

/* Aguante y fuerza segun el nivel */
static void aplicar_nivel(void)
{
    fw_fighter_set_resource(heroe, FW_RES_STAMINA, 100 + nivel * 12.0f, 50, 0.5f);
    fw_fighter_set_attack_multiplier(heroe, 1 + nivel * 0.15f);
}

static void avisar(const char *texto)
{
    snprintf(aviso, sizeof aviso, "%s", texto);
    aviso_tiempo = 2.5f;
}

/* Los muertos vuelven a su lugar (el guardian, solo si sigue en pie) */
static void revivir_enemigos(void)
{
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        if (e->tipo == GUARDIAN && e->luchador && fw_fighter_is_dead(e->luchador))
            continue;
        if (e->luchador)
            fw_fighter_free(e->luchador);
        const TipoEnemigo *tipo = &TIPOS[e->tipo];
        e->luchador = fw_fighter_create(tipo->vida);
        fw_fighter_set_resource(e->luchador, FW_RES_POISE, tipo->vida * 0.6f, 12, 2);
        fw_fighter_set_stagger(e->luchador, 1.6f, 2.5f);   /* aturdido: golpes por 2.5 */
        fw_fighter_set_weak_spot(e->luchador, 180, 100, 2); /* la espalda: dano doble */
        e->col = e->inicio_col;
        e->fila = e->inicio_fila;
        e->despierto = false;
        e->dio_ecos = false;
        e->pausa = 1;
        e->buscar = 0;
        fw_fighter_set_facing(e->luchador, fw_random_float(0, 360));
        fw_anim_set_direction(e->anim, fw_random_int(0, 7));
        fw_anim_play(e->anim, "quieto");
    }
}

/* Se vuelve al altar: vida y frascos llenos, los muertos se levantan */
static void descansar(void)
{
    fw_fighter_heal(heroe, fw_fighter_max_health(heroe));
    frascos = FRASCOS;
    heroe_col = altar_col + 1.5f;
    heroe_fila = altar_fila + 1.5f;
    camino_largo = 0;
    objetivo = -1;
    revivir_enemigos();
}

static void empezar_partida(void)
{
    if (heroe)
        fw_fighter_free(heroe);
    for (int i = 0; i < cantidad_enemigos; i++) {
        if (enemigos[i].luchador)
            fw_fighter_free(enemigos[i].luchador);
        enemigos[i].luchador = FW_NONE;
    }
    preparar_heroe();
    nivel = 0;
    ecos = 0;
    hay_mancha = false;
    aplicar_nivel();
    descansar();
    heroe_col = inicio_col + 0.5f;
    heroe_fila = inicio_fila + 0.5f;
    estado = JUGANDO;
    fw_popup_clear();
    avisar("La cripta");
}

/* ---- Utilidades ------------------------------------------------------------------- */

/* Un punto de la grilla (en casillas) en el mundo */
static float mundo_x(float col, float fila) { return fw_iso_to_world_x(col, fila, 0); }
static float mundo_y(float col, float fila) { return fw_iso_to_world_y(col, fila, 0); }

static bool es_caminable(float col, float fila)
{
    return fw_grid_is(mapa, (int)floorf(col), (int)floorf(fila), CAMINABLE);
}

/* Mueve si la casilla de destino se camina: primero en columnas, despues en filas */
static void mover(float *col, float *fila, float paso_col, float paso_fila)
{
    if (es_caminable(*col + paso_col, *fila))
        *col += paso_col;
    if (es_caminable(*col, *fila + paso_fila))
        *fila += paso_fila;
}

/* Un angulo en la grilla, mirado en la pantalla (para elegir la direccion del dibujo) */
static void mirar(FwAnimator anim, float angulo)
{
    float dc = fw_dir_x(angulo);
    float df = fw_dir_y(angulo);
    fw_anim_face(anim, dc - df, (dc + df) * 0.5f);
}

static void mostrar(float col, float fila, const char *texto, FwColor color, float escala)
{
    fw_popup_add_ex(mundo_x(col, fila), mundo_y(col, fila) - 110, texto, color, escala);
}

/* Un numero que sale arriba de quien recibe el golpe */
static void mostrar_golpe(int resultado, FwFighter quien, float col, float fila, bool es_heroe)
{
    char texto[32];
    int dano = (int)(fw_fighter_last_damage(quien) + 0.5f);
    FwColor color = es_heroe ? FW_RED : FW_WHITE;
    switch (resultado) {
    case FW_HIT_DODGED:
        mostrar(col, fila, "esquivado", fw_rgb(170, 170, 190), 1.5f);
        break;
    case FW_HIT_PARRIED:
        mostrar(col, fila, "desviado!", FW_YELLOW, 2);
        fw_camera_shake(4, 0.15f);
        break;
    case FW_HIT_BLOCKED:
        snprintf(texto, sizeof texto, "bloqueado %d", dano);
        mostrar(col, fila, texto, fw_rgb(140, 190, 255), 1.5f);
        break;
    case FW_HIT_TAKEN:
    case FW_HIT_STAGGERED:
    case FW_HIT_KILLED:
        snprintf(texto, sizeof texto, "%d", dano);
        if (fw_fighter_last_multiplier(quien) > 1) {
            snprintf(texto, sizeof texto, "%d critico!", dano);
            color = fw_rgb(255, 150, 40);
        }
        mostrar(col, fila, texto, color, resultado == FW_HIT_TAKEN ? 1.5f : 2);
        fw_camera_shake(resultado == FW_HIT_TAKEN ? 3 : 6, 0.2f);
        break;
    default:
        break;
    }
}

/* El otro esta cerca y adelante (dentro del arco del golpe) */
static bool alcanza(float col, float fila, FwFighter atacante, float otro_col, float otro_fila,
                    float alcance)
{
    if (fw_distance(col, fila, otro_col, otro_fila) > alcance)
        return false;
    float hacia_el = fw_angle_to(col, fila, otro_col, otro_fila);
    float desvio = fw_angle_difference(fw_fighter_facing(atacante), hacia_el);
    return fabsf(desvio) <= FRENTE;
}

/* El enemigo vivo que esta debajo del mouse (su cuerpo, no solo los pies) */
static int enemigo_bajo_mouse(float mouse_x, float mouse_y)
{
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        if (fw_fighter_is_dead(e->luchador))
            continue;
        float alto = e->tipo == GUARDIAN ? 130 : 90;
        float pies_x = mundo_x(e->col, e->fila);
        float pies_y = mundo_y(e->col, e->fila);
        if (fabsf(mouse_x - pies_x) < 28 && mouse_y < pies_y + 10 && mouse_y > pies_y - alto)
            return i;
    }
    return -1;
}

/* Arranca un golpe en la animacion, estirada para que dure lo que el movimiento */
static void animar_golpe(FwAnimator anim, int movimiento_total_ms)
{
    fw_anim_play(anim, "golpe");
    fw_anim_restart(anim);
    fw_anim_set_speed(anim, DURACION_GOLPE * 1000 / movimiento_total_ms);
}

/* ---- Heroe ------------------------------------------------------------------------ */

static void ir_a(int col, int fila)
{
    int pasos = fw_grid_find_path(mapa, (int)heroe_col, (int)heroe_fila, col, fila, CAMINABLE,
                                  FW_TRUE);
    camino_largo = pasos < MAX_PASOS ? pasos : MAX_PASOS;
    for (int i = 0; i < camino_largo; i++) {
        camino_col[i] = fw_path_col(i);
        camino_fila[i] = fw_path_row(i);
    }
    camino_paso = 0;
}

static void atacar(int movimiento, float hacia_col, float hacia_fila)
{
    if (!fw_fighter_is_free(heroe))
        return;
    fw_fighter_set_facing(heroe, fw_angle_to(heroe_col, heroe_fila, hacia_col, hacia_fila));
    if (fw_fighter_start(heroe, movimiento)) {
        animar_golpe(capas[0], movimiento == TAJO ? 550 : 1050);
        camino_largo = 0;
    }
}

static void tomar_frasco(void)
{
    if (frascos == 0 || !fw_fighter_is_free(heroe))
        return;
    frascos--;
    fw_fighter_heal(heroe, CURA_FRASCO);
    mostrar(heroe_col, heroe_fila, "+45", fw_rgb(90, 230, 110), 1.5f);
}

static bool cerca_del_altar(void)
{
    return fw_distance(heroe_col, heroe_fila, altar_col + 0.5f, altar_fila + 0.5f) < 2.2f;
}

static void usar_altar(void)
{
    if (!cerca_del_altar())
        return;
    descansar();
    avisar("Descansaste en el altar");
}

static void subir_nivel(void)
{
    int costo = COSTO_NIVEL * (nivel + 1);
    if (!cerca_del_altar())
        return;
    if (ecos < costo) {
        avisar("No alcanzan los ecos");
        return;
    }
    ecos -= costo;
    nivel++;
    aplicar_nivel();
    avisar("Mas fuerte y con mas aguante");
}

static void entrada_heroe(void)
{
    float mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
    float mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    float mouse_col = fw_iso_col_at(mouse_x, mouse_y);
    float mouse_fila = fw_iso_row_at(mouse_x, mouse_y);
    bool shift = fw_is_key_down(FW_KEY_LSHIFT) || fw_is_key_down(FW_KEY_RSHIFT);

    if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
        int bajo_mouse = enemigo_bajo_mouse(mouse_x, mouse_y);
        objetivo = -1;
        if (shift)
            atacar(TAJO, mouse_col, mouse_fila);
        else if (bajo_mouse >= 0)
            objetivo = bajo_mouse;
        else
            ir_a((int)floorf(mouse_col), (int)floorf(mouse_fila));
    } else if (fw_is_mouse_down(FW_MOUSE_LEFT) && !shift && objetivo < 0 && camino_largo == 0) {
        ir_a((int)floorf(mouse_col), (int)floorf(mouse_fila));   /* mantener: sigue el mouse */
    }
    if (fw_was_key_pressed(FW_KEY_R))
        atacar(FUERTE, mouse_col, mouse_fila);
    if (fw_was_key_pressed(FW_KEY_Q) && fw_fighter_is_free(heroe)) {
        fw_fighter_set_facing(heroe, fw_angle_to(heroe_col, heroe_fila, mouse_col, mouse_fila));
        fw_fighter_start(heroe, DESVIAR);
    }
    if (fw_was_key_pressed(FW_KEY_SPACE) && fw_fighter_start(heroe, RODAR)) {
        float hacia = fw_angle_to(heroe_col, heroe_fila, mouse_col, mouse_fila);
        rodar_col = fw_dir_x(hacia);
        rodar_fila = fw_dir_y(hacia);
        fw_fighter_set_facing(heroe, hacia);
        camino_largo = 0;
    }
    if (fw_was_key_pressed(FW_KEY_1)) tomar_frasco();
    if (fw_was_key_pressed(FW_KEY_E)) usar_altar();
    if (fw_was_key_pressed(FW_KEY_U)) subir_nivel();

    bool guardia = fw_is_mouse_down(FW_MOUSE_RIGHT);
    fw_fighter_set_blocking(heroe, guardia);
    if (guardia && fw_fighter_is_free(heroe)) {
        fw_fighter_set_facing(heroe, fw_angle_to(heroe_col, heroe_fila, mouse_col, mouse_fila));
        camino_largo = 0;
    }
}

/* Camina por el camino del click, hacia el objetivo o con el teclado */
static bool mover_heroe(float dt)
{
    if (fw_fighter_move(heroe) == RODAR) {
        float paso = VELOCIDAD_RODANDO * dt;
        mover(&heroe_col, &heroe_fila, rodar_col * paso, rodar_fila * paso);
        return true;
    }
    if (!fw_fighter_is_free(heroe) && !fw_fighter_is_blocking(heroe))
        return false;
    float velocidad = fw_fighter_is_blocking(heroe) ? VELOCIDAD_GUARDIA : VELOCIDAD_HEROE;

    /* el teclado manda: las flechas mueven en la pantalla, hay que pasarlas a la grilla */
    float derecha = fw_axis_x();
    float abajo = fw_axis_y();
    float hacia_col = derecha + abajo;
    float hacia_fila = abajo - derecha;
    if (hacia_col != 0 || hacia_fila != 0) {
        camino_largo = 0;
        objetivo = -1;
    } else if (objetivo >= 0) {
        Enemigo *e = &enemigos[objetivo];
        if (fw_fighter_is_dead(e->luchador)) {
            objetivo = -1;
            return false;
        }
        if (fw_distance(heroe_col, heroe_fila, e->col, e->fila) < ALCANCE_HEROE - 0.2f) {
            atacar(TAJO, e->col, e->fila);            /* llego: pega */
            objetivo = -1;
            return false;
        }
        hacia_col = e->col - heroe_col;
        hacia_fila = e->fila - heroe_fila;
    } else if (camino_paso < camino_largo) {
        float destino_col = camino_col[camino_paso] + 0.5f;
        float destino_fila = camino_fila[camino_paso] + 0.5f;
        if (fw_distance(heroe_col, heroe_fila, destino_col, destino_fila) < 0.15f) {
            camino_paso++;
            return camino_paso < camino_largo;
        }
        hacia_col = destino_col - heroe_col;
        hacia_fila = destino_fila - heroe_fila;
    } else {
        camino_largo = 0;
        return false;
    }
    float largo = sqrtf(hacia_col * hacia_col + hacia_fila * hacia_fila);
    if (largo < 0.001f)
        return false;
    hacia_col /= largo;
    hacia_fila /= largo;
    if (!fw_fighter_is_blocking(heroe))
        fw_fighter_set_facing(heroe, fw_angle_to(0, 0, hacia_col, hacia_fila));
    mover(&heroe_col, &heroe_fila, hacia_col * velocidad * dt, hacia_fila * velocidad * dt);
    return true;
}

static void golpes_del_heroe(void)
{
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        float alcance = ALCANCE_HEROE + (e->tipo == GUARDIAN ? 0.4f : 0);
        if (!alcanza(heroe_col, heroe_fila, heroe, e->col, e->fila, alcance))
            continue;
        int resultado = fw_fighter_hit(heroe, e->luchador);   /* nada si no esta pegando */
        if (resultado == FW_HIT_NONE)
            continue;
        mostrar_golpe(resultado, e->luchador, e->col, e->fila, false);
        if (resultado >= FW_HIT_TAKEN) {
            e->destello = DESTELLO;
            e->despierto = true;
        }
    }
}

/* La animacion del heroe sale de lo que esta haciendo */
static void animar_heroe(bool caminando)
{
    FwAnimator lider = capas[0];
    int movimiento = fw_fighter_move(heroe);
    if (fw_fighter_is_dead(heroe))
        fw_anim_play(lider, "muerte");
    else if (fw_fighter_phase(heroe) == FW_PHASE_STAGGER)
        fw_anim_play(lider, "herido");
    else if (movimiento == RODAR)
        fw_anim_play(lider, "correr");
    else if (movimiento == DESVIAR || fw_fighter_is_blocking(heroe))
        fw_anim_play(lider, "bloqueo");
    else if (movimiento == TAJO || movimiento == FUERTE)
        ;                                              /* ya arranco en atacar() */
    else if (caminando)
        fw_anim_play(lider, "correr");
    else
        fw_anim_play(lider, "quieto");
    if (movimiento != TAJO && movimiento != FUERTE)
        fw_anim_set_speed(lider, movimiento == RODAR ? 2 : 1);
    mirar(lider, fw_fighter_facing(heroe));

    /* rodando se ve medio transparente; golpeado, rojo un instante */
    FwColor tinte = FW_WHITE;
    if (movimiento == RODAR)
        tinte = fw_rgba(255, 255, 255, 140);
    if (heroe_destello > 0)
        tinte = fw_rgb(255, 110, 110);
    for (int i = 0; i < CAPAS_HEROE; i++) {
        if (i > 0)
            fw_anim_sync(capas[i], lider);             /* las demas capas copian al lider */
        fw_anim_set_tint(capas[i], tinte);
    }
}

/* ---- Enemigos --------------------------------------------------------------------- */

static int elegir_ataque(const Enemigo *e)
{
    if (e->tipo == ZOMBI)
        return ZOMBI_GOLPE;
    if (e->tipo == ESQUELETO)
        return ESQUELETO_GOLPE;
    return fw_random_pick("60,40") == 0 ? GUARDIAN_TAJO : GUARDIAN_MAZAZO;
}

static int duracion_ataque_ms(int ataque)
{
    if (ataque == ZOMBI_GOLPE)     return 1550;
    if (ataque == ESQUELETO_GOLPE) return 1070;
    if (ataque == GUARDIAN_TAJO)   return 1300;
    return 2100;
}

/* Hacia donde camina: derecho si esta cerca; si no, por el camino mas corto */
static void perseguir(Enemigo *e, float dt)
{
    float velocidad = TIPOS[e->tipo].velocidad;
    float destino_col = heroe_col;
    float destino_fila = heroe_fila;
    e->buscar -= dt;
    if (fw_distance(e->col, e->fila, heroe_col, heroe_fila) > 2) {
        if (e->buscar <= 0) {
            e->buscar = 0.4f;
            int pasos = fw_grid_find_path(mapa, (int)e->col, (int)e->fila, (int)heroe_col,
                                          (int)heroe_fila, CAMINABLE, FW_TRUE);
            e->paso_col = pasos > 0 ? fw_path_col(0) : (int)heroe_col;
            e->paso_fila = pasos > 0 ? fw_path_row(0) : (int)heroe_fila;
        }
        destino_col = e->paso_col + 0.5f;
        destino_fila = e->paso_fila + 0.5f;
        if (fw_distance(e->col, e->fila, destino_col, destino_fila) < 0.2f)
            e->buscar = 0;
    }
    float hacia = fw_angle_to(e->col, e->fila, destino_col, destino_fila);
    fw_fighter_set_facing(e->luchador, hacia);
    float paso = velocidad * dt;
    mover(&e->col, &e->fila, fw_dir_x(hacia) * paso, fw_dir_y(hacia) * paso);
}

static void pensar_enemigo(Enemigo *e, float dt)
{
    FwFighter yo = e->luchador;
    if (fw_fighter_is_dead(yo) || fw_fighter_is_dead(heroe))
        return;
    float distancia = fw_distance(e->col, e->fila, heroe_col, heroe_fila);
    if (!e->despierto) {
        if (distancia > VISTA_ENEMIGO)
            return;
        e->despierto = true;
        if (e->tipo == GUARDIAN)
            avisar("El Guardian de la cripta");
    }
    float hacia_heroe = fw_angle_to(e->col, e->fila, heroe_col, heroe_fila);
    if (fw_fighter_phase(yo) == FW_PHASE_WINDUP) {       /* prepara: sigue girando, despacio */
        float mira = fw_rotate_towards(fw_fighter_facing(yo), hacia_heroe, 120 * dt);
        fw_fighter_set_facing(yo, mira);
    }
    e->pausa -= dt;
    if (!fw_fighter_is_free(yo))
        return;
    float alcance = TIPOS[e->tipo].alcance;
    if (distancia > alcance - 0.25f) {
        perseguir(e, dt);
        return;
    }
    fw_fighter_set_facing(yo, hacia_heroe);
    if (e->pausa > 0)
        return;
    int ataque = elegir_ataque(e);
    if (fw_fighter_start(yo, ataque))
        animar_golpe(e->anim, duracion_ataque_ms(ataque));
    e->pausa = fw_random_float(0.4f, 1.4f);
}

static void golpes_del_enemigo(Enemigo *e)
{
    if (!alcanza(e->col, e->fila, e->luchador, heroe_col, heroe_fila, TIPOS[e->tipo].alcance))
        return;
    int resultado = fw_fighter_hit(e->luchador, heroe);
    if (resultado == FW_HIT_NONE)
        return;
    mostrar_golpe(resultado, heroe, heroe_col, heroe_fila, true);
    if (resultado == FW_HIT_PARRIED)
        mostrar(e->col, e->fila, "aturdido", fw_rgb(200, 200, 255), 1.5f);
    if (resultado >= FW_HIT_TAKEN)
        heroe_destello = DESTELLO;
}

/* Al morir deja sus ecos */
static void cobrar(Enemigo *e)
{
    if (e->dio_ecos || !fw_fighter_is_dead(e->luchador))
        return;
    e->dio_ecos = true;
    ecos += TIPOS[e->tipo].ecos;
    char texto[32];
    snprintf(texto, sizeof texto, "+%d ecos", TIPOS[e->tipo].ecos);
    mostrar(e->col, e->fila - 0.4f, texto, fw_rgb(160, 230, 255), 1.5f);
    if (e->tipo == GUARDIAN)
        avisar("La escalera quedo libre");
}

/* El color avisa que prepara: amarillo se bloquea, rojo hay que esquivar */
static FwColor tinte_enemigo(const Enemigo *e)
{
    FwFighter yo = e->luchador;
    FwColor normal = e->tipo == GUARDIAN ? fw_rgb(255, 190, 170) : FW_WHITE;
    if (e->destello > 0)
        return fw_rgb(255, 90, 90);
    if (fw_fighter_phase(yo) == FW_PHASE_STAGGER)
        return fw_rgb(160, 160, 255);
    if (fw_fighter_phase(yo) != FW_PHASE_WINDUP)
        return normal;
    FwColor aviso_color = fw_fighter_move(yo) == GUARDIAN_MAZAZO ? FW_RED : FW_YELLOW;
    return fw_color_lerp(normal, aviso_color, fw_fighter_phase_progress(yo));
}

static void animar_enemigo(Enemigo *e, bool caminando)
{
    FwFighter yo = e->luchador;
    int fase = fw_fighter_phase(yo);
    if (fw_fighter_is_dead(yo)) {
        fw_anim_play(e->anim, "muerte");
        fw_anim_set_speed(e->anim, 1);
    } else if (fase == FW_PHASE_STAGGER) {
        fw_anim_play(e->anim, "herido");
        fw_anim_set_speed(e->anim, 1);
    } else if (fw_fighter_move(yo) < 0) {
        fw_anim_play(e->anim, caminando ? "correr" : "quieto");
        fw_anim_set_speed(e->anim, 1);
    }
    mirar(e->anim, fw_fighter_facing(yo));
    fw_anim_set_tint(e->anim, tinte_enemigo(e));
}

static void actualizar_enemigos(float dt)
{
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        float antes_col = e->col;
        float antes_fila = e->fila;
        pensar_enemigo(e, dt);
        fw_fighter_set_position(e->luchador, e->col, e->fila);
        golpes_del_enemigo(e);
        cobrar(e);
        if (e->destello > 0)
            e->destello -= dt;
        bool caminando = antes_col != e->col || antes_fila != e->fila;
        animar_enemigo(e, caminando);
    }
}

/* Nadie se pisa: se separan de a dos */
static void separar(float *col_a, float *fila_a, float *col_b, float *fila_b, bool mover_b)
{
    float distancia = fw_distance(*col_a, *fila_a, *col_b, *fila_b);
    if (distancia >= SEPARACION || distancia == 0)
        return;
    float falta = SEPARACION - distancia;
    float hacia_afuera = fw_angle_to(*col_b, *fila_b, *col_a, *fila_a);
    float parte = mover_b ? falta / 2 : falta;
    mover(col_a, fila_a, fw_dir_x(hacia_afuera) * parte, fw_dir_y(hacia_afuera) * parte);
    if (mover_b)
        mover(col_b, fila_b, -fw_dir_x(hacia_afuera) * parte, -fw_dir_y(hacia_afuera) * parte);
}

static void separar_todos(void)
{
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *a = &enemigos[i];
        if (fw_fighter_is_dead(a->luchador))
            continue;
        if (fw_fighter_move(heroe) != RODAR)            /* rodando se pasa entre ellos */
            separar(&heroe_col, &heroe_fila, &a->col, &a->fila, false);
        for (int j = i + 1; j < cantidad_enemigos; j++) {
            Enemigo *b = &enemigos[j];
            if (!fw_fighter_is_dead(b->luchador))
                separar(&a->col, &a->fila, &b->col, &b->fila, true);
        }
    }
}

/* ---- Morir y ganar ---------------------------------------------------------------- */

static void revisar_muerte(float dt)
{
    if (estado == JUGANDO && fw_fighter_is_dead(heroe)) {
        estado = CAIDO;
        tiempo_caido = TIEMPO_CAIDO;
        hay_mancha = ecos > 0;                         /* la mancha anterior se pierde */
        mancha_col = heroe_col;
        mancha_fila = heroe_fila;
        mancha_ecos = ecos;
        ecos = 0;
        return;
    }
    if (estado != CAIDO)
        return;
    tiempo_caido -= dt;
    if (tiempo_caido > 0)
        return;
    fw_fighter_free(heroe);
    preparar_heroe();
    aplicar_nivel();
    descansar();
    estado = JUGANDO;
}

static void revisar_mancha(void)
{
    if (estado != JUGANDO || !hay_mancha || fw_distance(heroe_col, heroe_fila, mancha_col, mancha_fila) > 0.7f)
        return;
    hay_mancha = false;
    ecos += mancha_ecos;
    char texto[40];
    snprintf(texto, sizeof texto, "Recuperaste %d ecos", mancha_ecos);
    avisar(texto);
}

static bool guardian_muerto(void)
{
    for (int i = 0; i < cantidad_enemigos; i++) {
        if (enemigos[i].tipo == GUARDIAN)
            return fw_fighter_is_dead(enemigos[i].luchador);
    }
    return true;
}

static void revisar_salida(void)
{
    if (estado != JUGANDO || !guardian_muerto())
        return;
    if ((int)heroe_col == salida_col && (int)heroe_fila == salida_fila)
        estado = VICTORIA;
}

/* ---- Dibujo ----------------------------------------------------------------------- */

static void dibujar_heroe(void)
{
    int direccion = fw_anim_direction(capas[0]);
    for (int i = 0; i < CAPAS_HEROE; i++) {
        FwAnimator capa = capas[ORDEN_CAPAS[direccion][i]];
        fw_iso_draw_anim(capa, heroe_col - 0.5f, heroe_fila - 0.5f, 0, FW_FLIP_NONE);
    }
}

static void dibujar_mundo(void)
{
    fw_clear(FW_BLACK);
    fw_tileset_draw(baldosas, mapa);
    if (hay_mancha) {
        float brillo = 0.6f + 0.4f * sinf((float)fw_time() * 4);
        fw_iso_draw_diamond(mancha_col - 0.5f, mancha_fila - 0.5f, 0,
                            fw_color_lerp(FW_BLACK, fw_rgb(90, 220, 200), brillo), FW_TRUE);
    }
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        fw_iso_draw_anim(e->anim, e->col - 0.5f, e->fila - 0.5f, 0, FW_FLIP_NONE);
    }
    dibujar_heroe();
    /* las paredes que tapan al heroe se ven transparentes */
    fw_iso_set_reveal(heroe_col - 0.5f, heroe_fila - 0.5f, 45, 70, 0.3f);
    fw_iso_flush();
}

static void dibujar_luces(void)
{
    float tiempo = (float)fw_time();
    fw_light_add(mundo_x(heroe_col, heroe_fila), mundo_y(heroe_col, heroe_fila) - 30, 330,
                 fw_rgba(255, 220, 170, 255));
    for (int i = 0; i < cantidad_braseros; i++) {
        float col = braseros_col[i] + 0.5f;
        float fila = braseros_fila[i] + 0.5f;
        float titila = 230 + 18 * sinf(tiempo * 9 + i * 1.7f);
        fw_light_add(mundo_x(col, fila), mundo_y(col, fila) - 40, titila,
                     fw_rgba(255, 150, 60, 230));
    }
    float altar_x = mundo_x(altar_col + 0.5f, altar_fila + 0.5f);
    float altar_y = mundo_y(altar_col + 0.5f, altar_fila + 0.5f);
    fw_light_add(altar_x, altar_y - 30, 200, fw_rgba(140, 170, 255, 220));
    if (hay_mancha)
        fw_light_add(mundo_x(mancha_col, mancha_fila), mundo_y(mancha_col, mancha_fila), 90,
                     fw_rgba(90, 220, 200, 200));
    if (guardian_muerto())
        fw_light_add(mundo_x(salida_col + 0.5f, salida_fila + 0.5f),
                     mundo_y(salida_col + 0.5f, salida_fila + 0.5f), 220,
                     fw_rgba(200, 140, 255, 230));
    fw_light_draw();
}

/* ---- Interfaz --------------------------------------------------------------------- */

static void texto_centrado(FwFont fuente, const char *texto, float y, FwColor color)
{
    float ancho = (float)fw_text_width(fuente, texto);
    fw_draw_text(fuente, texto, (ANCHO_PANTALLA - ancho) / 2, y, color);
}

/* Un circulo lleno hasta la altura del valor: se recorta con fw_clip_set */
static void dibujar_orbe(int centro_x, float valor, float maximo, FwColor color)
{
    const int radio = 52;
    const int centro_y = ALTO_PANTALLA - 64;
    int alto_lleno = (int)(2 * radio * valor / maximo);
    fw_fill_circle(centro_x, centro_y, radio, fw_color_lerp(color, FW_BLACK, 0.8f));
    fw_clip_set(centro_x - radio, centro_y + radio - alto_lleno, 2 * radio, alto_lleno);
    fw_fill_circle(centro_x, centro_y, radio, color);
    fw_clip_reset();
    fw_draw_circle(centro_x, centro_y, radio, fw_rgb(150, 130, 100));
}

static void dibujar_barra(float x, float y, float ancho, float alto, float valor, float maximo,
                          FwColor color)
{
    fw_fill_rect(x - 2, y - 2, ancho + 4, alto + 4, fw_rgb(20, 18, 16));
    fw_fill_rect(x, y, ancho * valor / maximo, alto, color);
}

/* Arriba: el enemigo que tiene el mouse encima, o el guardian si ya desperto */
static void dibujar_enemigo_marcado(void)
{
    float mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
    float mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    int marcado = enemigo_bajo_mouse(mouse_x, mouse_y);
    for (int i = 0; i < cantidad_enemigos && marcado < 0; i++) {
        Enemigo *e = &enemigos[i];
        if (e->tipo == GUARDIAN && e->despierto && !fw_fighter_is_dead(e->luchador))
            marcado = i;
    }
    if (marcado < 0)
        return;
    Enemigo *e = &enemigos[marcado];
    texto_centrado(letra, TIPOS[e->tipo].nombre, 14, fw_rgb(230, 210, 160));
    dibujar_barra(ANCHO_PANTALLA / 2 - 180, 44, 360, 10, fw_fighter_health(e->luchador),
                  fw_fighter_max_health(e->luchador), fw_rgb(170, 30, 30));
}

static void dibujar_interfaz(float dt)
{
    char texto[64];
    fw_camera_reset();
    dibujar_orbe(80, fw_fighter_health(heroe), fw_fighter_max_health(heroe), fw_rgb(190, 25, 35));
    float aguante = fw_fighter_resource(heroe, FW_RES_STAMINA);
    float aguante_maximo = fw_fighter_resource_max(heroe, FW_RES_STAMINA);
    dibujar_barra(150, ALTO_PANTALLA - 40, 260 * aguante_maximo / 100, 10, aguante, aguante_maximo,
                  fw_rgb(70, 190, 80));
    snprintf(texto, sizeof texto, "Frascos %d  (1)", frascos);
    fw_draw_text(letra, texto, 150, ALTO_PANTALLA - 72, fw_rgb(230, 120, 110));
    snprintf(texto, sizeof texto, "Ecos %d   Nivel %d", ecos, nivel);
    fw_draw_text(letra, texto, ANCHO_PANTALLA - 250, ALTO_PANTALLA - 44, fw_rgb(160, 230, 255));
    dibujar_enemigo_marcado();

    if (cerca_del_altar() && estado == JUGANDO) {
        snprintf(texto, sizeof texto, "E: descansar    U: subir de nivel (%d ecos)",
                 COSTO_NIVEL * (nivel + 1));
        texto_centrado(letra, texto, ALTO_PANTALLA - 120, fw_rgb(170, 190, 255));
    }
    if (aviso_tiempo > 0) {
        aviso_tiempo -= dt;
        float alfa = aviso_tiempo > 1 ? 1 : aviso_tiempo;
        texto_centrado(letra_grande, aviso, 170, fw_rgba(230, 210, 160, (int)(alfa * 255)));
    }
    if (estado == CAIDO)
        texto_centrado(letra_grande, "HAS CAIDO", ALTO_PANTALLA / 2 - 30, fw_rgb(170, 20, 20));
    if (estado == VICTORIA) {
        fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 170));
        texto_centrado(letra_grande, "La cripta queda en silencio", ALTO_PANTALLA / 2 - 40,
                       fw_rgb(230, 210, 160));
        texto_centrado(letra, "Enter: jugar de nuevo", ALTO_PANTALLA / 2 + 20, FW_WHITE);
    }
}

int main(void)
{
    if (!fw_init("La cripta", ANCHO_PANTALLA, ALTO_PANTALLA, 0))
        return 1;
    fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA);      /* el mismo rombo que la grilla */
    fw_light_set_ambient(fw_rgb(14, 12, 22));
    fw_light_set_shadows(FW_FALSE);
    fw_popup_set_motion(1.0f, 50, 20, 0);
    letra = fw_font_load("assets/DejaVuSans.ttf", 22);
    letra_grande = fw_font_load("assets/DejaVuSans-Bold.ttf", 44);
    fw_popup_set_font(letra);
    fw_random_randomize();
    preparar_movimientos();
    preparar_baldosas();
    preparar_mapa();
    empezar_partida();

    while (fw_frame()) {
        float dt = fw_delta();
        fw_camera_follow(mundo_x(heroe_col, heroe_fila), mundo_y(heroe_col, heroe_fila) - 40, 8);

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (estado == VICTORIA && fw_was_key_pressed(FW_KEY_ENTER))
            empezar_partida();
        if (estado == JUGANDO)
            entrada_heroe();

        /* logica */
        bool caminando = false;
        if (estado == JUGANDO)
            caminando = mover_heroe(dt);
        fw_fighter_set_position(heroe, heroe_col, heroe_fila);
        golpes_del_heroe();
        actualizar_enemigos(dt);
        separar_todos();
        if (heroe_destello > 0)
            heroe_destello -= dt;
        animar_heroe(caminando);
        revisar_muerte(dt);
        revisar_mancha();
        revisar_salida();

        /* dibujo */
        dibujar_mundo();
        dibujar_luces();
        fw_popup_draw();

        /* interfaz */
        dibujar_interfaz(dt);
    }

    fw_shutdown();
    return 0;
}
