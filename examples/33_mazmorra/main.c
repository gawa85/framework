/*
 * Ejemplo 33 - Mazmorra isometrica (accion y rol)
 *
 * Un aventurero baja por una mazmorra hecha al azar: salas, pasillos,
 * monstruos que lo persiguen cuando lo ven y botin que queda en el piso.
 *
 *   Click en el piso       caminar hasta ahi (esquivando paredes)
 *   Click en un monstruo   ir hasta el y pegarle
 *   Click derecho o Q      tomar una pocion
 *   Escalera (amarilla)    bajar al nivel siguiente
 *   Esc                    salir
 *
 * Todo se dibuja con cajas de color, sin imagenes. El mapa es una grilla
 * isometrica: caminos, niebla y mouse funcionan igual que en una cuadrada.
 * Los monstruos solo persiguen si tienen linea de vista.
 *
 * Novedades: FW_GRID_ISO, fw_iso_draw_box, fw_grid_dungeon, fw_room_count,
 * fw_room_col, fw_room_row, fw_room_cols, fw_room_rows, fw_room_center_col,
 * fw_room_center_row, fw_grid_can_see, fw_random_pick.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO_PANTALLA    480       /* pantalla logica */
#define ALTO_PANTALLA     270
#define ZOOM              1.5f
#define ANCHO_CASILLA     32        /* pixeles del rombo */
#define ALTO_CASILLA      16
#define COLUMNAS          48
#define FILAS             36
#define SALAS             12        /* las que se intentan poner en cada nivel */
#define SALA_MINIMA       4         /* casillas de lado */
#define SALA_MAXIMA       8
#define PISABLE           ".>"      /* piso y escalera */
#define PARED             "#"
#define RADIO_LUZ         6         /* casillas que alumbra el aventurero */
#define ALTO_PARED        18        /* pixeles */
#define ALTO_PARED_BAJA   4         /* las de adelante, cerca del aventurero */
#define CERCA             3         /* casillas */
#define MAX_MONSTRUOS     40
#define MAX_PISO          64        /* objetos tirados */
#define MAX_CAMINO        256       /* pasos */
#define VIDA_MAXIMA       100
#define CURA              40        /* vida que da una pocion */
#define VELOCIDAD_HEROE   4.0f      /* casillas por segundo */
#define PAUSA_GOLPE       0.5f      /* segundos entre golpes del aventurero */
#define DANO_MINIMO       5
#define DANO_MAXIMO       12
#define VISION            8         /* casillas: mas lejos los monstruos no ven */
#define BOTIN             "45,30,25"    /* pesos de oro, pocion y nada */

enum { RATA, GUARDIAN, TIPOS_DE_MONSTRUO };

typedef struct {
    const char *nombre;
    int     vida;
    int     dano_minimo, dano_maximo;
    float   velocidad;      /* casillas por segundo */
    float   pausa_golpe;    /* segundos entre golpes */
    float   lado;           /* la caja: lado en casillas */
    float   alto;           /* y alto en pixeles */
    FwColor color;
} TipoDeMonstruo;

static const TipoDeMonstruo TIPOS[TIPOS_DE_MONSTRUO] = {
    { "Rata de cripta",    14, 2, 5,  3.0f, 0.8f, 0.35f, 10, 0x8C6E5AFFu },
    { "Guardian de hueso", 40, 4, 9,  1.6f, 1.3f, 0.5f,  24, 0xD8D2BEFFu },
};

/* Algo que camina de casilla en casilla sin saltar */
typedef struct {
    float col, fila;                /* donde esta (entre dos casillas mientras camina) */
    int   destino_col, destino_fila;    /* la casilla a la que va, o en la que esta */
} Caminante;

typedef struct {
    Caminante cuerpo;
    int       tipo;
    int       vida;
    float     espera;               /* segundos hasta que pueda pegar otra vez */
    bool      vivo;
} Monstruo;

enum { CLASE_ORO, CLASE_POCION };

typedef struct {
    int col, fila;
    int clase;                      /* CLASE_ORO o CLASE_POCION */
    int cantidad;                   /* monedas */
} ObjetoEnElPiso;

