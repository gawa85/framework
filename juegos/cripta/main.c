/*
 * La cripta de los ahogados - prueba de concepto de un juego de accion oscuro
 *
 * Hubo una Llama que ardia sobre el valle. El ultimo rey bebio del agua negra
 * para no morir, la Llama se apago y desde entonces llueve y los muertos
 * caminan. Sos el ultimo de la Orden de la Ceniza: cruzas el patio inundado,
 * bajas a la cripta y buscas al Rey Ahogado.
 *
 * Pixel art crudo, vista de arriba, combate exigente: cada golpe cuesta
 * aguante, los enemigos avisan antes de pegar y morir tiene precio.
 *
 *   Click izquierdo       caminar / atacar al enemigo marcado (mantener: seguir)
 *   Doble click           rodar hacia el mouse (nada te toca)
 *   Shift + click         tajo ahi mismo; mantenido, golpe cargado
 *   Click derecho         guardia (mantener)
 *   Click de la rueda, Q  desviar justo antes del golpe (lo deja aturdido)
 *   Boton atras, 1        tomar un frasco
 *   WASD                  caminar (tambien)    Espacio  rodar    R  golpe fuerte
 *   E                     descansar en el altar (cura y revive a los muertos)
 *   U                     en el altar: subir de nivel con ecos
 *   Esc                   pausa
 *
 * Al morir dejas tus ecos en el piso y volves al ultimo altar: si llegas de
 * nuevo hasta la mancha, los recuperas; si moris antes, se pierden. Los
 * enemigos se iluminan antes de atacar: amarillo se bloquea o se desvia,
 * rojo hay que esquivarlo. Por la espalda, el dano es doble.
 *
 * Usa del motor: FW_SCALE_PIXEL y fw_post (pixel art oscuro), fw_tileset en
 * dos partes con fw_sort, fw_decal (sangre y barro que quedan), fw_water
 * (charcos que reflejan), fw_weather (lluvia, niebla y tormenta que cambia),
 * fw_light con sombras, fw_action con tiempos y mouse (doble click,
 * mantener), fw_dialog (la historia), fw_fighter, fw_grid_find_path,
 * fw_popup, fw_emitter, fw_camera_follow y fw_effects (bordes rojos con poca
 * vida, colores corridos al recibir un golpe, la peste marea, gris al caer y
 * pixelado al bajar de nivel).
 *
 * Arte: 0x72, "16x16 DungeonTileset II" (CC0), oscurecido con
 * herramientas/empaquetar_0x72.ps1. Letra: Press Start 2P (OFL). Ver CREDITOS.txt.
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
#define CAMINABLE          ".xP~," /* piso, huesos, la salida, agua y barro */
#define PAREDES            "#wv "  /* se unen entre si y tapan la luz */
#define VELOCIDAD_HEROE    4.2f    /* casillas por segundo */
#define VELOCIDAD_GUARDIA  1.8f
#define VELOCIDAD_RODANDO  8.5f
#define ALCANCE_HEROE      1.35f   /* casillas */
#define FRENTE             70      /* grados a cada lado: lo que alcanza un golpe */
#define SEPARACION         0.7f    /* casillas: nadie se pisa */
#define FRASCOS            4
#define CURA_FRASCO        45
#define TEXTOS             "assets/textos.json"
#define RANURA             0       /* una sola partida guardada, como en los souls */
#define VISTA_ENEMIGO      6.5f    /* casillas: hasta donde ven */
#define OPACO              "#wv"   /* las paredes tapan la vista */
#define RUIDO_PASO         2.5f    /* casillas hasta donde se oye un paso (en agua, mas) */
#define RUIDO_PELEA        7.0f    /* un golpe se oye lejos */
#define RUIDO_GRITO        4.0f    /* el que te ve avisa a los de al lado */
#define MAX_ENEMIGOS       16
#define MAX_PASOS          64
#define MAX_BRASEROS       16
#define TIEMPO_CAIDO       3.0f    /* segundos de "has caido" antes de volver al altar */
#define DESTELLO           0.12f   /* segundos que brilla alguien al recibir un golpe */
#define COSTO_NIVEL        150     /* ecos por nivel, por el nivel que se tiene */
#define ARCO_GOLPE         120     /* grados a cada lado que barre el arma */
#define FRENO_AGUA         0.7f    /* el agua y el barro frenan */
#define FRENO_BARRO        0.6f
#define PISADA             0.3f    /* segundos entre huellas u ondas */
#define TOQUE              0.3f    /* segundos: soltar antes es un tajo; despues, cargado */
#define DOBLE_CLICK        0.3f
#define MAX_MANCHAS_ALTAS  64      /* sangre en paredes y columnas */
#define MAX_NIVELES        2

/* Movimientos: el numero es del juego, de 0 a 63 */
enum {
    TAJO, FUERTE, RODAR, DESVIAR,                           /* del heroe */
    AHOGADO_GOLPE, HUECO_GOLPE, PESTE_GOLPE,
    CARCELERO_TAJO, CARCELERO_MAZAZO, REY_TAJO, REY_BARRIDA
};

enum { AHOGADO, HUECO, PESTE, CARCELERO, REY, HEROE, FIGURAS };
enum { MENU, HISTORIA, JUGANDO, CAIDO, PAUSA, EPILOGO, CONTROLES, OPCIONES, LOGROS };
enum { SIN_ARMA = -1, ESPADA, CUCHILLO, MAZO, ESPADON, CUCHILLA, HACHA };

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
    { 58, 12, 30 },    /* el espadon del portador */
    { 70, 9, 19 },     /* cuchilla */
    { 79, 12, 23 },    /* hacha */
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
    FwSenses  sentidos;        /* ve en un cono que las paredes tapan y oye ruidos */
    bool      sospecha;        /* oyo algo: ya mostro el "?" */
} Enemigo;

typedef struct {
    const char *nombre;
    float vida, velocidad, alcance;
    int   ecos;
    int   arma;
    bool  jefe;
    FwColor sangre;
} TipoEnemigo;

static const TipoEnemigo TIPOS[] = {
    /* nombre (clave en textos.json) vida velocidad alcance ecos arma       jefe  sangre */
    { "enemigo.ahogado",            70,  1.3f,     1.3f,   40,  SIN_ARMA,  false, 0x3A1C22E6 },
    { "enemigo.hueco",              50,  2.3f,     1.4f,   60,  CUCHILLO,  false, 0x5A5048C8 },
    { "enemigo.medico",             90,  1.9f,     1.5f,   90,  HACHA,     false, 0x6E0A10E6 },
    { "enemigo.carcelero",          380, 1.7f,     2.0f,   500, MAZO,      true,  0x6E0A10E6 },
    { "enemigo.rey",                620, 1.8f,     2.1f,   1200, CUCHILLA, true,  0x1E3A2CF0 },
};

/* Un nivel: su mapa y su clima */
typedef struct {
    const char  *titulo;
    const char **mapa;
    int          filas;
    bool         afuera;          /* a cielo abierto: llueve */
    FwColor      ambiente;
} Nivel;

static const char *PATIO[] = {
    "########################################",
    "#,,,....~~~.......######.......,,,,....#",
    "#,,.....~~~~..x...######........,,,....#",
    "#.......~~~.......b....b.....Z.........#",
    "#..H..........Z..........~~~~..........#",
    "#.A.............,,,.....~~~~~~.....E...#",
    "#..........b....,,,,.....~~~~..........#",
    "#...~~~.........,,,....................#",
    "#..~~~~~...E.........#####....M........#",
    "#...~~~.............######.............#",
    "#.......x...........######.....~~~.....#",
    "#.....Z.......,,....######....~~~~~....#",
    "#............,,,,..............~~~.....#",
    "######.....######......Z.......b.....###",
    "######.....######..........,,,.......###",
    "#..........#####.........,,,,,,..x...###",
    "#...~~~~...........M.....,,,,........###",
    "#..~~~~~~......b.....................###",
    "#...~~~~..............~~~~.......C...###",
    "#.....E...x..........~~~~~~..........###",
    "#.....................~~~~........P..###",
    "########################################",
};

static const char *CRIPTA[] = {
    "##################################",
    "#........####..............#######",
    "#......B.####............Z.#######",
    "#..~~~............Z........#######",
    "#.~~~~..........#......#...#######",
    "#..~~....####.......B......#######",
    "#..H.....####..~~~.........#######",
    "#.x...A..####.~~~~~#...#...#######",
    "#############..~~~...Z.....#######",
    "#############.x.........x..#######",
    "#############......M.......#######",
    "###################..#############",
    "###################~~#############",
    "###################~~#############",
    "###################..#############",
    "###################..#############",
    "############..................####",
    "############.B......B.......Z.####",
    "############...#....~~~...#...####",
    "############.....E.~~~~~......####",
    "############........~~~.E.....####",
    "############...#..........#...####",
    "############.........E........####",
    "############.................x####",
    "#############..###################",
    "#############~~###################",
    "#############..###################",
    "###....................###########",
    "###.B.~~~~.....,,,...B.###########",
    "###..~~~~~~x....,,.....###########",
    "###P..~~~~...R.........###########",
    "###..............x.....###########",
    "###.B................B.###########",
    "##################################",
};

static const Nivel NIVELES[MAX_NIVELES] = {
    { "nivel.patio", PATIO, (int)(sizeof PATIO / sizeof PATIO[0]), true,
      0x464A62FF },
    { "nivel.cripta", CRIPTA, (int)(sizeof CRIPTA / sizeof CRIPTA[0]), false,
      0x100C16FF },
};

