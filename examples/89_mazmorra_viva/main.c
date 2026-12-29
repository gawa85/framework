/*
 * Ejemplo 89 - Mazmorra viva: salas hechas a mano y solo piensan los de cerca
 *
 * Una mazmorra grande (160x120 casillas) hecha al azar, con dos salas
 * dibujadas a mano adentro: el salon del trono (columnas y un trono) y una
 * cripta con tumbas. La recorren 300 muertos y un cazador.
 *
 *   Flechas   caminar
 *   Espacio   gritar: los muertos de alrededor se despiertan y vienen
 *   Tab       ver las distancias (cerca y lejos)
 *   R         otra mazmorra
 *   Esc       salir
 *
 * No piensan todos en todos los cuadros: los de cerca (verde) si; los de
 * mas lejos (amarillo) piensan uno de cada 4 cuadros, con el tiempo
 * juntado, asi caminan igual; los lejanos (gris) duermen. El cazador
 * (violeta) piensa siempre: te busca por todo el mapa.
 *
 * Novedades: fw_dungeon_reserve, fw_dungeon_set_corridor_width,
 * fw_room_find_reserved, fw_room_reserved, fw_grid_stamp, fw_wake_create,
 * fw_wake_set, fw_wake_set_always, fw_wake_alert, fw_wake_update,
 * fw_wake_thinks, fw_wake_dt, fw_wake_level, fw_wake_count, fw_wake_clear,
 * fw_wake_draw_debug.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define ANCHO           640
#define ALTO            360
#define CASILLA         8         /* pixeles */
#define COLUMNAS        160
#define FILAS           120
#define SALAS           40
#define SALA_MINIMA     5         /* casillas de lado */
#define SALA_MAXIMA     14
#define ANCHO_PASILLO   2         /* casillas */
#define PISO            "."
#define CUANTOS_MUERTOS 300
#define CERCA           12        /* casillas: piensan siempre */
#define LEJOS           30        /* casillas: mas alla duermen */
#define GRITO           30        /* casillas que alcanza el grito */
#define ALERTA          6.0f      /* segundos que dura el grito */
#define PASO_HEROE      4         /* cuadros por casilla */
#define PASO_MUERTO     14
#define PASO_CAZADOR    9

/* Las salas hechas a mano: ' ' deja lo que haya (piso de la sala) */
static const char *TRONO =
    "             \n"
    " o  o    o o \n"
    "             \n"
    " o  o    o o \n"
    "             \n"
    "             \n"
    "             \n"
    " o  o T  o o \n"
    "             ";

static const char *CRIPTA =
    "           \n"
    " ++ ++  ++ \n"
    "           \n"
    "           \n"
    "           \n"
    " ++ ++  ++ \n"
    "           ";

typedef struct {
    int  col, fila;
    int  cuadros;                 /* juntados para el proximo paso */
    bool cazador;
} Muerto;

static FwGrid  mapa;
static FwGrid  dibujo_trono;
static FwGrid  dibujo_cripta;
static FwWake  despertar;
static Muerto  muertos[CUANTOS_MUERTOS + 1];  /* el 0 es el cazador */
static int     cantidad = 0;
static int     heroe_col, heroe_fila;
static int     cuadros_heroe = 0;     /* desde el ultimo paso */
static int     toques = 0;            /* veces que un muerto te alcanzo */
static int     semilla = 7;
static bool    ver_distancias = false;

static int signo(int valor)
{
    if (valor > 0)
        return 1;
    if (valor < 0)
        return -1;
    return 0;
}

static bool libre(int col, int fila)
{
    return fw_grid_is(mapa, col, fila, PISO);
}

static float centro(int lugar)
{
    return (float)(lugar * CASILLA + CASILLA / 2);
}

/* La sala reservada numero 'reserva' con su dibujo encima; -1 si no entro */
static int estampar(int reserva, FwGrid dibujo)
{
    int sala = fw_room_find_reserved(reserva);
    if (sala < 0)
        return -1;
    fw_grid_stamp(mapa, dibujo, fw_room_col(sala), fw_room_row(sala), " ");
    return sala;
}

static void poner_muerto(int col, int fila, bool cazador)
{
    Muerto *muerto = &muertos[cantidad];
    muerto->col = col;
    muerto->fila = fila;
    muerto->cuadros = 0;
    muerto->cazador = cazador;
    fw_wake_set(despertar, cantidad, centro(col), centro(fila));
    fw_wake_set_always(despertar, cantidad, cazador);
    cantidad++;
}

