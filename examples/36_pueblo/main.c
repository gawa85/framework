/*
 * Ejemplo 36 - Pueblo y dialogos
 *
 * Un pueblo con cuatro vecinos para hablar. Las charlas tienen opciones que
 * dependen de lo que ya paso (oro, misiones, si tenes espada) y lo cambian.
 * Dos misiones: hierbas para la curandera y la gema del otro lado del rio.
 *
 *   WASD / flechas     caminar
 *   E                  hablar con quien esta cerca
 *   En una charla      flechas o 1..9 eligen, Enter / Espacio / E siguen,
 *                      o con el mouse
 *   J                  diario de misiones
 *
 * El mapa (assets/pueblo.txt) y las charlas (assets/dialogos.json) son
 * datos: se cambian sin recompilar. Las variables de las charlas y las
 * misiones viven en un solo FwData, que seria la partida guardada.
 *
 * Novedades: fw_dialog_create, fw_dialog_load, fw_dialog_check_all,
 * fw_dialog_set_variables, fw_dialog_start, fw_dialog_is_active,
 * fw_dialog_update, fw_dialog_draw, fw_dialog_next_event, fw_quests_create,
 * fw_quest_define, fw_quest_advance, fw_quest_state, fw_quest_progress,
 * fw_quest_goal, fw_quest_title, fw_quest_description, fw_quest_count,
 * fw_quest_id, fw_quests_next_change.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ANCHO_PANTALLA  480     /* pantalla logica */
#define ALTO_PANTALLA   270
#define CASILLA         16      /* pixeles */
#define VELOCIDAD       80      /* pixeles por segundo */
#define MEDIO_CUERPO    5       /* el jugador ocupa 10 x 10 pixeles */
#define ALCANCE_CHARLA  24      /* pixeles para poder hablar */
#define MAX_HIERBAS     8
#define PISABLE         ".,="   /* pasto, camino, puente */
#define DURACION_AVISO  3       /* segundos */

typedef struct {
    const char *nombre;
    char        letra;          /* donde esta en el mapa */
    const char *nodo;           /* donde empieza su charla */
    FwColor     color;
    float       x, y;
} Vecino;

#define VECINOS 4
static Vecino vecinos[VECINOS] = {
    { "Curandera", 'c', "curandera", 0, 0, 0 },
    { "Herrero",   'h', "herrero",   0, 0, 0 },
    { "Guardia",   'g', "guardia",   0, 0, 0 },
    { "Alcalde",   'a', "alcalde",   0, 0, 0 },
};

static FwGrid   mapa;
static FwData   estado;         /* variables de las charlas y misiones */
static FwDialog charla;
static FwQuests misiones;
static float    jugador_x, jugador_y;
static float    hierbas_x[MAX_HIERBAS], hierbas_y[MAX_HIERBAS];
static int      cantidad_hierbas;
static float    cofre_x, cofre_y;
static bool     cofre_abierto;
static bool     diario_abierto;
static char     aviso[96];      /* cartel de arriba (misiones) */
static float    aviso_tiempo;