static FwGrid         mapa;
static FwFog          niebla;
static Caminante      heroe;
static int            vida = VIDA_MAXIMA;
static int            oro = 0;
static int            pociones = 1;
static int            nivel = 1;
static float          espera_heroe = 0;     /* segundos hasta el proximo golpe */
static int            objetivo = -1;        /* el monstruo al que va a pegar; -1 ninguno */
static int            camino[MAX_CAMINO][2];    /* columna y fila de cada paso */
static int            largo_camino = 0;
static int            paso_actual = 0;
static Monstruo       monstruos[MAX_MONSTRUOS];
static int            cantidad_monstruos = 0;
static ObjetoEnElPiso piso[MAX_PISO];
static int            en_piso = 0;
static char           aviso[80];            /* lo ultimo que paso, arriba de todo */

static void colocar(Caminante *caminante, int col, int fila)
{
    caminante->col = (float)col;
    caminante->fila = (float)fila;
    caminante->destino_col = col;
    caminante->destino_fila = fila;
}

/* Camina hacia su casilla de destino; verdadero cuando ya llego */
static bool avanzar(Caminante *caminante, float velocidad, float dt)
{
    float destino_col = (float)caminante->destino_col;
    float destino_fila = (float)caminante->destino_fila;
    float paso = velocidad * dt;
    float col = fw_move_towards_x(caminante->col, caminante->fila,
                                  destino_col, destino_fila, paso);
    float fila = fw_move_towards_y(caminante->col, caminante->fila,
                                   destino_col, destino_fila, paso);
    caminante->col = col;
    caminante->fila = fila;
    return col == destino_col && fila == destino_fila;
}

/* El monstruo vivo que esta en (o va hacia) esa casilla; -1 si no hay */
static int monstruo_en(int col, int fila)
{
    for (int i = 0; i < cantidad_monstruos; i++) {
        const Caminante *cuerpo = &monstruos[i].cuerpo;
        if (monstruos[i].vivo && cuerpo->destino_col == col && cuerpo->destino_fila == fila)
            return i;
    }
    return -1;
}

static bool ocupada(int col, int fila)
{
    if (heroe.destino_col == col && heroe.destino_fila == fila)
        return true;
    return monstruo_en(col, fila) >= 0;
}

/* El monstruo bajo el mouse, si se ve; -1 si no hay */
static int monstruo_bajo_el_mouse(void)
{
    int col = fw_grid_mouse_col(mapa);
    int fila = fw_grid_mouse_row(mapa);
    if (!fw_fog_is_visible(niebla, col, fila))
        return -1;
    return monstruo_en(col, fila);
}

/* Los numeros salen arriba de la cabeza */
static void mostrar_numero(float col, float fila, const char *texto, FwColor color)
{
    float x = fw_iso_to_world_x(col + 0.5f, fila + 0.5f, 0);
    float y = fw_iso_to_world_y(col + 0.5f, fila + 0.5f, 30);
    fw_popup_add(x, y, texto, color);
}

/* De 1 a 3 monstruos por sala, menos en la primera (la entrada) */
static void poner_monstruos(void)
{
    cantidad_monstruos = 0;
    const char *pesos = nivel == 1 ? "80,20" : "50,50";   /* ratas y guardianes */
    for (int sala = 1; sala < fw_room_count(); sala++) {
        int cuantos = fw_random_int(1, 3);
        for (int k = 0; k < cuantos && cantidad_monstruos < MAX_MONSTRUOS; k++) {
            int col = fw_room_col(sala) + fw_random_int(0, fw_room_cols(sala) - 1);
            int fila = fw_room_row(sala) + fw_random_int(0, fw_room_rows(sala) - 1);
            if (ocupada(col, fila) || !fw_grid_is(mapa, col, fila, "."))
                continue;
            Monstruo *monstruo = &monstruos[cantidad_monstruos];
            colocar(&monstruo->cuerpo, col, fila);
            monstruo->tipo = fw_random_pick(pesos);
            monstruo->vida = TIPOS[monstruo->tipo].vida;
            monstruo->espera = 0;
            monstruo->vivo = true;
            cantidad_monstruos++;
        }
    }
}