/* La historia: se cuenta con fw_dialog, una pagina por nodo */
/* Los textos estan en assets/textos.json (castellano e ingles); aca van sus claves */
static const char *HISTORIA_TEXTO[] = {
    "historia.p0", "historia.p1", "historia.p2", "historia.p3", "historia.p4",
};
#define PAGINAS(relato) ((int)(sizeof relato / sizeof relato[0]))
static const char *EPILOGO_TEXTO[] = {
    "epilogo.p0", "epilogo.p1", "epilogo.p2",
};

static FwGrid     mapa;
static int        nivel_actual;
static FwDialog   relato;
static int        relato_siguiente;          /* estado al terminar de contar */
static int        menu_elegido;
static bool       hay_partida;
static FwTexture  manchas[3];                /* sangre suelta para paredes y columnas */
static float      altas_x[MAX_MANCHAS_ALTAS], altas_y[MAX_MANCHAS_ALTAS];
static float      altas_fondo[MAX_MANCHAS_ALTAS];
static int        altas_tex[MAX_MANCHAS_ALTAS];
static int        cantidad_altas;
static float      hasta_la_pisada;
static FwCutscene escena_jefe;               /* la presentacion de un jefe al despertar */
static bool       en_escena;
static float      hasta_la_gota;
static bool       tormenta_fuerte;
static FwTileset  baldosas;
static FwTexture  armas;
static FwFont     letra;
static FwFont     letra_grande;
static Figura     figuras[FIGURAS];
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
static int        nivel;                     /* del heroe (ecos) */
static bool       hay_mancha;
static float      mancha_col, mancha_fila;
static int        mancha_ecos;
static int        estado;
static float      tiempo_caido;
static char       aviso[80];
static float      aviso_tiempo;

/* ---- Preparar --------------------------------------------------------------------- */

/* ---- Sonido ------------------------------------------------------------------------ *
 * Todo sale de recetas (fw_sound_synth): no hay archivos de sonido. */
static struct {
    FwSound tajo, carne, bloqueo, desvio, rodar, frasco, altar;
    FwSound paso_piedra, paso_agua, paso_barro;
    FwSound muerte, rugido, caida, trueno;
    FwSound menu_mover, menu_elegir;
    FwSound lluvia, viento, zumbido, gota, gemido, agua;
} sonido;

static void cargar_sonidos(void)
{
    sonido.tajo = fw_sound_synth("wave=noise highpass=1200 lowpass=5000 duration=0.16 attack=0.04 "
                                 "release=0.11 volume=0.35");
    sonido.carne = fw_sound_synth("wave=noise lowpass=900 duration=0.12 release=0.1 volume=0.7"
                                  "|wave=sine freq=120 freq_end=50 duration=0.12 volume=0.6");
    sonido.bloqueo = fw_sound_synth("wave=square freq=1200 freq_end=900 duration=0.15 release=0.14 "
                                    "lowpass=3000 volume=0.22|wave=noise highpass=3000 "
                                    "duration=0.05 volume=0.3");
    sonido.desvio = fw_sound_synth("wave=triangle freq=1800 duration=0.5 release=0.45 vibrato=7 "
                                   "volume=0.3|wave=noise highpass=4000 duration=0.04 volume=0.4");
    sonido.rodar = fw_sound_synth("wave=noise lowpass=700 duration=0.25 attack=0.05 release=0.15 "
                                  "volume=0.35");
    sonido.frasco = fw_sound_synth("wave=sine freq=500 freq_end=900 duration=0.25 vibrato=12 "
                                   "volume=0.3");
    sonido.altar = fw_sound_synth("wave=sine freq=440 duration=1.4 release=1.2 volume=0.25"
                                  "|wave=sine freq=660 duration=1.4 delay=0.12 release=1.2 "
                                  "volume=0.15");
    sonido.paso_piedra = fw_sound_synth("wave=noise lowpass=500 duration=0.05 release=0.04 "
                                        "volume=0.25");
    sonido.paso_agua = fw_sound_synth("wave=noise lowpass=1500 highpass=300 duration=0.12 "
                                      "release=0.1 volume=0.3|wave=sine freq=300 freq_end=700 "
                                      "duration=0.06 volume=0.15");
    sonido.paso_barro = fw_sound_synth("wave=brown lowpass=300 duration=0.1 release=0.08 "
                                       "volume=0.5");
    sonido.muerte = fw_sound_synth("wave=saw freq=180 freq_end=60 duration=0.6 release=0.5 "
                                   "lowpass=800 volume=0.35|wave=noise lowpass=600 duration=0.3 "
                                   "volume=0.35");
    sonido.rugido = fw_sound_synth("wave=saw freq=90 freq_end=55 duration=1.6 attack=0.2 release=1 "
                                   "lowpass=600 vibrato=9 vibrato_depth=0.08 volume=0.6"
                                   "|wave=brown lowpass=300 duration=1.6 volume=0.5");
    sonido.caida = fw_sound_synth("wave=sine freq=110 freq_end=40 duration=2 release=1.5 "
                                  "volume=0.5");
    sonido.trueno = fw_sound_synth("wave=brown lowpass=160 duration=3.5 attack=0.02 release=3 "
                                   "crackle=5 volume=0.9|wave=noise lowpass=1200 duration=0.5 "
                                   "release=0.45 volume=0.4");
    sonido.menu_mover = fw_sound_synth("wave=square freq=220 duration=0.04 lowpass=1500 "
                                       "volume=0.1");
    sonido.menu_elegir = fw_sound_synth("wave=noise lowpass=600 duration=0.3 release=0.25 "
                                        "volume=0.4|wave=sine freq=80 duration=0.3 volume=0.5");
    sonido.lluvia = fw_sound_synth("wave=noise lowpass=3000 highpass=500 crackle=50 duration=2 "
                                   "volume=0.3 loop");
    sonido.viento = fw_sound_synth("wave=brown lowpass=500 wobble=0.4 duration=4 volume=0.6 loop");
    sonido.zumbido = fw_sound_synth("wave=brown lowpass=120 duration=3 volume=0.5 loop");
    sonido.gota = fw_sound_synth("wave=sine freq=900 freq_end=1700 duration=0.08 release=0.06 "
                                 "volume=0.5");
    sonido.gemido = fw_sound_synth("wave=saw freq=140 freq_end=110 duration=1.4 attack=0.4 "
                                   "release=0.8 lowpass=400 vibrato=4 volume=0.25");
    sonido.agua = fw_sound_synth("wave=noise lowpass=700 wobble=0.8 duration=3 volume=0.25 loop");
    fw_sound_set_variation(sonido.tajo, 0.12f, 0.1f);
    fw_sound_set_variation(sonido.carne, 0.15f, 0.1f);
    fw_sound_set_variation(sonido.paso_piedra, 0.2f, 0.3f);
    fw_sound_set_variation(sonido.paso_agua, 0.2f, 0.2f);
    fw_sound_set_variation(sonido.paso_barro, 0.2f, 0.2f);
    fw_sound_set_variation(sonido.gota, 0.3f, 0.3f);
    fw_sound_set_max_voices(sonido.trueno, 2);
    fw_sound_set_group(sonido.menu_mover, FW_AUDIO_UI);
    fw_sound_set_group(sonido.menu_elegir, FW_AUDIO_UI);
}

/* El fondo de cada nivel: afuera lluvia y viento; adentro zumbido, gotas y eco */
static void poner_ambiente(bool afuera)
{
    fw_ambience_clear();
    float ancho = (float)fw_grid_cols(mapa) * CASILLA;
    float alto = (float)fw_grid_rows(mapa) * CASILLA;
    fw_ambience_zone("lugar", 0, 0, ancho, alto);
    fw_ambience_set_default("lugar");
    fw_ambience_zone_cells("agua", mapa, "~");
    if (afuera) {
        fw_ambience_loop("lugar", sonido.lluvia, 0.8f);
        fw_ambience_loop("lugar", sonido.viento, 0.5f);
        fw_ambience_reverb("lugar", 0.08f, 0.3f);
        fw_ambience_loop("agua", sonido.lluvia, 0.9f);
        fw_ambience_loop("agua", sonido.agua, 0.6f);
        fw_ambience_reverb("agua", 0.08f, 0.3f);
    } else {
        fw_ambience_loop("lugar", sonido.zumbido, 0.7f);
        fw_ambience_random("lugar", sonido.gota, 0.5f, 2.0f, 0.7f);
        fw_ambience_random("lugar", sonido.gemido, 6, 14, 0.6f);
        fw_ambience_reverb("lugar", 0.6f, 0.9f);
        fw_ambience_loop("agua", sonido.zumbido, 0.8f);
        fw_ambience_loop("agua", sonido.agua, 0.7f);
        fw_ambience_random("agua", sonido.gota, 0.3f, 1.0f, 0.8f);
        fw_ambience_reverb("agua", 0.75f, 1.0f);
        fw_ambience_muffle("agua", 0.25f);
    }
    fw_ambience_set_fade(1.2f);
}

