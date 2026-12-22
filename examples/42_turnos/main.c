/*
 * Ejemplo 42 - Turnos y puntos de movimiento
 *
 * Dos jugadores en la misma computadora se turnan sobre un mapa de
 * hexagonos. Cada pieza tiene puntos por turno: la pradera cuesta 1, el
 * bosque 2 y la montana 3; el agua no se cruza. Se ve hasta donde llega
 * la pieza elegida y el camino hasta el mouse (en gris lo que queda para
 * el turno siguiente).
 *
 *   Click           mover la pieza elegida (o elegir otra propia)
 *   Espacio         esperar (pasa a la siguiente pieza)
 *   F               fortificar / despertar (no pide ordenes)
 *   Enter           terminar el turno
 *   Esc             salir
 *
 * El motor lleva de quien es el turno, la ronda, los puntos de cada pieza
 * y cual espera ordenes (fw_turns); fw_path_steps_within dice hasta que
 * paso del camino alcanzan los puntos.
 *
 * Novedades: fw_turns_create, fw_turns_add_player, fw_turns_player_name,
 * fw_turns_current, fw_turns_round, fw_turns_end_turn, fw_turns_started,
 * fw_turns_add_unit, fw_turns_unit_owner, fw_turns_moves, fw_turns_spend,
 * fw_turns_next_unit, fw_turns_ready_count, fw_turns_wait,
 * fw_turns_set_sleeping, fw_turns_sleeping, fw_path_step_cost,
 * fw_path_steps_within.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define COLUMNAS        25
#define FILAS           13
#define SEMILLA         7
#define ESCALA_TERRENO  0.18f
#define TERRENO         "~~....bb^"      /* agua, pradera, bosque, montana */
#define PISABLE         ".b^"
#define MAX_PIEZAS      12
#define MAX_CAMINO      64
#define SEGUNDOS_PASO   0.15f            /* lo que tarda en cruzar una casilla */
#define SEGUNDOS_CARTEL 1.5f

typedef struct {
    int numero;                          /* el de fw_turns */
    int col, fila;
    const char *nombre;
} Pieza;

static const FwColor COLOR_JUGADOR[2] = { 0xD04A3CFF, 0x3C78D0FF };

static FwGrid  mapa;
static FwTurns turnos;
static Pieza   piezas[MAX_PIEZAS];
static int     num_piezas = 0;
static int     elegida = 0;              /* numero de la pieza elegida, 0 = ninguna */
static int     camino_col[MAX_CAMINO];   /* el camino que esta recorriendo */
static int     camino_fila[MAX_CAMINO];
static float   camino_costo[MAX_CAMINO];
static int     camino_largo = 0;
static int     camino_paso = 0;
static float   reloj_paso = 0;
static float   reloj_cartel = 0;

static void preparar_mapa(void)
{
    mapa = fw_grid_create(COLUMNAS, FILAS, '.');
    fw_grid_set_shape(mapa, FW_GRID_HEX);
    fw_grid_set_cell_size(mapa, 36, 42);
    fw_grid_set_origin(mapa, 20, 20);
    fw_grid_generate(mapa, SEMILLA, ESCALA_TERRENO, TERRENO);
    fw_grid_fill_area(mapa, 1, 4, 3, 5, '.');              /* las bases, en pradera */
    fw_grid_fill_area(mapa, COLUMNAS - 4, 4, 3, 5, '.');
    fw_grid_set_cost(mapa, "b", 2);
    fw_grid_set_cost(mapa, "^", 3);
    fw_grid_set_color(mapa, "~", fw_rgb(40, 80, 150));
    fw_grid_set_color(mapa, ".", fw_rgb(110, 160, 80));
    fw_grid_set_color(mapa, "b", fw_rgb(50, 110, 60));
    fw_grid_set_color(mapa, "^", fw_rgb(130, 120, 110));
}

static void agregar_pieza(int jugador, const char *nombre, float puntos, int col, int fila)
{
    Pieza *pieza = &piezas[num_piezas];
    pieza->numero = fw_turns_add_unit(turnos, jugador, puntos);
    pieza->nombre = nombre;
    pieza->col = col;
    pieza->fila = fila;
    num_piezas++;
}