/* Las letras del mapa marcan donde va cada cosa; despues queda pasto */
static void cargar_mapa(void)
{
    mapa = fw_grid_load("assets/pueblo.txt");
    fw_grid_set_cell_size(mapa, CASILLA, CASILLA);
    fw_grid_set_color(mapa, ".",   fw_rgb(78, 120, 60));
    fw_grid_set_color(mapa, ",",   fw_rgb(150, 125, 85));
    fw_grid_set_color(mapa, "#",   fw_rgb(120, 70, 50));
    fw_grid_set_color(mapa, "T",   fw_rgb(35, 70, 35));
    fw_grid_set_color(mapa, "~",   fw_rgb(50, 90, 160));
    fw_grid_set_color(mapa, "=",   fw_rgb(120, 90, 60));
    for (int fila = 0; fila < fw_grid_rows(mapa); fila++) {
        for (int col = 0; col < fw_grid_cols(mapa); col++) {
            char letra = (char)fw_grid_get(mapa, col, fila);
            float x = fw_grid_cell_x(mapa, col, fila);
            float y = fw_grid_cell_y(mapa, col, fila);
            for (int i = 0; i < VECINOS; i++) {
                if (vecinos[i].letra != letra)
                    continue;
                vecinos[i].x = x;
                vecinos[i].y = y;
                fw_grid_set(mapa, col, fila, ',');
            }
            if (letra == '@') {
                jugador_x = x;
                jugador_y = y;
                fw_grid_set(mapa, col, fila, '.');
            }
            if (letra == '*' && cantidad_hierbas < MAX_HIERBAS) {
                hierbas_x[cantidad_hierbas] = x;
                hierbas_y[cantidad_hierbas] = y;
                cantidad_hierbas++;
                fw_grid_set(mapa, col, fila, '.');
            }
            if (letra == 'C') {
                cofre_x = x;
                cofre_y = y;
                fw_grid_set(mapa, col, fila, '.');
            }
        }
    }
    vecinos[0].color = fw_rgb(170, 90, 200);
    vecinos[1].color = fw_rgb(90, 90, 100);
    vecinos[2].color = fw_rgb(200, 60, 60);
    vecinos[3].color = fw_rgb(230, 190, 60);
}

/* Las charlas y las misiones comparten las variables */
static void cargar_historia(void)
{
    estado = fw_data_create();
    fw_data_set_number(estado, "oro", 0);
    FwData libro = fw_data_load("assets/dialogos.json");
    charla = fw_dialog_create();
    fw_dialog_set_variables(charla, estado);
    fw_dialog_load(charla, libro, "nodos");
    fw_data_free(libro);
    if (fw_dialog_check_all(charla) > 0)
        printf("Ojo con dialogos.json: %s\n", fw_last_error());

    misiones = fw_quests_create(estado);
    fw_quest_define(misiones, "hierbas", "Hierbas para la curandera",
                    "Junta hierbas en el prado del sur.", 3);
    fw_quest_define(misiones, "gema", "La gema del pueblo",
                    "Busca el cofre del otro lado del rio.", 1);
}

/* Las cuatro esquinas del cuerpo tienen que caer en piso, y sin pisar a nadie */
static bool puede_pararse(float x, float y)
{
    for (int esquina = 0; esquina < 4; esquina++) {
        float esquina_x = x - MEDIO_CUERPO + (float)(esquina % 2) * 2 * MEDIO_CUERPO;
        float esquina_y = y - MEDIO_CUERPO + (float)(esquina / 2) * 2 * MEDIO_CUERPO;
        int col = fw_grid_col_at(mapa, esquina_x, esquina_y);
        int fila = fw_grid_row_at(mapa, esquina_x, esquina_y);
        if (!fw_grid_is(mapa, col, fila, PISABLE))
            return false;
    }
    for (int i = 0; i < VECINOS; i++) {
        if (fw_distance(x, y, vecinos[i].x, vecinos[i].y) < CASILLA - 2)
            return false;
    }
    return true;
}

static void mover_jugador(float dt)
{
    float paso_x = fw_axis_x() * VELOCIDAD * dt;
    float paso_y = fw_axis_y() * VELOCIDAD * dt;
    if (puede_pararse(jugador_x + paso_x, jugador_y))
        jugador_x += paso_x;
    if (puede_pararse(jugador_x, jugador_y + paso_y))
        jugador_y += paso_y;
}

/* El vecino mas cercano a distancia de charla, o -1 */
static int vecino_cercano(void)
{
    int cercano = -1;
    float mejor = ALCANCE_CHARLA;
    for (int i = 0; i < VECINOS; i++) {
        float distancia = fw_distance(jugador_x, jugador_y, vecinos[i].x, vecinos[i].y);
        if (distancia < mejor) {
            mejor = distancia;
            cercano = i;
        }
    }
    return cercano;
}