/* Un sonido en el lugar de una casilla (se oye de su lado) */
static void sonar(FwSound sonido_a_tocar, float col, float fila)
{
    fw_sound_play_at(sonido_a_tocar, col * CASILLA, fila * CASILLA);
}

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

    fw_move_set(AHOGADO_GOLPE,    FW_MOVE_ATTACK, 0.70f, 0.15f, 0.70f);
    fw_move_set(HUECO_GOLPE,      FW_MOVE_ATTACK, 0.45f, 0.12f, 0.50f);
    fw_move_set(PESTE_GOLPE,      FW_MOVE_ATTACK, 0.55f, 0.15f, 0.60f);
    fw_move_set(CARCELERO_TAJO,   FW_MOVE_ATTACK, 0.60f, 0.15f, 0.55f);
    fw_move_set(CARCELERO_MAZAZO, FW_MOVE_ATTACK, 1.00f, 0.20f, 0.90f);
    fw_move_set(REY_TAJO,         FW_MOVE_ATTACK, 0.50f, 0.15f, 0.50f);
    fw_move_set(REY_BARRIDA,      FW_MOVE_ATTACK, 0.95f, 0.25f, 0.80f);
    fw_move_set_damage(AHOGADO_GOLPE, 16, 20);
    fw_move_set_damage(HUECO_GOLPE, 13, 15);
    fw_move_set_damage(PESTE_GOLPE, 22, 25);
    fw_move_set_damage(CARCELERO_TAJO, 24, 25);
    fw_move_set_damage(CARCELERO_MAZAZO, 42, 45);
    fw_move_set_damage(REY_TAJO, 28, 30);
    fw_move_set_damage(REY_BARRIDA, 50, 60);
    fw_move_set_unblockable(CARCELERO_MAZAZO, FW_TRUE);
    fw_move_set_unblockable(REY_BARRIDA, FW_TRUE);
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
    fw_tileset_set_variant_list(baldosas, ".~,", "0,0,0,0,0,0,0,1,2,3,4,5,6,7");  /* casi liso */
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
    e->sentidos = fw_senses_create(VISTA_ENEMIGO * CASILLA, 150, 1);
    fw_senses_set_walls(e->sentidos, mapa, OPACO);
    fw_senses_set_near(e->sentidos, 1.5f * CASILLA);     /* pegado, te nota aunque no mire */
    fw_senses_set_alert_speed(e->sentidos, TIPOS[tipo].jefe ? 4.0f : 2.5f, 0.15f);
    if (tipo == AHOGADO) {                          /* una sola animacion: camina y espera igual */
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
static void preparar_mapa(const Nivel *n)
{
    int filas = n->filas;
    int columnas = (int)strlen(n->mapa[0]);
    mapa = fw_grid_create(columnas, filas, '#');
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
    for (int fila = 0; fila < filas; fila++) {
        for (int col = 0; col < columnas; col++) {
            char letra_mapa = n->mapa[fila][col];
            char casilla = letra_mapa;
            if (letra_mapa == 'H') { inicio_col = col; inicio_fila = fila; casilla = '.'; }
            if (letra_mapa == 'Z') { agregar_enemigo(AHOGADO, col, fila); casilla = '.'; }
            if (letra_mapa == 'E') { agregar_enemigo(HUECO, col, fila); casilla = '.'; }
            if (letra_mapa == 'M') { agregar_enemigo(PESTE, col, fila); casilla = '.'; }
            if (letra_mapa == 'C') { agregar_enemigo(CARCELERO, col, fila); casilla = '.'; }
            if (letra_mapa == 'R') { agregar_enemigo(REY, col, fila); casilla = '.'; }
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
        if (TIPOS[e->tipo].jefe && e->luchador && fw_fighter_is_dead(e->luchador))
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
        e->sospecha = false;
        fw_senses_forget(e->sentidos);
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

/* ---- Niveles ---------------------------------------------------------------------- */

/* Lo de un nivel se suelta antes de armar el proximo */
static void liberar_nivel(void)
{
    for (int i = 0; i < cantidad_enemigos; i++) {
        if (enemigos[i].luchador)
            fw_fighter_free(enemigos[i].luchador);
        fw_anim_free(enemigos[i].anim);
        fw_senses_free(enemigos[i].sentidos);
    }
    cantidad_enemigos = 0;
    for (int i = 0; i < cantidad_braseros; i++)
        fw_emitter_free(fuegos[i]);
    cantidad_braseros = 0;
    if (brillos_altar)
        fw_emitter_free(brillos_altar);
    brillos_altar = FW_NONE;
    if (mapa)
        fw_grid_free(mapa);
    mapa = FW_NONE;
    cantidad_altas = 0;
    hay_mancha = false;
}

/* Mugre de entrada: el barro en su lugar, manchas viejas y sangre junto a los huesos */
static void ensuciar(void)
{
    for (int fila = 0; fila < fw_grid_rows(mapa); fila++) {
        for (int col = 0; col < fw_grid_cols(mapa); col++) {
            float x = (col + 0.5f) * CASILLA;
            float y = (fila + 0.5f) * CASILLA;
            if (fw_grid_is(mapa, col, fila, ",")) {
                for (int i = 0; i < 3; i++)
                    fw_decal_splat(x + fw_random_float(-5, 5), y + fw_random_float(-5, 5),
                                   fw_random_float(4, 6), fw_rgba(44, 32, 20, 235));
            } else if (fw_grid_is(mapa, col, fila, "x")) {
                fw_decal_splat(x + fw_random_float(-4, 4), y + fw_random_float(-4, 4),
                               fw_random_float(3, 5), fw_rgba(60, 10, 12, 170));
            } else if (fw_grid_is(mapa, col, fila, ".") && fw_random_int(0, 99) < 14) {
                fw_decal_splat(x + fw_random_float(-6, 6), y + fw_random_float(-6, 6),
                               fw_random_float(2, 5), fw_rgba(10, 8, 8, 110));
            }
        }
    }
}

/* El clima de cada nivel: afuera llueve; abajo, una niebla verdosa */
static void poner_clima(bool afuera, bool fuerte)
{
    if (afuera) {
        fw_weather_set_rain(fuerte ? 1.0f : 0.7f);
        fw_weather_set_wind(fuerte ? -0.7f : -0.35f);
        fw_weather_set_fog(fuerte ? 0.45f : 0.3f, fw_rgb(58, 64, 82));
        fw_weather_set_storm(fuerte ? 14 : 4);
    } else {
        fw_weather_set_rain(0);
        fw_weather_set_wind(fuerte ? 0.2f : 0.05f);
        fw_weather_set_fog(fuerte ? 0.5f : 0.25f, fw_rgb(26, 42, 36));
        fw_weather_set_storm(0);
    }
}

static void cargar_nivel(int numero)
{
    liberar_nivel();
    nivel_actual = numero;
    const Nivel *n = &NIVELES[numero];
    preparar_mapa(n);
    preparar_fuegos();
    fw_decal_setup(0, 0, fw_grid_cols(mapa) * CASILLA, fw_grid_rows(mapa) * CASILLA);
    ensuciar();
    fw_water_setup(mapa, "~");
    fw_light_set_ambient(n->ambiente);
    poner_ambiente(n->afuera);
    fw_weather_set_transition(0);
    tormenta_fuerte = false;
    poner_clima(n->afuera, false);
    fw_weather_set_transition(6);                   /* lo que cambie despues, de a poco */
    revivir_enemigos();
    heroe_col = inicio_col + 0.5f;
    heroe_fila = inicio_fila + 0.5f;
    camino_largo = 0;
    objetivo = -1;
    fw_popup_clear();
}

/* Cuando despierta un jefe, el cielo (o la cripta) se pone peor */
static void empeorar_clima(void)
{
    if (tormenta_fuerte)
        return;
    tormenta_fuerte = true;
    poner_clima(NIVELES[nivel_actual].afuera, true);
}

/* ---- Partida guardada -------------------------------------------------------------- */
/* Se guarda al descansar en un altar y al bajar de nivel (como en los souls):
 * el nivel, los ecos, los jefes muertos y la mancha de ecos perdidos. */

static void guardar_partida(void)
{
    FwData datos = fw_data_create();
    fw_data_set_number(datos, "lugar", nivel_actual);
    fw_data_set_number(datos, "nivel", nivel);
    fw_data_set_number(datos, "ecos", ecos);
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        if (!TIPOS[e->tipo].jefe || !fw_fighter_is_dead(e->luchador))
            continue;
        char clave[24];
        snprintf(clave, sizeof clave, "jefes.e%d", i);
        fw_data_set_bool(datos, clave, true);
    }
    fw_data_set_bool(datos, "mancha.hay", hay_mancha);
    fw_data_set_number(datos, "mancha.col", mancha_col);
    fw_data_set_number(datos, "mancha.fila", mancha_fila);
    fw_data_set_number(datos, "mancha.ecos", mancha_ecos);
    fw_savegame_write(RANURA, datos, NIVELES[nivel_actual].titulo);   /* la clave del titulo */
    fw_data_free(datos);
}

static void cargar_partida(void)
{
    FwData datos = fw_savegame_read(RANURA);
    if (!datos)
        return;
    if (heroe)
        fw_fighter_free(heroe);
    preparar_heroe();
    nivel = (int)fw_data_get_number(datos, "nivel", 0);
    ecos = (int)fw_data_get_number(datos, "ecos", 0);
    aplicar_nivel();
    int lugar = (int)fw_data_get_number(datos, "lugar", 0);
    cargar_nivel(lugar >= 0 && lugar < MAX_NIVELES ? lugar : 0);
    for (int i = 0; i < cantidad_enemigos; i++) {
        char clave[24];
        snprintf(clave, sizeof clave, "jefes.e%d", i);
        Enemigo *e = &enemigos[i];
        if (!fw_data_get_bool(datos, clave, false))
            continue;
        fw_fighter_damage(e->luchador, 0, 0, fw_fighter_max_health(e->luchador) * 10, 0, false);
        e->dio_ecos = true;                       /* sus ecos ya se cobraron */
    }
    hay_mancha = fw_data_get_bool(datos, "mancha.hay", false);
    mancha_col = (float)fw_data_get_number(datos, "mancha.col", 0);
    mancha_fila = (float)fw_data_get_number(datos, "mancha.fila", 0);
    mancha_ecos = (int)fw_data_get_number(datos, "mancha.ecos", 0);
    fw_data_free(datos);
    descansar();                                  /* se arranca en el altar */
    estado = JUGANDO;
    hay_partida = true;
    fw_post_flash(FW_BLACK, 1.5f);
    avisar(fw_tr(NIVELES[nivel_actual].titulo));
}

static void empezar_partida(void)
{
    if (heroe)
        fw_fighter_free(heroe);
    preparar_heroe();
    nivel = 0;
    ecos = 0;
    frascos = FRASCOS;
    aplicar_nivel();
    cargar_nivel(0);
    estado = JUGANDO;
    hay_partida = true;
    fw_savegame_set_clock(0);
    fw_post_flash(FW_BLACK, 1.5f);                  /* se abre desde lo oscuro */
    avisar(fw_tr(NIVELES[0].titulo));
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
        mostrar(col, fila, fw_tr("aviso.esquivado"), fw_rgb(170, 170, 190), 1);
        break;
    case FW_HIT_PARRIED:
        sonar(sonido.desvio, col, fila);
        mostrar(col, fila, fw_tr("aviso.desviado"), FW_YELLOW, 1);
        fw_camera_shake(3, 0.15f);
        fw_post_flash(fw_rgba(255, 240, 200, 70), 0.1f);
        break;
    case FW_HIT_BLOCKED:
        sonar(sonido.bloqueo, col, fila);
        snprintf(texto, sizeof texto, "%d", dano);
        mostrar(col, fila, texto, fw_rgb(140, 190, 255), 1);
        break;
    case FW_HIT_TAKEN:
    case FW_HIT_STAGGERED:
    case FW_HIT_KILLED:
        sonar(sonido.carne, col, fila);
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

/* ---- Sangre y barro ---------------------------------------------------------------- */

/* Una mancha pegada en el frente de una pared o en una columna (se dibuja con fw_sort) */
static void agregar_mancha_alta(float x, float y, float fondo)
{
    int i = cantidad_altas % MAX_MANCHAS_ALTAS;       /* si se llena, pisa las viejas */
    altas_x[i] = x;
    altas_y[i] = y;
    altas_fondo[i] = fondo;
    altas_tex[i] = fw_random_int(0, 2);
    cantidad_altas++;
}

/* Si quien sangra esta pegado a una pared (arriba) o a una columna, salpica ahi tambien */
static void manchar_alrededor(float col, float fila)
{
    int c = (int)floorf(col);
    int f = (int)floorf(fila);
    if (fila - f < 0.6f && fw_grid_is(mapa, c, f - 1, PAREDES)) {
        float x = mundo_x(col) + fw_random_float(-5, 5);
        agregar_mancha_alta(x, f * CASILLA - fw_random_float(3, 13), f * CASILLA);
        return;
    }
    for (int df = -1; df <= 0; df++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (!fw_grid_is(mapa, c + dc, f + df, "b"))
                continue;
            if (fw_distance(col, fila, c + dc + 0.5f, f + df + 0.5f) > 1.3f)
                continue;
            float abajo = (f + df + 1) * CASILLA;
            agregar_mancha_alta((c + dc + 0.5f) * CASILLA + fw_random_float(-3, 3),
                                abajo - fw_random_float(8, 30), abajo);
            return;
        }
    }
}

static void sangrar(float col, float fila, FwColor color, float radio)
{
    float x = mundo_x(col);
    float y = mundo_y(fila);
    fw_senses_noise(x, y, RUIDO_PELEA * CASILLA);
    fw_decal_splat(x + fw_random_float(-3, 3), y + fw_random_float(-2, 2), radio, color);
    if (fw_water_is_at(x, y))
        fw_water_ripple(x, y);
    if (fw_random_int(0, 1) == 0)
        manchar_alrededor(col, fila);
}

/* Al caminar: ondas en el agua, huellas en el barro y, herido, un rastro de sangre */
static void pisar(float col, float fila, float dt, bool herido)
{
    float x = mundo_x(col);
    float y = mundo_y(fila);
    hasta_la_pisada -= dt;
    if (hasta_la_pisada <= 0) {
        hasta_la_pisada = PISADA;
        float ruido = RUIDO_PASO;
        if (fw_water_is_at(x, y)) {
            fw_water_ripple(x, y);
            sonar(sonido.paso_agua, col, fila);
            ruido = RUIDO_PASO * 1.8f;                   /* chapotear se oye mas */
        } else if (fw_grid_is(mapa, (int)floorf(col), (int)floorf(fila), ",")) {
            fw_decal_splat(x + fw_random_float(-2, 2), y, 1, fw_rgba(24, 16, 10, 220));
            sonar(sonido.paso_barro, col, fila);
        } else {
            sonar(sonido.paso_piedra, col, fila);
        }
        fw_senses_noise(x, y, ruido * CASILLA);         /* los enemigos tambien lo oyen */
    }
    hasta_la_gota -= dt;
    if (herido && hasta_la_gota <= 0) {
        hasta_la_gota = 0.35f;
        fw_decal_splat(x + fw_random_float(-3, 3), y + fw_random_float(-1, 1), 1,
                       fw_rgba(110, 8, 12, 220));
    }
}

/* El agua y el barro frenan */
static float freno(float col, float fila)
{
    int c = (int)floorf(col);
    int f = (int)floorf(fila);
    if (fw_grid_is(mapa, c, f, "~"))
        return FRENO_AGUA;
    if (fw_grid_is(mapa, c, f, ","))
        return FRENO_BARRO;
    return 1;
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
    if (!fw_fighter_start(heroe, movimiento))
        return;
    camino_largo = 0;
    sonar(sonido.tajo, heroe_col, heroe_fila);
}

static void tomar_frasco(void)
{
    if (frascos == 0 || !fw_fighter_is_free(heroe))
        return;
    frascos--;
    fw_fighter_heal(heroe, CURA_FRASCO);
    fw_sound_play(sonido.frasco);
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
    guardar_partida();
    fw_achievement_unlock("descanso");
    fw_sound_play(sonido.altar);
    avisar(fw_tr("aviso.descanso"));
}

static void subir_nivel(void)
{
    int costo = COSTO_NIVEL * (nivel + 1);
    if (!cerca_del_altar())
        return;
    if (ecos < costo) {
        avisar(fw_tr("aviso.sin_ecos"));
        return;
    }
    ecos -= costo;
    nivel++;
    aplicar_nivel();
    avisar(fw_tr("aviso.subiste"));
}

/* Los controles son acciones: el juego pregunta por "guardia", no por el boton */
static void preparar_acciones(void)
{
    fw_action_bind_mouse("pisar", FW_MOUSE_LEFT);
    fw_action_bind_mouse_mod("tajo_aqui", FW_MOUSE_LEFT, FW_KEY_LSHIFT);
    fw_action_bind_mouse_mod("tajo_aqui", FW_MOUSE_LEFT, FW_KEY_RSHIFT);
    fw_action_bind_mouse("guardia", FW_MOUSE_RIGHT);
    fw_action_bind_mouse("desviar", FW_MOUSE_MIDDLE);
    fw_action_bind_key("desviar", FW_KEY_Q);
    fw_action_bind_key("rodar", FW_KEY_SPACE);
    fw_action_bind_key("fuerte", FW_KEY_R);
    fw_action_bind_mouse("frasco", FW_MOUSE_X1);
    fw_action_bind_key("frasco", FW_KEY_1);
    fw_action_bind_key("altar", FW_KEY_E);
    fw_action_bind_key("subir", FW_KEY_U);
    fw_action_bind_key("pausa", FW_KEY_ESCAPE);
    fw_action_bind_key("menu_arriba", FW_KEY_UP);
    fw_action_bind_key("menu_arriba", FW_KEY_W);
    fw_action_bind_wheel("menu_arriba", 1);
    fw_action_bind_key("menu_abajo", FW_KEY_DOWN);
    fw_action_bind_key("menu_abajo", FW_KEY_S);
    fw_action_bind_wheel("menu_abajo", -1);
    fw_action_bind_key("menu_aceptar", FW_KEY_ENTER);
    fw_action_bind_key("menu_aceptar", FW_KEY_SPACE);
}

static void rodar_hacia(float col, float fila)
{
    if (!fw_fighter_start(heroe, RODAR))
        return;
    fw_sound_play(sonido.rodar);
    float hacia = fw_angle_to(heroe_col, heroe_fila, col, fila);
    rodar_col = fw_dir_x(hacia);
    rodar_fila = fw_dir_y(hacia);
    fw_fighter_set_facing(heroe, hacia);
    camino_largo = 0;
    objetivo = -1;
}

/* Click mantenido: lo que esta debajo del mouse manda en cada momento. Sobre
 * un enemigo, lo persigue y le pega una y otra vez (cada golpe sale cuando
 * termina el anterior); en el piso, camina hacia el mouse y cambia el camino
 * apenas el mouse pasa a otra casilla. */
static void click_sostenido(float mouse_x, float mouse_y)
{
    int bajo_mouse = enemigo_bajo_mouse(mouse_x, mouse_y);
    if (bajo_mouse >= 0) {
        objetivo = bajo_mouse;
        return;
    }
    objetivo = -1;
    int col = (int)floorf(mouse_x / CASILLA);
    int fila = (int)floorf(mouse_y / CASILLA);
    if (col == (int)heroe_col && fila == (int)heroe_fila)
        return;
    bool mismo_destino = camino_paso < camino_largo && camino_col[camino_largo - 1] == col &&
                         camino_fila[camino_largo - 1] == fila;
    if (!mismo_destino)
        ir_a(col, fila);
}

static void entrada_heroe(void)
{
    float mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
    float mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    float mouse_col = mouse_x / CASILLA;
    float mouse_fila = mouse_y / CASILLA;
    bool con_shift = fw_action_down("tajo_aqui") || fw_action_released("tajo_aqui");

    /* shift + click: tocar es un tajo; mantener, un golpe cargado */
    if (fw_action_held("tajo_aqui", TOQUE))
        atacar(FUERTE, mouse_col, mouse_fila);
    if (fw_action_tapped("tajo_aqui", TOQUE))
        atacar(TAJO, mouse_col, mouse_fila);

    if (!con_shift && fw_action_double("pisar", DOBLE_CLICK)) {
        rodar_hacia(mouse_col, mouse_fila);
    } else if (!con_shift && fw_action_pressed("pisar")) {
        int bajo_mouse = enemigo_bajo_mouse(mouse_x, mouse_y);
        objetivo = -1;
        if (bajo_mouse >= 0)
            objetivo = bajo_mouse;
        else
            ir_a((int)floorf(mouse_col), (int)floorf(mouse_fila));
    } else if (!con_shift && fw_action_down("pisar")) {
        click_sostenido(mouse_x, mouse_y);                      /* mantener: pega o sigue el mouse */
    }
    if (fw_action_pressed("fuerte"))
        atacar(FUERTE, mouse_col, mouse_fila);
    if (fw_action_pressed("desviar") && fw_fighter_is_free(heroe)) {
        fw_fighter_set_facing(heroe, fw_angle_to(heroe_col, heroe_fila, mouse_col, mouse_fila));
        fw_fighter_start(heroe, DESVIAR);
    }
    if (fw_action_pressed("rodar"))
        rodar_hacia(mouse_col, mouse_fila);
    if (fw_action_pressed("frasco")) tomar_frasco();
    if (fw_action_pressed("altar")) usar_altar();
    if (fw_action_pressed("subir")) subir_nivel();

    bool guardia = fw_action_down("guardia");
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
    velocidad *= freno(heroe_col, heroe_fila);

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
        float alcance = ALCANCE_HEROE + (TIPOS[e->tipo].jefe ? 0.4f : 0);
        if (!alcanza(heroe_col, heroe_fila, heroe, e->col, e->fila, alcance))
            continue;
        int resultado = fw_fighter_hit(heroe, e->luchador);   /* nada si no esta pegando */
        if (resultado == FW_HIT_NONE)
            continue;
        mostrar_golpe(resultado, e->luchador, e->col, e->fila, false);
        if (resultado >= FW_HIT_TAKEN) {
            e->destello = DESTELLO;
            e->despierto = true;
            float radio = 2 + fw_fighter_last_damage(e->luchador) / 15;
            sangrar(e->col, e->fila, TIPOS[e->tipo].sangre, radio);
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
    switch (e->tipo) {
    case AHOGADO:   return AHOGADO_GOLPE;
    case HUECO:     return HUECO_GOLPE;
    case PESTE:     return PESTE_GOLPE;
    case CARCELERO: return fw_random_pick("60,40") == 0 ? CARCELERO_TAJO : CARCELERO_MAZAZO;
    default:        return fw_random_pick("55,45") == 0 ? REY_TAJO : REY_BARRIDA;
    }
}

/* Hacia donde camina: derecho si esta cerca; si no, por el camino mas corto */
static void perseguir(Enemigo *e, float dt)
{
    float velocidad = TIPOS[e->tipo].velocidad * freno(e->col, e->fila);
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

/* Cuando despierta un jefe: franjas de cine, la camara lo busca y su nombre.
 * El juego queda quieto (escala de tiempo 0); la escena corre igual. */
static void presentar_jefe(const Enemigo *e)
{
    char guion[512];
    snprintf(guion, sizeof guion,
             "bars on 0.4\n"
             "camera %.1f %.1f 1 0.9\n"           /* hasta el jefe */
             "text \"@%s\" 1.8\n"                 /* su nombre, traducido */
             "& shake 3 0.9\n"
             "camera %.1f %.1f 1 0.6\n"           /* de vuelta al heroe */
             "bars off 0.4\n",
             mundo_x(e->col), mundo_y(e->fila) - 10, TIPOS[e->tipo].nombre,
             mundo_x(heroe_col), mundo_y(heroe_fila) - 10);
    if (escena_jefe)
        fw_cutscene_free(escena_jefe);
    escena_jefe = fw_cutscene_create(guion);
    fw_cutscene_set_font(escena_jefe, letra);
    fw_cutscene_play(escena_jefe);
    fw_set_time_scale(0);
    en_escena = true;
}

/* Dormido: mira y escucha. Un ruido lo hace darse vuelta (y muestra "?");
 * se despierta cuando esta seguro de que te vio */
static bool despertar(Enemigo *e, float dt)
{
    FwFighter yo = e->luchador;
    fw_senses_update(e->sentidos, mundo_x(e->col), mundo_y(e->fila), fw_fighter_facing(yo),
                     mundo_x(heroe_col), mundo_y(heroe_fila), dt);
    if (fw_senses_heard(e->sentidos)) {
        float ruido_col = fw_senses_last_x(e->sentidos) / CASILLA;
        float ruido_fila = fw_senses_last_y(e->sentidos) / CASILLA;
        fw_fighter_set_facing(yo, fw_angle_to(e->col, e->fila, ruido_col, ruido_fila));
        if (!e->sospecha)
            mostrar(e->col, e->fila, "?", fw_rgb(220, 200, 120), 1);
        e->sospecha = true;
    }
    return fw_senses_alerted(e->sentidos);
}

static void pensar_enemigo(Enemigo *e, float dt)
{
    FwFighter yo = e->luchador;
    if (fw_fighter_is_dead(yo) || fw_fighter_is_dead(heroe))
        return;
    float distancia = fw_distance(e->col, e->fila, heroe_col, heroe_fila);
    if (!e->despierto && !despertar(e, dt))
        return;
    if (!e->despierto) {
        e->despierto = true;
        fw_senses_noise(mundo_x(e->col), mundo_y(e->fila), RUIDO_GRITO * CASILLA);   /* avisa */
        if (TIPOS[e->tipo].jefe) {
            presentar_jefe(e);
            sonar(sonido.rugido, e->col, e->fila);
            empeorar_clima();
        }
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
    if (fw_fighter_start(yo, elegir_ataque(e)))
        sonar(sonido.tajo, e->col, e->fila);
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
        mostrar(e->col, e->fila, fw_tr("aviso.aturdido"), fw_rgb(200, 200, 255), 1);
    if (resultado >= FW_HIT_TAKEN) {
        heroe_destello = DESTELLO;
        fw_effects_pulse(FW_EFFECT_ABERRATION, 2.5f, 0.3f);    /* el golpe se siente */
        if (e->tipo == PESTE)
            fw_effects_pulse(FW_EFFECT_WAVE, 0.8f, 2.5f);      /* y la peste marea */
        float radio = 2 + fw_fighter_last_damage(heroe) / 15;
        sangrar(heroe_col, heroe_fila, fw_rgba(110, 8, 12, 230), radio);
    }
}

/* Al morir deja sus ecos */
static void cobrar(Enemigo *e)
{
    if (e->dio_ecos || !fw_fighter_is_dead(e->luchador))
        return;
    e->dio_ecos = true;
    ecos += TIPOS[e->tipo].ecos;
    fw_counter_add("muertos", 1);
    fw_achievement_unlock("primera_sangre");
    if (TIPOS[e->tipo].jefe)
        fw_counter_add("jefes", 1);
    sonar(sonido.muerte, e->col, e->fila);
    for (int i = 0; i < 3; i++)                      /* cae en un charco propio */
        fw_decal_splat(mundo_x(e->col) + fw_random_float(-6, 6),
                       mundo_y(e->fila) + fw_random_float(-3, 3), fw_random_float(3, 6),
                       TIPOS[e->tipo].sangre);
    fw_post_flash(fw_rgba(255, 230, 200, 40), 0.15f);
    const char *texto = fw_tr_count("aviso.ganaste", TIPOS[e->tipo].ecos);
    mostrar(e->col, e->fila - 0.4f, texto, fw_rgb(160, 230, 255), 1);
    if (TIPOS[e->tipo].jefe) {
        avisar(fw_tr(nivel_actual == 0 ? "aviso.puertas" : "aviso.aquieta"));
        tormenta_fuerte = false;
        poner_clima(NIVELES[nivel_actual].afuera, false);
    }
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
    int ataque = fw_fighter_move(yo);
    FwColor aviso_color = ataque == CARCELERO_MAZAZO || ataque == REY_BARRIDA ? FW_RED : FW_YELLOW;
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
        bool en_agua = fw_water_is_at(mundo_x(e->col), mundo_y(e->fila));
        if (caminando && en_agua && fw_random_int(0, 20) == 0)
            fw_water_ripple(mundo_x(e->col), mundo_y(e->fila));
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
        fw_counter_add("caidas", 1);
        fw_achievement_unlock("ahogado");
        hay_mancha = ecos > 0;                         /* la mancha anterior se pierde */
        mancha_col = heroe_col;
        mancha_fila = heroe_fila;
        mancha_ecos = ecos;
        ecos = 0;
        fw_post_flash(fw_rgba(120, 0, 0, 160), 1.2f);
        fw_sound_play(sonido.caida);
        for (int i = 0; i < 4; i++)
            fw_decal_splat(mundo_x(heroe_col) + fw_random_float(-7, 7),
                           mundo_y(heroe_fila) + fw_random_float(-3, 3), fw_random_float(3, 6),
                           fw_rgba(110, 8, 12, 235));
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
    avisar(fw_tr_count("aviso.recuperaste", mancha_ecos));
}

static bool jefes_muertos(void)
{
    for (int i = 0; i < cantidad_enemigos; i++) {
        if (TIPOS[enemigos[i].tipo].jefe && !fw_fighter_is_dead(enemigos[i].luchador))
            return false;
    }
    return true;
}

static void contar(const char **paginas, int cantidad, int despues);

/* La salida lleva al nivel siguiente; la ultima, al final de la historia */
static void revisar_salida(void)
{
    if (estado != JUGANDO || !jefes_muertos())
        return;
    if ((int)heroe_col != salida_col || (int)heroe_fila != salida_fila)
        return;
    if (nivel_actual + 1 < MAX_NIVELES) {
        cargar_nivel(nivel_actual + 1);
        guardar_partida();
        fw_post_flash(FW_BLACK, 2.0f);
        fw_effects_pulse(FW_EFFECT_PIXELATE, 10, 1.2f);          /* se arma de a poco */
        avisar(fw_tr(NIVELES[nivel_actual].titulo));
        return;
    }
    hay_partida = false;
    fw_savegame_delete(RANURA);                     /* terminada: no hay nada que seguir */
    contar(EPILOGO_TEXTO, PAGINAS(EPILOGO_TEXTO), MENU);
    estado = EPILOGO;
    fw_achievement_unlock("llama");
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
                       floorf(y - alto), ancho, alto, ancho / 2, alto / 2, giro, espejo_flag,
                       tinte);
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
    dibujar_luchador(&figuras[HEROE], heroe_anim, heroe, ESPADON, x, y, giro, tinte);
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

/* El agua es piso oscuro y transparente; arriba, un borde que brilla */
static void dibujar_agua(void)
{
    int col0 = (int)floorf(fw_screen_to_world_x(0, 0) / CASILLA) - 1;
    int fila0 = (int)floorf(fw_screen_to_world_y(0, 0) / CASILLA) - 1;
    int col1 = col0 + ANCHO_PANTALLA / CASILLA + 3;
    int fila1 = fila0 + ALTO_PANTALLA / CASILLA + 3;
    for (int fila = fila0; fila <= fila1; fila++) {
        for (int col = col0; col <= col1; col++) {
            if (!fw_grid_is(mapa, col, fila, "~"))
                continue;
            fw_fill_rect(col * CASILLA, fila * CASILLA, CASILLA, CASILLA, fw_rgba(22, 36, 52, 175));
            if (!fw_grid_is(mapa, col, fila - 1, "~"))
                fw_fill_rect(col * CASILLA, fila * CASILLA, CASILLA, 1, fw_rgba(70, 90, 110, 140));
        }
    }
}

/* Un cuadro de la figura espejado en el agua, con los pies en (x, y) */
static void reflejar_figura(const Figura *f, int cuadro, float x, float y, bool espejo,
                            FwColor tinte)
{
    float ancho = (float)f->ancho;
    float alto = (float)f->alto;
    fw_water_reflect(f->hoja, cuadro * ancho, 0, ancho, alto, floorf(x - ancho / 2),
                     floorf(y - alto), ancho, alto, espejo ? FW_FLIP_H : FW_FLIP_NONE, tinte);
}

/* Lo que se ve en los charcos: los que estan de pie y el fuego de las columnas */
static void dibujar_reflejos(void)
{
    fw_water_begin();
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        if (fw_fighter_is_dead(e->luchador))
            continue;
        bool espejo = mira_a_la_izquierda(fw_fighter_facing(e->luchador));
        reflejar_figura(&figuras[e->tipo], fw_anim_frame(e->anim), mundo_x(e->col),
                        mundo_y(e->fila), espejo, tinte_enemigo(e));
    }
    if (!fw_fighter_is_dead(heroe)) {
        bool espejo = mira_a_la_izquierda(fw_fighter_facing(heroe));
        reflejar_figura(&figuras[HEROE], fw_anim_frame(heroe_anim), mundo_x(heroe_col),
                        mundo_y(heroe_fila), espejo, FW_WHITE);
    }
    for (int i = 0; i < cantidad_braseros; i++) {
        float abajo = (braseros_fila[i] + 1) * CASILLA;
        float x = (braseros_col[i] + 0.5f) * CASILLA - 2;
        fw_fill_rect(x, abajo + 42, 5, 4, fw_rgba(255, 150, 60, 200));     /* la llama, al reves */
    }
    fw_water_end();
}

/* La sangre en paredes y columnas va a la misma altura que la pieza */
static void dibujar_manchas_altas(void)
{
    int cantidad = cantidad_altas < MAX_MANCHAS_ALTAS ? cantidad_altas : MAX_MANCHAS_ALTAS;
    for (int i = 0; i < cantidad; i++) {
        FwTexture t = manchas[altas_tex[i]];
        float lado = (float)fw_texture_width(t);
        fw_sort_depth(altas_fondo[i] + 0.5f);
        fw_draw_texture(t, floorf(altas_x[i] - lado / 2), floorf(altas_y[i] - lado / 2));
    }
}

/* Lo fijo de los efectos de pantalla sale del estado del heroe */
static void actualizar_efectos(void)
{
    float vida = fw_fighter_health(heroe) / fw_fighter_max_health(heroe);
    bool jugando = estado == JUGANDO || estado == PAUSA;
    float sangre = jugando && vida < 0.35f ? (0.35f - vida) / 0.35f : 0;
    fw_effects_set(FW_EFFECT_BLOOD, sangre);
    fw_effects_set(FW_EFFECT_DESATURATE, estado == CAIDO ? 0.85f : 0);
    if (estado == MENU)
        fw_effects_clear();
}

static void dibujar_mundo(void)
{
    fw_clear(fw_rgb(6, 4, 8));
    fw_tileset_draw_part(baldosas, mapa, FW_TILESET_FLOOR);   /* primero el piso */
    dibujar_agua();
    fw_decal_draw();                                           /* sangre y barro que quedaron */
    dibujar_reflejos();
    fw_sort_begin();
    fw_tileset_draw_part(baldosas, mapa, FW_TILESET_RAISED);  /* paredes y columnas, ordenadas */
    dibujar_manchas_altas();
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
    float relampago = fw_weather_lightning_level();       /* el relampago aclara todo un instante */
    fw_light_set_ambient(fw_color_lerp(NIVELES[nivel_actual].ambiente, fw_rgb(190, 196, 230),
                                       relampago * 0.8f));
    if (fw_weather_lightning_started()) {
        fw_camera_shake(1.5f, 0.4f);
        fw_sound_play(sonido.trueno);
    }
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
    if (jefes_muertos())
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
        if (TIPOS[e->tipo].jefe && e->despierto && !fw_fighter_is_dead(e->luchador))
            marcado = i;
    }
    if (marcado < 0)
        marcado = enemigo_bajo_mouse(mouse_x, mouse_y);
    if (marcado < 0)
        return;
    Enemigo *e = &enemigos[marcado];
    const char *nombre = fw_tr(TIPOS[e->tipo].nombre);
    fw_draw_text(letra, nombre, 72, ALTO_PANTALLA - 30, fw_rgb(220, 200, 160));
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
        const char *altar = fw_tr_count("aviso.altar", COSTO_NIVEL * (nivel + 1));
        texto_centrado(letra, altar, ALTO_PANTALLA - 48, fw_rgb(150, 170, 240));
    }
    if (aviso_tiempo > 0) {
        aviso_tiempo -= dt;
        float alfa = aviso_tiempo > 1 ? 1 : aviso_tiempo;
        bool cabe = fw_text_width(letra_grande, aviso) < ANCHO_PANTALLA - 16;
        FwColor color = fw_rgba(220, 200, 160, (int)(alfa * 255));
        texto_centrado(cabe ? letra_grande : letra, aviso, 52, color);
    }
    if (estado == CAIDO)
        texto_centrado(letra_grande, fw_tr("aviso.caido"), ALTO_PANTALLA / 2 - 8,
                       fw_rgb(160, 16, 16));

    /* golpe cargado: una barrita que se llena manteniendo shift + click */
    float carga = fw_action_held_time("tajo_aqui") / TOQUE;
    if (carga > 0 && estado == JUGANDO) {
        float x = fw_mouse_x() - 8;
        float y = fw_mouse_y() + 10;
        fw_fill_rect(x, y, 16, 2, fw_rgb(30, 20, 20));
        fw_fill_rect(x, y, floorf(16 * fw_clamp(carga, 0, 1)), 2, fw_rgb(220, 70, 50));
    }
}

/* ---- Menu, pausa y relato ---------------------------------------------------------- */

/* Una lista de opciones: mouse (marca y click), flechas o rueda y Enter.
 * Devuelve la elegida en este frame, o -1 */
static int menu(const char **opciones, int cantidad, float arriba)
{
    int antes = menu_elegido;
    if (fw_action_pressed("menu_arriba")) menu_elegido = (menu_elegido + cantidad - 1) % cantidad;
    if (fw_action_pressed("menu_abajo")) menu_elegido = (menu_elegido + 1) % cantidad;
    int elegida = -1;
    for (int i = 0; i < cantidad; i++) {
        float y = arriba + i * 16;
        float ancho = (float)fw_text_width(letra, opciones[i]);
        float x = floorf((ANCHO_PANTALLA - ancho) / 2);
        bool encima = fw_mouse_x() > x - 10 && fw_mouse_x() < x + ancho + 10 &&
                      fw_mouse_y() > y - 4 && fw_mouse_y() < y + 12;
        if (encima && (fw_mouse_dx() != 0 || fw_mouse_dy() != 0))
            menu_elegido = i;
        if (encima && fw_was_mouse_pressed(FW_MOUSE_LEFT))
            elegida = i;
        bool marcada = i == menu_elegido;
        if (marcada) {                                   /* dos gotas de sangre a los costados */
            fw_fill_rect(x - 10, y + 2, 3, 4, fw_rgb(140, 14, 18));
            fw_fill_rect(x + ancho + 7, y + 2, 3, 4, fw_rgb(140, 14, 18));
        }
        FwColor color = marcada ? fw_rgb(232, 206, 150) : fw_rgb(110, 100, 92);
        fw_draw_text(letra, opciones[i], x, y, color);
    }
    if (fw_action_pressed("menu_aceptar"))
        elegida = menu_elegido;
    if (menu_elegido != antes)
        fw_sound_play(sonido.menu_mover);
    if (elegida >= 0)
        fw_sound_play(sonido.menu_elegir);
    return elegida;
}

/* El titulo con su sombra, en grande */
static void dibujar_titulo(void)
{
    texto_centrado(letra_grande, fw_tr("titulo.arriba"), 41, fw_rgb(20, 0, 0));
    texto_centrado(letra_grande, fw_tr("titulo.arriba"), 40, fw_rgb(150, 18, 20));
    texto_centrado(letra, fw_tr("titulo.abajo"), 62, fw_rgb(150, 140, 130));
}

/* Se cambio textos.json con el juego abierto: se lee de nuevo en el mismo idioma */
static void recargar_textos(void)
{
    char idioma[16];
    snprintf(idioma, sizeof idioma, "%s", fw_lang_current());
    fw_lang_clear();
    fw_lang_load(TEXTOS);
    fw_lang_set(idioma);
}

/* Las opciones (sonido, pantalla, idioma y teclas) son las del motor: van en
 * opciones.json, aparte de la partida. Estas son las teclas que se pueden cambiar. */
static void preparar_opciones(void)
{
    static const char *ACCIONES[] = { "rodar", "fuerte", "desviar", "frasco", "altar", "subir" };
    char clave[48];
    for (int i = 0; i < 6; i++) {
        snprintf(clave, sizeof clave, "acciones.%s", ACCIONES[i]);
        fw_options_add_action(ACCIONES[i], fw_tr(clave));
    }
    fw_ui_set_font(letra);                       /* la interfaz, oscura como todo lo demas */
    fw_ui_set_color(FW_UI_COLOR_PANEL, fw_rgba(14, 10, 12, 235));
    fw_ui_set_color(FW_UI_COLOR_TEXT, fw_rgb(200, 180, 150));
    fw_ui_set_color(FW_UI_COLOR_WIDGET, fw_rgb(36, 26, 28));
    fw_ui_set_color(FW_UI_COLOR_HOVER, fw_rgb(70, 40, 38));
    fw_ui_set_color(FW_UI_COLOR_ACCENT, fw_rgb(120, 30, 30));
    fw_ui_set_color(FW_UI_COLOR_FOCUS, fw_rgb(200, 150, 90));
    fw_options_load();                           /* en una repeticion no lee nada */
    fw_window_set_title(fw_tr("ventana"));
}

/* Logros: duran entre partidas (logros.json). Nombres y textos en textos.json */
static void preparar_logros(void)
{
    fw_achievement_add("primera_sangre", "@logros.primera", "@logros.primera_d", 1, FW_FALSE);
    fw_achievement_add("carnicero", "@logros.carnicero", "@logros.carnicero_d", 40, FW_FALSE);
    fw_achievement_bind_counter("carnicero", "muertos");
    fw_achievement_add("guardian", "@logros.guardian", "@logros.guardian_d", 1, FW_FALSE);
    fw_achievement_bind_counter("guardian", "jefes");
    fw_achievement_add("descanso", "@logros.descanso", "@logros.descanso_d", 1, FW_FALSE);
    fw_achievement_add("ahogado", "@logros.ahogado", "@logros.ahogado_d", 1, FW_TRUE);
    fw_achievement_add("llama", "@logros.llama", "@logros.llama_d", 1, FW_FALSE);
    fw_achievement_load();                       /* en una repeticion no lee nada */
}

static void pantalla_logros(void)
{
    fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 170));
    if (fw_achievement_menu(fw_tr("logros.titulo")))
        estado = MENU;
}

static void pantalla_opciones(void)
{
    fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 170));
    if (fw_options_menu(fw_tr("opciones.titulo"))) {
        fw_window_set_title(fw_tr("ventana"));   /* por si cambio el idioma */
        estado = MENU;
    }
}