static void volver_a_la_entrada(void)
{
    colocar(&heroe, fw_room_center_col(0), fw_room_center_row(0));
    largo_camino = 0;
    objetivo = -1;
}

static void nivel_nuevo(void)
{
    if (mapa) {
        fw_fog_free(niebla);
        fw_grid_free(mapa);
    }
    mapa = fw_grid_create(COLUMNAS, FILAS, '#');
    fw_grid_set_shape(mapa, FW_GRID_ISO);
    fw_grid_set_cell_size(mapa, ANCHO_CASILLA, ALTO_CASILLA);
    fw_grid_dungeon(mapa, (uint32_t)fw_random_int(1, 100000), SALAS, SALA_MINIMA, SALA_MAXIMA,
                    PARED, ".");
    fw_grid_set_color(mapa, ".", fw_rgb(70, 64, 58));
    fw_grid_set_color(mapa, ">", fw_rgb(200, 170, 60));
    fw_grid_set_color(mapa, "#", fw_rgb(40, 36, 34));

    /* la escalera, en la ultima sala: la mas lejos de la entrada */
    int ultima = fw_room_count() - 1;
    fw_grid_set(mapa, fw_room_center_col(ultima), fw_room_center_row(ultima), '>');

    niebla = fw_fog_create(mapa);
    fw_fog_set_blockers(niebla, PARED);
    fw_fog_set_colors(niebla, FW_BLACK, fw_rgba(0, 0, 0, 150));
    volver_a_la_entrada();
    en_piso = 0;
    poner_monstruos();
    snprintf(aviso, sizeof aviso, "Nivel %d", nivel);
}

static void ir_a(int col, int fila)
{
    int pasos = fw_grid_find_path(mapa, heroe.destino_col, heroe.destino_fila, col, fila,
                                  PISABLE, FW_TRUE);
    if (pasos > MAX_CAMINO)
        pasos = MAX_CAMINO;
    for (int i = 0; i < pasos; i++) {
        camino[i][0] = fw_path_col(i);
        camino[i][1] = fw_path_row(i);
    }
    largo_camino = pasos;
    paso_actual = 0;
}

static void click_izquierdo(void)
{
    int monstruo = monstruo_bajo_el_mouse();
    if (monstruo >= 0) {
        objetivo = monstruo;
        largo_camino = 0;
        return;
    }
    int col = fw_grid_mouse_col(mapa);
    int fila = fw_grid_mouse_row(mapa);
    if (fw_fog_state(niebla, col, fila) == FW_FOG_HIDDEN)
        return;                     /* no se camina a lo que nunca se vio */
    objetivo = -1;
    ir_a(col, fila);
}

static void tomar_pocion(void)
{
    if (pociones == 0 || vida == VIDA_MAXIMA)
        return;
    pociones--;
    vida += CURA;
    if (vida > VIDA_MAXIMA)
        vida = VIDA_MAXIMA;
    mostrar_numero(heroe.col, heroe.fila, "+40", fw_rgb(90, 230, 110));
}

/* Al morir, un monstruo puede dejar oro o una pocion */
static void soltar_botin(int col, int fila)
{
    int que = fw_random_pick(BOTIN);
    if (que == 2 || en_piso == MAX_PISO)
        return;
    ObjetoEnElPiso *objeto = &piso[en_piso];
    objeto->col = col;
    objeto->fila = fila;
    objeto->clase = que == 0 ? CLASE_ORO : CLASE_POCION;
    objeto->cantidad = fw_random_int(5, 15) * nivel;
    en_piso++;
}

static void golpear_monstruo(int indice)
{
    Monstruo *monstruo = &monstruos[indice];
    int dano = fw_random_int(DANO_MINIMO, DANO_MAXIMO);
    char texto[16];
    snprintf(texto, sizeof texto, "%d", dano);
    mostrar_numero(monstruo->cuerpo.col, monstruo->cuerpo.fila, texto, FW_WHITE);
    monstruo->vida -= dano;
    if (monstruo->vida > 0)
        return;
    monstruo->vivo = false;
    objetivo = -1;
    soltar_botin(monstruo->cuerpo.destino_col, monstruo->cuerpo.destino_fila);
    snprintf(aviso, sizeof aviso, "Cayo: %s", TIPOS[monstruo->tipo].nombre);
}