static void preparar_turnos(void)
{
    turnos = fw_turns_create();
    int rojo = fw_turns_add_player(turnos, "Rojo");
    int azul = fw_turns_add_player(turnos, "Azul");
    for (int i = 0; i < 3; i++) {
        agregar_pieza(rojo, "guerrero", 2, 2, 4 + i * 2);
        agregar_pieza(azul, "guerrero", 2, COLUMNAS - 3, 4 + i * 2);
    }
    agregar_pieza(rojo, "jinete", 4, 1, 6);
    agregar_pieza(azul, "jinete", 4, COLUMNAS - 2, 6);
}

static Pieza *buscar_pieza(int numero)
{
    for (int i = 0; i < num_piezas; i++) {
        if (piezas[i].numero == numero)
            return &piezas[i];
    }
    return NULL;
}

static Pieza *pieza_en(int col, int fila)
{
    for (int i = 0; i < num_piezas; i++) {
        if (piezas[i].col == col && piezas[i].fila == fila)
            return &piezas[i];
    }
    return NULL;
}

static bool moviendo(void)
{
    return camino_paso < camino_largo;
}

/* Copia el camino hasta donde alcanzan los puntos de la pieza */
static void ordenar_mover(int col, int fila)
{
    Pieza *pieza = buscar_pieza(elegida);
    int pasos = fw_grid_find_path(mapa, pieza->col, pieza->fila, col, fila, PISABLE, FW_FALSE);
    int alcanza = fw_path_steps_within(fw_turns_moves(turnos, elegida));
    if (pasos == 0 || alcanza == 0)
        return;
    camino_largo = 0;
    camino_paso = 0;
    float gastado = 0;
    for (int i = 0; i < alcanza && i < MAX_CAMINO; i++) {
        camino_col[i] = fw_path_col(i);
        camino_fila[i] = fw_path_row(i);
        camino_costo[i] = fw_path_step_cost(i) - gastado;
        gastado = fw_path_step_cost(i);
        camino_largo++;
    }
    reloj_paso = 0;
}

/* Un paso por vez; se frena si la casilla siguiente esta ocupada */
static void avanzar(float dt)
{
    reloj_paso += dt;
    if (reloj_paso < SEGUNDOS_PASO)
        return;
    reloj_paso = 0;
    Pieza *pieza = buscar_pieza(elegida);
    int col = camino_col[camino_paso];
    int fila = camino_fila[camino_paso];
    if (pieza_en(col, fila) || !fw_turns_spend(turnos, elegida, camino_costo[camino_paso])) {
        camino_largo = 0;
        return;
    }
    pieza->col = col;
    pieza->fila = fila;
    camino_paso++;
}

static void click(void)
{
    int col = fw_grid_mouse_col(mapa);
    int fila = fw_grid_mouse_row(mapa);
    Pieza *otra = pieza_en(col, fila);
    if (otra && fw_turns_unit_owner(turnos, otra->numero) == fw_turns_current(turnos)) {
        elegida = otra->numero;
        fw_turns_set_sleeping(turnos, elegida, FW_FALSE);
        return;
    }
    if (elegida && !otra)
        ordenar_mover(col, fila);
}

static void esperar(void)
{
    if (elegida == 0)
        return;
    fw_turns_wait(turnos, elegida);
    elegida = fw_turns_next_unit(turnos);
}

static void fortificar(void)
{
    if (elegida == 0)
        return;
    fw_turns_set_sleeping(turnos, elegida, !fw_turns_sleeping(turnos, elegida));
    elegida = fw_turns_next_unit(turnos);
}

/* Cuando la elegida ya no puede hacer nada, pasa a la que sigue */
static void elegir_siguiente(void)
{
    if (moviendo())
        return;
    bool propia = elegida && fw_turns_unit_owner(turnos, elegida) == fw_turns_current(turnos);
    if (!propia || fw_turns_moves(turnos, elegida) <= 0)
        elegida = fw_turns_next_unit(turnos);
}