/* Abajo del menu: donde quedo la partida guardada y cuanto se jugo */
static void dibujar_ficha_guardada(void)
{
    if (!fw_savegame_exists(RANURA))
        return;
    char texto[96];
    snprintf(texto, sizeof texto, "%s  %s", fw_tr(fw_savegame_label(RANURA)),
             fw_format_time(fw_savegame_playtime(RANURA)));
    texto_centrado(letra, texto, ALTO_PANTALLA - 14, fw_rgb(110, 100, 95));
}

/* Lo que hace cada opcion del menu principal */
enum { OP_SEGUIR, OP_NUEVA, OP_HISTORIA, OP_CONTROLES, OP_OPCIONES, OP_LOGROS, OP_SALIR };

static void menu_principal(void)
{
    /* "Seguir" solo si hay una partida (en curso o guardada) */
    bool se_puede_seguir = hay_partida || fw_savegame_exists(RANURA);
    int acciones[7];
    const char *opciones[7];
    int cantidad = 0;
    if (se_puede_seguir) {
        acciones[cantidad] = OP_SEGUIR;
        opciones[cantidad++] = fw_tr("menu.seguir");
    }
    acciones[cantidad] = OP_NUEVA;
    opciones[cantidad++] = fw_tr("menu.nueva");
    acciones[cantidad] = OP_HISTORIA;
    opciones[cantidad++] = fw_tr("menu.historia");
    acciones[cantidad] = OP_CONTROLES;
    opciones[cantidad++] = fw_tr("menu.controles");
    acciones[cantidad] = OP_OPCIONES;
    opciones[cantidad++] = fw_tr("menu.opciones");
    acciones[cantidad] = OP_LOGROS;
    opciones[cantidad++] = fw_tr("menu.logros");
    acciones[cantidad] = OP_SALIR;
    opciones[cantidad++] = fw_tr("menu.salir");

    fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 60));
    dibujar_titulo();
    dibujar_ficha_guardada();
    int elegida = menu(opciones, cantidad, 96);
    if (elegida < 0)
        return;
    switch (acciones[elegida]) {
    case OP_SEGUIR:
        if (hay_partida)
            estado = JUGANDO;
        else
            cargar_partida();
        break;
    case OP_NUEVA:
        contar(HISTORIA_TEXTO, PAGINAS(HISTORIA_TEXTO), JUGANDO);
        estado = HISTORIA;
        break;
    case OP_HISTORIA:
        contar(HISTORIA_TEXTO, PAGINAS(HISTORIA_TEXTO), MENU);
        estado = HISTORIA;
        break;
    case OP_CONTROLES:
        estado = CONTROLES;
        break;
    case OP_OPCIONES:
        fw_options_menu_reset();
        estado = OPCIONES;
        break;
    case OP_LOGROS:
        estado = LOGROS;
        break;
    case OP_SALIR:
        fw_quit();
        break;
    default:
        break;
    }
}