/* Lo que hay en la casilla del aventurero pasa a ser suyo */
static void levantar_objetos(void)
{
    for (int i = en_piso - 1; i >= 0; i--) {
        if (piso[i].col != heroe.destino_col || piso[i].fila != heroe.destino_fila)
            continue;
        char texto[24];
        if (piso[i].clase == CLASE_ORO) {
            oro += piso[i].cantidad;
            snprintf(texto, sizeof texto, "+%d oro", piso[i].cantidad);
            mostrar_numero(heroe.col, heroe.fila, texto, FW_YELLOW);
        } else {
            pociones++;
            mostrar_numero(heroe.col, heroe.fila, "pocion", fw_rgb(240, 90, 90));
        }
        en_piso--;
        piso[i] = piso[en_piso];    /* el ultimo ocupa su lugar */
    }
}

/* Cada vez que el aventurero llega a una casilla decide que hace */
static void decidir_heroe(void)
{
    levantar_objetos();
    if (fw_grid_is(mapa, heroe.destino_col, heroe.destino_fila, ">")) {
        nivel++;
        nivel_nuevo();
        return;
    }
    if (objetivo >= 0) {
        const Caminante *cuerpo = &monstruos[objetivo].cuerpo;
        int distancia = fw_grid_distance(mapa, heroe.destino_col, heroe.destino_fila,
                                         cuerpo->destino_col, cuerpo->destino_fila);
        if (distancia <= 1) {
            if (espera_heroe <= 0) {
                golpear_monstruo(objetivo);
                espera_heroe = PAUSA_GOLPE;
            }
            return;
        }
        ir_a(cuerpo->destino_col, cuerpo->destino_fila);    /* se movio */
    }
    if (paso_actual >= largo_camino)
        return;
    int col = camino[paso_actual][0];
    int fila = camino[paso_actual][1];
    if (ocupada(col, fila)) {
        largo_camino = 0;           /* alguien se puso en el medio */
        return;
    }
    heroe.destino_col = col;
    heroe.destino_fila = fila;
    paso_actual++;
}

static void actualizar_heroe(float dt)
{
    espera_heroe -= dt;
    if (avanzar(&heroe, VELOCIDAD_HEROE, dt))
        decidir_heroe();
}

static void pegar_al_heroe(const Monstruo *monstruo)
{
    const TipoDeMonstruo *tipo = &TIPOS[monstruo->tipo];
    int dano = fw_random_int(tipo->dano_minimo, tipo->dano_maximo);
    char texto[16];
    snprintf(texto, sizeof texto, "-%d", dano);
    mostrar_numero(heroe.col, heroe.fila, texto, FW_RED);
    vida -= dano;
    if (vida > 0)
        return;
    vida = VIDA_MAXIMA;
    oro /= 2;
    volver_a_la_entrada();
    snprintf(aviso, sizeof aviso, "Caiste: perdiste la mitad del oro");
}

/* Pega si esta al lado; si ve al aventurero, da un paso hacia el */
static void actualizar_monstruo(Monstruo *monstruo, float dt)
{
    const TipoDeMonstruo *tipo = &TIPOS[monstruo->tipo];
    monstruo->espera -= dt;
    if (!avanzar(&monstruo->cuerpo, tipo->velocidad, dt))
        return;
    int col = monstruo->cuerpo.destino_col;
    int fila = monstruo->cuerpo.destino_fila;
    int distancia = fw_grid_distance(mapa, col, fila, heroe.destino_col, heroe.destino_fila);
    if (distancia <= 1) {
        if (monstruo->espera <= 0) {
            pegar_al_heroe(monstruo);
            monstruo->espera = tipo->pausa_golpe;
        }
        return;
    }
    if (distancia > VISION)
        return;
    if (!fw_grid_can_see(mapa, col, fila, heroe.destino_col, heroe.destino_fila, PARED))
        return;
    int pasos = fw_grid_find_path(mapa, col, fila, heroe.destino_col, heroe.destino_fila,
                                  PISABLE, FW_TRUE);
    if (pasos == 0)
        return;
    int siguiente_col = fw_path_col(0);
    int siguiente_fila = fw_path_row(0);
    if (ocupada(siguiente_col, siguiente_fila))
        return;
    monstruo->cuerpo.destino_col = siguiente_col;
    monstruo->cuerpo.destino_fila = siguiente_fila;
}

