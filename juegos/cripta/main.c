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
 *   Tab                   el mapa de lo explorado, encima del juego
 *   Z                     vista lejana o cercana
 *   I                     equipo
 *   C                     ficha: el heroe y su arma, en numeros
 *   U                     en el altar: subir de nivel con ecos
 *   T                     en el altar: volver al pueblo
 *   E                     en el pueblo: hablar, abrir el baul
 *   Esc                   pausa
 *
 * Leyes naturales (fw_matter, assets/reglas.json): la lluvia moja y el hierro
 * mojado o con sangre se oxida (protege y corta menos); el rayo busca el metal
 * y aturde; los braseros secan y calientan; la peste envenena; los golpes
 * fuertes hacen sangrar. Rodar por el piso apaga el fuego y descarga; el agua
 * apaga; el frasco venda y el altar cura todo. Cajas, puertas y rejas se
 * rompen segun el arma (el filo se mella contra el hierro, la maza lo quiebra)
 * y la fuerza; el veneno la baja. Con armadura pesada, el agua y el barro
 * frenan mas. reglas.json se recarga al guardarlo: sirve para balancear.
 *
 * Vado Gris, el pueblo, se alcanza desde cualquier altar (T): ahi esta el herrero
 * (compra, vende y repara: fw_shop), la hermana de la iglesia (ofrendas que dan
 * fe; la fe abarata y bendice), el viejo que da misiones (fw_quest), un medico de
 * la peste que vende frascos y tu casa con un baul. El herrero tambien forja: con
 * hierro o acero (y la brasa del Carcelero, si se tiene) se martilla el arma al
 * rojo justo; lo que queda (filo, grietas, nombre) es del arma (fw_item_set_prop).
 * Las charlas estan en
 * assets/dialogos.json (fw_dialog). La moneda son los ecos. La salida del pueblo
 * lleva al nivel mas hondo al que se llego.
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
 * Arte: Liberated Pixel Cup (LPC, CC-BY-SA 3.0 / GPL 3.0 / CC-BY, segun la
 * pieza), armado y oscurecido con herramientas/armar_lpc.ps1: personajes por
 * capas (cuerpo, armadura, casco, arma) en hojas de Aseprite, y baldosas de
 * 32 px. Los iconos (frasco, calavera) siguen siendo de 0x72 (CC0).
 * Letra: Press Start 2P (OFL). Ver CREDITOS.txt.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ANCHO_PANTALLA     640     /* pixeles del lienzo: se agranda entero */
#define ALTO_PANTALLA      360
#define ZOOM_VENTANA       2
#define CASILLA            32      /* pixeles */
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
#define OPACO              "#wvd"  /* las paredes y las puertas tapan la vista */
#define RUIDO_PASO         2.5f    /* casillas hasta donde se oye un paso (en agua, mas) */
#define RUIDO_PELEA        7.0f    /* un golpe se oye lejos */
#define RUIDO_GRITO        4.0f    /* el que te ve avisa a los de al lado */
#define MAX_ENEMIGOS       256
#define MAX_BRASEROS       64
#define TIEMPO_CAIDO       3.0f    /* segundos de "has caido" antes de volver al altar */
#define DESTELLO           0.12f   /* segundos que brilla alguien al recibir un golpe */
#define COSTO_NIVEL        150     /* ecos por nivel, por el nivel que se tiene */
#define FRENO_AGUA        0.7f    /* el agua y el barro frenan */
#define FRENO_BARRO        0.6f
#define PISADA             0.3f    /* segundos entre huellas u ondas */
#define TOQUE              0.3f    /* segundos: soltar antes es un tajo; despues, cargado */
#define MAX_MANCHAS_ALTAS  64      /* sangre en paredes y columnas */
#define MAX_NIVELES        4
#define ULTIMO_NIVEL       2       /* la cripta: su salida es el final */
#define PUEBLO             3       /* Vado Gris: se llega desde cualquier altar */
#define MAX_VECINOS        8
#define ALCANCE_CHARLA     1.6f    /* casillas para hablar o abrir el baul */
#define DIALOGOS           "assets/dialogos.json"
#define COSTO_OFRENDA      100     /* ecos por punto de fe, por la fe que se tiene + 1 */
#define PRECIO_FRASCO      300     /* ecos por un frasco mas, por los que ya se compraron + 1 */
#define FRASCOS_EXTRA      3       /* los que vende el medico, como mucho */
#define DESCUENTO_FE       0.05f   /* por punto de fe, hasta 0.3 */
#define PREMIO_CARCELERO   400
#define PREMIO_LENA        150
#define CAJAS_LENA         6
#define COSTO_FORJA        50      /* ecos por forjar, ademas del metal */
#define PRECIO_HIERRO      60
#define GOLPES_FORJA       8       /* martillazos por vez; despues se templa solo */
#define FORJA_FRIO         40      /* calor (0..100): por debajo se agrieta */
#define FORJA_QUEMA        80      /* por encima se quema */
#define CAJAS_POR_GEMA     5       /* cada tantas cajas rotas aparece una gema */
#define PIENSA_CERCA       14      /* casillas: a menos de esto, piensan siempre */
#define PIENSA_LEJOS       28      /* mas lejos, duermen; en el medio, de a ratos */
#define OLFATO_CAZADOR     16      /* casillas: el cazador te encuentra sin verte */
#define SEMILLA_CATACUMBAS 1331    /* las catacumbas son siempre las mismas */
#define COLUMNAS_CATACUMBAS 96
#define FILAS_CATACUMBAS   72
#define MAX_HALLAZGOS      16      /* piezas de equipo tiradas en un nivel */
#define LADO_INVENTARIO    32      /* pixeles de una casilla en la pantalla de equipo */
#define REGLAS             "assets/reglas.json"   /* leyes naturales y numeros para balancear */
#define VISTA_LEJOS        0.5f    /* zoom de la camara: lejos se ve el doble, como en Diablo */
#define VISTA_CERCA        1.0f
#define VE_HEROE           9       /* casillas que descubre el heroe para el mapa (afuera, mas) */
#define ESCALA_MAPA        0.25f   /* el mapa encima: una casilla de 32 pixeles mide 8 */
#define TAPA_EN_MAPA       "#wv dr" /* las paredes, puertas y rejas son rayitas en el mapa */
#define ROMPIBLES          "cdr"   /* caja, puerta de roble, reja: se rompen a golpes */

/* Movimientos: el numero es del juego, de 0 a 63 */
enum {
    TAJO, FUERTE, RODAR, DESVIAR,                           /* del heroe */
    AHOGADO_GOLPE, HUECO_GOLPE, PESTE_GOLPE,
    CARCELERO_TAJO, CARCELERO_MAZAZO, REY_TAJO, REY_BARRIDA,
    PENITENTE_GOLPE, MACEADOR_GOLPE, CABALLERO_TAJO, CABALLERO_ESTOCADA, CAZADOR_TAJO,
    OSARIO_HACHAZO, OSARIO_BARRIDA
};

enum {
    AHOGADO, HUECO, PESTE, CARCELERO, REY, PENITENTE, MACEADOR, CABALLERO, CAZADOR, OSARIO,
    HEROE, FIGURAS
};
enum {
    MENU, HISTORIA, JUGANDO, CAIDO, PAUSA, EPILOGO, CONTROLES, OPCIONES, LOGROS, EQUIPO,
    HABLANDO, TIENDA, FORJA, FICHA
};

/* Las hojas de los personajes (assets/lpc2, formato de Aseprite), en el orden de FIGURAS */
static const char *HOJAS[] = {
    "assets/lpc2/ahogado.json", "assets/lpc2/hueco.json", "assets/lpc2/peste.json",
    "assets/lpc2/carcelero.json", "assets/lpc2/rey.json", "assets/lpc2/penitente.json",
    "assets/lpc2/maceador.json", "assets/lpc2/caballero_hueco.json", "assets/lpc2/cazador.json",
    "assets/lpc2/osario.json",
    "assets/lpc2/equipo/cuerpo.json",           /* el heroe: lo demas se lo pone (ver Equipo) */
};
/* Las figuras estan redibujadas al doble de pixeles, con proporciones de persona
 * (herramientas/detallar_lpc.ps1 a partir de assets/lpc): la pantalla tiene ese detalle
 * (fw_set_pixel_detail) y se dibujan a la mitad */
#define DETALLE       2
#define ESCALA_FIGURA (1.0f / DETALLE)
#define EQUIPO_HOJAS  "assets/lpc2/equipo"
#define ALTO_COLUMNA 104   /* pixeles del centro de su casilla a la punta de una columna */
#define PASO_HOJA   2.6f   /* casillas por segundo que camina la hoja a velocidad 1 */
#define ALTO_FIGURA 60     /* pixeles de alto de un personaje, de los pies a la cabeza */
#define ANCHO_FIGURA 24

#define FRASCO_X  26    /* iconos de armas.png (0x72) */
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
    bool  armado;              /* sin arma, al pegar se tira encima */
    bool  jefe;
    FwColor sangre;
    bool  siempre;             /* piensa aunque este lejos (el cazador) */
} TipoEnemigo;

static const TipoEnemigo TIPOS[] = {
    /* nombre (clave en textos.json) vida velocidad alcance ecos armado jefe  sangre  siempre */
    { "enemigo.ahogado",            70,  1.3f,     1.3f,   40,  false,  false, 0x3A1C22E6, false },
    { "enemigo.hueco",              50,  2.3f,     1.4f,   60,  true,   false, 0x5A5048C8, false },
    { "enemigo.medico",             90,  1.9f,     1.5f,   90,  false,  false, 0x6E0A10E6, false },
    { "enemigo.carcelero",          380, 1.7f,     2.0f,   500, true,   true,  0x6E0A10E6, true },
    { "enemigo.rey",                620, 1.8f,     2.1f,   1200, true,  true,  0x1E3A2CF0, true },
    { "enemigo.penitente",          110, 1.5f,     1.7f,   110, true,   false, 0x3A1C22E6, false },
    { "enemigo.maceador",           90,  1.9f,     1.5f,   100, true,   false, 0x5A5048C8, false },
    { "enemigo.caballero",          200, 1.8f,     1.8f,   250, true,   false, 0x5A5048C8, false },
    { "enemigo.cazador",            130, 3.0f,     1.5f,   200, true,   false, 0x6E0A10E6, true },
    { "enemigo.osario",             520, 1.7f,     2.0f,   900, true,   true,  0x5A5048C8, true },
};

/* Un nivel: su mapa y su clima */
typedef struct {
    const char  *titulo;
    const char **mapa;
    int          filas;
    bool         afuera;          /* a cielo abierto: llueve */
    FwColor      ambiente;
    int          primer_hallazgo; /* las 'I' del mapa son HALLAZGOS[primer_hallazgo], ... */
} Nivel;

static const char *PATIO[] = {
    "########################################",
    "#,,,....~~~....cc.######.......,,,,....#",
    "#,,.....~~~~..x..c######........,,,....#",
    "#.......~~~.......b....b.....Z.........#",
    "#..H..........Z..........~~~~..........#",
    "#.A.............,,,.....~~~~~~.....E...#",
    "#..........b....,,,,.....~~~~..........#",
    "#...~~~.........,,,....................#",
    "#..~~~~~...E.........#####....M........#",
    "#...~~~.......I.....######.............#",
    "#.......x...........######.....~~~.....#",
    "#.....Z.......,,....######....~~~~~....#",
    "#............,,,,..............~~~.....#",
    "######.....######......Z.......b.....###",
    "######.....######..........,,,.......###",
    "#cc........#####.........,,,,,,..x...###",
    "#...~~~~...........M.....,,,,........###",
    "#..~~~~~~......b.....................###",
    "#...~~~~..............~~~~.......C...###",
    "#c....E...x..........~~~~~~...I......###",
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
    "###################dd#############",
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
    "#############rr###################",
    "###....................###########",
    "###.B.~~~~.....,,,...Bc###########",
    "###..~~~~~~x....,,.....###########",
    "###P..~~~~...R.........###########",
    "###.....I........x.....###########",
    "###.B................B.###########",
    "##################################",
};

/* Las catacumbas no se dibujan a mano: salen de fw_grid_dungeon con una semilla fija
 * (ver armar_catacumbas), con tres salas hechas a mano adentro */
static char        catacumbas_texto[FILAS_CATACUMBAS][COLUMNAS_CATACUMBAS + 1];
static const char *CATACUMBAS[FILAS_CATACUMBAS];

static const char *SALA_ENTRADA[] = {      /* el altar, al llegar */
    "         ",
    " B     B ",
    "         ",
    "    A    ",
    "   H     ",
    " B     B ",
    "         ",
};
static const char *SALA_CAPILLA[] = {      /* un caballero cuida algo */
    "             ",
    " B         B ",
    "   x     x   ",
    "      N      ",
    " c,,  I  ,,c ",
    "             ",
    "   x     x   ",
    " B         B ",
    "             ",
};
static const char *SALA_OSARIO[] = {       /* el guardian y la bajada a la cripta */
    "               ",
    " B    x x    B ",
    " c ,,     ,, c ",
    "  ,,,     ,,,  ",
    "       O       ",
    "   x       x   ",
    "  ~~~     ~~~  ",
    " B~~~  P  ~~~B ",
    "   ~       ~   ",
    "     x   x     ",
    "               ",
};
/* Vado Gris: casas de piedra alrededor de una plaza con un pozo. Arriba la herreria (1)
 * y la casa del viejo (3); en el medio la iglesia, con su altar y la hermana (2); abajo
 * tu casa con el baul (5) y la del medico de la peste (4). Se empieza junto a la
 * escalera, que baja al patio */
static const char *VADO_GRIS[] = {
    "############################################",
    "#,,,,.........b............b..........,,,,,#",
    "#,....########........~~.......########....#",
    "#.....#......#.......~~~~......#......#....#",
    "#.....#..1...#........~~.......#..3...#....#",
    "#.....#......#.................#......#....#",
    "#.....###..###........b........###..###....#",
    "#..........,,,,,,,,,,,,,,,,,,,,,,,.........#",
    "#..b.......,.....................,.....b...#",
    "#..........,..################...,.........#",
    "#..........,..#..............#...,.........#",
    "#..#####...,..#..B...A....B..#...,.#####...#",
    "#..#...#...,..#..............#...,.#...#...#",
    "#..#.5.#...,..#......2.......#...,.#.4.#...#",
    "#..#...#...,..#..............#...,.#...#...#",
    "#..##.##...,..#######..#######...,.##.##...#",
    "#..........,,,,,,,,,,,,,,,,,,,,,,,,........#",
    "#..b............................b..........#",
    "#..........................,H,,............#",
    "#~~~......................,,P,,..........~~#",
    "############################################",
};
#define LARGO(lista) ((int)(sizeof lista / sizeof lista[0]))

static const Nivel NIVELES[MAX_NIVELES] = {
    { "nivel.patio", PATIO, (int)(sizeof PATIO / sizeof PATIO[0]), true,
      0x464A62FF, 0 },
    { "nivel.catacumbas", CATACUMBAS, FILAS_CATACUMBAS, false,
      0x0E0C14FF, 2 },
    { "nivel.cripta", CRIPTA, (int)(sizeof CRIPTA / sizeof CRIPTA[0]), false,
      0x100C16FF, 9 },
    { "nivel.pueblo", VADO_GRIS, LARGO(VADO_GRIS), true,
      0xE8E0D6FF, 0 },                              /* de dia: lo nublado lo oscurece */
};

/* El clima del pueblo cambia solo: un rato despejado, despues se nubla, llueve,
 * a veces nieva. Cada uno dice cuanto de cada cosa y como queda la luz */
typedef struct {
    const char *aviso;
    float nubes, lluvia, fuerza, nieve, viento, niebla, tormenta;
} Clima;

static const Clima CLIMAS[] = {
    { "clima.despejado", 0.25f, 0,     0,     0,     0.15f, 0.04f, 0 },
    { "clima.nublado",   0.80f, 0,     0,     0,     0.30f, 0.12f, 0 },
    { "clima.viento",    0.55f, 0,     0,     0,     0.90f, 0.06f, 0 },
    { "clima.lluvia",    0.95f, 0.65f, 0.45f, 0,    -0.40f, 0.22f, 2 },
    { "clima.nieve",     0.85f, 0,     0,     0.75f, 0.35f, 0.16f, 0 },
};
#define CUANTOS_CLIMAS     (int)(sizeof CLIMAS / sizeof CLIMAS[0])
#define CLIMA_DURA         70      /* segundos, mas o menos, que dura cada clima */
static int   clima_pueblo;                      /* CLIMAS[...] */
static float clima_reloj = CLIMA_DURA;          /* segundos hasta el proximo cambio */

/* ---- El pueblo ------------------------------------------------------------------------
 * Los vecinos no pelean: se paran, miran al heroe cuando se acerca y hablan
 * (assets/dialogos.json, un nodo por vecino). Los de figura de heroe se visten con
 * piezas del equipo; el medico es de la peste. */
typedef struct {
    const char *nombre;        /* su nodo en dialogos.json y su clave vecino.<nombre> */
    int         figura;
    int         ropa[3];       /* piezas puestas (solo la figura del heroe); -1: nada */
    FwColor     tinte;
} TipoVecino;

/* ---- Equipo -------------------------------------------------------------------------
 * El heroe es un cuerpo (equipo/cuerpo.json) con lo que lleva puesto pegado encima
 * (fw_anim_attach): cambiar una pieza le cambia el aspecto. Cada pieza es un objeto
 * de inventario (su numero: la pieza + 1) que se gasta con los golpes (unas aguantan
 * mas que otras), se rompe (rota no protege y se ve oscura) y se repara en el altar. */
enum { CABEZA, TORSO, PIERNAS, ESPALDA, ARMA, RANURAS };

typedef struct {
    const char *nombre;        /* su hoja en assets/lpc2/equipo y su clave en textos.json */
    int   ranura;
    int   profundidad;         /* adelante del cuerpo (las de LPC) */
    int   profundidad_atras;   /* su hoja de atras; 0: no tiene */
    int   durabilidad;
    int   proteccion;          /* por ciento de dano que para */
    float filo;                /* las armas: cuanto multiplica el dano */
    const char *material;      /* fw_matter: de que esta hecha (se oxida, conduce, arde) */
    int   peso;                /* decimas de kilo */
    int   golpe;               /* las armas: FW_STRIKE_CUT o FW_STRIKE_BLUNT */
    int   valor;               /* en ecos, nueva (fw_shop) */
} Pieza;

enum {
    CAPUCHA, CAPACETE, YELMO, GRAN_YELMO, CUERO, COTA, CORAZA, GREBAS, CAPA,
    ESPADA_VIEJA, ESPADA_LARGA, HACHA, MAZA, MAYAL, CUANTAS_PIEZAS
};

static const Pieza PIEZAS[CUANTAS_PIEZAS] = {
    /* nombre        ranura   adelante atras durab. protege filo   material   peso golpe valor */
    { "capucha",      CABEZA,  130, 0,    40,  2,  0,     "cloth",   5,   0, 40 },
    { "capacete",     CABEZA,  130, 0,    120, 4,  0,     "iron",    15,  0, 120 },
    { "yelmo",        CABEZA,  130, 0,    160, 5,  0,     "steel",   25,  0, 200 },
    { "gran_yelmo",   CABEZA,  130, 0,    220, 7,  0,     "steel",   40,  0, 320 },
    { "cuero",        TORSO,   60,  0,    100, 6,  0,     "leather", 50,  0, 110 },
    { "cota",         TORSO,   55,  0,    180, 9,  0,     "iron",    100, 0, 260 },
    { "coraza",       TORSO,   60,  0,    300, 14, 0,     "steel",   150, 0, 480 },
    { "grebas",       PIERNAS, 15,  0,    200, 5,  0,     "iron",    40,  0, 150 },
    { "capa",         ESPALDA, 85,  -5,   70,  2,  0,     "cloth",   15,  0, 60 },
    { "espada_vieja", ARMA,    140, -2,   80,  0,  0.85f, "iron",    12,  FW_STRIKE_CUT, 80 },
    { "espada_larga", ARMA,    140, -1,   200, 0,  1.0f,  "steel",   15,  FW_STRIKE_CUT, 260 },
    { "hacha",        ARMA,    140, -2,   220, 0,  1.2f,  "steel",   25,  FW_STRIKE_CUT, 300 },
    { "maza",         ARMA,    140, -2,   300, 0,  1.15f, "iron",    30,  FW_STRIKE_BLUNT, 280 },
    { "mayal",        ARMA,    140, -2,   150, 0,  1.3f,  "iron",    35,  FW_STRIKE_BLUNT, 340 },
};
static const TipoVecino VECINOS[] = {
    /* nombre     figura  ropa                          tinte */
    { "herrero",  HEROE,  { CUERO, GREBAS, MAZA },       0xD8C0A8FF },
    { "hermana",  HEROE,  { CAPUCHA, CAPA, -1 },         0xC4C4DCFF },
    { "viejo",    HEROE,  { CAPUCHA, CUERO, -1 },        0xA8A090FF },
    { "medico",   PESTE,  { -1, -1, -1 },                0xD0D0C0FF },
};
static const int EQUIPO_INICIAL[] = { YELMO, COTA, CAPA, ESPADA_LARGA };
/* Lo que tiene el herrero (si no lo tiene el heroe): se renueva al volver al pueblo */
static const int HERRERO_VENDE[] = { CAPACETE, CUERO, GREBAS, ESPADA_VIEJA, HACHA, MAZA, CORAZA };
/* Lo que se encuentra tirado, en orden: 2 en el patio, 7 en las catacumbas, 1 en la cripta */
static const int HALLAZGOS[] = {
    GREBAS, HACHA, CAPUCHA, CUERO, CAPACETE, MAZA, MAYAL, CORAZA, ESPADA_VIEJA, GRAN_YELMO,
};
#define FILO_ROTO   0.5f       /* con el arma rota se pega la mitad */
#define FILO_PUNOS  0.6f
#define GASTO_TAJO  1.5f       /* lo que se gasta el arma al pegar... */
#define GASTO_GUARDIA 3.0f     /* ...y al parar un golpe */
#define PIES_ICONO_Y 50        /* pixeles: el icono se recorta a la parte que importa */
static const int ALTURA_ICONO[RANURAS] = { 0, -10, -24, -12, -17 };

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
static FwAnimator plantillas[FIGURAS];      /* una hoja por personaje: los demas son copias */
static FwAnimator heroe_anim;
static FwFighter  heroe;
static float      heroe_col, heroe_fila;
static float      rodar_col, rodar_fila;
static float      heroe_destello;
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
static FwWake     despiertos;                /* solo piensan los enemigos de cerca */
static int        hallazgos_col[MAX_HALLAZGOS], hallazgos_fila[MAX_HALLAZGOS];
static int        hallazgos_pieza[MAX_HALLAZGOS];
static int        cantidad_hallazgos;
static FwAnimator pieza_puesta[CUANTAS_PIEZAS], pieza_atras[CUANTAS_PIEZAS];
static FwAnimator pieza_icono[CUANTAS_PIEZAS];
static FwInventory ranuras[RANURAS];
static FwInventory mochila;
static float      tiempo_caido;
static char       aviso[80];
static float      aviso_tiempo;