/* En las salas al azar, lejos de la entrada (la sala 0) */
static void poblar(int salas_hechas)
{
    int intentos = 0;
    while (cantidad < CUANTOS_MUERTOS + 1 && intentos < CUANTOS_MUERTOS * 20) {
        intentos++;
        int sala = fw_random_int(1, salas_hechas - 1);
        if (fw_room_reserved(sala) >= 0)
            continue;
        int col = fw_room_col(sala) + fw_random_int(0, fw_room_cols(sala) - 1);
        int fila = fw_room_row(sala) + fw_random_int(0, fw_room_rows(sala) - 1);
        if (libre(col, fila))
            poner_muerto(col, fila, false);
    }
}

static void mazmorra_nueva(void)
{
    fw_dungeon_reserve(fw_grid_cols(dibujo_trono), fw_grid_rows(dibujo_trono));     /* reserva 0 */
    fw_dungeon_reserve(fw_grid_cols(dibujo_cripta), fw_grid_rows(dibujo_cripta));   /* reserva 1 */
    int salas_hechas = fw_grid_dungeon(mapa, (uint32_t)semilla, SALAS, SALA_MINIMA, SALA_MAXIMA,
                                "#", PISO);
    int sala_trono = estampar(0, dibujo_trono);
    estampar(1, dibujo_cripta);

    fw_random_seed((uint32_t)semilla);
    fw_wake_clear(despertar);
    cantidad = 0;
    heroe_col = fw_room_center_col(0);
    heroe_fila = fw_room_center_row(0);
    if (sala_trono < 0)
        sala_trono = salas_hechas - 1;
    poner_muerto(fw_room_center_col(sala_trono), fw_room_center_row(sala_trono), true);
    poblar(salas_hechas);
    toques = 0;
}

static void preparar(void)
{
    dibujo_trono = fw_grid_from_text(TRONO);
    dibujo_cripta = fw_grid_from_text(CRIPTA);
    mapa = fw_grid_create(COLUMNAS, FILAS, '#');
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
    fw_grid_set_color(mapa, "#", fw_rgb(24, 22, 28));
    fw_grid_set_color(mapa, ".", fw_rgb(56, 52, 60));
    fw_grid_set_color(mapa, "o", fw_rgb(120, 112, 120));
    fw_grid_set_color(mapa, "T", fw_rgb(200, 160, 60));
    fw_grid_set_color(mapa, "+", fw_rgb(90, 80, 104));
    fw_dungeon_set_corridor_width(ANCHO_PASILLO);
    despertar = fw_wake_create(CERCA * CASILLA, LEJOS * CASILLA);
    mazmorra_nueva();
}

static void caminar_heroe(void)
{
    cuadros_heroe++;
    if (cuadros_heroe < PASO_HEROE)
        return;
    int paso_col = 0;
    int paso_fila = 0;
    if (fw_is_key_down(FW_KEY_LEFT))  paso_col = -1;
    if (fw_is_key_down(FW_KEY_RIGHT)) paso_col = 1;
    if (fw_is_key_down(FW_KEY_UP))    paso_fila = -1;
    if (fw_is_key_down(FW_KEY_DOWN))  paso_fila = 1;
    if (paso_col == 0 && paso_fila == 0)
        return;
    cuadros_heroe = 0;
    if (libre(heroe_col + paso_col, heroe_fila))
        heroe_col += paso_col;
    if (libre(heroe_col, heroe_fila + paso_fila))
        heroe_fila += paso_fila;
}

/* Los que oyen el grito se despiertan del todo un rato, aunque esten lejos */
static void gritar(void)
{
    for (int i = 0; i < cantidad; i++) {
        int distancia = abs(muertos[i].col - heroe_col) + abs(muertos[i].fila - heroe_fila);
        if (distancia <= GRITO)
            fw_wake_alert(despertar, i, ALERTA);
    }
}

/* Mueve una casilla hacia el destino, si no hay pared; al heroe no lo pisa */
static void ir_hacia(Muerto *muerto, int col, int fila)
{
    if (col == heroe_col && fila == heroe_fila) {
        toques++;
        return;
    }
    if (!libre(col, fila))
        return;
    muerto->col = col;
    muerto->fila = fila;
}

/* El cazador sabe el camino; los demas van derecho o dan vueltas */
static void dar_paso(int indice)
{
    Muerto *muerto = &muertos[indice];
    if (muerto->cazador) {
        int pasos = fw_grid_find_path_fast(mapa, muerto->col, muerto->fila,
                                           heroe_col, heroe_fila, PISO, FW_FALSE);
        if (pasos > 0)
            ir_hacia(muerto, fw_path_col(0), fw_path_row(0));
        return;
    }
    int falta_col = heroe_col - muerto->col;
    int falta_fila = heroe_fila - muerto->fila;
    int distancia = abs(falta_col) + abs(falta_fila);
    bool despierto = fw_wake_level(despertar, indice) == FW_WAKE_AWAKE;
    if (despierto && distancia <= GRITO) {
        int col = muerto->col;
        int fila = muerto->fila;
        if (abs(falta_col) >= abs(falta_fila))
            col += signo(falta_col);
        else
            fila += signo(falta_fila);
        ir_hacia(muerto, col, fila);
        return;
    }
    int direccion = fw_random_int(0, 4);              /* 4: se queda */
    if (direccion == 0) ir_hacia(muerto, muerto->col + 1, muerto->fila);
    if (direccion == 1) ir_hacia(muerto, muerto->col - 1, muerto->fila);
    if (direccion == 2) ir_hacia(muerto, muerto->col, muerto->fila + 1);
    if (direccion == 3) ir_hacia(muerto, muerto->col, muerto->fila - 1);
}

