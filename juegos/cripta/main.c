/*
 * La cripta - prueba de concepto de un juego de accion en una mazmorra
 *
 * Bajas a una cripta llena de muertos que se levantan. Pixel art crudo y
 * oscuro, vista de arriba: se juega como un clasico de mazmorras con click,
 * pero el combate es exigente: cada golpe cuesta aguante, los enemigos
 * avisan antes de pegar y morir tiene precio.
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
 * Usa del motor: fw_set_logical_size con FW_SCALE_PIXEL (lienzo chico,
 * pixeles gordos), fw_post_* (vineta tramada, grano, tinte, destellos),
 * fw_tileset_load con autotile de 47 piezas, fw_sort con las paredes,
 * fw_light_* con sombras de las paredes, fw_fighter_*, fw_grid_find_path,
 * fw_popup_*, fw_emitter_* y fw_camera_follow.
 *
 * Arte: 0x72, "16x16 DungeonTileset II" (CC0). Letra: Press Start 2P (OFL).
 * Ver CREDITOS.txt.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ANCHO_PANTALLA     384     /* pixeles del lienzo: se agranda entero */
#define ALTO_PANTALLA      216
#define ZOOM_VENTANA       3
#define CASILLA            16      /* pixeles */
#define CAMINABLE          ".xP"   /* piso, huesos y la salida */
#define PAREDES            "#wv "  /* se unen entre si y tapan la luz */
#define VELOCIDAD_HEROE    4.2f    /* casillas por segundo */
#define VELOCIDAD_GUARDIA  1.8f
#define VELOCIDAD_RODANDO  8.5f
#define ALCANCE_HEROE      1.35f   /* casillas */
#define FRENTE             70      /* grados a cada lado: lo que alcanza un golpe */
#define SEPARACION         0.7f    /* casillas: nadie se pisa */
#define FRASCOS            4
#define CURA_FRASCO        45
#define VISTA_ENEMIGO      6.5f    /* casillas: a esta distancia se despiertan */
#define MAX_ENEMIGOS       16
#define MAX_PASOS          64
#define MAX_BRASEROS       16
#define TIEMPO_CAIDO       3.0f    /* segundos de "has caido" antes de volver al altar */
#define DESTELLO           0.12f   /* segundos que brilla alguien al recibir un golpe */
#define COSTO_NIVEL        150     /* ecos por nivel, por el nivel que se tiene */
#define ARCO_GOLPE         120     /* grados a cada lado que barre el arma */

/* Movimientos: el numero es del juego, de 0 a 63 */
enum {
    TAJO, FUERTE, RODAR, DESVIAR,                           /* del heroe */
    ZOMBI_GOLPE, ESQUELETO_GOLPE, GUARDIAN_TAJO, GUARDIAN_MAZAZO
};

enum { ZOMBI, ESQUELETO, GUARDIAN, HEROE };
enum { JUGANDO, CAIDO, VICTORIA };
enum { SIN_ARMA = -1, ESPADA, CUCHILLO, MAZO };

/* Una hoja de personaje: cuadros seguidos del mismo tamano */
typedef struct {
    FwTexture hoja;
    int       ancho, alto;
} Figura;

/* Un arma de armas.png: su recorte y donde se agarra */
typedef struct {
    float x, ancho, alto;
} Arma;

static const Arma ARMAS[] = {
    { 0, 10, 21 },     /* espada oxidada */
    { 10, 6, 13 },     /* cuchillo */
    { 16, 10, 37 },    /* mazo */
};
#define FRASCO_X  26    /* objetos de armas.png */
#define CALAVERA_X 42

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
    int   arma;
} TipoEnemigo;