static void dibujar_alcance(void)
{
    if (elegida == 0 || moviendo())
        return;
    Pieza *pieza = buscar_pieza(elegida);
    float puntos = fw_turns_moves(turnos, elegida);
    int cuantas = fw_grid_reach(mapa, pieza->col, pieza->fila, puntos, PISABLE, FW_FALSE);
    FwColor alcance = fw_rgba(255, 255, 255, 50);
    for (int i = 0; i < cuantas; i++)
        fw_grid_draw_cell(mapa, fw_reach_col(i), fw_reach_row(i), alcance, FW_TRUE);

    /* el camino hasta el mouse: blanco lo de este turno, gris el resto */
    int pasos = fw_grid_find_path(mapa, pieza->col, pieza->fila, fw_grid_mouse_col(mapa),
                                  fw_grid_mouse_row(mapa), PISABLE, FW_FALSE);
    int alcanza = fw_path_steps_within(puntos);
    for (int i = 0; i < pasos; i++) {
        FwColor color = fw_rgb(120, 120, 120);
        if (i < alcanza)
            color = FW_WHITE;
        fw_fill_circle(fw_grid_cell_x(mapa, fw_path_col(i), fw_path_row(i)),
                       fw_grid_cell_y(mapa, fw_path_col(i), fw_path_row(i)), 3, color);
    }
}

static void dibujar_piezas(void)
{
    for (int i = 0; i < num_piezas; i++) {
        const Pieza *pieza = &piezas[i];
        float x = fw_grid_cell_x(mapa, pieza->col, pieza->fila);
        float y = fw_grid_cell_y(mapa, pieza->col, pieza->fila);
        FwColor color = COLOR_JUGADOR[fw_turns_unit_owner(turnos, pieza->numero)];
        float radio = 10;
        if (pieza->nombre[0] == 'j')
            radio = 13;
        fw_fill_circle(x, y, radio, color);
        if (fw_turns_sleeping(turnos, pieza->numero))
            fw_draw_debug_text("F", x - 3, y - 4, FW_WHITE);
        if (pieza->numero == elegida)
            fw_draw_circle(x, y, radio + 4, fw_rgb(255, 240, 120));
    }
}

static void dibujar_interfaz(void)
{
    char texto[120];
    int jugador = fw_turns_current(turnos);
    fw_fill_rect(0, 480, 960, 60, fw_rgb(30, 30, 36));
    snprintf(texto, sizeof texto, "Ronda %d - juega %s - piezas que esperan ordenes: %d",
             fw_turns_round(turnos), fw_turns_player_name(turnos, jugador),
             fw_turns_ready_count(turnos));
    fw_draw_debug_text(texto, 8, 488, COLOR_JUGADOR[jugador]);
    if (elegida) {
        snprintf(texto, sizeof texto, "%s: %.0f de %.0f puntos", buscar_pieza(elegida)->nombre,
                 fw_turns_moves(turnos, elegida), fw_turns_max_moves(turnos, elegida));
        fw_draw_debug_text(texto, 8, 504, FW_WHITE);
    } else {
        fw_draw_debug_text("Nadie espera ordenes: Enter termina el turno", 8, 504, FW_WHITE);
    }
    fw_draw_debug_text("Click mover   Espacio esperar   F fortificar   Enter terminar turno",
                       8, 520, fw_rgb(170, 170, 170));
    if (reloj_cartel > 0) {
        snprintf(texto, sizeof texto, "Turno de %s", fw_turns_player_name(turnos, jugador));
        fw_fill_rect(330, 200, 300, 40, fw_rgba(0, 0, 0, 180));
        fw_draw_debug_text(texto, 420, 216, COLOR_JUGADOR[jugador]);
    }
}

int main(void)
{
    if (!fw_init("42 - Turnos y puntos de movimiento", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(960, 540, FW_SCALE_LETTERBOX);
    preparar_mapa();
    preparar_turnos();

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        if (!moviendo()) {
            if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) click();
            if (fw_was_key_pressed(FW_KEY_SPACE))     esperar();
            if (fw_was_key_pressed(FW_KEY_F))         fortificar();
            if (fw_was_key_pressed(FW_KEY_ENTER))     fw_turns_end_turn(turnos);
        }
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();

        /* logica */
        if (fw_turns_started(turnos)) {
            reloj_cartel = SEGUNDOS_CARTEL;
            elegida = 0;
        }
        reloj_cartel -= dt;
        if (moviendo())
            avanzar(dt);
        elegir_siguiente();

        /* dibujo */
        fw_grid_draw(mapa);
        dibujar_alcance();
        dibujar_piezas();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