/* Hierbas y cofre: solo sirven con la mision empezada */
static void recoger_cosas(void)
{
    if (fw_quest_state(misiones, "hierbas") == FW_QUEST_ACTIVE) {
        for (int i = cantidad_hierbas - 1; i >= 0; i--) {
            if (fw_distance(jugador_x, jugador_y, hierbas_x[i], hierbas_y[i]) > 10)
                continue;
            fw_quest_advance(misiones, "hierbas", 1);
            fw_popup_add(hierbas_x[i], hierbas_y[i] - 8, "+1 hierba", FW_GREEN);
            cantidad_hierbas--;
            hierbas_x[i] = hierbas_x[cantidad_hierbas];         /* la ultima ocupa su lugar */
            hierbas_y[i] = hierbas_y[cantidad_hierbas];
        }
    }
    bool sobre_el_cofre = fw_distance(jugador_x, jugador_y, cofre_x, cofre_y) < 12;
    if (sobre_el_cofre && !cofre_abierto && fw_quest_state(misiones, "gema") == FW_QUEST_ACTIVE) {
        cofre_abierto = true;
        fw_quest_advance(misiones, "gema", 1);
        fw_popup_add(cofre_x, cofre_y - 8, "La gema!", FW_YELLOW);
    }
}

static void mostrar_aviso(const char *texto)
{
    snprintf(aviso, sizeof aviso, "%s", texto);
    aviso_tiempo = DURACION_AVISO;
}

/* Lo que la charla no sabe hacer sola lo pide con 'emit' */
static void atender_eventos(void)
{
    const char *evento = fw_dialog_next_event(charla);
    while (evento[0] != 0) {
        if (strcmp(evento, "abrir_puente") == 0)
            vecinos[2].y -= CASILLA;                            /* el guardia se corre */
        if (strcmp(evento, "fiesta") == 0)
            mostrar_aviso("Fiesta en el pueblo!");
        evento = fw_dialog_next_event(charla);
    }
}

/* Las misiones avisan cuando cambian (por el juego o por una charla) */
static void avisar_misiones(void)
{
    const char *cambio = fw_quests_next_change(misiones);
    while (cambio[0] != 0) {
        char texto[96];
        int estado_mision = fw_quest_state(misiones, cambio);
        const char *titulo = fw_quest_title(misiones, cambio);
        texto[0] = 0;
        if (estado_mision == FW_QUEST_ACTIVE)
            snprintf(texto, sizeof texto, "Mision nueva: %s", titulo);
        if (estado_mision == FW_QUEST_READY)
            snprintf(texto, sizeof texto, "Listo! Volve a entregarla");
        if (estado_mision == FW_QUEST_DONE)
            snprintf(texto, sizeof texto, "Mision cumplida: %s", titulo);
        if (texto[0] != 0)
            mostrar_aviso(texto);
        cambio = fw_quests_next_change(misiones);
    }
}

static void dibujar_mundo(void)
{
    fw_clear(FW_BLACK);
    fw_grid_draw(mapa);
    for (int i = 0; i < cantidad_hierbas; i++) {
        fw_fill_circle(hierbas_x[i], hierbas_y[i], 4, fw_rgb(60, 190, 70));
        fw_fill_circle(hierbas_x[i], hierbas_y[i] - 2, 2, FW_WHITE);
    }
    FwColor color_cofre = fw_rgb(150, 100, 40);
    if (cofre_abierto)
        color_cofre = fw_rgb(70, 50, 30);
    fw_fill_rect(cofre_x - 6, cofre_y - 4, 12, 9, color_cofre);
    for (int i = 0; i < VECINOS; i++) {
        const Vecino *vecino = &vecinos[i];
        fw_fill_rect(vecino->x - 6, vecino->y - 7, 12, 14, vecino->color);
        float ancho = (float)fw_text_width(FW_NONE, vecino->nombre);
        fw_draw_debug_text(vecino->nombre, vecino->x - ancho / 2, vecino->y - 18, FW_WHITE);
    }
    fw_fill_rect(jugador_x - MEDIO_CUERPO, jugador_y - MEDIO_CUERPO, 10, 10, fw_rgb(60, 140, 255));
    fw_popup_draw();
}