static void menu_pausa(void)
{
    const char *opciones[] = { fw_tr("menu.seguir"), fw_tr("menu.principal"), fw_tr("menu.salir") };
    fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 150));
    texto_centrado(letra_grande, fw_tr("menu.pausa"), 60, fw_rgb(200, 180, 150));
    int elegida = menu(opciones, 3, 104);
    if (elegida == 0)
        estado = JUGANDO;
    if (elegida == 1) {
        estado = MENU;
        menu_elegido = 0;
    }
    if (elegida == 2)
        fw_quit();
    if (estado != PAUSA)
        fw_set_time_scale(1);
}

static void pantalla_controles(void)
{
    static const char *lineas[] = {
        "controles.c0", "controles.c1", "controles.c2", "controles.c3",
        "controles.c4", "controles.c5", "controles.c6",
    };
    fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 190));
    texto_centrado(letra_grande, fw_tr("controles.titulo"), 24, fw_rgb(200, 180, 150));
    for (int i = 0; i < (int)(sizeof lineas / sizeof lineas[0]); i++)
        fw_draw_text(letra, fw_tr(lineas[i]), 40, 58 + i * 16, fw_rgb(170, 160, 150));
    texto_centrado(letra, fw_tr("menu.volver"), ALTO_PANTALLA - 20, fw_rgb(90, 80, 80));
    if (fw_action_pressed("pausa") || fw_action_pressed("menu_aceptar") ||
        fw_was_mouse_pressed(FW_MOUSE_LEFT))
        estado = MENU;
}