/* Leyes naturales: todo es de un material y tiene estados (ver assets/reglas.json) */
static FwMatter   leyes;
static FwStats    atributos;                 /* fuerza, destreza y velocidad del heroe */
static int        heroe_cuerpo;              /* el heroe como cosa: se moja, arde, se envenena */
static int        cosa_pieza[CUANTAS_PIEZAS];
static bool       golpe_al_mapa;             /* el golpe de ahora ya pego en una caja o puerta */
static float      vista = VISTA_LEJOS;       /* zoom de la camara (Z) */
static FwFog      explorado;                 /* lo que el heroe ya vio del nivel: el mapa */
static bool       mapa_abierto;              /* Tab */
static FwRng      azar_rayo;                 /* aparte: el rayo no cambia lo demas */

/* El pueblo */
static int        cantidad_vecinos;
static int        vecino_tipo[MAX_VECINOS];
static float      vecino_col[MAX_VECINOS], vecino_fila[MAX_VECINOS];
static FwAnimator vecino_anim[MAX_VECINOS];
static FwAnimator vecino_ropa[MAX_VECINOS * 6];  /* copias de las piezas que lleva puestas */
static int        cantidad_ropa;
static int        baul_col = -1, baul_fila = -1;
static FwInventory baul;                     /* en tu casa: lo que no se lleva */
static bool       con_baul;                  /* la pantalla de equipo, abierta en el baul */
static FwShop     herrero;
static FwDialog   charla;
static FwData     dialogos;
static FwData     memoria;                   /* variables de las charlas y misiones */
static FwQuests   misiones;
static int        fe;
static int        frascos_extra;             /* comprados al medico */
static int        hondo;                     /* el nivel mas hondo al que se llego */
static int        hierro, acero, brasas;     /* materiales para la forja */
static int        acero_negro, gemas;        /* lo mejor: de los jefes y de las cajas */
static int        martillo, fuelle;          /* 0..2: herramientas de la forja */
static int        cajas_rotas;
static bool       forja_negro;               /* se forja con acero negro */
static int        forja_calor;               /* 0..100 */
static int        forja_golpes;
static int        forja_arma;                /* la pieza que se forja */
static char       forja_aviso[64];
static uint32_t   visitados;                 /* bit por nivel: la primera vez se entra por H */
static uint32_t   jefes_caidos[MAX_NIVELES]; /* bit por jefe (en el orden del mapa) */
static struct {
    float fuerza, destreza;
    float dano_fuego, dano_calor, dano_veneno, dano_sangrado, dano_rayo;
    float rayo_busca_metal, rayo_al_cuerpo, agua_electrizada, veneno_peste, sangrado_por_dano;
    float calor_brasero, peso_frena;
} regla;
static void limpiar_heroe(void);
static void enganchar_mapa(void);
static void ir_a(int numero);
/* Lo malo que se le puede pegar a alguien: se cura en el altar */
static const char *MALES[] = {
    "wet", "muddy", "bloody", "hot", "chilled", "burning", "shocked", "stunned", "poisoned",
    "confused", "bleeding",
};
/* Lo que se ve en la interfaz, en ese orden, con su color */
static const struct { const char *estado; FwColor color; } SE_NOTA[] = {
    { "burning", 0xF08A30FF },  { "stunned", 0xF0F0A0FF },  { "shocked", 0xC8D2FFFF },
    { "poisoned", 0x82C84AFF }, { "bleeding", 0xC0282CFF }, { "confused", 0xB48CDCFF },
    { "chilled", 0x8CB4E6FF },  { "wet", 0x6E96BEFF },      { "muddy", 0x8C6E4BFF },
};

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
    if (nivel_actual == PUEBLO) {                    /* suena lo que hace el cielo de ahora */
        const Clima *c = &CLIMAS[clima_pueblo];
        fw_ambience_loop("lugar", sonido.viento, 0.25f + 0.5f * fabsf(c->viento));
        if (c->lluvia > 0)
            fw_ambience_loop("lugar", sonido.lluvia, 0.9f * c->lluvia);
        fw_ambience_reverb("lugar", 0.05f, 0.3f);
        fw_ambience_loop("agua", sonido.agua, 0.6f);
    } else if (afuera) {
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

    fw_move_set(PENITENTE_GOLPE,    FW_MOVE_ATTACK, 0.80f, 0.20f, 0.80f);   /* el mayal */
    fw_move_set(MACEADOR_GOLPE,     FW_MOVE_ATTACK, 0.55f, 0.15f, 0.55f);
    fw_move_set(CABALLERO_TAJO,     FW_MOVE_ATTACK, 0.45f, 0.15f, 0.45f);
    fw_move_set(CABALLERO_ESTOCADA, FW_MOVE_ATTACK, 0.70f, 0.15f, 0.65f);
    fw_move_set(CAZADOR_TAJO,       FW_MOVE_ATTACK, 0.35f, 0.10f, 0.40f);
    fw_move_set(OSARIO_HACHAZO,     FW_MOVE_ATTACK, 0.65f, 0.20f, 0.60f);
    fw_move_set(OSARIO_BARRIDA,     FW_MOVE_ATTACK, 1.05f, 0.25f, 0.85f);
    fw_move_set_damage(PENITENTE_GOLPE, 30, 45);
    fw_move_set_damage(MACEADOR_GOLPE, 20, 35);
    fw_move_set_damage(CABALLERO_TAJO, 22, 20);
    fw_move_set_damage(CABALLERO_ESTOCADA, 30, 30);
    fw_move_set_damage(CAZADOR_TAJO, 15, 10);
    fw_move_set_damage(OSARIO_HACHAZO, 30, 35);
    fw_move_set_damage(OSARIO_BARRIDA, 46, 55);
    fw_move_set_unblockable(CABALLERO_ESTOCADA, FW_TRUE);
    fw_move_set_unblockable(OSARIO_BARRIDA, FW_TRUE);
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
    baldosas = fw_tileset_load("assets/lpc/baldosas.json");
    fw_tileset_set_variant_list(baldosas, ".~,", "0,0,0,0,0,0,0,1,2,3,4,5,6,7");  /* casi liso */
    fw_tileset_set_tile(baldosas, "x", 12);         /* huesos */
    fw_tileset_set_tile(baldosas, "P", 13);         /* escalera de salida */
    fw_tileset_set_tile(baldosas, "b", 14);         /* columna con brasero */
    fw_tileset_set_tile(baldosas, "a", 15);         /* pila del altar, con agua que se mueve */
    fw_tileset_set_animation(baldosas, "a", 3, 5, 1);
    fw_tileset_set_under(baldosas, "xPba" ROMPIBLES, '.');   /* cajas y puertas: piso abajo */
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
    e->anim = fw_anim_copy(plantillas[tipo]);
    e->sentidos = fw_senses_create(VISTA_ENEMIGO * CASILLA, 150, 1);
    fw_senses_set_walls(e->sentidos, mapa, OPACO);
    fw_senses_set_near(e->sentidos, 1.5f * CASILLA);     /* pegado, te nota aunque no mire */
    fw_senses_set_alert_speed(e->sentidos, TIPOS[tipo].jefe ? 4.0f : 2.5f, 0.15f);
    int numero = cantidad_enemigos - 1;
    fw_wake_set(despiertos, numero, e->inicio_col, e->inicio_fila);
    fw_wake_set_always(despiertos, numero, TIPOS[tipo].siempre);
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

/* ---- Las catacumbas ------------------------------------------------------------------ */

/* Una sala hecha a mano (texto) como grilla, para estamparla */
static FwGrid sala_como_grilla(const char **dibujo, int filas)
{
    int columnas = (int)strlen(dibujo[0]);
    FwGrid sala = fw_grid_create(columnas, filas, ' ');
    for (int fila = 0; fila < filas; fila++)
        for (int col = 0; col < columnas; col++)
            fw_grid_set(sala, col, fila, dibujo[fila][col]);
    return sala;
}

/* Una casilla de piso libre adentro de una sala (sin tocar los bordes); -1 si no hay */
static bool lugar_libre(FwGrid grilla, FwRng azar, int sala, int *col, int *fila)
{
    for (int intento = 0; intento < 20; intento++) {
        *col = fw_room_col(sala) + fw_rng_int(azar, 1, fw_room_cols(sala) - 2);
        *fila = fw_room_row(sala) + fw_rng_int(azar, 1, fw_room_rows(sala) - 2);
        if (fw_grid_get(grilla, *col, *fila) == '.')
            return true;
    }
    return false;
}

/* Lo que hay en una sala de las de al azar: agua, barro, huesos, fuego y muertos */
static void llenar_sala(FwGrid grilla, FwRng azar, int sala, int *braseros)
{
    int col0 = fw_room_col(sala);
    int fila0 = fw_room_row(sala);
    int ancho = fw_room_cols(sala);
    int alto = fw_room_rows(sala);
    int dado = fw_rng_int(azar, 0, 99);
    char charco = dado < 30 ? '~' : (dado < 55 ? ',' : 0);
    if (charco && ancho > 6 && alto > 6) {
        int charco_ancho = fw_rng_int(azar, 2, ancho / 2);
        int charco_alto = fw_rng_int(azar, 2, alto / 2);
        int charco_col = col0 + fw_rng_int(azar, 2, ancho - charco_ancho - 2);
        int charco_fila = fila0 + fw_rng_int(azar, 2, alto - charco_alto - 2);
        for (int fila = 0; fila < charco_alto; fila++)
            for (int col = 0; col < charco_ancho; col++)
                fw_grid_set(grilla, charco_col + col, charco_fila + fila, charco);
    }
    int col, fila;
    for (int i = fw_rng_int(azar, 0, 3); i > 0; i--) {
        if (lugar_libre(grilla, azar, sala, &col, &fila))
            fw_grid_set(grilla, col, fila, 'x');
    }
    if (ancho * alto > 60 && *braseros < MAX_BRASEROS - 4 && fw_rng_int(azar, 0, 99) < 45) {
        fw_grid_set(grilla, col0 + 1, fila0 + 1, 'B');
        fw_grid_set(grilla, col0 + ancho - 2, fila0 + alto - 2, 'B');
        *braseros += 2;
    }
    /*                     ahogado hueco peste penitente maceador caballero */
    static const char LETRAS[] = { 'Z', 'E', 'M', 'F', 'K', 'N' };
    int cuantos = fw_rng_int(azar, 1, 2 + ancho * alto / 25);
    for (int i = 0; i < cuantos; i++) {
        if (lugar_libre(grilla, azar, sala, &col, &fila))
            fw_grid_set(grilla, col, fila, LETRAS[fw_rng_pick(azar, "30,25,10,15,15,5")]);
    }
}

/* Mazmorra de salas y pasillos con la entrada, una capilla y el osario hechos a mano.
 * Se prueban semillas (siempre las mismas) hasta que el osario queda lejos. */
static void armar_catacumbas(void)
{
    FwGrid grilla = fw_grid_create(COLUMNAS_CATACUMBAS, FILAS_CATACUMBAS, '#');
    FwGrid entrada = sala_como_grilla(SALA_ENTRADA, LARGO(SALA_ENTRADA));
    FwGrid capilla = sala_como_grilla(SALA_CAPILLA, LARGO(SALA_CAPILLA));
    FwGrid osario = sala_como_grilla(SALA_OSARIO, LARGO(SALA_OSARIO));
    FwGrid salas[] = { entrada, capilla, osario };
    uint32_t semilla = SEMILLA_CATACUMBAS;
    int sala_entrada, sala_capilla, sala_osario;
    fw_dungeon_set_corridor_width(2);
    for (;; semilla++) {
        for (int i = 0; i < 3; i++)
            fw_dungeon_reserve(fw_grid_cols(salas[i]), fw_grid_rows(salas[i]));
        fw_grid_dungeon(grilla, semilla, 46, 6, 13, "#", ".");
        sala_entrada = fw_room_find_reserved(0);
        sala_capilla = fw_room_find_reserved(1);
        sala_osario = fw_room_find_reserved(2);
        if (sala_entrada < 0 || sala_capilla < 0 || sala_osario < 0)
            continue;
        float lejos = fw_distance((float)fw_room_center_col(sala_entrada),
                                  (float)fw_room_center_row(sala_entrada),
                                  (float)fw_room_center_col(sala_osario),
                                  (float)fw_room_center_row(sala_osario));
        if (lejos > 55)
            break;
    }
    fw_dungeon_set_corridor_width(1);
    FwRng azar = fw_rng_create(semilla);
    int braseros = 12;                               /* los de las salas hechas a mano */
    int salas_al_azar = 0;
    for (int sala = 0; sala < fw_room_count(); sala++) {
        if (fw_room_reserved(sala) >= 0)
            continue;
        llenar_sala(grilla, azar, sala, &braseros);
        salas_al_azar++;
    }
    /* las piezas tiradas y los dos cazadores, repartidos a lo largo de la cadena de salas */
    int piezas = 0;
    int cazadores = 0;
    int col, fila;
    for (int sala = 1; sala < fw_room_count(); sala++) {
        if (fw_room_reserved(sala) >= 0)
            continue;
        bool toca_pieza = piezas < 6 && sala % 6 == 3;
        float desde_la_entrada = fw_distance((float)fw_room_center_col(sala),
                                             (float)fw_room_center_row(sala),
                                             (float)fw_room_center_col(sala_entrada),
                                             (float)fw_room_center_row(sala_entrada));
        bool toca_cazador = cazadores < 2 && sala % 7 == 4 && desde_la_entrada > 35;
        if (toca_pieza && lugar_libre(grilla, azar, sala, &col, &fila)) {
            fw_grid_set(grilla, col, fila, 'I');
            piezas++;
        }
        if (toca_cazador && lugar_libre(grilla, azar, sala, &col, &fila)) {
            fw_grid_set(grilla, col, fila, 'J');
            cazadores++;
        }
    }
    fw_rng_free(azar);
    int lugares[] = { sala_entrada, sala_capilla, sala_osario };
    for (int i = 0; i < 3; i++)
        fw_grid_stamp(grilla, salas[i], fw_room_col(lugares[i]), fw_room_row(lugares[i]), " ");
    for (fila = 0; fila < FILAS_CATACUMBAS; fila++) {
        for (col = 0; col < COLUMNAS_CATACUMBAS; col++)
            catacumbas_texto[fila][col] = (char)fw_grid_get(grilla, col, fila);
        catacumbas_texto[fila][COLUMNAS_CATACUMBAS] = 0;
        CATACUMBAS[fila] = catacumbas_texto[fila];
    }
    for (int i = 0; i < 3; i++)
        fw_grid_free(salas[i]);
    fw_grid_free(grilla);
}

/* Un vecino: una copia de su figura, vestida con copias de sus piezas */
static void agregar_vecino(int tipo, int col, int fila)
{
    if (cantidad_vecinos == MAX_VECINOS)
        return;
    int numero = cantidad_vecinos++;
    const TipoVecino *v = &VECINOS[tipo];
    vecino_tipo[numero] = tipo;
    vecino_col[numero] = col + 0.5f;
    vecino_fila[numero] = fila + 0.5f;
    vecino_anim[numero] = fw_anim_copy(plantillas[v->figura]);
    fw_anim_set_angle(vecino_anim[numero], 90);
    fw_anim_play(vecino_anim[numero], "quieto");
    for (int i = 0; i < 3 && v->figura == HEROE; i++) {
        int pieza = v->ropa[i];
        if (pieza < 0)
            continue;
        FwAnimator puesta = fw_anim_copy(pieza_puesta[pieza]);
        vecino_ropa[cantidad_ropa++] = puesta;
        fw_anim_attach(vecino_anim[numero], puesta, PIEZAS[pieza].profundidad);
        if (!pieza_atras[pieza])
            continue;
        FwAnimator atras = fw_anim_copy(pieza_atras[pieza]);
        vecino_ropa[cantidad_ropa++] = atras;
        fw_anim_attach(vecino_anim[numero], atras, PIEZAS[pieza].profundidad_atras);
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
            if (letra_mapa == 'F') { agregar_enemigo(PENITENTE, col, fila); casilla = '.'; }
            if (letra_mapa == 'K') { agregar_enemigo(MACEADOR, col, fila); casilla = '.'; }
            if (letra_mapa == 'N') { agregar_enemigo(CABALLERO, col, fila); casilla = '.'; }
            if (letra_mapa == 'J') { agregar_enemigo(CAZADOR, col, fila); casilla = '.'; }
            if (letra_mapa == 'O') { agregar_enemigo(OSARIO, col, fila); casilla = '.'; }
            if (letra_mapa == 'I') {                   /* una pieza de equipo tirada */
                int hallazgo = n->primer_hallazgo + cantidad_hallazgos;
                if (cantidad_hallazgos < MAX_HALLAZGOS && hallazgo < LARGO(HALLAZGOS)) {
                    hallazgos_col[cantidad_hallazgos] = col;
                    hallazgos_fila[cantidad_hallazgos] = fila;
                    hallazgos_pieza[cantidad_hallazgos] = HALLAZGOS[hallazgo];
                    cantidad_hallazgos++;
                }
                casilla = '.';
            }
            if (letra_mapa == 'A') { altar_col = col; altar_fila = fila; casilla = 'a'; }
            if (letra_mapa == 'P') { salida_col = col; salida_fila = fila; }
            if (letra_mapa >= '1' && letra_mapa <= '4') {
                agregar_vecino(letra_mapa - '1', col, fila);
                casilla = '.';
            }
            if (letra_mapa == '5') { baul_col = col; baul_fila = fila; casilla = '.'; }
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
                                (braseros_fila[i] + 0.5f) * CASILLA - ALTO_COLUMNA);
        fw_emitter_set_area(fuegos[i], 12, 4);
        fw_emitter_set_rate(fuegos[i], 26);
        fw_emitter_set_speed(fuegos[i], 12, 28);
        fw_emitter_set_life(fuegos[i], 0.3f, 0.6f);
        fw_emitter_set_size(fuegos[i], 4, 2);
    }
    brillos_altar = fw_emitter_create(FW_PARTICLES_SPARKLE);   /* el altar se ve de lejos */
    fw_emitter_set_position(brillos_altar, (altar_col + 0.5f) * CASILLA,
                            (altar_fila + 0.5f) * CASILLA - 36);
    fw_emitter_set_area(brillos_altar, 20, 8);
    fw_emitter_set_rate(brillos_altar, 8);
    fw_emitter_set_direction(brillos_altar, -90, 15);
    fw_emitter_set_speed(brillos_altar, 8, 20);
    fw_emitter_set_life(brillos_altar, 0.8f, 1.6f);
    fw_emitter_set_colors(brillos_altar, fw_rgba(150, 200, 255, 255), fw_rgba(80, 120, 255, 0));
}

static void preparar_heroe(void)
{
    heroe = fw_fighter_create(100);
    fw_fighter_set_resource(heroe, FW_RES_POISE, 30, 20, 1);
    fw_fighter_set_stagger(heroe, 0.7f, 1.5f);
    fw_fighter_set_guard(heroe, 140, 0.15f);       /* arco de la guardia y cuanto dano pasa */
}

/* ---- Equipo (lo que se sabe de el) --------------------------------------------------- */

static int objeto_de(int pieza)
{
    return pieza + 1;
}

/* La pieza puesta en una ranura; -1 si no hay */
static int pieza_en(int ranura)
{
    if (fw_inv_count(ranuras[ranura]) == 0)
        return -1;
    return fw_inv_item(ranuras[ranura], 0) - 1;
}

static bool la_tiene(int pieza)
{
    if (fw_inv_contains(mochila, objeto_de(pieza)) || fw_inv_held() == objeto_de(pieza))
        return true;
    if (baul && fw_inv_contains(baul, objeto_de(pieza)))
        return true;
    return fw_inv_contains(ranuras[PIEZAS[pieza].ranura], objeto_de(pieza));
}