/* Las misiones con su estado y, si tienen contador, cuanto falta */
static void dibujar_diario(void)
{
    const char *const NOMBRE_ESTADO[] = { "", "en curso", "para entregar", "cumplida", "fallida" };
    float x = 90;
    float y = 40;
    fw_fill_rect(x, y, 300, 130, fw_rgba(20, 18, 30, 235));
    fw_draw_rect(x, y, 300, 130, fw_rgb(240, 200, 110));
    fw_draw_debug_text("DIARIO", x + 8, y + 8, fw_rgb(240, 200, 110));
    y += 24;
    int anotadas = 0;
    for (int i = 0; i < fw_quest_count(misiones); i++) {
        const char *mision = fw_quest_id(misiones, i);
        int estado_mision = fw_quest_state(misiones, mision);
        if (estado_mision == FW_QUEST_NONE)
            continue;
        char texto[128];
        const char *titulo = fw_quest_title(misiones, mision);
        snprintf(texto, sizeof texto, "%s (%s)", titulo, NOMBRE_ESTADO[estado_mision]);
        fw_draw_debug_text(texto, x + 8, y, FW_WHITE);
        y += 11;
        snprintf(texto, sizeof texto, "%s", fw_quest_description(misiones, mision));
        if (fw_quest_goal(misiones, mision) > 1)
            snprintf(texto, sizeof texto, "%s %d/%d", fw_quest_description(misiones, mision),
                     fw_quest_progress(misiones, mision), fw_quest_goal(misiones, mision));
        fw_draw_debug_text(texto, x + 16, y, fw_rgb(190, 185, 170));
        y += 16;
        anotadas++;
    }
    if (anotadas == 0)
        fw_draw_debug_text("Nada todavia. Habla con la gente.", x + 8, y, fw_rgb(190, 185, 170));
}

static void dibujar_interfaz(void)
{
    char texto[64];
    float oro = (float)fw_data_get_number(estado, "oro", 0);
    bool espada = fw_data_get_bool(estado, "espada", false);
    snprintf(texto, sizeof texto, "Oro %.0f   Espada: %s", oro, espada ? "si" : "no");
    fw_fill_rect(0, 256, ANCHO_PANTALLA, 14, FW_BLACK);
    fw_draw_debug_text(texto, 6, 259, fw_rgb(240, 210, 120));
    fw_draw_debug_text("E: hablar   J: diario", 300, 259, fw_rgb(160, 160, 160));
    int cercano = vecino_cercano();
    if (cercano >= 0 && !fw_dialog_is_active(charla)) {
        const Vecino *vecino = &vecinos[cercano];
        fw_draw_debug_text("E", vecino->x - 4, vecino->y - 30, FW_YELLOW);
    }
    if (aviso_tiempo > 0) {
        float ancho = (float)fw_text_width(FW_NONE, aviso);
        float x = (ANCHO_PANTALLA - ancho) / 2;
        fw_fill_rect(x - 8, 6, ancho + 16, 18, fw_rgba(20, 18, 30, 220));
        fw_draw_debug_text(aviso, x, 11, fw_rgb(255, 230, 140));
    }
    if (diario_abierto)
        dibujar_diario();
    fw_dialog_draw(charla, FW_NONE, 8, 160, ANCHO_PANTALLA - 16, 92);
}

int main(void)
{
    if (!fw_init("36 - Pueblo y dialogos", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
    cargar_mapa();
    cargar_historia();

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada: mientras hay charla, la caja se queda con las teclas */
        bool hablando = fw_dialog_update(charla);
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
        if (!hablando) {
            int cercano = vecino_cercano();
            if (fw_was_key_pressed(FW_KEY_J)) diario_abierto = !diario_abierto;
            if (fw_was_key_pressed(FW_KEY_E) && cercano >= 0) {
                diario_abierto = false;
                fw_dialog_start(charla, vecinos[cercano].nodo);
            }
        }

        /* logica */
        if (!hablando)
            mover_jugador(dt);
        recoger_cosas();
        atender_eventos();
        avisar_misiones();
        aviso_tiempo -= dt;

        /* dibujo */
        dibujar_mundo();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