static void seguir_con_la_camara(void)
{
    float x = fw_iso_to_world_x(heroe.col + 0.5f, heroe.fila + 0.5f, 0);
    float y = fw_iso_to_world_y(heroe.col + 0.5f, heroe.fila + 0.5f, 0);
    fw_camera_set(x, y, ZOOM, 0);
}

/* Las paredes que ya se vieron: mas oscuras si ahora no se ven. Las que
 * estan delante del aventurero y cerca van bajas: si no, lo taparian. */
static void dibujar_paredes(void)
{
    int profundidad_heroe = heroe.destino_col + heroe.destino_fila;
    for (int fila = 0; fila < FILAS; fila++) {
        for (int col = 0; col < COLUMNAS; col++) {
            if (!fw_grid_is(mapa, col, fila, PARED))
                continue;
            int estado = fw_fog_state(niebla, col, fila);
            if (estado == FW_FOG_HIDDEN)
                continue;
            FwColor color = fw_rgb(120, 104, 92);
            if (estado == FW_FOG_SEEN)
                color = fw_rgb(50, 44, 40);
            float alto = ALTO_PARED;
            bool delante = col + fila > profundidad_heroe;
            int distancia = fw_grid_distance(mapa, col, fila,
                                             heroe.destino_col, heroe.destino_fila);
            if (delante && distancia <= CERCA)
                alto = ALTO_PARED_BAJA;
            fw_iso_draw_box((float)col, (float)fila, 0, 1, alto, color);
        }
    }
}

static void dibujar_objetos(void)
{
    for (int i = 0; i < en_piso; i++) {
        if (fw_fog_state(niebla, piso[i].col, piso[i].fila) == FW_FOG_HIDDEN)
            continue;
        float col = (float)piso[i].col;
        float fila = (float)piso[i].fila;
        if (piso[i].clase == CLASE_ORO)
            fw_iso_draw_box(col, fila, 0, 0.25f, 4, fw_rgb(240, 200, 60));
        else
            fw_iso_draw_box(col, fila, 0, 0.2f, 8, fw_rgb(220, 50, 60));
    }
}

/* Solo los que se ven: la niebla los tapa */
static void dibujar_monstruos(void)
{
    int bajo_el_mouse = monstruo_bajo_el_mouse();
    for (int i = 0; i < cantidad_monstruos; i++) {
        const Caminante *cuerpo = &monstruos[i].cuerpo;
        const TipoDeMonstruo *tipo = &TIPOS[monstruos[i].tipo];
        if (!monstruos[i].vivo)
            continue;
        if (!fw_fog_is_visible(niebla, cuerpo->destino_col, cuerpo->destino_fila))
            continue;
        FwColor color = tipo->color;
        if (i == bajo_el_mouse || i == objetivo)
            color = fw_color_lerp(color, fw_rgb(255, 80, 80), 0.5f);    /* rojizo: se le pega */
        fw_iso_draw_box(cuerpo->col, cuerpo->fila, 0, tipo->lado, tipo->alto, color);
    }
}

/* Arriba de los monstruos heridos que se ven */
static void dibujar_barras_de_vida(void)
{
    for (int i = 0; i < cantidad_monstruos; i++) {
        const Monstruo *monstruo = &monstruos[i];
        const TipoDeMonstruo *tipo = &TIPOS[monstruo->tipo];
        if (!monstruo->vivo || monstruo->vida == tipo->vida)
            continue;
        if (!fw_fog_is_visible(niebla, monstruo->cuerpo.destino_col, monstruo->cuerpo.destino_fila))
            continue;
        float x = fw_iso_to_world_x(monstruo->cuerpo.col + 0.5f, monstruo->cuerpo.fila + 0.5f, 0);
        float y = fw_iso_to_world_y(monstruo->cuerpo.col + 0.5f, monstruo->cuerpo.fila + 0.5f,
                                    tipo->alto + 6);
        float lleno = 16.0f * (float)monstruo->vida / (float)tipo->vida;
        fw_fill_rect(x - 8, y, 16, 2, fw_rgb(60, 20, 20));
        fw_fill_rect(x - 8, y, lleno, 2, FW_RED);
    }
}