/* Lo que le queda a una pieza de su dureza: el oxido y el calor la ablandan */
static float firmeza(int pieza)
{
    float base = fw_matter_property(leyes, PIEZAS[pieza].material, "hardness");
    if (base <= 0)
        return 1;
    return fw_matter_value(leyes, cosa_pieza[pieza], "hardness") / base;
}

static float estado_pieza(int pieza, const char *estado)
{
    return fw_matter_state(leyes, cosa_pieza[pieza], estado);
}

/* Por ciento del dano que paran las piezas puestas (las rotas no cuentan) */
static float proteccion(void)
{
    float total = 0;
    for (int ranura = 0; ranura < ARMA; ranura++) {
        int pieza = pieza_en(ranura);
        if (pieza >= 0 && !fw_item_is_broken(objeto_de(pieza)))
            total += PIEZAS[pieza].proteccion * firmeza(pieza);
    }
    return total;
}

/* El arma oxidada corta menos; mellada, la mitad de lo que perdio el filo */
static float filo(void)
{
    int arma = pieza_en(ARMA);
    if (arma < 0)
        return FILO_PUNOS;
    if (fw_item_is_broken(objeto_de(arma)))
        return FILO_ROTO;
    float forjado = fw_item_prop(objeto_de(arma), "filo", 1);   /* lo que le dejo la forja */
    return PIEZAS[arma].filo * forjado * firmeza(arma) * (1 - 0.5f * estado_pieza(arma, "dull"));
}

/* Lo que cuesta en ecos dejar todo como nuevo (lo puesto y la mochila) */
static int costo_reparar(void)
{
    float falta = 0;
    for (int pieza = 0; pieza < CUANTAS_PIEZAS; pieza++) {
        int objeto = objeto_de(pieza);
        if (!la_tiene(pieza))
            continue;
        falta += fw_item_max_durability(objeto) - fw_item_durability(objeto);
        falta += 40 * (estado_pieza(pieza, "rust") + estado_pieza(pieza, "dull"));
    }
    return (int)ceilf(falta / 4);
}

/* La fuerza segun el nivel, el arma y el atributo (el veneno la baja); la armadura,
 * segun lo puesto */
static void aplicar_equipo(void)
{
    float fuerza = fw_stats_get(atributos, "strength") / fmaxf(1, regla.fuerza);
    fw_fighter_set_attack_multiplier(heroe, (1 + nivel * 0.15f) * filo() * fuerza);
    fw_fighter_set_armor(heroe, proteccion() / 100.0f);
}

/* El aguante segun el nivel */
static void aplicar_nivel(void)
{
    fw_fighter_set_resource(heroe, FW_RES_STAMINA, 100 + nivel * 12.0f, 50, 0.5f);
    aplicar_equipo();
}

static void avisar(const char *texto)
{
    snprintf(aviso, sizeof aviso, "%s", texto);
    aviso_tiempo = 2.5f;
}

/* Las piezas en su hoja: puestas (pegadas al cuerpo) y como icono */
static void cargar_equipo(void)
{
    char ruta[96];
    for (int pieza = 0; pieza < CUANTAS_PIEZAS; pieza++) {
        snprintf(ruta, sizeof ruta, EQUIPO_HOJAS "/%s.json", PIEZAS[pieza].nombre);
        pieza_puesta[pieza] = fw_anim_load_aseprite(ruta);
        pieza_icono[pieza] = fw_anim_copy(pieza_puesta[pieza]);
        fw_anim_set_scale(pieza_icono[pieza], 0.8f * ESCALA_FIGURA);
        fw_anim_set_angle(pieza_icono[pieza], 90);
        fw_anim_play(pieza_icono[pieza], "quieto");
        pieza_atras[pieza] = FW_NONE;
        if (PIEZAS[pieza].profundidad_atras == 0)
            continue;
        snprintf(ruta, sizeof ruta, EQUIPO_HOJAS "/%s_atras.json", PIEZAS[pieza].nombre);
        pieza_atras[pieza] = fw_anim_load_aseprite(ruta);
        FwAnimator icono_atras = fw_anim_copy(pieza_atras[pieza]);
        fw_anim_attach(pieza_icono[pieza], icono_atras, PIEZAS[pieza].profundidad_atras);
    }
}

/* Cinco ranuras de una casilla (cada una acepta lo suyo) y la mochila */
static void preparar_inventarios(void)
{
    fw_inv_set_colors(fw_rgba(28, 24, 30, 230), fw_rgba(70, 60, 64, 255),
                      fw_rgba(90, 160, 90, 120), fw_rgba(170, 60, 60, 120));
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        ranuras[ranura] = fw_inv_create(1, 1);
        fw_inv_set_single(ranuras[ranura], FW_TRUE);
        fw_inv_set_accept(ranuras[ranura], 1u << ranura);
        fw_inv_set_layout(ranuras[ranura], 300, 70.0f + ranura * (LADO_INVENTARIO + 12),
                          LADO_INVENTARIO);
    }
    mochila = fw_inv_create(4, 4);
    fw_inv_set_layout(mochila, 460, 70, LADO_INVENTARIO);
    for (int pieza = 0; pieza < CUANTAS_PIEZAS; pieza++)
        fw_item_set_kind(objeto_de(pieza), PIEZAS[pieza].ranura);
}

/* El herrero (fw_shop: cobra el valor, paga el 40% y compra de todo), el baul de tu
 * casa y las charlas y misiones del pueblo */
static void preparar_pueblo(void)
{
    for (int pieza = 0; pieza < CUANTAS_PIEZAS; pieza++)
        fw_item_set_value(objeto_de(pieza), PIEZAS[pieza].valor);
    herrero = fw_shop_create(6, 5);
    fw_shop_set_rates(herrero, 1.0f, 0.4f);
    fw_inv_set_layout(fw_shop_stock(herrero), 40, 70, LADO_INVENTARIO);
    baul = fw_inv_create(6, 5);
    fw_inv_set_layout(baul, 40, 70, LADO_INVENTARIO);
    dialogos = fw_data_load(DIALOGOS);
    memoria = fw_data_create();
    charla = fw_dialog_create();
    fw_dialog_set_variables(charla, memoria);
    fw_dialog_set_speed(charla, 0);                 /* de una: hablando, el juego esta quieto */
    fw_dialog_set_colors(fw_rgba(14, 10, 12, 235), fw_rgb(200, 180, 150), fw_rgb(230, 200, 120),
                         fw_rgb(240, 150, 90));
    misiones = fw_quests_create(memoria);
    fw_quest_define(misiones, "carcelero", "mision.carcelero", "", 1);
    fw_quest_define(misiones, "lena", "mision.lena", "", CAJAS_LENA);
}

/* Lo que la forja le dejo a una pieza (fw_item_prop, se guarda con el inventario):
 * las grietas le acortan lo que dura y, con el filo, cambian lo que vale */
static void aplicar_forja(int pieza)
{
    int objeto = objeto_de(pieza);
    float sana = fmaxf(0.3f, 1 - 0.1f * fw_item_prop(objeto, "grietas", 0));
    float queda = fw_item_durability(objeto);
    bool nueva = fw_item_max_durability(objeto) <= 1;
    fw_item_set_durability(objeto, PIEZAS[pieza].durabilidad * sana);
    if (!nueva)
        fw_item_set_durability_left(objeto, queda);
    fw_item_set_value(objeto, (int)(PIEZAS[pieza].valor * fw_item_prop(objeto, "filo", 1) * sana));
}

/* Al empezar: lo que trae puesto, todo nuevo */
static void equipo_inicial(void)
{
    fw_inv_return_held();
    fw_inv_clear(mochila);
    for (int ranura = 0; ranura < RANURAS; ranura++)
        fw_inv_clear(ranuras[ranura]);
    for (int pieza = 0; pieza < CUANTAS_PIEZAS; pieza++)
        fw_item_set_durability(objeto_de(pieza), (float)PIEZAS[pieza].durabilidad);
    for (int i = 0; i < LARGO(EQUIPO_INICIAL); i++) {
        int pieza = EQUIPO_INICIAL[i];
        fw_inv_add(ranuras[PIEZAS[pieza].ranura], objeto_de(pieza));
    }
}

/* Gastado se ve mas oscuro; roto, casi negro */
static FwColor color_de_pieza(int pieza)
{
    int objeto = objeto_de(pieza);
    if (fw_item_is_broken(objeto))
        return fw_rgb(70, 55, 50);
    FwColor color = fw_color_lerp(fw_rgb(120, 105, 95), FW_WHITE, fw_item_condition(objeto));
    color = fw_color_lerp(color, fw_rgb(150, 80, 50), estado_pieza(pieza, "rust") * 0.7f);
    color = fw_color_lerp(color, fw_rgb(255, 110, 60), estado_pieza(pieza, "hot") * 0.6f);
    return fw_color_lerp(color, fw_rgb(255, 170, 60), estado_pieza(pieza, "burning"));
}

/* Se arma cada cuadro: el cuerpo y encima (o detras) lo que lleva */
static void vestir_heroe(void)
{
    fw_anim_detach_all(heroe_anim);
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        int pieza = pieza_en(ranura);
        if (pieza < 0)
            continue;
        fw_anim_set_tint(pieza_puesta[pieza], color_de_pieza(pieza));
        fw_anim_attach(heroe_anim, pieza_puesta[pieza], PIEZAS[pieza].profundidad);
        if (pieza_atras[pieza]) {
            fw_anim_set_tint(pieza_atras[pieza], color_de_pieza(pieza));
            fw_anim_attach(heroe_anim, pieza_atras[pieza], PIEZAS[pieza].profundidad_atras);
        }
    }
}

/* Su nombre en el idioma elegido (clave pieza.<nombre>) */
static const char *nombre_pieza(int pieza)
{
    char clave[40];
    snprintf(clave, sizeof clave, "pieza.%s", PIEZAS[pieza].nombre);
    return fw_tr(clave);
}

static void avisar_roto(int pieza)
{
    char texto[80];
    snprintf(texto, sizeof texto, "%s: %s", fw_tr("aviso.roto"),
             nombre_pieza(pieza));
    avisar(texto);
    fw_sound_play(sonido.bloqueo);
    aplicar_equipo();
}

/* Un golpe recibido gasta lo que protege (cada pieza, un poco distinto) */
static void gastar_armadura(float dano)
{
    for (int ranura = 0; ranura < ARMA; ranura++) {
        int pieza = pieza_en(ranura);
        if (pieza < 0)
            continue;
        if (fw_item_wear(objeto_de(pieza), dano * fw_random_float(0.15f, 0.35f)))
            avisar_roto(pieza);
    }
}

static void gastar_arma(float cantidad)
{
    int arma = pieza_en(ARMA);
    if (arma >= 0 && fw_item_wear(objeto_de(arma), cantidad))
        avisar_roto(arma);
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
        fw_wake_set(despiertos, i, e->col, e->fila);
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
    limpiar_heroe();
    frascos = FRASCOS + frascos_extra;
    heroe_col = altar_col + 1.5f;
    heroe_fila = altar_fila + 1.5f;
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
    for (int i = 0; i < cantidad_vecinos; i++)
        fw_anim_free(vecino_anim[i]);
    for (int i = 0; i < cantidad_ropa; i++)
        fw_anim_free(vecino_ropa[i]);
    cantidad_vecinos = 0;
    cantidad_ropa = 0;
    baul_col = -1;
    baul_fila = -1;
    for (int i = 0; i < cantidad_braseros; i++)
        fw_emitter_free(fuegos[i]);
    cantidad_braseros = 0;
    if (brillos_altar)
        fw_emitter_free(brillos_altar);
    brillos_altar = FW_NONE;
    fw_matter_attach(leyes, FW_NONE);
    if (explorado)
        fw_fog_free(explorado);
    explorado = FW_NONE;
    if (mapa)
        fw_grid_free(mapa);
    mapa = FW_NONE;
    cantidad_altas = 0;
    cantidad_hallazgos = 0;
    hay_mancha = false;
    fw_wake_clear(despiertos);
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
                    fw_decal_splat(x + fw_random_float(-10, 10), y + fw_random_float(-10, 10),
                                   fw_random_float(8, 12), fw_rgba(44, 32, 20, 235));
            } else if (fw_grid_is(mapa, col, fila, "x")) {
                fw_decal_splat(x + fw_random_float(-8, 8), y + fw_random_float(-8, 8),
                               fw_random_float(6, 10), fw_rgba(60, 10, 12, 170));
            } else if (fw_grid_is(mapa, col, fila, ".") && fw_random_int(0, 99) < 14) {
                fw_decal_splat(x + fw_random_float(-12, 12), y + fw_random_float(-12, 12),
                               fw_random_float(4, 10), fw_rgba(10, 8, 8, 110));
            }
        }
    }
}

/* El clima de cada nivel: afuera llueve; abajo, una niebla verdosa */

static void poner_clima_pueblo(void)
{
    const Clima *c = &CLIMAS[clima_pueblo];
    fw_weather_set_clouds(c->nubes);
    fw_weather_set_rain(c->lluvia);
    fw_weather_set_rain_intensity(c->fuerza);
    fw_weather_set_snow(c->nieve);
    fw_weather_set_wind(c->viento);
    fw_weather_set_fog(c->niebla, fw_rgb(150, 154, 166));
    fw_weather_set_storm(c->tormenta);
}

static void poner_clima(bool afuera, bool fuerte)
{
    fw_weather_set_snow(0);
    fw_weather_set_clouds(0);
    if (nivel_actual == PUEBLO) {
        poner_clima_pueblo();
    } else if (afuera) {
        fw_weather_set_rain(fuerte ? 1.0f : 0.7f);
        fw_weather_set_rain_intensity(fuerte ? 0.9f : 0.4f);   /* llovizna; el jefe, aguacero */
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

/* Los jefes de un nivel, en el orden del mapa: su numero de jefe (para jefes_caidos) */
static int numero_de_jefe(int enemigo)
{
    int numero = 0;
    for (int i = 0; i < enemigo; i++) {
        if (TIPOS[enemigos[i].tipo].jefe)
            numero++;
    }
    return numero;
}

/* Un jefe muerto queda muerto aunque se vuelva al pueblo y se baje de nuevo */
static void tumbar_jefes_caidos(void)
{
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        if (!TIPOS[e->tipo].jefe || !(jefes_caidos[nivel_actual] >> numero_de_jefe(i) & 1))
            continue;
        fw_fighter_damage(e->luchador, 0, 0, fw_fighter_max_health(e->luchador) * 10, 0, false);
        e->dio_ecos = true;                       /* sus ecos ya se cobraron */
    }
}

/* Lo que tiene el herrero: lo de siempre que el heroe no tenga (y lo que le vendio) */
static void renovar_herrero(void)
{
    for (int i = 0; i < LARGO(HERRERO_VENDE); i++) {
        int pieza = HERRERO_VENDE[i];
        if (!la_tiene(pieza) && !fw_inv_contains(baul, objeto_de(pieza)))
            fw_shop_add(herrero, objeto_de(pieza));
    }
}

static void cargar_nivel(int numero)
{
    liberar_nivel();
    nivel_actual = numero;
    const Nivel *n = &NIVELES[numero];
    preparar_mapa(n);
    enganchar_mapa();
    explorado = fw_fog_create(mapa);
    fw_fog_set_blockers(explorado, OPACO);
    fw_grid_set_color(mapa, "~", fw_rgba(70, 110, 170, 90));   /* en el mapa: agua y barro */
    fw_grid_set_color(mapa, ",", fw_rgba(110, 80, 50, 90));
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
    tumbar_jefes_caidos();
    heroe_col = inicio_col + 0.5f;
    heroe_fila = inicio_fila + 0.5f;
    fw_popup_clear();
    if (numero == PUEBLO)
        renovar_herrero();
    else if (numero > hondo)
        hondo = numero;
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

/* Las misiones, por su estado y lo que llevan */
static const char *MISIONES[] = { "carcelero", "lena" };

static void guardar_misiones(FwData datos)
{
    for (int i = 0; i < LARGO(MISIONES); i++) {
        char clave[48];
        snprintf(clave, sizeof clave, "misiones.%s.estado", MISIONES[i]);
        fw_data_set_number(datos, clave, fw_quest_state(misiones, MISIONES[i]));
        snprintf(clave, sizeof clave, "misiones.%s.lleva", MISIONES[i]);
        fw_data_set_number(datos, clave, fw_quest_progress(misiones, MISIONES[i]));
    }
}

static void cargar_misiones(FwData datos)
{
    static const char *NOMBRE_ESTADO[] = { "", "active", "ready", "done", "failed" };
    for (int i = 0; i < LARGO(MISIONES); i++) {
        char clave[48];
        char destino[48];
        snprintf(clave, sizeof clave, "misiones.%s.estado", MISIONES[i]);
        int estado_mision = (int)fw_data_get_number(datos, clave, 0);
        snprintf(destino, sizeof destino, "quests.%s.state", MISIONES[i]);
        if (estado_mision > 0 && estado_mision < LARGO(NOMBRE_ESTADO))
            fw_data_set_text(memoria, destino, NOMBRE_ESTADO[estado_mision]);
        else
            fw_data_remove(memoria, destino);
        snprintf(clave, sizeof clave, "misiones.%s.lleva", MISIONES[i]);
        snprintf(destino, sizeof destino, "quests.%s.progress", MISIONES[i]);
        fw_data_set_number(memoria, destino, fw_data_get_number(datos, clave, 0));
    }
}

/* Todo lo del pueblo, como al empezar */
static void pueblo_inicial(void)
{
    fe = 0;
    frascos_extra = 0;
    hierro = 0;
    acero = 0;
    brasas = 0;
    acero_negro = 0;
    gemas = 0;
    martillo = 0;
    fuelle = 0;
    cajas_rotas = 0;
    for (int pieza = 0; pieza < CUANTAS_PIEZAS; pieza++)
        fw_item_clear_props(objeto_de(pieza));      /* sin forjar */
    for (int pieza = 0; pieza < CUANTAS_PIEZAS; pieza++)
        fw_item_set_value(objeto_de(pieza), PIEZAS[pieza].valor);
    hondo = 0;
    visitados = 0;
    memset(jefes_caidos, 0, sizeof jefes_caidos);
    fw_inv_clear(baul);
    fw_shop_clear(herrero);
    for (int i = 0; i < LARGO(MISIONES); i++) {
        char clave[48];
        snprintf(clave, sizeof clave, "quests.%s", MISIONES[i]);
        fw_data_remove(memoria, clave);
    }
}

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
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        char clave[24];
        snprintf(clave, sizeof clave, "equipo.r%d", ranura);
        fw_inv_to_data(ranuras[ranura], datos, clave);
    }
    fw_inv_to_data(mochila, datos, "equipo.mochila");
    fw_fog_to_data(explorado, datos, "explorado");
    fw_inv_to_data(baul, datos, "baul");
    fw_shop_to_data(herrero, datos, "herrero");
    fw_data_set_number(datos, "fe", fe);
    fw_data_set_number(datos, "frascos_extra", frascos_extra);
    fw_data_set_number(datos, "forja.hierro", hierro);
    fw_data_set_number(datos, "forja.acero", acero);
    fw_data_set_number(datos, "forja.brasas", brasas);
    fw_data_set_number(datos, "forja.negro", acero_negro);
    fw_data_set_number(datos, "forja.gemas", gemas);
    fw_data_set_number(datos, "forja.martillo", martillo);
    fw_data_set_number(datos, "forja.fuelle", fuelle);
    fw_data_set_number(datos, "forja.cajas", cajas_rotas);
    fw_data_set_number(datos, "hondo", hondo);
    fw_data_set_number(datos, "visitados", visitados | 1u << nivel_actual);
    for (int n = 0; n < MAX_NIVELES; n++) {
        char clave[24];
        snprintf(clave, sizeof clave, "jefes_caidos.n%d", n);
        fw_data_set_number(datos, clave, jefes_caidos[n]);
    }
    guardar_misiones(datos);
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
    equipo_inicial();
    pueblo_inicial();
    fe = (int)fw_data_get_number(datos, "fe", 0);
    frascos_extra = (int)fw_data_get_number(datos, "frascos_extra", 0);
    hierro = (int)fw_data_get_number(datos, "forja.hierro", 0);
    acero = (int)fw_data_get_number(datos, "forja.acero", 0);
    brasas = (int)fw_data_get_number(datos, "forja.brasas", 0);
    acero_negro = (int)fw_data_get_number(datos, "forja.negro", 0);
    gemas = (int)fw_data_get_number(datos, "forja.gemas", 0);
    martillo = (int)fw_data_get_number(datos, "forja.martillo", 0);
    fuelle = (int)fw_data_get_number(datos, "forja.fuelle", 0);
    cajas_rotas = (int)fw_data_get_number(datos, "forja.cajas", 0);
    hondo = (int)fw_data_get_number(datos, "hondo", 0);
    visitados = (uint32_t)fw_data_get_number(datos, "visitados", (1u << (hondo + 1)) - 1);
    for (int n = 0; n < MAX_NIVELES; n++) {
        char clave[24];
        snprintf(clave, sizeof clave, "jefes_caidos.n%d", n);
        jefes_caidos[n] = (uint32_t)fw_data_get_number(datos, clave, 0);
    }
    if (fw_data_has(datos, "baul"))
        fw_inv_from_data(baul, datos, "baul");
    if (fw_data_has(datos, "herrero"))
        fw_shop_from_data(herrero, datos, "herrero");
    cargar_misiones(datos);
    if (fw_data_has(datos, "equipo.mochila")) {     /* las partidas viejas no lo tienen */
        for (int ranura = 0; ranura < RANURAS; ranura++) {
            char clave[24];
            snprintf(clave, sizeof clave, "equipo.r%d", ranura);
            fw_inv_from_data(ranuras[ranura], datos, clave);
        }
        fw_inv_from_data(mochila, datos, "equipo.mochila");
    }
    for (int pieza = 0; pieza < CUANTAS_PIEZAS; pieza++)
        aplicar_forja(pieza);                       /* lo forjado: cuanto dura y vale */
    aplicar_nivel();
    int lugar = (int)fw_data_get_number(datos, "lugar", 0);
    if (!fw_data_has(datos, "equipo.mochila") && lugar == 1)
        lugar = 2;                                /* de antes de las catacumbas: la cripta */
    cargar_nivel(lugar >= 0 && lugar < MAX_NIVELES ? lugar : 0);
    for (int i = 0; i < cantidad_enemigos; i++) {
        char clave[24];
        snprintf(clave, sizeof clave, "jefes.e%d", i);
        Enemigo *e = &enemigos[i];
        if (!fw_data_get_bool(datos, clave, false))
            continue;
        fw_fighter_damage(e->luchador, 0, 0, fw_fighter_max_health(e->luchador) * 10, 0, false);
        e->dio_ecos = true;                       /* sus ecos ya se cobraron */
        jefes_caidos[nivel_actual] |= 1u << numero_de_jefe(i);   /* partidas viejas */
    }
    if (hondo < nivel_actual && nivel_actual != PUEBLO)
        hondo = nivel_actual;
    hay_mancha = fw_data_get_bool(datos, "mancha.hay", false);
    mancha_col = (float)fw_data_get_number(datos, "mancha.col", 0);
    mancha_fila = (float)fw_data_get_number(datos, "mancha.fila", 0);
    mancha_ecos = (int)fw_data_get_number(datos, "mancha.ecos", 0);
    if (fw_data_has(datos, "explorado"))
        fw_fog_from_data(explorado, datos, "explorado");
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
    equipo_inicial();
    pueblo_inicial();
    aplicar_nivel();
    cargar_nivel(PUEBLO);                         /* se empieza en el pueblo, como en Diablo */
    visitados = 1u << PUEBLO;
    estado = JUGANDO;
    hay_partida = true;
    fw_savegame_set_clock(0);
    fw_post_flash(FW_BLACK, 1.5f);                  /* se abre desde lo oscuro */
    avisar(fw_tr(NIVELES[PUEBLO].titulo));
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
    fw_popup_add_ex(mundo_x(col), mundo_y(fila) - ALTO_FIGURA - 12, texto, color, escala / vista);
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
        float x = mundo_x(col) + fw_random_float(-10, 10);
        agregar_mancha_alta(x, f * CASILLA - fw_random_float(6, 26), f * CASILLA);
        return;
    }
    for (int df = -1; df <= 0; df++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (!fw_grid_is(mapa, c + dc, f + df, "b"))
                continue;
            if (fw_distance(col, fila, c + dc + 0.5f, f + df + 0.5f) > 1.3f)
                continue;
            float abajo = (f + df + 1) * CASILLA;
            agregar_mancha_alta((c + dc + 0.5f) * CASILLA + fw_random_float(-6, 6),
                                abajo - fw_random_float(16, ALTO_COLUMNA - 10), abajo);
            return;
        }
    }
}