/* Un relato: una pagina por nodo de fw_dialog, que se escribe sola */
static void contar(const char **paginas, int cantidad, int despues)
{
    char nodo[8];
    char siguiente[8];
    if (relato)
        fw_dialog_free(relato);
    relato = fw_dialog_create();
    for (int i = 0; i < cantidad; i++) {
        snprintf(nodo, sizeof nodo, "p%d", i);
        fw_dialog_add_node(relato, nodo, "", fw_tr(paginas[i]));
        if (i + 1 < cantidad) {
            snprintf(siguiente, sizeof siguiente, "p%d", i + 1);
            fw_dialog_add_next(relato, nodo, siguiente, "");
        }
    }
    fw_dialog_set_speed(relato, 40);
    fw_dialog_start(relato, "p0");
    relato_siguiente = despues;
}

static void terminar_relato(void)
{
    if (relato_siguiente == JUGANDO) {
        empezar_partida();
    } else {
        estado = MENU;
        menu_elegido = 0;
    }
}

static void pantalla_relato(void)
{
    bool pasar = fw_action_pressed("menu_aceptar") || fw_was_mouse_pressed(FW_MOUSE_LEFT);
    fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 200));
    fw_draw_text_wrapped(letra, fw_dialog_visible_text(relato), 40, 70, ANCHO_PANTALLA - 80,
                         FW_ALIGN_CENTER, fw_rgb(214, 198, 172));
    bool parpadeo = fmodf((float)fw_time(), 1.0f) < 0.6f;
    if (!fw_dialog_is_typing(relato) && parpadeo)
        texto_centrado(letra, fw_tr("menu.click"), ALTO_PANTALLA - 34, fw_rgb(120, 100, 90));
    fw_draw_text(letra, fw_tr("menu.saltar"), ANCHO_PANTALLA - 100, ALTO_PANTALLA - 14,
                 fw_rgb(70, 64, 60));
    if (fw_action_pressed("pausa")) {
        fw_dialog_end(relato);
        terminar_relato();
    } else if (pasar && !fw_dialog_advance(relato)) {
        terminar_relato();
    }
}