static const TipoEnemigo TIPOS[] = {
    /* nombre                     vida  velocidad alcance ecos  arma */
    { "Muerto que camina",        70,   1.3f,     1.3f,   40,   SIN_ARMA },
    { "Esqueleto de la guardia",  50,   2.3f,     1.4f,   60,   CUCHILLO },
    { "El Guardian de la cripta", 420,  1.7f,     2.0f,   600,  MAZO },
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

static FwGrid     mapa;
static FwTileset  baldosas;
static FwTexture  armas;
static FwFont     letra;
static FwFont     letra_grande;
static Figura     figuras[4];
static FwAnimator heroe_anim;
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
static FwEmitter  fuegos[MAX_BRASEROS];
static FwEmitter  brillos_altar;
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

/* Que pieza de pared va segun sus 8 vecinas (bit prendido = vecina pared):
 * con piso abajo se ve el frente; a los costados, un borde fino; con piso
 * arriba, el borde de arriba; adentro de la pared, nada */
static int pieza_de_pared(int vecinas)
{
    const int N = 1, E = 4, S = 16, O = 64;
    if (!(vecinas & S)) return 8;
    if (!(vecinas & E)) return 9;
    if (!(vecinas & O)) return 10;
    if (!(vecinas & N)) return 11;
    return -1;
}

/* Las baldosas de 0x72, recortadas y con su punto de apoyo (ver herramientas/) */
static void preparar_baldosas(void)
{
    char lista[47 * 4];
    int largo = 0;
    for (int i = 0; i < 47; i++)
        largo += snprintf(lista + largo, sizeof lista - (size_t)largo, "%s%d", i ? "," : "",
                          pieza_de_pared(fw_autotile_blob_mask(i)));
    baldosas = fw_tileset_load("assets/mazmorra.json");
    fw_tileset_set_variant_list(baldosas, ".", "0,0,0,0,0,0,0,1,2,3,4,5,6,7");   /* casi liso */
    fw_tileset_set_tile(baldosas, "x", 12);         /* huesos */
    fw_tileset_set_tile(baldosas, "P", 13);         /* escalera de salida */
    fw_tileset_set_tile(baldosas, "b", 14);         /* columna con brasero */
    fw_tileset_set_tile(baldosas, "a", 15);         /* pila del altar, con agua que se mueve */
    fw_tileset_set_animation(baldosas, "a", 3, 5, 1);
    fw_tileset_set_under(baldosas, "xPba", '.');
    fw_tileset_set_autotile_list(baldosas, "#", lista, FW_AUTOTILE_BLOB, PAREDES);
    fw_tileset_set_tile(baldosas, "w", 19);         /* frentes con un agujero o un estandarte */
    fw_tileset_set_tile(baldosas, "v", 20);
    fw_tileset_set_raised(baldosas, "#wvb", FW_TRUE);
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
    const Figura *f = &figuras[tipo];
    e->anim = fw_anim_create(f->hoja, f->ancho, f->alto);
    if (tipo == ZOMBI) {                            /* una sola animacion: camina y espera igual */
        fw_anim_add(e->anim, "quieto", 0, 4, 4, FW_TRUE);
        fw_anim_add(e->anim, "correr", 0, 4, 7, FW_TRUE);
    } else {
        fw_anim_add(e->anim, "quieto", 0, 4, 6, FW_TRUE);
        fw_anim_add(e->anim, "correr", 4, 4, 10, FW_TRUE);
    }
}

/* Algunos frentes de pared llevan un agujero o un estandarte */
static void romper_paredes(void)
{
    for (int fila = 0; fila + 1 < fw_grid_rows(mapa); fila++) {
        for (int col = 0; col < fw_grid_cols(mapa); col++) {
            if (!fw_grid_is(mapa, col, fila, "#") || !fw_grid_is(mapa, col, fila + 1, CAMINABLE))
                continue;
            int dado = fw_random_int(0, 99);
            if (dado < 8)
                fw_grid_set(mapa, col, fila, 'w');
            else if (dado < 14)
                fw_grid_set(mapa, col, fila, 'v');
        }
    }
}

/* Lee el mapa: las letras de cosas se cambian por lo que va en la casilla */
static void preparar_mapa(void)
{
    int filas = (int)(sizeof MAPA / sizeof MAPA[0]);
    int columnas = (int)strlen(MAPA[0]);
    mapa = fw_grid_create(columnas, filas, '#');
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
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
    romper_paredes();
}

/* Un fuego chico arriba de cada columna */
static void preparar_fuegos(void)
{
    for (int i = 0; i < cantidad_braseros; i++) {
        fuegos[i] = fw_emitter_create(FW_PARTICLES_FIRE);
        fw_emitter_set_position(fuegos[i], (braseros_col[i] + 0.5f) * CASILLA,
                                (braseros_fila[i] + 0.5f) * CASILLA - 38);
        fw_emitter_set_area(fuegos[i], 6, 2);
        fw_emitter_set_rate(fuegos[i], 18);
        fw_emitter_set_speed(fuegos[i], 6, 14);
        fw_emitter_set_life(fuegos[i], 0.3f, 0.6f);
        fw_emitter_set_size(fuegos[i], 2, 1);
    }
    brillos_altar = fw_emitter_create(FW_PARTICLES_SPARKLE);   /* el altar se ve de lejos */
    fw_emitter_set_position(brillos_altar, (altar_col + 0.5f) * CASILLA,
                            (altar_fila + 0.5f) * CASILLA - 4);
    fw_emitter_set_area(brillos_altar, 10, 4);
    fw_emitter_set_rate(brillos_altar, 6);
    fw_emitter_set_direction(brillos_altar, -90, 15);
    fw_emitter_set_speed(brillos_altar, 4, 10);
    fw_emitter_set_life(brillos_altar, 0.8f, 1.6f);
    fw_emitter_set_colors(brillos_altar, fw_rgba(150, 200, 255, 255), fw_rgba(80, 120, 255, 0));
}

static void cargar_figura(int tipo, const char *archivo, int ancho, int alto)
{
    figuras[tipo].hoja = fw_texture_load(archivo);
    figuras[tipo].ancho = ancho;
    figuras[tipo].alto = alto;
}

static void preparar_heroe(void)
{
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
        fw_fighter_set_facing(e->luchador, fw_random_int(0, 1) * 180.0f);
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
    fw_post_flash(FW_BLACK, 1.5f);                  /* se abre desde lo oscuro */
    avisar("La cripta");
}

/* ---- Utilidades ------------------------------------------------------------------- */

/* Un punto de la grilla (en casillas) en el mundo (en pixeles) */
static float mundo_x(float col) { return col * CASILLA; }
static float mundo_y(float fila) { return fila * CASILLA; }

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

/* Mira a la izquierda: el dibujo se espeja */
static bool mira_a_la_izquierda(float angulo)
{
    return fw_dir_x(angulo) < -0.01f;
}

static void mostrar(float col, float fila, const char *texto, FwColor color, float escala)
{
    fw_popup_add_ex(mundo_x(col), mundo_y(fila) - 30, texto, color, escala);
}

/* Un numero que sale arriba de quien recibe el golpe */
static void mostrar_golpe(int resultado, FwFighter quien, float col, float fila, bool es_heroe)
{
    char texto[32];
    int dano = (int)(fw_fighter_last_damage(quien) + 0.5f);
    FwColor color = es_heroe ? fw_rgb(230, 40, 40) : FW_WHITE;
    switch (resultado) {
    case FW_HIT_DODGED:
        mostrar(col, fila, "esquivado", fw_rgb(170, 170, 190), 1);
        break;
    case FW_HIT_PARRIED:
        mostrar(col, fila, "desviado!", FW_YELLOW, 1);
        fw_camera_shake(3, 0.15f);
        fw_post_flash(fw_rgba(255, 240, 200, 70), 0.1f);
        break;
    case FW_HIT_BLOCKED:
        snprintf(texto, sizeof texto, "%d", dano);
        mostrar(col, fila, texto, fw_rgb(140, 190, 255), 1);
        break;
    case FW_HIT_TAKEN:
    case FW_HIT_STAGGERED:
    case FW_HIT_KILLED:
        snprintf(texto, sizeof texto, "%d", dano);
        if (fw_fighter_last_multiplier(quien) > 1) {
            snprintf(texto, sizeof texto, "%d!", dano);
            color = fw_rgb(255, 150, 40);
        }
        mostrar(col, fila, texto, color, resultado == FW_HIT_TAKEN ? 1 : 2);
        fw_camera_shake(resultado == FW_HIT_TAKEN ? 2 : 4, 0.2f);
        if (es_heroe)
            fw_post_flash(fw_rgba(150, 0, 0, 90), 0.25f);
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
        const Figura *f = &figuras[e->tipo];
        float pies_x = mundo_x(e->col);
        float pies_y = mundo_y(e->fila);
        if (fabsf(mouse_x - pies_x) < f->ancho / 2.0f + 3 && mouse_y < pies_y + 4 &&
            mouse_y > pies_y - f->alto)
            return i;
    }
    return -1;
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
    if (fw_fighter_start(heroe, movimiento))
        camino_largo = 0;
}

static void tomar_frasco(void)
{
    if (frascos == 0 || !fw_fighter_is_free(heroe))
        return;
    frascos--;
    fw_fighter_heal(heroe, CURA_FRASCO);
    mostrar(heroe_col, heroe_fila, "+45", fw_rgb(90, 230, 110), 1);
    fw_post_flash(fw_rgba(60, 200, 90, 50), 0.3f);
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
    float mouse_col = mouse_x / CASILLA;
    float mouse_fila = mouse_y / CASILLA;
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

    /* el teclado manda */
    float hacia_col = fw_axis_x();
    float hacia_fila = fw_axis_y();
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

/* La animacion del heroe sale de lo que esta haciendo (el golpe lo hace el arma) */
static void animar_heroe(bool caminando)
{
    int movimiento = fw_fighter_move(heroe);
    if (fw_fighter_phase(heroe) == FW_PHASE_STAGGER || heroe_destello > 0)
        fw_anim_play(heroe_anim, "herido");
    else if (caminando || movimiento == RODAR)
        fw_anim_play(heroe_anim, "correr");
    else
        fw_anim_play(heroe_anim, "quieto");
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
    fw_fighter_start(yo, elegir_ataque(e));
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
        mostrar(e->col, e->fila, "aturdido", fw_rgb(200, 200, 255), 1);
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
    mostrar(e->col, e->fila - 0.4f, texto, fw_rgb(160, 230, 255), 1);
    if (e->tipo == GUARDIAN)
        avisar("La escalera quedo libre");
}

/* El color avisa que prepara: amarillo se bloquea, rojo hay que esquivar */
static FwColor tinte_enemigo(const Enemigo *e)
{
    FwFighter yo = e->luchador;
    if (fw_fighter_is_dead(yo))
        return fw_rgb(90, 80, 80);
    if (e->destello > 0)
        return fw_rgb(255, 90, 90);
    if (fw_fighter_phase(yo) == FW_PHASE_STAGGER)
        return fw_rgb(160, 160, 255);
    if (fw_fighter_phase(yo) != FW_PHASE_WINDUP)
        return FW_WHITE;
    FwColor aviso_color = fw_fighter_move(yo) == GUARDIAN_MAZAZO ? FW_RED : FW_YELLOW;
    return fw_color_lerp(FW_WHITE, aviso_color, fw_fighter_phase_progress(yo));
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
        fw_anim_play(e->anim, caminando ? "correr" : "quieto");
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
        fw_post_flash(fw_rgba(120, 0, 0, 160), 1.2f);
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
    fw_post_flash(FW_BLACK, 1.0f);
}

static void revisar_mancha(void)
{
    if (estado != JUGANDO || !hay_mancha)
        return;
    if (fw_distance(heroe_col, heroe_fila, mancha_col, mancha_fila) > 0.7f)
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

/* Un cuadro de la figura con los pies en (x, y); gira alrededor de su centro */
static void dibujar_figura(const Figura *f, int cuadro, float x, float y, bool espejo, float giro,
                           FwColor tinte)
{
    float ancho = (float)f->ancho;
    float alto = (float)f->alto;
    int espejo_flag = espejo ? FW_FLIP_H : FW_FLIP_NONE;
    fw_draw_texture_ex(f->hoja, cuadro * ancho, 0, ancho, alto, floorf(x - ancho / 2),
                       floorf(y - alto), ancho, alto, ancho / 2, alto / 2, giro, espejo_flag, tinte);
}

/* El arma con la empunadura en la mano, apuntando hacia angulo */
static void dibujar_arma(int arma, float mano_x, float mano_y, float angulo, FwColor tinte)
{
    const Arma *a = &ARMAS[arma];
    float agarre_x = a->ancho / 2;
    float agarre_y = a->alto - 3;
    fw_draw_texture_ex(armas, a->x, 0, a->ancho, a->alto, floorf(mano_x - agarre_x),
                       floorf(mano_y - agarre_y), a->ancho, a->alto, agarre_x, agarre_y,
                       angulo + 90, FW_FLIP_NONE, tinte);
}

/* Hacia donde apunta el arma: quieta arriba; al pegar barre de un lado al otro */
static float angulo_de_arma(FwFighter quien)
{
    float frente = fw_fighter_facing(quien);
    float lado = mira_a_la_izquierda(frente) ? -1.0f : 1.0f;
    float quieta = -90 + lado * 25;
    float desde = frente - ARCO_GOLPE * lado;
    float hasta = frente + ARCO_GOLPE * lado;
    float avance = fw_fighter_phase_progress(quien);
    int movimiento = fw_fighter_move(quien);
    if (movimiento == DESVIAR || fw_fighter_is_blocking(quien))
        return frente - 80 * lado;                     /* cruzada adelante */
    if (movimiento < 0 || movimiento == RODAR)
        return quieta;
    switch (fw_fighter_phase(quien)) {
    case FW_PHASE_WINDUP:   return fw_lerp(quieta, desde, avance);
    case FW_PHASE_ACTIVE:   return fw_lerp(desde, hasta, avance);
    case FW_PHASE_RECOVERY: return fw_lerp(hasta, quieta, avance);
    default:                return quieta;
    }
}

/* Cuerpo y arma; mientras pega, la estela del arma queda un instante */
static void dibujar_luchador(const Figura *f, FwAnimator anim, FwFighter quien, int arma, float x,
                             float y, float giro, FwColor tinte)
{
    float frente = fw_fighter_facing(quien);
    bool espejo = mira_a_la_izquierda(frente);
    float lado = espejo ? -1.0f : 1.0f;
    float mano_x = x + lado * f->ancho * 0.3f;
    float mano_y = y - f->alto * 0.35f;
    float angulo = angulo_de_arma(quien);
    bool pega = fw_fighter_phase(quien) == FW_PHASE_ACTIVE && fw_fighter_move(quien) != RODAR;
    if (arma == SIN_ARMA && pega) {                     /* sin arma: se tira encima */
        x += fw_dir_x(frente) * 4;
        y += fw_dir_y(frente) * 4;
    }
    bool arma_atras = fw_dir_y(angulo) < -0.3f && !pega;
    if (arma != SIN_ARMA && arma_atras && giro == 0)
        dibujar_arma(arma, mano_x, mano_y, angulo, tinte);
    dibujar_figura(f, fw_anim_frame(anim), x, y, espejo, giro, tinte);
    if (arma == SIN_ARMA || giro != 0 || arma_atras)
        return;
    if (pega) {
        for (int i = 3; i >= 1; i--) {
            float atras = angulo - i * 22 * lado;
            dibujar_arma(arma, mano_x, mano_y, atras, fw_rgba(255, 255, 255, 40 * (4 - i)));
        }
    }
    dibujar_arma(arma, mano_x, mano_y, angulo, tinte);
}

static void dibujar_heroe(void)
{
    float x = mundo_x(heroe_col);
    float y = mundo_y(heroe_fila);
    if (fw_fighter_is_dead(heroe)) {
        dibujar_figura(&figuras[HEROE], 8, x, y + 6, false, 90, fw_rgb(120, 90, 90));
        return;
    }
    float giro = 0;
    FwColor tinte = FW_WHITE;
    if (fw_fighter_move(heroe) == RODAR) {               /* rueda en el piso */
        float lado = mira_a_la_izquierda(fw_fighter_facing(heroe)) ? -1.0f : 1.0f;
        giro = 360 * fw_fighter_phase_progress(heroe) * lado;
        if (fw_fighter_phase(heroe) != FW_PHASE_ACTIVE)
            giro = 0;
    }
    if (heroe_destello > 0)
        tinte = fw_rgb(255, 110, 110);
    fw_sort_depth(y);
    dibujar_luchador(&figuras[HEROE], heroe_anim, heroe, ESPADA, x, y, giro, tinte);
}

static void dibujar_enemigos(void)
{
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        const Figura *f = &figuras[e->tipo];
        float x = mundo_x(e->col);
        float y = mundo_y(e->fila);
        if (fw_fighter_is_dead(e->luchador)) {         /* tirado en el piso, debajo de todo */
            fw_sort_depth(y - CASILLA);
            dibujar_figura(f, 0, x, y + f->ancho / 2.0f - 2, false, 90, tinte_enemigo(e));
            continue;
        }
        fw_sort_depth(y);
        dibujar_luchador(f, e->anim, e->luchador, TIPOS[e->tipo].arma, x, y, 0, tinte_enemigo(e));
    }
}

static void dibujar_mundo(void)
{
    fw_clear(fw_rgb(6, 4, 8));
    fw_sort_begin();
    fw_tileset_draw(baldosas, mapa);
    if (hay_mancha) {                                   /* tus ecos: una calavera que brilla */
        float brillo = 0.6f + 0.4f * sinf((float)fw_time() * 4);
        fw_sort_depth(mundo_y(mancha_fila) - CASILLA);
        fw_draw_texture_ex(armas, CALAVERA_X, 0, 16, 16, floorf(mundo_x(mancha_col) - 8),
                           floorf(mundo_y(mancha_fila) - 12), 16, 16, 0, 0, 0, FW_FLIP_NONE,
                           fw_color_lerp(fw_rgb(40, 90, 90), fw_rgb(120, 255, 230), brillo));
    }
    dibujar_enemigos();
    dibujar_heroe();
    fw_sort_end();
    for (int i = 0; i < cantidad_braseros; i++)
        fw_emitter_draw(fuegos[i]);
    fw_emitter_draw(brillos_altar);
}

static void dibujar_luces(void)
{
    float tiempo = (float)fw_time();
    fw_light_add(mundo_x(heroe_col), mundo_y(heroe_fila) - 8, 95, fw_rgba(255, 210, 160, 200));
    for (int i = 0; i < cantidad_braseros; i++) {
        float x = (braseros_col[i] + 0.5f) * CASILLA;
        float y = (braseros_fila[i] + 0.5f) * CASILLA;
        float titila = 88 + 8 * sinf(tiempo * 9 + i * 1.7f) + 5 * sinf(tiempo * 23 + i);
        fw_light_add(x, y - 10, titila, fw_rgba(255, 130, 45, 235));
    }
    fw_light_add((altar_col + 0.5f) * CASILLA, (altar_fila + 0.5f) * CASILLA, 80,
                 fw_rgba(120, 160, 255, 230));
    if (hay_mancha)
        fw_light_add(mundo_x(mancha_col), mundo_y(mancha_fila), 36, fw_rgba(90, 220, 200, 220));
    if (guardian_muerto())
        fw_light_add((salida_col + 0.5f) * CASILLA, (salida_fila + 0.5f) * CASILLA, 90,
                     fw_rgba(200, 140, 255, 230));
    fw_light_add_occluder_grid(mapa, PAREDES);
    fw_light_draw();
}

/* ---- Interfaz --------------------------------------------------------------------- */

static void texto_centrado(FwFont fuente, const char *texto, float y, FwColor color)
{
    float ancho = (float)fw_text_width(fuente, texto);
    fw_draw_text(fuente, texto, floorf((ANCHO_PANTALLA - ancho) / 2), y, color);
}

static void dibujar_barra(float x, float y, float ancho, float alto, float valor, float maximo,
                          FwColor color)
{
    fw_fill_rect(x - 1, y - 1, ancho + 2, alto + 2, fw_rgb(14, 10, 12));
    fw_fill_rect(x, y, ancho, alto, fw_color_lerp(color, FW_BLACK, 0.75f));
    fw_fill_rect(x, y, floorf(ancho * valor / maximo), alto, color);
}

/* Abajo, como en los juegos de jefes: el guardian si desperto, o el enemigo marcado */
static void dibujar_enemigo_marcado(void)
{
    float mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
    float mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    int marcado = -1;
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        if (e->tipo == GUARDIAN && e->despierto && !fw_fighter_is_dead(e->luchador))
            marcado = i;
    }
    if (marcado < 0)
        marcado = enemigo_bajo_mouse(mouse_x, mouse_y);
    if (marcado < 0)
        return;
    Enemigo *e = &enemigos[marcado];
    fw_draw_text(letra, TIPOS[e->tipo].nombre, 72, ALTO_PANTALLA - 30, fw_rgb(220, 200, 160));
    dibujar_barra(72, ALTO_PANTALLA - 19, 240, 4, fw_fighter_health(e->luchador),
                  fw_fighter_max_health(e->luchador), fw_rgb(150, 24, 24));
}

static void dibujar_interfaz(float dt)
{
    char texto[64];
    fw_camera_reset();
    float vida_maxima = fw_fighter_max_health(heroe);
    float aguante = fw_fighter_resource(heroe, FW_RES_STAMINA);
    float aguante_maximo = fw_fighter_resource_max(heroe, FW_RES_STAMINA);
    dibujar_barra(8, 8, vida_maxima, 4, fw_fighter_health(heroe), vida_maxima, fw_rgb(170, 28, 32));
    dibujar_barra(8, 15, aguante_maximo * 0.8f, 3, aguante, aguante_maximo, fw_rgb(70, 150, 70));
    for (int i = 0; i < frascos; i++)
        fw_draw_texture_ex(armas, FRASCO_X, 0, 16, 16, 6 + i * 11, 20, 16, 16, 0, 0, 0,
                           FW_FLIP_NONE, FW_WHITE);
    snprintf(texto, sizeof texto, "%d", ecos);
    fw_draw_text(letra, texto, ANCHO_PANTALLA - 8 - fw_text_width(letra, texto), ALTO_PANTALLA - 14,
                 fw_rgb(160, 220, 240));
    if (nivel > 0) {
        snprintf(texto, sizeof texto, "nv %d", nivel);
        float x = ANCHO_PANTALLA - 8 - fw_text_width(letra, texto);
        fw_draw_text(letra, texto, x, ALTO_PANTALLA - 26, fw_rgb(140, 140, 160));
    }
    dibujar_enemigo_marcado();

    if (cerca_del_altar() && estado == JUGANDO) {
        snprintf(texto, sizeof texto, "E descansar  U nivel (%d)", COSTO_NIVEL * (nivel + 1));
        texto_centrado(letra, texto, ALTO_PANTALLA - 48, fw_rgb(150, 170, 240));
    }
    if (aviso_tiempo > 0) {
        aviso_tiempo -= dt;
        float alfa = aviso_tiempo > 1 ? 1 : aviso_tiempo;
        texto_centrado(letra_grande, aviso, 52, fw_rgba(220, 200, 160, (int)(alfa * 255)));
    }
    if (estado == CAIDO)
        texto_centrado(letra_grande, "HAS CAIDO", ALTO_PANTALLA / 2 - 8, fw_rgb(160, 16, 16));
    if (estado == VICTORIA) {
        fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 170));
        texto_centrado(letra_grande, "Silencio en la cripta", ALTO_PANTALLA / 2 - 20,
                       fw_rgb(220, 200, 160));
        texto_centrado(letra, "Enter: jugar de nuevo", ALTO_PANTALLA / 2 + 10, FW_WHITE);
    }
}