static void sangrar(float col, float fila, FwColor color, float radio)
{
    float x = mundo_x(col);
    float y = mundo_y(fila);
    fw_senses_noise(x, y, RUIDO_PELEA * CASILLA);
    fw_decal_splat(x + fw_random_float(-6, 6), y + fw_random_float(-4, 4), radio * 2, color);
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
            fw_decal_splat(x + fw_random_float(-4, 4), y, 2, fw_rgba(24, 16, 10, 220));
            sonar(sonido.paso_barro, col, fila);
        } else {
            sonar(sonido.paso_piedra, col, fila);
        }
        fw_senses_noise(x, y, ruido * CASILLA);         /* los enemigos tambien lo oyen */
    }
    hasta_la_gota -= dt;
    if (herido && hasta_la_gota <= 0) {
        hasta_la_gota = 0.35f;
        fw_decal_splat(x + fw_random_float(-6, 6), y + fw_random_float(-2, 2), 2,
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
        float pies_x = mundo_x(e->col);
        float pies_y = mundo_y(e->fila);
        if (fabsf(mouse_x - pies_x) < ANCHO_FIGURA / 2.0f + 6 && mouse_y < pies_y + 8 &&
            mouse_y > pies_y - ALTO_FIGURA)
            return i;
    }
    return -1;
}

/* ---- Heroe ------------------------------------------------------------------------ */

static void atacar(int movimiento, float hacia_col, float hacia_fila)
{
    if (!fw_fighter_is_free(heroe))
        return;
    fw_fighter_set_facing(heroe, fw_angle_to(heroe_col, heroe_fila, hacia_col, hacia_fila));
    if (!fw_fighter_start(heroe, movimiento))
        return;
    sonar(sonido.tajo, heroe_col, heroe_fila);
}

static void tomar_frasco(void)
{
    if (frascos == 0 || !fw_fighter_is_free(heroe))
        return;
    frascos--;
    fw_fighter_heal(heroe, CURA_FRASCO);
    fw_matter_hit(leyes, heroe_cuerpo, "bandage", 1);          /* para la sangre... */
    fw_matter_hit(leyes, heroe_cuerpo, "antidote", 0.3f);      /* ...y algo el veneno */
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

/* Desde cualquier altar se vuelve al pueblo */
static void volver_al_pueblo(void)
{
    if (!cerca_del_altar() || nivel_actual == PUEBLO)
        return;
    ir_a(PUEBLO);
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

/* En el altar (o con el herrero) se deja todo como nuevo, por ecos */
static void dejar_como_nuevo(void)
{
    int costo = costo_reparar();
    if (costo == 0)
        return;
    if (ecos < costo) {
        avisar(fw_tr("aviso.sin_ecos"));
        return;
    }
    ecos -= costo;
    for (int pieza = 0; pieza < CUANTAS_PIEZAS; pieza++) {
        if (!la_tiene(pieza))
            continue;
        fw_item_repair(objeto_de(pieza), 0);
        fw_matter_set_state(leyes, cosa_pieza[pieza], "rust", 0);     /* limpio y afilado */
        fw_matter_set_state(leyes, cosa_pieza[pieza], "dull", 0);
    }
    aplicar_equipo();
    fw_sound_play(sonido.altar);
    avisar(fw_tr("aviso.reparado"));
}

static void reparar(void)
{
    if (cerca_del_altar())
        dejar_como_nuevo();
}

/* Pasar por encima de una pieza tirada la guarda en la mochila */
static void revisar_hallazgos(void)
{
    for (int i = 0; i < cantidad_hallazgos; i++) {
        int pieza = hallazgos_pieza[i];
        float col = hallazgos_col[i] + 0.5f;
        float fila = hallazgos_fila[i] + 0.5f;
        if (la_tiene(pieza) || fw_distance(heroe_col, heroe_fila, col, fila) > 0.7f)
            continue;
        fw_shop_remove(herrero, objeto_de(pieza));   /* lo tenia el herrero: ya no */
        if (!fw_inv_add(mochila, objeto_de(pieza))) {
            avisar(fw_tr("aviso.mochila_llena"));
            continue;
        }
        char texto[80];
        snprintf(texto, sizeof texto, "%s: %s", fw_tr("aviso.encontraste"), nombre_pieza(pieza));
        avisar(texto);
        fw_sound_play(sonido.frasco);
    }
}

/* ---- El pueblo: charlas, tienda y baul ------------------------------------------- */

static void abrir_equipo(void);

/* El vecino a mano (-1 si no hay ninguno) */
static int vecino_cerca(void)
{
    for (int i = 0; i < cantidad_vecinos; i++) {
        if (fw_distance(heroe_col, heroe_fila, vecino_col[i], vecino_fila[i]) < ALCANCE_CHARLA)
            return i;
    }
    return -1;
}

static bool cerca_del_baul(void)
{
    return baul_col >= 0 &&
           fw_distance(heroe_col, heroe_fila, baul_col + 0.5f, baul_fila + 0.5f) < ALCANCE_CHARLA;
}

static int costo_ofrenda(void) { return COSTO_OFRENDA * (fe + 1); }

/* El metal que hace falta para forjar el arma puesta (NULL si no hay arma o metal) */
static int *metal_para_forjar(void)
{
    int arma = pieza_en(ARMA);
    if (arma < 0)
        return NULL;
    if (acero_negro > 0)
        return &acero_negro;                               /* lo mejor, para cualquier arma */
    int *metal = strcmp(PIEZAS[arma].material, "steel") == 0 ? &acero : &hierro;
    return *metal > 0 ? metal : NULL;
}

/* Al yunque: se paga, se gasta el metal y empieza el martillado */
static void empezar_forja(void)
{
    int *metal = metal_para_forjar();
    if (!metal || ecos < COSTO_FORJA)
        return;
    ecos -= COSTO_FORJA;
    forja_negro = metal == &acero_negro;
    (*metal)--;
    forja_arma = pieza_en(ARMA);
    forja_calor = 0;
    forja_golpes = 0;
    snprintf(forja_aviso, sizeof forja_aviso, "%s", fw_tr("forja.empieza"));
    fw_dialog_end(charla);
    estado = FORJA;
    fw_set_time_scale(0);
}
static int precio_frasco(void) { return PRECIO_FRASCO * (frascos_extra + 1); }

/* Lo que las charlas pueden preguntar: {ecos}, "if": "ecos >= costo_ofrenda" */
static void contar_a_las_charlas(void)
{
    fw_data_set_number(memoria, "ecos", ecos);
    fw_data_set_number(memoria, "fe", fe);
    fw_data_set_number(memoria, "costo_ofrenda", costo_ofrenda());
    fw_data_set_number(memoria, "costo_reparar", costo_reparar());
    fw_data_set_number(memoria, "precio_frasco", precio_frasco());
    fw_data_set_number(memoria, "frascos_extra", frascos_extra);
    fw_data_set_number(memoria, "frascos_max", FRASCOS_EXTRA);
    fw_data_set_number(memoria, "costo_forja", COSTO_FORJA);
    fw_data_set_number(memoria, "precio_hierro", PRECIO_HIERRO);
    fw_data_set_number(memoria, "hierro", hierro);
    fw_data_set_number(memoria, "acero", acero);
    bool confia = fw_quest_state(misiones, "carcelero") == FW_QUEST_DONE;   /* te vio capaz */
    fw_data_set_bool(memoria, "confia", confia);
    fw_data_set_bool(memoria, "puede_forjar",
                     confia && metal_para_forjar() != NULL && ecos >= COSTO_FORJA);
    fw_data_set_number(memoria, "costo_fuelle", 200 * (fuelle + 1));
    fw_data_set_bool(memoria, "puede_fuelle",
                     confia && fuelle < 2 && ecos >= 200 * (fuelle + 1) && acero >= 2);
    fw_data_set_bool(memoria, "fuelle_roto", fuelle < 2);
    fw_data_set_bool(memoria, "tiene_arma", pieza_en(ARMA) >= 0);
}

/* E en el pueblo: hablar con quien este cerca o abrir el baul. Falso si no habia nada */
static bool usar_pueblo(void)
{
    if (cerca_del_baul()) {
        con_baul = true;
        abrir_equipo();
        return true;
    }
    int vecino = vecino_cerca();
    if (vecino < 0)
        return false;
    contar_a_las_charlas();
    fw_dialog_load(charla, dialogos, fw_lang_current());   /* en el idioma de ahora */
    if (!fw_dialog_start(charla, VECINOS[vecino_tipo[vecino]].nombre))
        return false;
    estado = HABLANDO;
    fw_set_time_scale(0);
    return true;
}

static void abrir_tienda(void)
{
    fw_shop_set_discount(herrero, fminf(0.3f, fe * DESCUENTO_FE));   /* la fe abarata */
    estado = TIENDA;
    fw_set_time_scale(0);
}

/* Lo que una charla pide que haga el juego ("do": "emit tienda") */
static void hacer(const char *evento)
{
    if (strcmp(evento, "tienda") == 0) {
        fw_dialog_end(charla);
        abrir_tienda();
    } else if (strcmp(evento, "forja") == 0) {
        empezar_forja();
    } else if (strcmp(evento, "fuelle") == 0 && fuelle < 2 && acero >= 2 &&
               ecos >= 200 * (fuelle + 1)) {
        ecos -= 200 * (fuelle + 1);
        acero -= 2;
        fuelle++;
        fw_sound_play(sonido.bloqueo);
    } else if (strcmp(evento, "hierro") == 0 && ecos >= PRECIO_HIERRO) {
        ecos -= PRECIO_HIERRO;
        hierro++;
        fw_sound_play(sonido.bloqueo);
    } else if (strcmp(evento, "reparar") == 0) {
        dejar_como_nuevo();
    } else if (strcmp(evento, "ofrenda") == 0 && ecos >= costo_ofrenda()) {
        ecos -= costo_ofrenda();
        fe++;
        fw_sound_play(sonido.altar);
        fw_post_flash(fw_rgba(200, 200, 255, 60), 0.5f);
    } else if (strcmp(evento, "bendicion") == 0) {
        limpiar_heroe();
        fw_fighter_heal(heroe, fw_fighter_max_health(heroe));
        fw_sound_play(sonido.altar);
        fw_post_flash(fw_rgba(200, 200, 255, 80), 0.6f);
    } else if (strcmp(evento, "frasco") == 0 && ecos >= precio_frasco() &&
               frascos_extra < FRASCOS_EXTRA) {
        ecos -= precio_frasco();
        frascos_extra++;
        frascos = FRASCOS + frascos_extra;
        fw_sound_play(sonido.frasco);
    } else if (strcmp(evento, "premio_carcelero") == 0) {
        ecos += PREMIO_CARCELERO;
        avisar(fw_tr_count("aviso.premio", PREMIO_CARCELERO));
    } else if (strcmp(evento, "premio_lena") == 0) {
        ecos += PREMIO_LENA;
        fe++;
        avisar(fw_tr_count("aviso.premio", PREMIO_LENA));
    }
    contar_a_las_charlas();                       /* lo que cambio, ya en la charla */
}

/* Mientras se habla, el juego queda quieto */
static void hablar(void)
{
    fw_dialog_update(charla);
    const char *evento = fw_dialog_next_event(charla);
    while (evento[0]) {
        hacer(evento);
        evento = fw_dialog_next_event(charla);
    }
    bool carcelero_muerto = jefes_caidos[0] & 1;      /* si lo mato antes de que se lo pidan */
    if (carcelero_muerto && fw_quest_state(misiones, "carcelero") == FW_QUEST_ACTIVE)
        fw_quest_advance(misiones, "carcelero", 1);
    if (estado == HABLANDO && !fw_dialog_is_active(charla)) {
        estado = JUGANDO;
        fw_set_time_scale(1);
    }
}

/* Comprar (click en lo del herrero) o vender (click en la mochila) */
static void comerciar(void)
{
    if (fw_action_pressed("pausa") || fw_action_pressed("altar")) {
        estado = JUGANDO;
        fw_set_time_scale(1);
        return;
    }
    if (!fw_was_mouse_pressed(FW_MOUSE_LEFT))
        return;
    int suyo = fw_inv_hovered_item(fw_shop_stock(herrero));
    int mio = fw_inv_hovered_item(mochila);
    if (suyo) {
        int queda = fw_shop_buy(herrero, suyo, mochila, ecos);
        if (queda < 0) {
            avisar(fw_tr(ecos < fw_shop_price(herrero, suyo) ? "aviso.sin_ecos" :
                                                               "aviso.mochila_llena"));
        } else {
            ecos = queda;
            fw_sound_play(sonido.frasco);
        }
    }
    if (mio) {
        int ahora = fw_shop_sell(herrero, mio, mochila, ecos);
        if (ahora >= 0) {
            ecos = ahora;
            fw_sound_play(sonido.frasco);
        }
    }
}

/* ---- Leyes naturales ---------------------------------------------------------------
 * El heroe, cada pieza y las cajas, puertas, rejas y charcos del mapa son cosas de
 * fw_matter: tienen material y estados. Las leyes de base son del motor; las de la
 * cripta y los numeros para balancear, de assets/reglas.json ("juego"). */

static float numero_de_regla(FwData datos, const char *clave, float si_no)
{
    char ruta[64];
    snprintf(ruta, sizeof ruta, "juego.%s", clave);
    return datos ? (float)fw_data_get_number(datos, ruta, si_no) : si_no;
}

/* Al empezar y cada vez que se guarda reglas.json */
static void cargar_reglas(void)
{
    fw_matter_clear(leyes);
    fw_matter_add_nature(leyes);
    FwData datos = fw_data_load(REGLAS);
    if (datos)
        fw_matter_load(leyes, datos, "");
    fw_matter_add_transform(leyes, "wood", "broken", 1, ".");     /* roto o quemado: piso */
    fw_matter_add_transform(leyes, "oak", "broken", 1, ".");
    fw_matter_add_transform(leyes, "bars", "broken", 1, ".");
    fw_matter_add_transform(leyes, "wood", "charred", 0.9f, ".");
    fw_matter_add_transform(leyes, "oak", "charred", 0.9f, ".");
    regla.fuerza = numero_de_regla(datos, "fuerza", 10);
    regla.destreza = numero_de_regla(datos, "destreza", 10);
    regla.dano_fuego = numero_de_regla(datos, "dano_fuego", 10);
    regla.dano_calor = numero_de_regla(datos, "dano_calor", 6);
    regla.dano_veneno = numero_de_regla(datos, "dano_veneno", 3);
    regla.dano_sangrado = numero_de_regla(datos, "dano_sangrado", 4);
    regla.dano_rayo = numero_de_regla(datos, "dano_rayo", 12);
    regla.rayo_busca_metal = numero_de_regla(datos, "rayo_busca_metal", 0.08f);
    regla.rayo_al_cuerpo = numero_de_regla(datos, "rayo_al_cuerpo", 0.5f);
    regla.agua_electrizada = numero_de_regla(datos, "agua_electrizada", 0.4f);
    regla.veneno_peste = numero_de_regla(datos, "veneno_peste", 0.5f);
    regla.sangrado_por_dano = numero_de_regla(datos, "sangrado_por_dano", 0.01f);
    regla.calor_brasero = numero_de_regla(datos, "calor_brasero", 0.1f);
    regla.peso_frena = numero_de_regla(datos, "peso_frena", 0.008f);
    fw_stats_set_base(atributos, "strength", regla.fuerza);
    fw_stats_set_base(atributos, "dexterity", regla.destreza);
    fw_stats_set_base(atributos, "speed", 1);
    if (datos)
        fw_data_free(datos);
}

static void preparar_leyes(void)
{
    leyes = fw_matter_create();
    atributos = fw_stats_create();
    azar_rayo = fw_rng_create(SEMILLA_CATACUMBAS);
    cargar_reglas();
    fw_matter_set_cell(leyes, "~", "water");
    fw_matter_set_cell(leyes, "c", "wood");
    fw_matter_set_cell(leyes, "d", "oak");
    fw_matter_set_cell(leyes, "r", "bars");
    heroe_cuerpo = fw_matter_thing(leyes, "hero");
    for (int pieza = 0; pieza < CUANTAS_PIEZAS; pieza++)
        cosa_pieza[pieza] = fw_matter_thing(leyes, PIEZAS[pieza].material);
    fw_watch_file(REGLAS);
}

/* El mapa nuevo: cada caja, puerta, reja y charco es una cosa; las rejas, algo oxidadas */
static void enganchar_mapa(void)
{
    fw_matter_attach(leyes, mapa);
    for (int fila = 0; fila < fw_grid_rows(mapa); fila++) {
        for (int col = 0; col < fw_grid_cols(mapa); col++) {
            if (fw_grid_is(mapa, col, fila, "r"))
                fw_matter_set_state(leyes, fw_matter_cell(leyes, col, fila), "rust", 0.3f);
        }
    }
}

/* El altar (o volver a levantarse) deja todo limpio */
static void limpiar(int cosa)
{
    for (int i = 0; i < LARGO(MALES); i++)
        fw_matter_set_state(leyes, cosa, MALES[i], 0);
}

static void limpiar_heroe(void)
{
    limpiar(heroe_cuerpo);
    for (int pieza = 0; pieza < CUANTAS_PIEZAS; pieza++)
        limpiar(cosa_pieza[pieza]);
}

/* Lo que toca al heroe toca tambien lo que lleva puesto: exponer dura un cuadro... */
static void exponer_puesto(const char *causa, float intensidad)
{
    fw_matter_expose(leyes, heroe_cuerpo, causa, intensidad);
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        int pieza = pieza_en(ranura);
        if (pieza >= 0)
            fw_matter_expose(leyes, cosa_pieza[pieza], causa, intensidad);
    }
}

/* ...y golpear es de una vez (rodar por el piso, un chapuzon, un rayo) */
static void golpe_puesto(const char *causa, float intensidad)
{
    fw_matter_hit(leyes, heroe_cuerpo, causa, intensidad);
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        int pieza = pieza_en(ranura);
        if (pieza >= 0)
            fw_matter_hit(leyes, cosa_pieza[pieza], causa, intensidad);
    }
}

/* Lo que pesa lo puesto, en kilos: la tela mojada pesa mas (la densidad sube) */
static float peso_puesto(void)
{
    float kilos = 0;
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        int pieza = pieza_en(ranura);
        if (pieza < 0)
            continue;
        float base = fw_matter_property(leyes, PIEZAS[pieza].material, "density");
        float ahora = fw_matter_value(leyes, cosa_pieza[pieza], "density");
        kilos += PIEZAS[pieza].peso / 10.0f * (base > 0 ? ahora / base : 1);
    }
    return kilos;
}