/* Una partida: entrada, logica y lo que pasa al morir o al llegar a la salida */
static void jugar(float dt)
{
    if (estado == JUGANDO)
        entrada_heroe();
    bool caminando = false;
    if (estado == JUGANDO)
        caminando = mover_heroe(dt);
    if (caminando) {
        bool herido = fw_fighter_health(heroe) < fw_fighter_max_health(heroe) * 0.35f;
        pisar(heroe_col, heroe_fila, dt, herido);
    }
    fw_fighter_set_position(heroe, heroe_col, heroe_fila);
    fw_audio_set_listener(mundo_x(heroe_col), mundo_y(heroe_fila));   /* el oido va con el */
    golpes_del_heroe();
    actualizar_enemigos(dt);
    separar_todos();
    if (heroe_destello > 0)
        heroe_destello -= dt;
    animar_heroe(caminando);
    revisar_muerte(dt);
    revisar_mancha();
    revisar_salida();
}

/* Detras del menu y del relato, el patio de noche, con la camara que pasea */
static void pasear_camara(void)
{
    fw_audio_listener_auto();                       /* se oye desde la camara */
    float t = (float)fw_time();
    float centro_x = fw_grid_cols(mapa) * CASILLA * 0.5f;
    float centro_y = fw_grid_rows(mapa) * CASILLA * 0.5f;
    fw_camera_set(centro_x + sinf(t * 0.07f) * 150, centro_y + sinf(t * 0.05f) * 50, 1, 0);
}