/* El tiempo que le toca (todo el que paso desde que penso) en pasos enteros */
static void pensar(int indice)
{
    Muerto *muerto = &muertos[indice];
    int cuadros = (int)(fw_wake_dt(despertar, indice) * 60 + 0.5f);
    int paso = muerto->cazador ? PASO_CAZADOR : PASO_MUERTO;
    muerto->cuadros += cuadros;
    while (muerto->cuadros >= paso) {
        muerto->cuadros -= paso;
        dar_paso(indice);
    }
    fw_wake_set(despertar, indice, centro(muerto->col), centro(muerto->fila));
}

static int pensando(void)
{
    int cuantos = 0;
    for (int i = 0; i < cantidad; i++) {
        if (fw_wake_thinks(despertar, i))
            cuantos++;
    }
    return cuantos;
}

static void dibujar_muertos(void)
{
    static const FwColor POR_ESTADO[3] = { 0x4A4652FF, 0xB89A48FF, 0x7CD070FF };
    for (int i = 0; i < cantidad; i++) {
        float x = (float)(muertos[i].col * CASILLA + 1);
        float y = (float)(muertos[i].fila * CASILLA + 1);
        FwColor color = POR_ESTADO[fw_wake_level(despertar, i)];
        if (muertos[i].cazador)
            color = fw_rgb(190, 90, 230);
        fw_fill_rect(x, y, CASILLA - 2, CASILLA - 2, color);
    }
}

static void dibujar_interfaz(int piensan)
{
    char linea[96];
    snprintf(linea, sizeof linea, "Despiertos %d   De a ratos %d   Dormidos %d",
             fw_wake_count(despertar, FW_WAKE_AWAKE), fw_wake_count(despertar, FW_WAKE_DROWSY),
             fw_wake_count(despertar, FW_WAKE_ASLEEP));
    fw_draw_debug_text(linea, 8, 8, FW_WHITE);
    snprintf(linea, sizeof linea, "Piensan en este cuadro: %d de %d", piensan, cantidad);
    fw_draw_debug_text(linea, 8, 20, fw_rgb(170, 200, 170));
    snprintf(linea, sizeof linea, "Mazmorra %d   Te alcanzaron %d", semilla, toques);
    fw_draw_debug_text(linea, 8, 32, fw_rgb(200, 170, 170));
    fw_draw_debug_text("Flechas caminar  Espacio gritar  Tab distancias  R otra mazmorra",
                       8, ALTO - 14, fw_rgb(150, 150, 170));
}

int main(void)
{
    if (!fw_init("89 - Mazmorra viva", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    preparar();

    while (fw_frame()) {
        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
        if (fw_was_key_pressed(FW_KEY_SPACE))  gritar();
        if (fw_was_key_pressed(FW_KEY_TAB))    ver_distancias = !ver_distancias;
        if (fw_was_key_pressed(FW_KEY_R)) {
            semilla++;
            mazmorra_nueva();
        }

        /* logica: primero quien piensa, despues que piensa cada uno */
        caminar_heroe();
        fw_wake_update(despertar, centro(heroe_col), centro(heroe_fila), fw_delta());
        int piensan = pensando();
        for (int i = 0; i < cantidad; i++) {
            if (fw_wake_thinks(despertar, i))
                pensar(i);
        }

        /* dibujo */
        fw_clear(FW_BLACK);
        fw_camera_set(centro(heroe_col), centro(heroe_fila), 1, 0);
        fw_grid_draw(mapa);
        dibujar_muertos();
        fw_fill_rect((float)(heroe_col * CASILLA), (float)(heroe_fila * CASILLA),
                     CASILLA, CASILLA, fw_rgb(90, 150, 255));
        if (ver_distancias)
            fw_wake_draw_debug(despertar);

        /* interfaz */
        fw_camera_reset();
        dibujar_interfaz(piensan);
    }

    fw_wake_free(despertar);
    fw_grid_free(mapa);
    fw_grid_free(dibujo_trono);
    fw_grid_free(dibujo_cripta);
    fw_shutdown();
    return 0;
}