/* El agua y el barro frenan, y con armadura pesada mas */
static float freno_heroe(void)
{
    int col = (int)floorf(heroe_col);
    int fila = (int)floorf(heroe_fila);
    if (fw_grid_is(mapa, col, fila, "~"))
        return fmaxf(0.3f, FRENO_AGUA - peso_puesto() * regla.peso_frena);
    if (fw_grid_is(mapa, col, fila, ","))
        return fmaxf(0.3f, FRENO_BARRO - peso_puesto() * regla.peso_frena * 0.5f);
    return 1;
}

static bool esta(const char *estado, float nivel_minimo)
{
    return fw_matter_state(leyes, heroe_cuerpo, estado) >= nivel_minimo;
}

/* Lo de alrededor: el charco, el barro, la lluvia, el calor de los braseros, lo que
 * arde al lado y el agua electrizada por un rayo */
static void exponer_heroe(void)
{
    int col = (int)floorf(heroe_col);
    int fila = (int)floorf(heroe_fila);
    if (fw_grid_is(mapa, col, fila, "~")) {
        exponer_puesto("water", 1);
        float electrizada = fw_matter_state(leyes, fw_matter_cell(leyes, col, fila), "shocked");
        if (electrizada > 0.05f)                    /* un rayo cayo en este charco */
            exponer_puesto("lightning", electrizada * regla.agua_electrizada);
    }
    if (fw_grid_is(mapa, col, fila, ","))
        exponer_puesto("mud", 1);
    if (NIVELES[nivel_actual].afuera) {
        float lluvia = fw_weather_rain_level() * (0.4f + 0.6f * fw_weather_rain_intensity_level());
        fw_matter_expose_all(leyes, "rain", lluvia);
        float nieve = fw_weather_snow_level();
        if (nieve > 0.01f) {                              /* la nieve enfria y moja un poco */
            exponer_puesto("cold", nieve * 0.5f);
            fw_matter_expose_all(leyes, "rain", nieve * 0.1f);
        }
    }
    for (int i = 0; i < cantidad_braseros; i++) {
        float lejos = fw_distance(heroe_col, heroe_fila, braseros_col[i] + 0.5f,
                                  braseros_fila[i] + 0.5f);
        if (lejos < 1.8f) {
            exponer_puesto("fire", regla.calor_brasero);
            exponer_puesto("warmth", 1);
        }
    }
    static const int VECINA[5][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    for (int i = 0; i < 5; i++) {
        int cosa = fw_matter_cell(leyes, col + VECINA[i][0], fila + VECINA[i][1]);
        float arde = cosa ? fw_matter_state(leyes, cosa, "burning") : 0;
        if (arde > 0.1f)
            exponer_puesto("fire", arde * 0.5f);
    }
    for (int ranura = 0; ranura < RANURAS; ranura++) {   /* lo que arde quema al que lo lleva */
        int pieza = pieza_en(ranura);
        if (pieza >= 0 && estado_pieza(pieza, "burning") > 0)
            fw_matter_expose(leyes, heroe_cuerpo, "fire", estado_pieza(pieza, "burning"));
    }
}

/* Quemarse, envenenarse o sangrar no es un golpe: no lo para la guardia ni la armadura */
static void sufrir(float dt)
{
    float dano = fw_matter_state(leyes, heroe_cuerpo, "burning") * regla.dano_fuego +
                 fw_matter_state(leyes, heroe_cuerpo, "poisoned") * regla.dano_veneno +
                 fw_matter_state(leyes, heroe_cuerpo, "bleeding") * regla.dano_sangrado;
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        int pieza = pieza_en(ranura);
        if (pieza < 0)
            continue;
        float calor = estado_pieza(pieza, "hot");             /* el acero caliente quema */
        if (calor > 0.3f)
            dano += (calor - 0.3f) * regla.dano_calor;
        dano += estado_pieza(pieza, "burning") * regla.dano_fuego * 0.5f;
    }
    if (dano > 0 && !fw_fighter_is_dead(heroe))
        fw_fighter_heal(heroe, -dano * dt);
}

static void avisar_pieza(const char *clave, int pieza)
{
    char texto[80];
    snprintf(texto, sizeof texto, "%s: %s", nombre_pieza(pieza), fw_tr(clave));
    avisar(texto);
}

/* Lo que acaba de pasar, en palabras */
static void contar_estados(void)
{
    if (fw_matter_rose(leyes, heroe_cuerpo, "burning", 0.3f))
        avisar(fw_tr("estado.ardes"));
    if (fw_matter_fell(leyes, heroe_cuerpo, "burning", 0.3f))
        avisar(fw_tr("estado.apagado"));
    if (fw_matter_rose(leyes, heroe_cuerpo, "poisoned", 0.3f))
        avisar(fw_tr("estado.envenenado"));
    if (fw_matter_rose(leyes, heroe_cuerpo, "bleeding", 0.3f))
        avisar(fw_tr("estado.sangras"));
    if (fw_matter_rose(leyes, heroe_cuerpo, "stunned", 0.3f))
        avisar(fw_tr("estado.aturdido"));
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        int pieza = pieza_en(ranura);
        if (pieza < 0)
            continue;
        if (fw_matter_rose(leyes, cosa_pieza[pieza], "burning", 0.3f))
            avisar_pieza("estado.arde", pieza);
        if (fw_matter_rose(leyes, cosa_pieza[pieza], "hot", 0.5f))
            avisar_pieza("estado.quema", pieza);
        if (fw_matter_rose(leyes, cosa_pieza[pieza], "rust", 0.25f))
            avisar_pieza("estado.oxido", pieza);
    }
}

/* El rayo cae donde quiere, pero el metal lo llama: con mas hierro encima (y mojado,
 * que conduce el doble) es mas facil que te busque a vos. Si cae en un charco, el
 * agua lo lleva: el que esta parado en ese charco tambien lo siente. */
static void caer_rayo(void)
{
    float metal = 0;
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        int pieza = pieza_en(ranura);
        if (pieza >= 0)
            metal = fmaxf(metal, fw_matter_value(leyes, cosa_pieza[pieza], "conduct"));
    }
    if (fw_rng_float(azar_rayo, 0, 1) < fminf(1, metal) * regla.rayo_busca_metal) {
        for (int ranura = 0; ranura < RANURAS; ranura++) {
            int pieza = pieza_en(ranura);
            if (pieza >= 0)
                fw_matter_hit(leyes, cosa_pieza[pieza], "lightning", 1);
        }
        fw_matter_hit(leyes, heroe_cuerpo, "lightning", metal * regla.rayo_al_cuerpo);
        fw_fighter_heal(heroe, -regla.dano_rayo * fminf(1, metal));
        fw_post_flash(fw_rgba(220, 230, 255, 170), 0.4f);
        fw_decal_splat(mundo_x(heroe_col), mundo_y(heroe_fila), 14, fw_rgba(10, 8, 8, 200));
        avisar(fw_tr("estado.rayo"));
        return;
    }
    int col = (int)floorf(heroe_col) + fw_rng_int(azar_rayo, -8, 8);
    int fila = (int)floorf(heroe_fila) + fw_rng_int(azar_rayo, -5, 5);
    if (!fw_grid_is(mapa, col, fila, CAMINABLE ROMPIBLES))
        return;
    if (fw_grid_is(mapa, col, fila, "~"))
        fw_matter_hit_connected(leyes, col, fila, "lightning", 1, "water", 0.5f, 0.85f);
    int cosa = fw_matter_cell(leyes, col, fila);
    if (cosa)
        fw_matter_hit(leyes, cosa, "lightning", 1);
    fw_decal_splat(mundo_x(col + 0.5f), mundo_y(fila + 0.5f), 10, fw_rgba(10, 8, 8, 200));
}

static const char *nombre_rompible(int col, int fila)
{
    if (fw_grid_is(mapa, col, fila, "d"))
        return fw_tr("mapa.puerta");
    if (fw_grid_is(mapa, col, fila, "r"))
        return fw_tr("mapa.reja");
    return fw_tr("mapa.caja");
}

/* La caja, puerta o reja mas cerca dentro del arco del golpe (como con los enemigos) */
static bool rompible_al_frente(int *col, int *fila)
{
    float frente = fw_fighter_facing(heroe);
    float mejor = ALCANCE_HEROE + 0.5f;
    bool hay = false;
    for (int f = (int)floorf(heroe_fila) - 1; f <= (int)floorf(heroe_fila) + 1; f++) {
        for (int c = (int)floorf(heroe_col) - 1; c <= (int)floorf(heroe_col) + 1; c++) {
            if (!fw_grid_is(mapa, c, f, ROMPIBLES))
                continue;
            float lejos = fw_distance(heroe_col, heroe_fila, c + 0.5f, f + 0.5f);
            float hacia = fw_angle_to(heroe_col, heroe_fila, c + 0.5f, f + 0.5f);
            if (lejos < mejor && fabsf(fw_angle_difference(frente, hacia)) <= FRENTE) {
                mejor = lejos;
                *col = c;
                *fila = f;
                hay = true;
            }
        }
    }
    return hay;
}

/* El golpe del heroe tambien pega en lo que tiene adelante. Lo que rompe sale de los
 * materiales (fw_matter_strike): la maza quiebra el hierro, el filo corta la madera y se
 * mella contra el hierro, el puno sangra. La fuerza es la del heroe por el peso del arma;
 * con filo cuenta tambien la destreza. */
static void golpear_mapa(void)
{
    int movimiento = fw_fighter_move(heroe);
    bool pega = fw_fighter_phase(heroe) == FW_PHASE_ACTIVE &&
                (movimiento == TAJO || movimiento == FUERTE);
    if (!pega) {
        golpe_al_mapa = false;
        return;
    }
    int col, fila;
    if (golpe_al_mapa || !rompible_al_frente(&col, &fila))
        return;
    golpe_al_mapa = true;
    int blanco = fw_matter_cell(leyes, col, fila);
    int arma = pieza_en(ARMA);
    int con = arma >= 0 ? cosa_pieza[arma] : heroe_cuerpo;
    int tipo = arma >= 0 ? PIEZAS[arma].golpe : FW_STRIKE_BLUNT;
    float fuerza = fw_stats_get(atributos, "strength");
    if (tipo != FW_STRIKE_BLUNT)
        fuerza = (fuerza + fw_stats_get(atributos, "dexterity")) / 2;
    float kilos = arma >= 0 ? PIEZAS[arma].peso / 10.0f : 1;
    if (movimiento == FUERTE)
        kilos *= 1.5f;
    float mellado = fw_matter_state(leyes, con, "dull");
    float sangre = fw_matter_state(leyes, heroe_cuerpo, "bleeding");
    const char *nombre = nombre_rompible(col, fila);
    float rompio = fw_matter_strike(leyes, blanco, con, fuerza * kilos / 10, tipo);
    sonar(sonido.bloqueo, col + 0.5f, fila + 0.5f);
    fw_camera_shake(0.6f, 0.15f);
    if (arma >= 0)
        gastar_arma(GASTO_TAJO);
    char texto[80];
    if (fw_matter_state(leyes, blanco, "broken") >= 1) {
        snprintf(texto, sizeof texto, "%s: %s", fw_tr("aviso.rompiste"), nombre);
        avisar(texto);
        if (fw_grid_is(mapa, col, fila, "c")) {
            fw_quest_advance(misiones, "lena", 1);   /* leña para el viejo */
            cajas_rotas++;
            if (cajas_rotas % CAJAS_POR_GEMA == 0) {
                gemas++;                             /* entre las astillas, algo brilla */
                mostrar(col + 0.5f, fila, fw_tr("forja.gema"), fw_rgb(230, 120, 160), 1);
            }
        }
        if (fw_grid_is(mapa, col, fila, "r"))
            hierro++;                                /* una reja rota es hierro */
        for (int i = 0; i < 5; i++)
            fw_decal_splat(mundo_x(col + 0.5f) + fw_random_float(-12, 12),
                           mundo_y(fila + 0.5f) + fw_random_float(-10, 10),
                           fw_random_float(3, 6), fw_rgba(60, 46, 34, 230));
    } else if (arma < 0 && fw_matter_state(leyes, heroe_cuerpo, "bleeding") > sangre) {
        avisar(fw_tr("aviso.mano"));
    } else if (fw_matter_state(leyes, con, "dull") > mellado + 0.02f) {
        avisar_pieza("aviso.mella", arma);
    } else if (rompio < 0.02f) {
        avisar(fw_tr("aviso.casi_nada"));
    }
}

/* Cada cuadro: lo de alrededor, el tiempo, lo que duele y lo que cambia en el heroe */
static void actualizar_leyes(float dt)
{
    if (fw_watch_changed(REGLAS)) {
        cargar_reglas();
        avisar(fw_tr("aviso.reglas"));
    }
    if (estado == JUGANDO)
        exponer_heroe();
    if (NIVELES[nivel_actual].afuera && fw_weather_lightning_started() && estado == JUGANDO)
        caer_rayo();
    fw_matter_update(leyes, dt);
    if (estado == JUGANDO) {
        contar_estados();
        sufrir(dt);
    }
    fw_matter_apply_stats(leyes, heroe_cuerpo, atributos);
    aplicar_equipo();
    golpear_mapa();
}

/* Los controles son acciones: el juego pregunta por "guardia", no por el boton */
static void preparar_acciones(void)
{
    fw_action_bind_key("arriba", FW_KEY_W);
    fw_action_bind_key("abajo", FW_KEY_S);
    fw_action_bind_key("izquierda", FW_KEY_A);
    fw_action_bind_key("derecha", FW_KEY_D);
    fw_action_bind_pad("arriba", FW_PAD_DPAD_UP);
    fw_action_bind_pad("abajo", FW_PAD_DPAD_DOWN);
    fw_action_bind_pad("izquierda", FW_PAD_DPAD_LEFT);
    fw_action_bind_pad("derecha", FW_PAD_DPAD_RIGHT);
    fw_action_bind_mouse("atacar", FW_MOUSE_LEFT);   /* tocar: tajo; mantener: golpe cargado */
    fw_action_bind_mouse("guardia", FW_MOUSE_RIGHT);
    fw_action_bind_mouse("desviar", FW_MOUSE_MIDDLE);
    fw_action_bind_key("desviar", FW_KEY_Q);
    fw_action_bind_key("rodar", FW_KEY_SPACE);
    fw_action_bind_key("fuerte", FW_KEY_R);
    fw_action_bind_mouse("frasco", FW_MOUSE_X1);
    fw_action_bind_key("frasco", FW_KEY_1);
    fw_action_bind_key("altar", FW_KEY_E);
    fw_action_bind_key("subir", FW_KEY_U);
    fw_action_bind_key("pueblo", FW_KEY_T);
    fw_action_bind_key("ficha", FW_KEY_C);
    fw_action_bind_key("reparar", FW_KEY_F);
    fw_action_bind_key("equipo", FW_KEY_I);
    fw_action_bind_key("mapa", FW_KEY_TAB);
    fw_action_bind_key("vista", FW_KEY_Z);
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

/* Hacia donde pide caminar (WASD o lo que se haya elegido): -1..1 en cada eje */
static float pide_col(void)
{
    return fw_action_axis("izquierda", "derecha");
}

static float pide_fila(void)
{
    return fw_action_axis("arriba", "abajo");
}

/* Rueda hacia donde camina; si esta quieto, hacia el mouse */
static void rodar(float mouse_col, float mouse_fila)
{
    float hacia = fw_angle_to(heroe_col, heroe_fila, mouse_col, mouse_fila);
    if (pide_col() != 0 || pide_fila() != 0)
        hacia = fw_angle_to(0, 0, pide_col(), pide_fila());
    if (fw_stats_get(atributos, "speed") < 0.2f || !fw_fighter_start(heroe, RODAR))
        return;
    fw_sound_play(sonido.rodar);
    golpe_puesto("ground", 1);                     /* rodar por el piso apaga y descarga */
    rodar_col = fw_dir_x(hacia);
    rodar_fila = fw_dir_y(hacia);
    fw_fighter_set_facing(heroe, hacia);
}

/* Moverse y pelear van separados: se camina con el teclado y todo golpe va
 * hacia el mouse. Tocar atacar es un tajo; mantenerlo, un golpe cargado. */
static void entrada_heroe(void)
{
    float mouse_col = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y()) / CASILLA;
    float mouse_fila = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y()) / CASILLA;
    if (esta("stunned", 0.3f)) {                   /* el rayo lo dejo duro */
        fw_fighter_set_blocking(heroe, false);
        return;
    }
    if (fw_action_held("atacar", TOQUE))
        atacar(FUERTE, mouse_col, mouse_fila);
    if (fw_action_tapped("atacar", TOQUE))
        atacar(TAJO, mouse_col, mouse_fila);
    if (fw_action_pressed("fuerte"))
        atacar(FUERTE, mouse_col, mouse_fila);
    if (fw_action_pressed("desviar") && fw_fighter_is_free(heroe)) {
        fw_fighter_set_facing(heroe, fw_angle_to(heroe_col, heroe_fila, mouse_col, mouse_fila));
        fw_fighter_start(heroe, DESVIAR);
    }
    if (fw_action_pressed("rodar"))
        rodar(mouse_col, mouse_fila);
    if (fw_action_pressed("frasco")) tomar_frasco();
    if (fw_action_pressed("altar") && !usar_pueblo()) usar_altar();
    if (fw_action_pressed("pueblo")) volver_al_pueblo();
    if (fw_action_pressed("subir")) subir_nivel();
    if (fw_action_pressed("reparar")) reparar();
    if (fw_action_pressed("mapa")) mapa_abierto = !mapa_abierto;
    if (fw_action_pressed("vista")) vista = vista == VISTA_LEJOS ? VISTA_CERCA : VISTA_LEJOS;

    bool guardia = fw_action_down("guardia");
    fw_fighter_set_blocking(heroe, guardia);
    if (guardia && fw_fighter_is_free(heroe))
        fw_fighter_set_facing(heroe, fw_angle_to(heroe_col, heroe_fila, mouse_col, mouse_fila));
}

/* Camina hacia donde se pide; mira hacia donde va (con la guardia, al mouse) */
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
    velocidad *= freno_heroe() * fw_stats_get(atributos, "speed");

    float hacia_col = pide_col();
    float hacia_fila = pide_fila();
    if (esta("confused", 0.5f)) {                  /* confundido, los pies van al reves */
        hacia_col = -hacia_col;
        hacia_fila = -hacia_fila;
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
        if (resultado >= FW_HIT_BLOCKED)                     /* esquivado: no toco nada */
            gastar_arma(resultado == FW_HIT_BLOCKED ? GASTO_GUARDIA : GASTO_TAJO);
        if (resultado >= FW_HIT_TAKEN) {
            if (pieza_en(ARMA) >= 0)                          /* la sangre oxida el hierro */
                fw_matter_hit(leyes, cosa_pieza[pieza_en(ARMA)], "blood", 0.5f);
            e->destello = DESTELLO;
            e->despierto = true;
            float radio = 2 + fw_fighter_last_damage(e->luchador) / 15;
            sangrar(e->col, e->fila, TIPOS[e->tipo].sangre, radio);
        }
    }
}

/* La animacion sale de lo que esta haciendo: mira hacia su frente, y los golpes
 * siguen sus fases (los 6 cuadros de la hoja: 2 de preparacion, 2 de impacto y
 * 2 de vuelta), duren lo que duren. ritmo: que tan rapido mueve las piernas. */
static void animar_luchador(FwAnimator anim, FwFighter quien, bool caminando, float ritmo)
{
    int movimiento = fw_fighter_move(quien);
    int fase = fw_fighter_phase(quien);
    fw_anim_set_angle(anim, fw_fighter_facing(quien));
    fw_anim_set_speed(anim, movimiento == RODAR ? ritmo * 2.5f : ritmo);
    if (fw_fighter_is_dead(quien)) {
        fw_anim_play(anim, "muerte");                   /* cae una vez y queda */
    } else if (fase == FW_PHASE_STAGGER) {
        fw_anim_play(anim, "muerte");                   /* aturdido: se dobla */
        fw_anim_set_progress(anim, 0.2f);
    } else if (fw_fighter_is_blocking(quien) || movimiento == DESVIAR) {
        fw_anim_play(anim, "estocada");                 /* el arma adelante */
        fw_anim_set_progress(anim, 0.3f);
    } else if (movimiento >= 0 && movimiento != RODAR && fase != FW_PHASE_NONE) {
        float tramo = fase == FW_PHASE_WINDUP ? 0.0f : (fase == FW_PHASE_ACTIVE ? 1.0f : 2.0f);
        fw_anim_play(anim, "golpe");
        fw_anim_set_progress(anim, (tramo + fw_fighter_phase_progress(quien)) / 3);
    } else if (caminando || movimiento == RODAR) {
        fw_anim_play(anim, "caminar");
    } else {
        fw_anim_play(anim, "quieto");
    }
}

static void animar_heroe(bool caminando)
{
    animar_luchador(heroe_anim, heroe, caminando, VELOCIDAD_HEROE / PASO_HOJA);
}

/* ---- Enemigos --------------------------------------------------------------------- */