static void cargar_arte(void)
{
    letra = fw_font_load("assets/PressStart2P.ttf", 8);
    letra_grande = fw_font_load("assets/PressStart2P.ttf", 16);
    fw_popup_set_font(letra);
    armas = fw_texture_load("assets/armas.png");
    cargar_figura(HEROE, "assets/heroe.png", 16, 28);
    cargar_figura(AHOGADO, "assets/zombi.png", 16, 16);
    cargar_figura(HUECO, "assets/esqueleto.png", 16, 16);
    cargar_figura(PESTE, "assets/peste.png", 16, 23);
    cargar_figura(CARCELERO, "assets/guardian.png", 32, 36);
    cargar_figura(REY, "assets/rey.png", 32, 36);
    heroe_anim = fw_anim_create(figuras[HEROE].hoja, 16, 28);
    fw_anim_add(heroe_anim, "quieto", 0, 4, 6, FW_TRUE);
    fw_anim_add(heroe_anim, "correr", 4, 4, 12, FW_TRUE);
    fw_anim_add(heroe_anim, "herido", 8, 1, 1, FW_TRUE);
    for (int i = 0; i < 3; i++)                          /* blancas: se tinen al dibujarlas */
        manchas[i] = fw_decal_make(2.0f + i, fw_rgba(110, 8, 12, 235));
}

int main(void)
{
    if (!fw_init("La cripta de los ahogados", ANCHO_PANTALLA * ZOOM_VENTANA,
                 ALTO_PANTALLA * ZOOM_VENTANA, FW_INIT_SHADERS))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL);
    if (fw_file_exists("cripta.pak"))            /* repartido en un paquete (tools/empaquetar.py) */
        fw_pack_mount("cripta.pak");
    fw_lang_load(TEXTOS);                        /* castellano (el primero) e ingles */
    /* Mientras se juega se puede retocar el arte o los textos y se ven al guardar
     * (en una repeticion no: tiene que salir siempre igual) */
    fw_hotreload_enable(!fw_replay_is_active());
    fw_watch_file(TEXTOS);
    fw_savegame_set_folder(fw_save_path("fw", "cripta"));
    fw_post_set_vignette(0.92f, fw_rgb(4, 2, 6));
    fw_post_set_vignette_size(0.22f);
    fw_post_set_grain(0.06f);
    fw_post_set_tint(fw_rgb(226, 214, 204));        /* frio, sucio y gastado */
    fw_popup_set_motion(0.9f, 18, 6, 0);
    fw_water_set_color(fw_rgba(130, 150, 170, 170));
    fw_water_set_waves(1, 7, 3);
    cargar_arte();
    cargar_sonidos();
    fw_random_randomize();
    preparar_movimientos();
    preparar_acciones();
    preparar_opciones();
    preparar_logros();
    preparar_baldosas();
    preparar_heroe();
    aplicar_nivel();
    cargar_nivel(0);                                /* el fondo del menu */
    estado = MENU;

    while (fw_frame()) {
        float dt = fw_delta();
        fw_savegame_pause(estado != JUGANDO && estado != CAIDO);   /* el menu no cuenta */
        if (fw_watch_changed(TEXTOS))
            recargar_textos();

        /* entrada y logica */
        if (en_escena) {                            /* mirando la presentacion de un jefe */
            bool saltar = fw_action_pressed("pausa") || fw_was_key_pressed(FW_KEY_SPACE) ||
                          fw_was_mouse_pressed(FW_MOUSE_LEFT);
            if (saltar)
                fw_cutscene_skip(escena_jefe);
            if (!fw_cutscene_playing(escena_jefe)) {
                en_escena = false;
                fw_set_time_scale(1);
            }
        } else if (estado == JUGANDO && fw_action_pressed("pausa")) {
            estado = PAUSA;
            menu_elegido = 0;
            fw_set_time_scale(0);
        } else if (estado == PAUSA && fw_action_pressed("pausa")) {
            estado = JUGANDO;
            fw_set_time_scale(1);
        } else if (estado == MENU && fw_action_pressed("pausa")) {
            fw_quit();
        } else if (estado == JUGANDO || estado == CAIDO) {
            jugar(dt);
        }

        /* dibujo */
        bool en_juego = estado == JUGANDO || estado == CAIDO || estado == PAUSA ||
                        (estado == EPILOGO);
        bool camara_de_escena = en_escena && fw_cutscene_camera(escena_jefe);
        if (en_juego && !camara_de_escena)
            fw_camera_follow(mundo_x(heroe_col), mundo_y(heroe_fila) - 10, 8);
        else if (!en_juego)
            pasear_camara();
        actualizar_efectos();
        fw_effects_begin();                         /* el mundo pasa por los efectos... */
        dibujar_mundo();
        dibujar_luces();
        fw_weather_draw();
        fw_popup_draw();
        fw_post_draw();
        fw_effects_end();                           /* ...la interfaz no */

        /* interfaz */
        fw_camera_reset();
        switch (estado) {
        case MENU:      menu_principal(); break;
        case CONTROLES: pantalla_controles(); break;
        case OPCIONES:  pantalla_opciones(); break;
        case LOGROS:    pantalla_logros(); break;
        case HISTORIA:
        case EPILOGO:   pantalla_relato(); break;
        case PAUSA:     dibujar_interfaz(0); menu_pausa(); break;
        default:        dibujar_interfaz(dt); break;
        }
        if (en_escena)
            fw_cutscene_draw(escena_jefe);          /* franjas y nombre, arriba de todo */
        fw_achievement_draw_toasts(letra);           /* "logro ganado", en la esquina */
    }

    fw_shutdown();
    return 0;
}