int main(void)
{
    if (!fw_init("La cripta", ANCHO_PANTALLA * ZOOM_VENTANA, ALTO_PANTALLA * ZOOM_VENTANA, 0))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL);
    fw_light_set_ambient(fw_rgb(16, 12, 22));
    fw_post_set_vignette(0.9f, fw_rgb(4, 2, 6));
    fw_post_set_vignette_size(0.25f);
    fw_post_set_grain(0.07f);
    fw_post_set_tint(fw_rgb(240, 226, 210));        /* calido y gastado */
    fw_popup_set_motion(0.9f, 18, 6, 0);
    letra = fw_font_load("assets/PressStart2P.ttf", 8);
    letra_grande = fw_font_load("assets/PressStart2P.ttf", 16);
    fw_popup_set_font(letra);
    armas = fw_texture_load("assets/armas.png");
    cargar_figura(HEROE, "assets/heroe.png", 16, 28);
    cargar_figura(ZOMBI, "assets/zombi.png", 16, 16);
    cargar_figura(ESQUELETO, "assets/esqueleto.png", 16, 16);
    cargar_figura(GUARDIAN, "assets/guardian.png", 32, 36);
    heroe_anim = fw_anim_create(figuras[HEROE].hoja, 16, 28);
    fw_anim_add(heroe_anim, "quieto", 0, 4, 6, FW_TRUE);
    fw_anim_add(heroe_anim, "correr", 4, 4, 12, FW_TRUE);
    fw_anim_add(heroe_anim, "herido", 8, 1, 1, FW_TRUE);
    fw_random_randomize();
    preparar_movimientos();
    preparar_baldosas();
    preparar_mapa();
    preparar_fuegos();
    empezar_partida();

    while (fw_frame()) {
        float dt = fw_delta();
        fw_camera_follow(mundo_x(heroe_col), mundo_y(heroe_fila) - 10, 8);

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
        fw_post_draw();

        /* interfaz */
        dibujar_interfaz(dt);
    }

    fw_shutdown();
    return 0;
}