static int elegir_ataque(const Enemigo *e)
{
    switch (e->tipo) {
    case AHOGADO:   return AHOGADO_GOLPE;
    case HUECO:     return HUECO_GOLPE;
    case PESTE:     return PESTE_GOLPE;
    case CARCELERO: return fw_random_pick("60,40") == 0 ? CARCELERO_TAJO : CARCELERO_MAZAZO;
    case PENITENTE: return PENITENTE_GOLPE;
    case MACEADOR:  return MACEADOR_GOLPE;
    case CABALLERO: return fw_random_pick("65,35") == 0 ? CABALLERO_TAJO : CABALLERO_ESTOCADA;
    case CAZADOR:   return CAZADOR_TAJO;
    case OSARIO:    return fw_random_pick("60,40") == 0 ? OSARIO_HACHAZO : OSARIO_BARRIDA;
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
    bool olfatea = e->tipo == CAZADOR && distancia < OLFATO_CAZADOR;   /* te encuentra igual */
    if (!e->despierto && !olfatea && !despertar(e, dt))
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
    if (resultado == FW_HIT_BLOCKED)
        gastar_arma(GASTO_GUARDIA);                         /* parar con el arma la gasta */
    if (resultado >= FW_HIT_TAKEN) {
        float dano = fw_fighter_last_damage(heroe);
        gastar_armadura(dano);
        if (e->tipo == PESTE)                              /* la peste envenena */
            fw_matter_hit(leyes, heroe_cuerpo, "poison", regla.veneno_peste);
        if (e->tipo == AHOGADO || e->tipo == REY)          /* los ahogados chorrean */
            golpe_puesto("water", 0.3f);
        float abierto = 1 - fminf(1, proteccion() / 40);   /* poca armadura, mas sangre */
        float sangra = fw_matter_state(leyes, heroe_cuerpo, "bleeding");
        fw_matter_set_state(leyes, heroe_cuerpo, "bleeding",
                            sangra + dano * regla.sangrado_por_dano * abierto);
        golpe_puesto("blood", 0.2f);
        heroe_destello = DESTELLO;
        fw_effects_pulse(FW_EFFECT_ABERRATION, 2.5f, 0.3f);    /* el golpe se siente */
        if (e->tipo == PESTE)
            fw_effects_pulse(FW_EFFECT_WAVE, 0.8f, 2.5f);      /* y la peste marea */
        float radio = 2 + fw_fighter_last_damage(heroe) / 15;
        sangrar(heroe_col, heroe_fila, fw_rgba(110, 8, 12, 230), radio);
    }
}

/* Al morir deja sus ecos */
/* Los armados dejan metal: hierro los de hierro viejo, acero los caballeros y los
 * jefes; el Carcelero, ademas, su brasa (una pieza unica para la forja) */
static void ganar_materiales(const Enemigo *e)
{
    int tipo = e->tipo;
    int de_hierro = tipo == HUECO || tipo == MACEADOR || tipo == PENITENTE ? 1 : 0;
    int de_acero = tipo == CABALLERO ? 1 : (TIPOS[tipo].jefe ? 2 : 0);
    hierro += de_hierro;
    acero += de_acero;
    if (tipo == CARCELERO)
        brasas++;
    if (tipo == REY || tipo == OSARIO)
        acero_negro++;                                     /* lo mejor sale de lo peor */
    int martillo_nuevo = tipo == CABALLERO ? 1 : (tipo == OSARIO ? 2 : 0);
    if (martillo_nuevo > martillo) {                       /* lo llevaba encima */
        martillo = martillo_nuevo;
        char clave[24];
        snprintf(clave, sizeof clave, "forja.martillo%d", martillo);
        avisar(fw_tr(clave));
    }
    if (de_hierro + de_acero == 0 && tipo != CARCELERO)
        return;
    char texto[48];
    if (tipo == CARCELERO)
        snprintf(texto, sizeof texto, "%s", fw_tr("forja.brasa"));
    else
        snprintf(texto, sizeof texto, "+%d %s", de_acero ? de_acero : de_hierro,
                 fw_tr(de_acero ? "forja.acero" : "forja.hierro"));
    mostrar(e->col, e->fila - 0.9f, texto, fw_rgb(200, 200, 210), 1);
}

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
        fw_decal_splat(mundo_x(e->col) + fw_random_float(-12, 12),
                       mundo_y(e->fila) + fw_random_float(-6, 6), fw_random_float(6, 12),
                       TIPOS[e->tipo].sangre);
    fw_post_flash(fw_rgba(255, 230, 200, 40), 0.15f);
    const char *texto = fw_tr_count("aviso.ganaste", TIPOS[e->tipo].ecos);
    mostrar(e->col, e->fila - 0.4f, texto, fw_rgb(160, 230, 255), 1);
    ganar_materiales(e);
    if (TIPOS[e->tipo].jefe) {
        jefes_caidos[nivel_actual] |= 1u << numero_de_jefe((int)(e - enemigos));
        if (e->tipo == CARCELERO)
            fw_quest_advance(misiones, "carcelero", 1);
    }
    if (TIPOS[e->tipo].jefe) {
        static const char *ABRE[MAX_NIVELES] = {
            "aviso.bajada", "aviso.puertas", "aviso.aquieta", "aviso.aquieta",
        };
        avisar(fw_tr(ABRE[nivel_actual]));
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
    bool imparable = ataque == CARCELERO_MAZAZO || ataque == REY_BARRIDA ||
                     ataque == CABALLERO_ESTOCADA || ataque == OSARIO_BARRIDA;
    FwColor aviso_color = imparable ? FW_RED : FW_YELLOW;
    return fw_color_lerp(FW_WHITE, aviso_color, fw_fighter_phase_progress(yo));
}

/* Solo piensan los de cerca (fw_wake): los de mas lejos, de a ratos y con el tiempo
 * juntado; los muy lejos, nada. Los jefes y el cazador piensan siempre. */
static void actualizar_enemigos(float dt)
{
    fw_wake_update(despiertos, heroe_col, heroe_fila, dt);
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        if (!fw_wake_thinks(despiertos, i))
            continue;
        float paso = fw_wake_dt(despiertos, i);
        float antes_col = e->col;
        float antes_fila = e->fila;
        pensar_enemigo(e, paso);
        fw_fighter_set_position(e->luchador, e->col, e->fila);
        fw_wake_set(despiertos, i, e->col, e->fila);
        golpes_del_enemigo(e);
        cobrar(e);
        if (e->destello > 0)
            e->destello -= paso;
        bool caminando = antes_col != e->col || antes_fila != e->fila;
        animar_luchador(e->anim, e->luchador, caminando, TIPOS[e->tipo].velocidad / PASO_HOJA);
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
        if (fw_fighter_is_dead(a->luchador) || fw_wake_level(despiertos, i) != FW_WAKE_AWAKE)
            continue;                                   /* los de lejos no se cruzan con nadie */
        if (fw_fighter_move(heroe) != RODAR)            /* rodando se pasa entre ellos */
            separar(&heroe_col, &heroe_fila, &a->col, &a->fila, false);
        for (int j = i + 1; j < cantidad_enemigos; j++) {
            Enemigo *b = &enemigos[j];
            bool cerca = fw_wake_level(despiertos, j) == FW_WAKE_AWAKE;
            if (cerca && !fw_fighter_is_dead(b->luchador))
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
            fw_decal_splat(mundo_x(heroe_col) + fw_random_float(-14, 14),
                           mundo_y(heroe_fila) + fw_random_float(-6, 6), fw_random_float(6, 12),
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

/* Ir a otro lugar: se llega al altar, descansado (la primera vez y al pueblo, a la entrada) */
static void ir_a(int numero)
{
    cargar_nivel(numero);
    if (numero != PUEBLO && (visitados >> numero & 1))
        descansar();                              /* ya se conocia: se llega al altar */
    visitados |= 1u << numero;
    guardar_partida();
    fw_post_flash(FW_BLACK, 1.5f);
    fw_effects_pulse(FW_EFFECT_PIXELATE, 10, 1.0f);
    avisar(fw_tr(NIVELES[numero].titulo));
}

/* La salida lleva al nivel siguiente; la ultima, al final de la historia */
static void revisar_salida(void)
{
    if (estado != JUGANDO || !jefes_muertos())
        return;
    if ((int)heroe_col != salida_col || (int)heroe_fila != salida_fila)
        return;
    if (nivel_actual == PUEBLO) {
        ir_a(hondo);
        return;
    }
    if (nivel_actual < ULTIMO_NIVEL) {
        cargar_nivel(nivel_actual + 1);
        visitados |= 1u << nivel_actual;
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

/* Esta en pantalla (en pixeles del mundo, con un margen)? En un mapa grande no se
 * dibuja ni se ilumina lo que no se ve */
static bool en_pantalla(float x, float y, float margen)
{
    float izquierda = fw_screen_to_world_x(0, 0);
    float arriba = fw_screen_to_world_y(0, 0);
    float derecha = fw_screen_to_world_x(ANCHO_PANTALLA, ALTO_PANTALLA);
    float abajo = fw_screen_to_world_y(ANCHO_PANTALLA, ALTO_PANTALLA);
    return x > izquierda - margen && x < derecha + margen &&
           y > arriba - margen && y < abajo + margen;
}

/* Quien esta de pie: el cuerpo (con su arma, que viene en la hoja) con los pies en
 * (x, y). Sin arma, al pegar se tira encima. */
static void dibujar_luchador(FwAnimator anim, FwFighter quien, bool armado, float x, float y,
                             FwColor tinte)
{
    bool pega = fw_fighter_phase(quien) == FW_PHASE_ACTIVE && fw_fighter_move(quien) != RODAR;
    if (!armado && pega) {
        float frente = fw_fighter_facing(quien);
        x += fw_dir_x(frente) * 8;
        y += fw_dir_y(frente) * 8;
    }
    /* la caida (y el aturdido) de LPC es una sola, de frente: mirando a la izquierda,
     * se espeja */
    bool cae = fw_fighter_is_dead(quien) || fw_fighter_phase(quien) == FW_PHASE_STAGGER;
    bool espejo = cae && mira_a_la_izquierda(fw_fighter_facing(quien));
    fw_anim_set_tint(anim, tinte);
    fw_anim_draw(anim, floorf(x), floorf(y), espejo ? FW_FLIP_H : FW_FLIP_NONE);
}

static void dibujar_heroe(void)
{
    float x = mundo_x(heroe_col);
    float y = mundo_y(heroe_fila);
    FwColor tinte = FW_WHITE;
    if (fw_fighter_is_dead(heroe))
        tinte = fw_rgb(150, 110, 110);
    else if (heroe_destello > 0)
        tinte = fw_rgb(255, 110, 110);
    else if (esta("shocked", 0.2f))
        tinte = fw_rgb(210, 220, 255);
    else if (esta("poisoned", 0.3f))
        tinte = fw_rgb(190, 225, 170);
    else if (fw_fighter_move(heroe) == RODAR && fw_fighter_phase(heroe) == FW_PHASE_ACTIVE)
        tinte = fw_rgba(200, 200, 220, 170);            /* rodando, nada lo toca */
    fw_sort_depth(fw_fighter_is_dead(heroe) ? y - CASILLA : y);
    dibujar_luchador(heroe_anim, heroe, true, x, y, tinte);
}

/* Arriba de cada monstruo herido, su salud: del mismo tamano lejos o cerca */
static void dibujar_salud_enemigos(void)
{
    float ancho = 26 / vista;
    float alto = 3 / vista;
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        FwFighter quien = e->luchador;
        float vida = fw_fighter_health(quien);
        float maxima = fw_fighter_max_health(quien);
        float x = mundo_x(e->col);
        float y = mundo_y(e->fila) - ALTO_FIGURA - 8;
        if (fw_fighter_is_dead(quien) || vida >= maxima || TIPOS[e->tipo].jefe ||
            !en_pantalla(x, y, 32))
            continue;
        fw_fill_rect(floorf(x - ancho / 2) - 1, floorf(y) - 1, ancho + 2, alto + 2,
                     fw_rgba(10, 6, 8, 200));
        fw_fill_rect(floorf(x - ancho / 2), floorf(y), ancho, alto, fw_rgb(50, 12, 14));
        fw_fill_rect(floorf(x - ancho / 2), floorf(y), floorf(ancho * vida / maxima), alto,
                     fw_rgb(170, 26, 30));
    }
}

/* Los vecinos, de pie; el baul, una caja con herrajes */
static void dibujar_pueblo(void)
{
    for (int i = 0; i < cantidad_vecinos; i++) {
        float x = mundo_x(vecino_col[i]);
        float y = mundo_y(vecino_fila[i]);
        if (!en_pantalla(x, y, 96))
            continue;
        fw_sort_depth(y);
        fw_anim_set_tint(vecino_anim[i], VECINOS[vecino_tipo[i]].tinte);
        fw_anim_draw(vecino_anim[i], floorf(x), floorf(y), FW_FLIP_NONE);
    }
    if (baul_col < 0)
        return;
    float x = mundo_x(baul_col + 0.5f);
    float y = mundo_y(baul_fila + 0.5f);
    fw_sort_depth(y + 6);
    fw_fill_rect(x - 13, y - 14, 26, 18, fw_rgb(58, 38, 24));
    fw_fill_rect(x - 13, y - 14, 26, 4, fw_rgb(76, 52, 32));
    fw_fill_rect(x - 13, y - 6, 26, 2, fw_rgb(90, 84, 80));      /* herrajes */
    fw_fill_rect(x - 2, y - 8, 4, 5, fw_rgb(150, 130, 80));
}

static void dibujar_enemigos(void)
{
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        float x = mundo_x(e->col);
        float y = mundo_y(e->fila);
        if (!en_pantalla(x, y, 96))
            continue;
        if (fw_fighter_is_dead(e->luchador))
            fw_sort_depth(y - CASILLA);                 /* tirado en el piso, debajo de todo */
        else
            fw_sort_depth(y);
        dibujar_luchador(e->anim, e->luchador, TIPOS[e->tipo].armado, x, y, tinte_enemigo(e));
    }
}

/* El agua es piso oscuro y transparente; arriba, un borde que brilla */
static void dibujar_agua(void)
{
    int col0 = (int)floorf(fw_screen_to_world_x(0, 0) / CASILLA) - 1;
    int fila0 = (int)floorf(fw_screen_to_world_y(0, 0) / CASILLA) - 1;
    int col1 = (int)floorf(fw_screen_to_world_x(ANCHO_PANTALLA, ALTO_PANTALLA) / CASILLA) + 2;
    int fila1 = (int)floorf(fw_screen_to_world_y(ANCHO_PANTALLA, ALTO_PANTALLA) / CASILLA) + 2;
    for (int fila = fila0; fila <= fila1; fila++) {
        for (int col = col0; col <= col1; col++) {
            if (!fw_grid_is(mapa, col, fila, "~"))
                continue;
            fw_fill_rect(col * CASILLA, fila * CASILLA, CASILLA, CASILLA, fw_rgba(22, 36, 52, 175));
            if (!fw_grid_is(mapa, col, fila - 1, "~"))
                fw_fill_rect(col * CASILLA, fila * CASILLA, CASILLA, 2, fw_rgba(70, 90, 110, 140));
        }
    }
}

/* Cajas, puertas de roble y rejas: se agrietan con lo roto, se oscurecen con lo quemado,
 * se ponen rojizas con el oxido y arden */
static void dibujar_rompible(int col, int fila)
{
    int cosa = fw_matter_cell(leyes, col, fila);
    float roto = fw_matter_state(leyes, cosa, "broken");
    float quemado = fw_matter_state(leyes, cosa, "charred");
    float arde = fw_matter_state(leyes, cosa, "burning");
    float x = col * (float)CASILLA;
    float abajo = (fila + 1) * (float)CASILLA;
    FwColor sombra = fw_rgba(0, 0, 0, 90);
    fw_sort_depth(abajo - 1);
    if (fw_grid_is(mapa, col, fila, "c")) {
        FwColor madera = fw_color_lerp(fw_rgb(104, 74, 46), fw_rgb(24, 20, 18), quemado);
        fw_fill_rect(x + 3, abajo - 6, 28, 5, sombra);
        fw_fill_rect(x + 4, abajo - 26, 24, 22, madera);
        fw_fill_rect(x + 4, abajo - 26, 24, 4, fw_color_lerp(madera, FW_WHITE, 0.15f));
        for (int i = 0; i < 3; i++)
            fw_fill_rect(x + 4, abajo - 19 + i * 6, 24, 1, fw_color_lerp(madera, FW_BLACK, 0.4f));
        fw_draw_line(x + 5, abajo - 21, x + 27, abajo - 5, fw_color_lerp(madera, FW_BLACK, 0.3f));
    } else if (fw_grid_is(mapa, col, fila, "d")) {
        FwColor roble = fw_color_lerp(fw_rgb(70, 46, 30), fw_rgb(20, 16, 14), quemado);
        FwColor hierro = fw_rgb(46, 44, 48);
        fw_fill_rect(x, abajo - 56, CASILLA, 56, roble);
        for (int i = 1; i < 4; i++)
            fw_fill_rect(x + i * 8, abajo - 56, 1, 56, fw_color_lerp(roble, FW_BLACK, 0.45f));
        fw_fill_rect(x, abajo - 48, CASILLA, 3, hierro);
        fw_fill_rect(x, abajo - 16, CASILLA, 3, hierro);
        fw_fill_rect(x + 24, abajo - 32, 3, 3, fw_rgb(90, 86, 80));
    } else {
        float oxido = fw_matter_state(leyes, cosa, "rust");
        FwColor barra = fw_color_lerp(fw_rgb(70, 70, 76), fw_rgb(110, 58, 36), oxido);
        fw_fill_rect(x, abajo - 52, CASILLA, 3, barra);
        fw_fill_rect(x, abajo - 4, CASILLA, 3, barra);
        for (int i = 0; i < 5; i++)
            fw_fill_rect(x + 2 + i * 7, abajo - 52, 2, 51, barra);
    }
    for (int i = 0; i < (int)(roto * 8); i++) {                 /* grietas */
        float y = abajo - 8 - i * 5;
        fw_draw_line(x + 6 + (i * 7) % 18, y, x + 12 + (i * 11) % 16, y - 6,
                     fw_rgba(10, 8, 6, 230));
    }
    if (arde > 0.05f) {                                           /* llamas */
        float t = (float)fw_time() * 9 + col * 1.3f;
        for (int i = 0; i < 4; i++) {
            float alto = (8 + 6 * sinf(t + i * 2.1f)) * arde * 2;
            fw_fill_rect(x + 4 + i * 7, abajo - 24 - alto, 5, alto, fw_rgba(255, 140, 40, 220));
        }
    }
}

static void dibujar_rompibles(void)
{
    int col0 = (int)floorf(fw_screen_to_world_x(0, 0) / CASILLA) - 1;
    int fila0 = (int)floorf(fw_screen_to_world_y(0, 0) / CASILLA) - 1;
    int col1 = (int)floorf(fw_screen_to_world_x(ANCHO_PANTALLA, ALTO_PANTALLA) / CASILLA) + 2;
    int fila1 = (int)floorf(fw_screen_to_world_y(ANCHO_PANTALLA, ALTO_PANTALLA) / CASILLA) + 4;
    for (int fila = fila0; fila <= fila1; fila++) {
        for (int col = col0; col <= col1; col++) {
            if (fw_grid_is(mapa, col, fila, ROMPIBLES))
                dibujar_rompible(col, fila);
        }
    }
}

/* Lo que arde en el mapa tambien alumbra */
static void luces_que_arden(void)
{
    int col0 = (int)floorf(fw_screen_to_world_x(0, 0) / CASILLA) - 2;
    int fila0 = (int)floorf(fw_screen_to_world_y(0, 0) / CASILLA) - 2;
    int col1 = (int)floorf(fw_screen_to_world_x(ANCHO_PANTALLA, ALTO_PANTALLA) / CASILLA) + 3;
    int fila1 = (int)floorf(fw_screen_to_world_y(ANCHO_PANTALLA, ALTO_PANTALLA) / CASILLA) + 3;
    for (int fila = fila0; fila <= fila1; fila++) {
        for (int col = col0; col <= col1; col++) {
            int cosa = fw_matter_cell(leyes, col, fila);
            float arde = cosa ? fw_matter_state(leyes, cosa, "burning") : 0;
            if (arde > 0.05f)
                fw_light_add((col + 0.5f) * CASILLA, (fila + 0.5f) * CASILLA - 16, 140 * arde,
                             fw_rgba(255, 130, 45, 230));
        }
    }
    if (fw_matter_state(leyes, heroe_cuerpo, "burning") > 0.05f)
        fw_light_add(mundo_x(heroe_col), mundo_y(heroe_fila) - 24, 120,
                     fw_rgba(255, 130, 45, 230));
}

/* Lo que se ve en los charcos: los que estan de pie y el fuego de las columnas */
static void dibujar_reflejos(void)
{
    fw_water_begin();
    for (int i = 0; i < cantidad_enemigos; i++) {
        Enemigo *e = &enemigos[i];
        bool se_ve = en_pantalla(mundo_x(e->col), mundo_y(e->fila), 96);
        if (se_ve && !fw_fighter_is_dead(e->luchador))
            fw_water_reflect_anim(e->anim, floorf(mundo_x(e->col)), floorf(mundo_y(e->fila)));
    }
    if (!fw_fighter_is_dead(heroe))
        fw_water_reflect_anim(heroe_anim, floorf(mundo_x(heroe_col)), floorf(mundo_y(heroe_fila)));
    for (int i = 0; i < cantidad_braseros; i++) {
        float abajo = (braseros_fila[i] + 1) * CASILLA;
        float x = (braseros_col[i] + 0.5f) * CASILLA - 5;
        float llama = abajo + CASILLA / 2 + ALTO_COLUMNA;       /* la llama, al reves */
        fw_fill_rect(x, llama, 10, 8, fw_rgba(255, 150, 60, 200));
    }
    fw_water_end();
}

/* Las piezas tiradas: chicas, mirando para abajo, con un brillo que va y viene */
static void dibujar_hallazgos(void)
{
    float brillo = 0.5f + 0.5f * sinf((float)fw_time() * 3);
    for (int i = 0; i < cantidad_hallazgos; i++) {
        int pieza = hallazgos_pieza[i];
        float x = (hallazgos_col[i] + 0.5f) * CASILLA;
        float y = (hallazgos_fila[i] + 0.5f) * CASILLA;
        if (la_tiene(pieza) || !en_pantalla(x, y, 64))
            continue;
        FwColor tinte = fw_color_lerp(fw_rgb(170, 160, 150), FW_WHITE, brillo);
        float pies = y + 14 + ALTURA_ICONO[PIEZAS[pieza].ranura];
        fw_sort_depth(y - CASILLA / 2);
        fw_anim_set_tint(pieza_icono[pieza], tinte);
        fw_anim_draw(pieza_icono[pieza], floorf(x), floorf(pies), FW_FLIP_NONE);
    }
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
    vestir_heroe();
    fw_clear(fw_rgb(6, 4, 8));
    fw_tileset_draw_part(baldosas, mapa, FW_TILESET_FLOOR);   /* primero el piso */
    dibujar_agua();
    fw_decal_draw();                                           /* sangre y barro que quedaron */
    dibujar_reflejos();
    fw_sort_begin();
    fw_tileset_draw_part(baldosas, mapa, FW_TILESET_RAISED);  /* paredes y columnas, ordenadas */
    dibujar_rompibles();
    dibujar_manchas_altas();
    if (hay_mancha) {                                   /* tus ecos: una calavera que brilla */
        float brillo = 0.6f + 0.4f * sinf((float)fw_time() * 4);
        fw_sort_depth(mundo_y(mancha_fila) - CASILLA);
        fw_draw_texture_ex(armas, CALAVERA_X, 0, 16, 16, floorf(mundo_x(mancha_col) - 16),
                           floorf(mundo_y(mancha_fila) - 24), 32, 32, 0, 0, 0, FW_FLIP_NONE,
                           fw_color_lerp(fw_rgb(40, 90, 90), fw_rgb(120, 255, 230), brillo));
    }
    dibujar_hallazgos();
    dibujar_pueblo();
    dibujar_enemigos();
    dibujar_heroe();
    fw_sort_end();
    for (int i = 0; i < cantidad_braseros; i++) {
        float x = (braseros_col[i] + 0.5f) * CASILLA;
        if (en_pantalla(x, braseros_fila[i] * CASILLA, ALTO_COLUMNA + 32))
            fw_emitter_draw(fuegos[i]);
    }
    fw_emitter_draw(brillos_altar);
    dibujar_salud_enemigos();
}

static void dibujar_luces(void)
{
    float tiempo = (float)fw_time();
    float relampago = fw_weather_lightning_level();       /* el relampago aclara todo un instante */
    FwColor ambiente = NIVELES[nivel_actual].ambiente;
    if (nivel_actual == PUEBLO) {                   /* las nubes y la lluvia oscurecen el dia */
        float gris = fw_weather_cloud_level() * 0.35f + fw_weather_rain_level() * 0.25f;
        ambiente = fw_color_lerp(ambiente, fw_rgb(96, 102, 124), gris);
    }
    fw_light_set_ambient(fw_color_lerp(ambiente, fw_rgb(190, 196, 230), relampago * 0.8f));
    if (fw_weather_lightning_started()) {
        fw_camera_shake(1.5f, 0.4f);
        fw_sound_play(sonido.trueno);
    }
    fw_light_add(mundo_x(heroe_col), mundo_y(heroe_fila) - 20, 190, fw_rgba(255, 210, 160, 200));
    for (int i = 0; i < cantidad_braseros; i++) {
        float x = (braseros_col[i] + 0.5f) * CASILLA;
        float y = (braseros_fila[i] + 0.5f) * CASILLA;
        if (!en_pantalla(x, y, 220))
            continue;
        float titila = 176 + 16 * sinf(tiempo * 9 + i * 1.7f) + 10 * sinf(tiempo * 23 + i);
        fw_light_add(x, y - 20, titila, fw_rgba(255, 130, 45, 235));
    }
    for (int i = 0; i < cantidad_hallazgos; i++) {       /* lo tirado se ve un poco */
        float x = (hallazgos_col[i] + 0.5f) * CASILLA;
        float y = (hallazgos_fila[i] + 0.5f) * CASILLA;
        if (!la_tiene(hallazgos_pieza[i]) && en_pantalla(x, y, 80))
            fw_light_add(x, y, 56, fw_rgba(200, 190, 150, 160));
    }
    fw_light_add((altar_col + 0.5f) * CASILLA, (altar_fila + 0.5f) * CASILLA, 160,
                 fw_rgba(120, 160, 255, 230));
    if (hay_mancha)
        fw_light_add(mundo_x(mancha_col), mundo_y(mancha_fila), 72, fw_rgba(90, 220, 200, 220));
    if (jefes_muertos())
        fw_light_add((salida_col + 0.5f) * CASILLA, (salida_fila + 0.5f) * CASILLA, 180,
                     fw_rgba(200, 140, 255, 230));
    luces_que_arden();
    fw_light_add_occluder_grid(mapa, PAREDES "d");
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
    fw_draw_text(letra, nombre, 120, ALTO_PANTALLA - 34, fw_rgb(220, 200, 160));
    dibujar_barra(120, ALTO_PANTALLA - 22, 400, 5, fw_fighter_health(e->luchador),
                  fw_fighter_max_health(e->luchador), fw_rgb(150, 24, 24));
}

/* Abajo a la izquierda, una rayita por pieza puesta: dorada, roja si le queda poco,
 * gris si esta rota */
static void dibujar_desgaste(void)
{
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        int pieza = pieza_en(ranura);
        if (pieza < 0)
            continue;
        float estado_pieza = fw_item_condition(objeto_de(pieza));
        FwColor color = estado_pieza < 0.25f ? fw_rgb(200, 60, 40) : fw_rgb(190, 160, 80);
        if (fw_item_is_broken(objeto_de(pieza)))
            color = fw_rgb(70, 60, 60);
        float x = 8 + ranura * 20.0f;
        float y = ALTO_PANTALLA - 10;
        fw_fill_rect(x, y, 16, 3, fw_rgb(30, 22, 22));
        fw_fill_rect(x, y, fmaxf(1, floorf(16 * estado_pieza)), 3, color);
    }
}

/* Arriba a la derecha, con el mapa abierto: las misiones que hay */
static void dibujar_misiones(void)
{
    float y = 40;
    for (int i = 0; i < LARGO(MISIONES); i++) {
        int estado_mision = fw_quest_state(misiones, MISIONES[i]);
        if (estado_mision == FW_QUEST_NONE || estado_mision == FW_QUEST_DONE)
            continue;
        char clave[48];
        char texto[96];
        snprintf(clave, sizeof clave, "mision.%s", MISIONES[i]);
        if (estado_mision == FW_QUEST_READY)
            snprintf(texto, sizeof texto, "%s  %s", fw_tr(clave), fw_tr("mision.lista"));
        else if (fw_quest_goal(misiones, MISIONES[i]) > 1)
            snprintf(texto, sizeof texto, "%s  %d/%d", fw_tr(clave),
                     fw_quest_progress(misiones, MISIONES[i]),
                     fw_quest_goal(misiones, MISIONES[i]));
        else
            snprintf(texto, sizeof texto, "%s", fw_tr(clave));
        FwColor color = fw_rgb(190, 180, 160);
        if (estado_mision == FW_QUEST_READY)
            color = fw_rgb(230, 200, 90);
        fw_draw_text(letra, texto, ANCHO_PANTALLA - 8 - fw_text_width(letra, texto), y, color);
        y += 12;
    }
}

/* Una marca en el mapa encima, si ese lugar ya se vio */
static void marcar_en_mapa(int col, int fila, FwColor color)
{
    if (fw_fog_state(explorado, col, fila) == FW_FOG_HIDDEN)
        return;
    float x = ANCHO_PANTALLA / 2 + ((col + 0.5f) * CASILLA - mundo_x(heroe_col)) * ESCALA_MAPA;
    float y = ALTO_PANTALLA / 2 + ((fila + 0.5f) * CASILLA - mundo_y(heroe_fila)) * ESCALA_MAPA;
    fw_fill_rect(floorf(x) - 2, floorf(y) - 2, 5, 5, color);
}

/* Tab: lo explorado encima del juego, traslucido y centrado en el heroe (como en Diablo).
 * Lo que nunca se vio no esta: el mapa se va descubriendo al caminar */
static void dibujar_mapa_encima(void)
{
    fw_minimap_draw_overlay(mapa, explorado, mundo_x(heroe_col), mundo_y(heroe_fila),
                            ESCALA_MAPA, TAPA_EN_MAPA, fw_rgba(210, 190, 150, 170));
    marcar_en_mapa(altar_col, altar_fila, fw_rgba(120, 160, 255, 220));
    marcar_en_mapa(salida_col, salida_fila, fw_rgba(200, 140, 255, 220));
    for (int i = 0; i < cantidad_vecinos; i++)
        marcar_en_mapa((int)vecino_col[i], (int)vecino_fila[i], fw_rgba(230, 200, 90, 220));
    if (baul_col >= 0)
        marcar_en_mapa(baul_col, baul_fila, fw_rgba(170, 120, 70, 220));
    dibujar_misiones();
    fw_fill_rect(ANCHO_PANTALLA / 2 - 2, ALTO_PANTALLA / 2 - 2, 5, 5, fw_rgb(230, 70, 50));
}

/* Arriba a la izquierda, debajo de los frascos: lo que tiene el heroe */
static void dibujar_estados(void)
{
    float y = 40;
    for (int i = 0; i < LARGO(SE_NOTA); i++) {
        if (!esta(SE_NOTA[i].estado, 0.3f))
            continue;
        char clave[40];
        snprintf(clave, sizeof clave, "estado.%s", SE_NOTA[i].estado);
        fw_draw_text(letra, fw_tr(clave), 8, y, SE_NOTA[i].color);
        y += 11;
    }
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
    if (mapa_abierto && estado == JUGANDO)
        dibujar_mapa_encima();
    dibujar_enemigo_marcado();
    dibujar_desgaste();
    dibujar_estados();

    int vecino = vecino_cerca();
    if (estado == JUGANDO && vecino >= 0) {
        char clave[40];
        snprintf(clave, sizeof clave, "vecino.%s", VECINOS[vecino_tipo[vecino]].nombre);
        snprintf(texto, sizeof texto, "%s: %s", fw_tr("aviso.hablar"), fw_tr(clave));
        texto_centrado(letra, texto, ALTO_PANTALLA - 48, fw_rgb(230, 200, 140));
    } else if (estado == JUGANDO && cerca_del_baul()) {
        texto_centrado(letra, fw_tr("aviso.baul"), ALTO_PANTALLA - 48, fw_rgb(230, 200, 140));
    }
    if (cerca_del_altar() && estado == JUGANDO) {
        const char *altar = fw_tr_count("aviso.altar", COSTO_NIVEL * (nivel + 1));
        texto_centrado(letra, altar, ALTO_PANTALLA - 60, fw_rgb(150, 170, 240));
        if (nivel_actual != PUEBLO)
            texto_centrado(letra, fw_tr("aviso.al_pueblo"), ALTO_PANTALLA - 48,
                           fw_rgb(150, 170, 240));
        int costo = costo_reparar();
        if (costo > 0)
            texto_centrado(letra, fw_tr_count("aviso.reparar", costo), ALTO_PANTALLA - 36,
                           fw_rgb(150, 170, 240));
    }
    if (aviso_tiempo > 0) {
        aviso_tiempo -= dt;
        float alfa = aviso_tiempo > 1 ? 1 : aviso_tiempo;
        bool cabe = fw_text_width(letra_grande, aviso) < ANCHO_PANTALLA - 16;
        FwColor color = fw_rgba(220, 200, 160, (int)(alfa * 255));
        texto_centrado(cabe ? letra_grande : letra, aviso, 86, color);
    }
    if (estado == CAIDO)
        texto_centrado(letra_grande, fw_tr("aviso.caido"), ALTO_PANTALLA / 2 - 8,
                       fw_rgb(160, 16, 16));

    /* golpe cargado: una barrita que se llena manteniendo shift + click */
    float carga = fw_action_held_time("atacar") / TOQUE;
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
        float y = arriba + i * 20;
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
    texto_centrado(letra_grande, fw_tr("titulo.arriba"), 67, fw_rgb(20, 0, 0));
    texto_centrado(letra_grande, fw_tr("titulo.arriba"), 66, fw_rgb(150, 18, 20));
    texto_centrado(letra, fw_tr("titulo.abajo"), 100, fw_rgb(150, 140, 130));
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
    static const char *ACCIONES[] = {
        "arriba", "abajo", "izquierda", "derecha", "atacar", "guardia", "desviar", "rodar",
        "fuerte", "frasco", "altar", "subir", "reparar", "equipo", "mapa", "vista",
        "pueblo", "ficha",
    };
    char clave[48];
    for (int i = 0; i < (int)(sizeof ACCIONES / sizeof ACCIONES[0]); i++) {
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
    int elegida = menu(opciones, cantidad, 160);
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
    texto_centrado(letra_grande, fw_tr("menu.pausa"), 100, fw_rgb(200, 180, 150));
    int elegida = menu(opciones, 3, 170);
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

/* El icono de una pieza: su hoja sola, chica y recortada a la casilla, y lo que le queda */
static void dibujar_icono(int pieza, float x, float y)
{
    int ranura = PIEZAS[pieza].ranura;
    fw_anim_set_tint(pieza_icono[pieza], color_de_pieza(pieza));
    fw_clip_set((int)x, (int)y, LADO_INVENTARIO, LADO_INVENTARIO);
    fw_anim_draw(pieza_icono[pieza], x + LADO_INVENTARIO / 2,
                 y + PIES_ICONO_Y + ALTURA_ICONO[ranura], FW_FLIP_NONE);
    fw_clip_reset();
    float queda = fw_item_condition(objeto_de(pieza));
    fw_fill_rect(x + 2, y + LADO_INVENTARIO - 4, LADO_INVENTARIO - 4, 2, fw_rgb(50, 20, 20));
    fw_fill_rect(x + 2, y + LADO_INVENTARIO - 4, floorf((LADO_INVENTARIO - 4) * queda), 2,
                 fw_rgb(200, 170, 80));
}

static void dibujar_inventario(FwInventory inventario)
{
    fw_inv_draw(inventario);
    for (int i = 0; i < fw_inv_count(inventario); i++) {
        int objeto = fw_inv_item(inventario, i);
        dibujar_icono(objeto - 1, fw_inv_item_x(inventario, objeto),
                      fw_inv_item_y(inventario, objeto));
    }
}

/* Lo que dice una pieza: nombre, filo o proteccion, material, peso y como esta */
static void dibujar_ficha(int objeto, float x, float y)
{
    int pieza = objeto - 1;
    char texto[96];
    fw_draw_text(letra, nombre_pieza(pieza), x, y, fw_rgb(230, 210, 170));
    if (fw_item_is_broken(objeto))
        snprintf(texto, sizeof texto, "%s", fw_tr("equipo.rota"));
    else if (PIEZAS[pieza].ranura == ARMA)
        snprintf(texto, sizeof texto, "%s x%.2f  %d/%d", fw_tr("equipo.filo"), PIEZAS[pieza].filo,
                 (int)ceilf(fw_item_durability(objeto)), (int)fw_item_max_durability(objeto));
    else
        snprintf(texto, sizeof texto, "%s %d%%  %d/%d", fw_tr("equipo.protege"),
                 PIEZAS[pieza].proteccion, (int)ceilf(fw_item_durability(objeto)),
                 (int)fw_item_max_durability(objeto));
    fw_draw_text(letra, texto, x, y + 14, fw_rgb(170, 160, 150));
    char clave[40];
    snprintf(clave, sizeof clave, "material.%s", PIEZAS[pieza].material);
    snprintf(texto, sizeof texto, "%s, %.1f kg", fw_tr(clave), PIEZAS[pieza].peso / 10.0f);
    int oxido = (int)(estado_pieza(pieza, "rust") * 100);
    int mellada = (int)(estado_pieza(pieza, "dull") * 100);
    size_t largo = strlen(texto);
    if (oxido > 0)
        largo += (size_t)snprintf(texto + largo, sizeof texto - largo, "  %s %d%%",
                                  fw_tr("equipo.oxido"), oxido);
    if (mellada > 0 && largo < sizeof texto)
        snprintf(texto + largo, sizeof texto - largo, "  %s %d%%", fw_tr("equipo.mellada"),
                 mellada);
    fw_draw_text(letra, texto, x, y + 28, fw_rgb(150, 140, 130));
}

/* La pieza que esta bajo el mouse */
static void dibujar_ficha_pieza(void)
{
    int objeto = fw_inv_hovered_item(mochila);
    for (int ranura = 0; ranura < RANURAS && objeto == 0; ranura++)
        objeto = fw_inv_hovered_item(ranuras[ranura]);
    if (objeto == 0 && con_baul)
        objeto = fw_inv_hovered_item(baul);
    if (objeto != 0)
        dibujar_ficha(objeto, 300, 290);
}

/* La herreria: lo suyo a la izquierda, la mochila a la derecha; abajo, el precio */
static void pantalla_tienda(void)
{
    char texto[96];
    fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 200));
    texto_centrado(letra_grande, fw_tr("vecino.herrero"), 24, fw_rgb(200, 180, 150));
    fw_draw_text(letra, fw_tr("tienda.vende"), 40, 56, fw_rgb(170, 160, 150));
    fw_draw_text(letra, fw_tr("equipo.mochila"), 460, 56, fw_rgb(170, 160, 150));
    dibujar_inventario(fw_shop_stock(herrero));
    dibujar_inventario(mochila);
    snprintf(texto, sizeof texto, "%s %d", fw_tr("tienda.ecos"), ecos);
    fw_draw_text(letra, texto, 460, 210, fw_rgb(160, 220, 240));
    if (fe > 0) {
        snprintf(texto, sizeof texto, "%s %d", fw_tr("tienda.fe"), fe);
        fw_draw_text(letra, texto, 460, 224, fw_rgb(190, 190, 240));
    }
    int suyo = fw_inv_hovered_item(fw_shop_stock(herrero));
    int mio = fw_inv_hovered_item(mochila);
    if (suyo) {
        dibujar_ficha(suyo, 40, 262);
        const char *clave = fw_shop_is_buyback(herrero, suyo) ? "tienda.recompra" : "tienda.cuesta";
        snprintf(texto, sizeof texto, "%s %d", fw_tr(clave), fw_shop_price(herrero, suyo));
        fw_draw_text(letra, texto, 40, 304, fw_rgb(230, 200, 120));
    }
    if (mio) {
        dibujar_ficha(mio, 40, 262);
        int oferta = fw_shop_offer(herrero, mio);
        snprintf(texto, sizeof texto, "%s %d", fw_tr("tienda.paga"), oferta);
        fw_draw_text(letra, texto, 40, 304, fw_rgb(140, 210, 230));
    }
    texto_centrado(letra, fw_tr("tienda.ayuda"), ALTO_PANTALLA - 18, fw_rgb(90, 80, 80));
}

/* ---- La forja ----------------------------------------------------------------------
 * Con el fuelle (F o click derecho) el metal se calienta; solo, se enfria. Martillado
 * (espacio o click) al rojo justo gana filo; frio se agrieta; blanco se quema. Al
 * templar (Enter, o al octavo golpe) queda en el arma: las grietas le bajan lo que
 * dura y su valor. Muy buena y sana, tiene nombre; con la brasa del Carcelero, mas. */

/* Lo que cambian las herramientas: un mejor martillo agranda el rojo justo, un
 * mejor fuelle calienta mas rapido y deja llegar mas lejos; el acero negro rinde mas */
static int forja_frio(void) { return FORJA_FRIO - 6 * martillo; }
static int forja_quema(void) { return FORJA_QUEMA + 6 * martillo; }
static float tope_filo(void) { return 1.3f + 0.1f * fuelle + (forja_negro ? 0.1f : 0); }

static void templar_arma(void)
{
    int objeto = objeto_de(forja_arma);
    float filo_forjado = fw_clamp(fw_item_prop(objeto, "filo", 1), 0.7f, tope_filo());
    int grietas = (int)fw_item_prop(objeto, "grietas", 0);
    if (gemas > 0 && grietas == 0) {                      /* una gema engarzada: un poco mas */
        gemas--;
        filo_forjado += 0.1f;
        fw_item_add_prop(objeto, "gemas", 1);
    }
    if (forja_negro)
        fw_item_set_prop(objeto, "negro", 1);
    if (brasas > 0 && grietas == 0) {                     /* la pieza unica: mas filo y nombre */
        brasas--;
        filo_forjado += 0.15f;
        fw_item_set_name(objeto, fw_tr("forja.colmillo"));
    } else if (filo_forjado >= 1.3f && grietas == 0 && fw_item_name(objeto)[0] == 0) {
        char nombre[64];
        snprintf(nombre, sizeof nombre, "%s %s", nombre_pieza(forja_arma), fw_tr("forja.de_osric"));
        fw_item_set_name(objeto, nombre);
    }
    fw_item_set_prop(objeto, "filo", filo_forjado);
    fw_item_add_prop(objeto, "temple", 1);
    fw_item_set_durability(objeto, 1);                     /* sale del yunque como nueva */
    aplicar_forja(forja_arma);
    fw_matter_set_state(leyes, cosa_pieza[forja_arma], "rust", 0);
    fw_matter_set_state(leyes, cosa_pieza[forja_arma], "dull", 0);
    aplicar_equipo();
    fw_sound_play(sonido.altar);
    estado = JUGANDO;
    fw_set_time_scale(1);
    const char *nombre = fw_item_name(objeto);
    avisar(nombre[0] ? nombre : fw_tr("forja.templada"));
}

static void martillar(void)
{
    int objeto = objeto_de(forja_arma);
    forja_golpes++;
    float paso = forja_negro ? 0.08f : 0.05f;
    if (forja_calor < forja_frio()) {
        fw_item_add_prop(objeto, "grietas", 1);
        snprintf(forja_aviso, sizeof forja_aviso, "%s", fw_tr("forja.frio"));
    } else if (forja_calor >= forja_quema()) {
        fw_item_add_prop(objeto, "filo", -0.05f);
        snprintf(forja_aviso, sizeof forja_aviso, "%s", fw_tr("forja.quema"));
    } else {
        fw_item_set_prop(objeto, "filo", fw_item_prop(objeto, "filo", 1) + paso);
        snprintf(forja_aviso, sizeof forja_aviso, "%s", fw_tr("forja.justo"));
    }
    forja_calor = forja_calor > 12 ? forja_calor - 12 : 0;
    fw_sound_play(sonido.bloqueo);
    fw_camera_shake(0.5f, 0.1f);
    if (forja_golpes >= GOLPES_FORJA)
        templar_arma();
}

static void forjar(void)
{
    if (fw_is_key_down(FW_KEY_F) || fw_is_mouse_down(FW_MOUSE_RIGHT))
        forja_calor = forja_calor + 2 + fuelle > 100 ? 100 : forja_calor + 2 + fuelle;
    else if (fw_frame_count() % (3 + fuelle) == 0 && forja_calor > 0)
        forja_calor--;
    if (fw_was_key_pressed(FW_KEY_SPACE) || fw_was_mouse_pressed(FW_MOUSE_LEFT))
        martillar();
    else if (fw_was_key_pressed(FW_KEY_ENTER) || fw_action_pressed("pausa"))
        templar_arma();
}

static FwColor color_del_hierro(void)
{
    int c = forja_calor * 80 / forja_quema();          /* el color, segun lo justo de ahora */
    if (c < FORJA_FRIO)
        return fw_rgb(70 + c * 3, 60, 60);
    if (c < 60)
        return fw_rgb(190 + c, 50 + (c - FORJA_FRIO) * 2, 30);
    if (c < FORJA_QUEMA)
        return fw_rgb(250, 90 + (c - 60) * 5, 30);
    return fw_rgb(255, 230, 150 + (c - FORJA_QUEMA) * 5);
}

static void pantalla_forja(void)
{
    char texto[96];
    int objeto = objeto_de(forja_arma);
    fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 210));
    texto_centrado(letra_grande, fw_tr("forja.titulo"), 24, fw_rgb(200, 180, 150));
    fw_fill_rect(200, 220, 240, 26, fw_rgb(46, 46, 52));                 /* el yunque */
    fw_fill_rect(250, 246, 140, 40, fw_rgb(36, 36, 42));
    fw_anim_set_scale(pieza_icono[forja_arma], 3 * ESCALA_FIGURA);       /* el arma, grande */
    fw_anim_set_tint(pieza_icono[forja_arma], color_del_hierro());
    fw_anim_draw(pieza_icono[forja_arma], 320, 300, FW_FLIP_NONE);
    fw_anim_set_scale(pieza_icono[forja_arma], 0.8f * ESCALA_FIGURA);
    fw_fill_rect(220, 70, 200, 10, fw_rgb(40, 34, 34));                  /* el calor */
    fw_fill_rect(220, 70, forja_calor * 2, 10, color_del_hierro());
    fw_fill_rect(220 + forja_frio() * 2, 66, 1, 18, fw_rgb(200, 200, 200));
    fw_fill_rect(220 + forja_quema() * 2, 66, 1, 18, fw_rgb(200, 200, 200));
    snprintf(texto, sizeof texto, "%s x%.2f   %s %d   %d/%d", fw_tr("equipo.filo"),
             fw_item_prop(objeto, "filo", 1), fw_tr("forja.grietas"),
             (int)fw_item_prop(objeto, "grietas", 0), forja_golpes, GOLPES_FORJA);
    texto_centrado(letra, texto, 96, fw_rgb(200, 190, 170));
    texto_centrado(letra, forja_aviso, 116, fw_rgb(240, 200, 120));
    if (brasas > 0)
        texto_centrado(letra, fw_tr("forja.con_brasa"), 132, fw_rgb(255, 140, 70));
    char clave_martillo[24];
    char clave_fuelle[24];
    snprintf(clave_martillo, sizeof clave_martillo, "forja.martillo%d", martillo);
    snprintf(clave_fuelle, sizeof clave_fuelle, "forja.fuelle%d", fuelle);
    snprintf(texto, sizeof texto, "%s   %s   %s %d", fw_tr(clave_martillo), fw_tr(clave_fuelle),
             fw_tr("forja.gemas"), gemas);
    texto_centrado(letra, texto, 316, fw_rgb(160, 150, 140));
    if (forja_negro)
        texto_centrado(letra, fw_tr("forja.con_negro"), 148, fw_rgb(170, 170, 220));
    texto_centrado(letra, fw_tr("forja.ayuda"), ALTO_PANTALLA - 18, fw_rgb(110, 100, 100));
}

/* ---- La ficha: el heroe y su arma, en numeros --------------------------------------- */
static float peso_total(void)
{
    float kilos = 0;
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        int pieza = pieza_en(ranura);
        if (pieza >= 0)
            kilos += PIEZAS[pieza].peso / 10.0f;
    }
    return kilos;
}