/* Piso y niebla primero; las cajas se ordenan solas por profundidad */
static void dibujar_mazmorra(void)
{
    fw_clear(FW_BLACK);
    fw_grid_draw(mapa);
    fw_fog_draw(niebla);

    int col = fw_grid_mouse_col(mapa);
    int fila = fw_grid_mouse_row(mapa);
    if (fw_fog_state(niebla, col, fila) != FW_FOG_HIDDEN)
        fw_iso_draw_diamond((float)col, (float)fila, 0, fw_rgba(255, 255, 255, 120), FW_FALSE);

    dibujar_paredes();
    dibujar_objetos();
    dibujar_monstruos();
    fw_iso_draw_box(heroe.col, heroe.fila, 0, 0.4f, 22, fw_rgb(70, 120, 230));
    dibujar_barras_de_vida();       /* dibujar otra cosa vacia la cola de cajas antes */
    fw_popup_draw();
}

/* Un circulo rojo lleno hasta la altura de la vida: se recorta con fw_clip_set */
static void dibujar_orbe_de_vida(void)
{
    const int radio = 26;
    const int centro_x = 34;
    const int centro_y = ALTO_PANTALLA - 34;
    int alto_lleno = 2 * radio * vida / VIDA_MAXIMA;
    fw_fill_circle(centro_x, centro_y, radio, fw_rgb(50, 10, 14));
    fw_clip_set(centro_x - radio, centro_y + radio - alto_lleno, 2 * radio, alto_lleno);
    fw_fill_circle(centro_x, centro_y, radio, fw_rgb(200, 30, 40));
    fw_clip_reset();
    fw_draw_circle(centro_x, centro_y, radio, fw_rgb(150, 130, 100));
    char texto[16];
    snprintf(texto, sizeof texto, "%d", vida);
    float ancho_texto = (float)fw_text_width(FW_NONE, texto);
    fw_draw_debug_text(texto, centro_x - ancho_texto / 2, centro_y - 4, FW_WHITE);
}

static void dibujar_interfaz(void)
{
    fw_camera_reset();
    dibujar_orbe_de_vida();
    char texto[80];
    snprintf(texto, sizeof texto, "Nivel %d   Oro %d   Pociones %d (Q)", nivel, oro, pociones);
    fw_draw_debug_text(texto, 72, ALTO_PANTALLA - 14, FW_WHITE);
    fw_draw_debug_text(aviso, 8, 8, fw_rgb(230, 210, 160));

    int monstruo = monstruo_bajo_el_mouse();
    if (monstruo >= 0) {
        const char *nombre = TIPOS[monstruos[monstruo].tipo].nombre;
        float x = (ANCHO_PANTALLA - (float)fw_text_width(FW_NONE, nombre)) / 2;
        fw_draw_debug_text(nombre, x, 24, fw_rgb(255, 140, 140));
    }
}

int main(void)
{
    if (!fw_init("33 - Mazmorra isometrica", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
    fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA);      /* el mismo rombo que la grilla */
    fw_random_randomize();
    nivel_nuevo();

    while (fw_frame()) {
        float dt = fw_delta();

        /* camara: antes de leer el mouse, que se pasa al mundo con ella */
        seguir_con_la_camara();

        /* entrada */
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT))  click_izquierdo();
        if (fw_was_mouse_pressed(FW_MOUSE_RIGHT)) tomar_pocion();
        if (fw_was_key_pressed(FW_KEY_Q))         tomar_pocion();
        if (fw_was_key_pressed(FW_KEY_ESCAPE))    fw_quit();

        /* logica */
        actualizar_heroe(dt);
        for (int i = 0; i < cantidad_monstruos; i++) {
            if (monstruos[i].vivo)
                actualizar_monstruo(&monstruos[i], dt);
        }
        fw_fog_begin(niebla);
        fw_fog_reveal(niebla, heroe.destino_col, heroe.destino_fila, RADIO_LUZ);

        /* dibujo */
        dibujar_mazmorra();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