static void linea_ficha(float x, float *y, const char *clave, const char *valor)
{
    fw_draw_text(letra, fw_tr(clave), x, *y, fw_rgb(150, 140, 130));
    fw_draw_text(letra, valor, x + 172, *y, fw_rgb(220, 210, 190));
    *y += 14;
}

static void pantalla_ficha(void)
{
    char valor[64];
    float y = 70;
    fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 210));
    texto_centrado(letra_grande, fw_tr("ficha.titulo"), 24, fw_rgb(200, 180, 150));
    fw_draw_text(letra, fw_tr("ficha.heroe"), 40, 54, fw_rgb(230, 200, 120));
    snprintf(valor, sizeof valor, "%d", nivel);
    linea_ficha(40, &y, "ficha.nivel", valor);
    snprintf(valor, sizeof valor, "%d / %d", (int)ceilf(fw_fighter_health(heroe)),
             (int)fw_fighter_max_health(heroe));
    linea_ficha(40, &y, "ficha.vida", valor);
    snprintf(valor, sizeof valor, "%d", (int)fw_fighter_resource_max(heroe, FW_RES_STAMINA));
    linea_ficha(40, &y, "ficha.aguante", valor);
    snprintf(valor, sizeof valor, "%.1f", fw_stats_get(atributos, "strength"));
    linea_ficha(40, &y, "ficha.fuerza", valor);
    snprintf(valor, sizeof valor, "%.1f", fw_stats_get(atributos, "dexterity"));
    linea_ficha(40, &y, "ficha.destreza", valor);
    snprintf(valor, sizeof valor, "%d", fe);
    linea_ficha(40, &y, "ficha.fe", valor);
    snprintf(valor, sizeof valor, "%d%%", (int)proteccion());
    linea_ficha(40, &y, "equipo.protege", valor);
    snprintf(valor, sizeof valor, "%.1f kg", peso_total());
    linea_ficha(40, &y, "ficha.peso", valor);
    snprintf(valor, sizeof valor, "%d / %d", frascos, FRASCOS + frascos_extra);
    linea_ficha(40, &y, "ficha.frascos", valor);
    snprintf(valor, sizeof valor, "%d", ecos);
    linea_ficha(40, &y, "tienda.ecos", valor);
    snprintf(valor, sizeof valor, "%d, %d, %d", hierro, acero, acero_negro);
    linea_ficha(40, &y, "ficha.metales", valor);
    snprintf(valor, sizeof valor, "%d, %d", gemas, brasas);
    linea_ficha(40, &y, "ficha.gemas", valor);

    int arma = pieza_en(ARMA);
    y = 70;
    float x = 340;
    if (arma < 0) {
        fw_draw_text(letra, fw_tr("ficha.sin_arma"), x, 54, fw_rgb(230, 200, 120));
        return;
    }
    int objeto = objeto_de(arma);
    const char *nombre = fw_item_name(objeto);
    fw_draw_text(letra, nombre[0] ? nombre : nombre_pieza(arma), x, 54, fw_rgb(230, 200, 120));
    float fuerza = fw_stats_get(atributos, "strength") / fmaxf(1, regla.fuerza);
    snprintf(valor, sizeof valor, "x%.2f", (1 + nivel * 0.15f) * filo() * fuerza);
    linea_ficha(x, &y, "ficha.dano", valor);
    snprintf(valor, sizeof valor, "x%.2f", filo());
    linea_ficha(x, &y, "equipo.filo", valor);
    linea_ficha(x, &y, "ficha.golpe",
                fw_tr(PIEZAS[arma].golpe == FW_STRIKE_BLUNT ? "ficha.contundente" : "ficha.corte"));
    char clave[40];
    snprintf(clave, sizeof clave, "material.%s", PIEZAS[arma].material);
    linea_ficha(x, &y, "ficha.material", fw_tr(clave));
    snprintf(valor, sizeof valor, "%.1f kg", PIEZAS[arma].peso / 10.0f);
    linea_ficha(x, &y, "ficha.peso", valor);
    snprintf(valor, sizeof valor, "%d / %d", (int)ceilf(fw_item_durability(objeto)),
             (int)fw_item_max_durability(objeto));
    linea_ficha(x, &y, "ficha.dura", valor);
    snprintf(valor, sizeof valor, "%d%% / %d%%", (int)(estado_pieza(arma, "rust") * 100),
             (int)(estado_pieza(arma, "dull") * 100));
    linea_ficha(x, &y, "ficha.oxido_mella", valor);
    snprintf(valor, sizeof valor, "%d", fw_item_value(objeto));
    linea_ficha(x, &y, "ficha.valor", valor);
    snprintf(valor, sizeof valor, "%d / %d", (int)fw_item_prop(objeto, "temple", 0),
             (int)fw_item_prop(objeto, "grietas", 0));
    linea_ficha(x, &y, "ficha.forja", valor);
    texto_centrado(letra, fw_tr("ficha.cerrar"), ALTO_PANTALLA - 18, fw_rgb(90, 80, 80));
}

/* Una charla: la caja del motor, abajo */
static void pantalla_charla(void)
{
    dibujar_interfaz(0);
    fw_dialog_draw(charla, letra, 60, ALTO_PANTALLA - 152, ANCHO_PANTALLA - 120, 134);
}

/* Vestir al heroe: arrastrar piezas entre la mochila y lo puesto. El juego queda quieto. */
static void pantalla_equipo(void)
{
    static const char *RANURA_TEXTO[RANURAS] = {
        "equipo.cabeza", "equipo.torso", "equipo.piernas", "equipo.espalda", "equipo.arma",
    };
    for (int ranura = 0; ranura < RANURAS; ranura++)
        fw_inv_update(ranuras[ranura]);
    fw_inv_update(mochila);
    if (con_baul)
        fw_inv_update(baul);
    aplicar_equipo();

    fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 200));
    texto_centrado(letra_grande, fw_tr("equipo.titulo"), 24, fw_rgb(200, 180, 150));
    if (con_baul) {                                 /* en casa: el baul en vez del retrato */
        fw_draw_text(letra, fw_tr("equipo.baul"), 40, 56, fw_rgb(170, 160, 150));
        dibujar_inventario(baul);
    } else {
        fw_fill_rect(40, 60, 220, 250, fw_rgba(20, 18, 22, 230));      /* el heroe, grande */
    }
    vestir_heroe();
    fw_anim_set_scale(heroe_anim, 3 * ESCALA_FIGURA);
    fw_anim_set_angle(heroe_anim, 90);
    fw_anim_play(heroe_anim, "quieto");
    fw_anim_set_tint(heroe_anim, FW_WHITE);
    if (!con_baul)
        fw_anim_draw(heroe_anim, 150, 270, FW_FLIP_NONE);
    fw_anim_set_scale(heroe_anim, ESCALA_FIGURA);
    char texto[64];
    snprintf(texto, sizeof texto, "%s %d%%", fw_tr("equipo.protege"), (int)proteccion());
    if (!con_baul)
        fw_draw_text(letra, texto, 52, 286, fw_rgb(170, 160, 150));
    snprintf(texto, sizeof texto, "%s x%.2f", fw_tr("equipo.filo"), filo());
    if (!con_baul)
        fw_draw_text(letra, texto, 52, 298, fw_rgb(170, 160, 150));

    for (int ranura = 0; ranura < RANURAS; ranura++) {
        dibujar_inventario(ranuras[ranura]);
        float y = 70.0f + ranura * (LADO_INVENTARIO + 12) + 12;
        fw_draw_text(letra, fw_tr(RANURA_TEXTO[ranura]), 340, y, fw_rgb(170, 160, 150));
    }
    fw_draw_text(letra, fw_tr("equipo.mochila"), 460, 56, fw_rgb(170, 160, 150));
    dibujar_inventario(mochila);
    if (fw_inv_held() != 0)
        dibujar_icono(fw_inv_held() - 1, fw_inv_held_x(), fw_inv_held_y());
    else
        dibujar_ficha_pieza();
    texto_centrado(letra, fw_tr("equipo.cerrar"), ALTO_PANTALLA - 18, fw_rgb(90, 80, 80));
}

static void abrir_equipo(void)
{
    estado = EQUIPO;
    fw_set_time_scale(0);
}

static void cerrar_equipo(void)
{
    fw_inv_return_held();                           /* lo que estaba en la mano vuelve */
    aplicar_equipo();
    con_baul = false;
    estado = JUGANDO;
    fw_set_time_scale(1);
}

static void pantalla_controles(void)
{
    static const char *lineas[] = {
        "controles.c0", "controles.c1", "controles.c2", "controles.c3",
        "controles.c4", "controles.c5", "controles.c6", "controles.c7",
    };
    fw_fill_rect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA, fw_rgba(0, 0, 0, 190));
    texto_centrado(letra_grande, fw_tr("controles.titulo"), 40, fw_rgb(200, 180, 150));
    for (int i = 0; i < (int)(sizeof lineas / sizeof lineas[0]); i++)
        fw_draw_text(letra, fw_tr(lineas[i]), 60, 96 + i * 24, fw_rgb(170, 160, 150));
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
    fw_draw_text_wrapped(letra, fw_dialog_visible_text(relato), 80, 116, ANCHO_PANTALLA - 160,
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
/* En el pueblo, el cielo no se queda quieto: cada tanto cambia, de a poco */
static void cambiar_clima(float dt)
{
    if (nivel_actual != PUEBLO)
        return;
    clima_reloj -= dt;
    if (clima_reloj > 0)
        return;
    clima_reloj = CLIMA_DURA * fw_random_float(0.7f, 1.3f);
    int nuevo = fw_random_int(0, CUANTOS_CLIMAS - 1);
    if (nuevo == clima_pueblo)
        nuevo = (nuevo + 1) % CUANTOS_CLIMAS;
    clima_pueblo = nuevo;
    poner_clima_pueblo();                       /* la transicion (6 s) ya esta puesta */
    poner_ambiente(true);
    avisar(fw_tr(CLIMAS[clima_pueblo].aviso));
}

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
    fw_fog_begin(explorado);
    fw_fog_reveal(explorado, (int)floorf(heroe_col), (int)floorf(heroe_fila),
                  NIVELES[nivel_actual].afuera ? VE_HEROE + 4 : VE_HEROE);
    fw_audio_set_listener(mundo_x(heroe_col), mundo_y(heroe_fila));   /* el oido va con el */
    golpes_del_heroe();
    cambiar_clima(dt);
    actualizar_leyes(dt);
    actualizar_enemigos(dt);
    separar_todos();
    if (heroe_destello > 0)
        heroe_destello -= dt;
    animar_heroe(caminando);
    revisar_muerte(dt);
    revisar_mancha();
    revisar_hallazgos();
    revisar_salida();
    for (int i = 0; i < cantidad_vecinos; i++) {
        if (fw_distance(heroe_col, heroe_fila, vecino_col[i], vecino_fila[i]) < 4)
            fw_anim_set_angle(vecino_anim[i], fw_angle_to(vecino_col[i], vecino_fila[i],
                                                          heroe_col, heroe_fila));
    }
}

/* Detras del menu y del relato, el patio de noche, con la camara que pasea */
static void pasear_camara(void)
{
    fw_audio_listener_auto();                       /* se oye desde la camara */
    float t = (float)fw_time();
    float centro_x = fw_grid_cols(mapa) * CASILLA * 0.5f;
    float centro_y = fw_grid_rows(mapa) * CASILLA * 0.5f;
    fw_camera_set(centro_x + sinf(t * 0.07f) * 300, centro_y + sinf(t * 0.05f) * 100, vista, 0);
}

static void cargar_arte(void)
{
    letra = fw_font_load("assets/PressStart2P.ttf", 8);
    letra_grande = fw_font_load("assets/PressStart2P.ttf", 16);
    fw_popup_set_font(letra);
    armas = fw_texture_load("assets/armas.png");
    for (int i = 0; i < FIGURAS; i++) {
        plantillas[i] = fw_anim_load_aseprite(HOJAS[i]);
        fw_anim_set_scale(plantillas[i], ESCALA_FIGURA);   /* las copias la heredan */
    }
    heroe_anim = fw_anim_copy(plantillas[HEROE]);
    fw_anim_set_scale(heroe_anim, ESCALA_FIGURA);
    fw_anim_play(heroe_anim, "quieto");
    cargar_equipo();
    for (int i = 0; i < 3; i++)                          /* blancas: se tinen al dibujarlas */
        manchas[i] = fw_decal_make(4.0f + 2 * i, fw_rgba(110, 8, 12, 235));
}

int main(void)
{
    if (!fw_init("La cripta de los ahogados", ANCHO_PANTALLA * ZOOM_VENTANA,
                 ALTO_PANTALLA * ZOOM_VENTANA, FW_INIT_SHADERS))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL);
    fw_set_pixel_detail(DETALLE);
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
    fw_popup_set_motion(0.9f, 36, 12, 0);
    fw_water_set_color(fw_rgba(130, 150, 170, 170));
    fw_water_set_waves(2, 14, 3);
    cargar_arte();
    cargar_sonidos();
    fw_random_randomize();
    preparar_movimientos();
    preparar_acciones();
    preparar_opciones();
    preparar_logros();
    preparar_baldosas();
    despiertos = fw_wake_create(PIENSA_CERCA, PIENSA_LEJOS);
    armar_catacumbas();
    preparar_leyes();
    preparar_inventarios();
    preparar_pueblo();
    equipo_inicial();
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
        } else if (estado == HABLANDO) {
            hablar();
        } else if (estado == TIENDA) {
            comerciar();
        } else if (estado == FORJA) {
            forjar();
        } else if (estado == FICHA) {
            if (fw_action_pressed("pausa") || fw_action_pressed("ficha")) {
                estado = JUGANDO;
                fw_set_time_scale(1);
            }
        } else if (estado == JUGANDO && fw_action_pressed("ficha")) {
            estado = FICHA;
            fw_set_time_scale(0);
        } else if (estado == EQUIPO) {
            if (fw_action_pressed("pausa") || fw_action_pressed("equipo"))
                cerrar_equipo();
        } else if (estado == JUGANDO && fw_action_pressed("pausa")) {
            estado = PAUSA;
            menu_elegido = 0;
            fw_set_time_scale(0);
        } else if (estado == JUGANDO && fw_action_pressed("equipo")) {
            abrir_equipo();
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
                        estado == EQUIPO || estado == EPILOGO || estado == HABLANDO ||
                        estado == TIENDA || estado == FORJA || estado == FICHA;
        bool camara_de_escena = en_escena && fw_cutscene_camera(escena_jefe);
        if (en_juego && !camara_de_escena && fw_camera_zoom() != vista)
            fw_camera_set(fw_camera_x(), fw_camera_y(), vista, 0);      /* Z: lejos o cerca */
        if (en_juego && !camara_de_escena)
            fw_camera_follow(mundo_x(heroe_col), mundo_y(heroe_fila) - 20, 8);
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
        case EQUIPO:    pantalla_equipo(); break;
        case HABLANDO:  pantalla_charla(); break;
        case TIENDA:    pantalla_tienda(); break;
        case FORJA:     pantalla_forja(); break;
        case FICHA:     pantalla_ficha(); break;
        default:        dibujar_interfaz(dt); break;
        }
        if (en_escena)
            fw_cutscene_draw(escena_jefe);          /* franjas y nombre, arriba de todo */
        fw_achievement_draw_toasts(letra);           /* "logro ganado", en la esquina */
    }

    fw_stats_free(atributos);
    fw_matter_free(leyes);
    fw_dialog_free(charla);
    fw_quests_free(misiones);
    fw_data_free(memoria);
    fw_data_free(dialogos);
    fw_shop_free(herrero);
    fw_shutdown();
    return 0;
}
