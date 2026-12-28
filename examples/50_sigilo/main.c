/*
 * Ejemplo 50 - Sigilo: guardias que ven, oyen y piensan
 *
 * Hay que llegar al cofre sin que te atrapen. Cada guardia mira hacia
 * adelante con un cono que las paredes tapan (fw_senses) y decide que hacer
 * con un cerebro de estados (fw_brain): patrulla, sospecha cuando algo le
 * llama la atencion, persigue cuando esta seguro y, si te pierde, busca en
 * el ultimo lugar donde te vio. Correr hace ruido; una piedra tirada lejos
 * los distrae.
 *
 *   WASD / flechas   caminar
 *   Shift            correr (se oye de lejos)
 *   Click            tirar una piedra (ruido donde cae)
 *   Esc              salir
 *
 * Arte: 0x72, "16x16 DungeonTileset II" (CC0).
 *
 * Novedades: fw_brain_create, fw_brain_free, fw_brain_add_transition,
 * fw_brain_set_number, fw_brain_set_bool, fw_brain_number, fw_brain_update,
 * fw_brain_go, fw_brain_state, fw_brain_previous, fw_brain_is,
 * fw_brain_entered, fw_brain_time, fw_senses_create, fw_senses_free,
 * fw_senses_set_walls, fw_senses_set_near, fw_senses_set_memory,
 * fw_senses_set_alert_speed, fw_senses_set_view, fw_senses_update, fw_senses_sees,
 * fw_senses_heard, fw_senses_awareness, fw_senses_alerted, fw_senses_remembers,
 * fw_senses_last_x, fw_senses_last_y, fw_senses_last_age, fw_senses_forget,
 * fw_senses_noise, fw_senses_draw.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define ANCHO_PANTALLA  320
#define ALTO_PANTALLA   192
#define ZOOM_VENTANA    4
#define BALDOSA         16
#define CAMINAR         35      /* pixeles por segundo */
#define CORRER          70
#define RUIDO_CAMINAR   24      /* radio del ruido de un paso */
#define RUIDO_CORRER    110
#define RUIDO_PIEDRA    150
#define PASO            0.3f    /* segundos entre pasos */
#define GUARDIAS        2
#define VISTA           90      /* alcance de la vista, en pixeles */
#define ANGULO_VISTA    80      /* grados */
#define ATRAPA          11      /* tan cerca te agarran */
#define PISABLE         ".JT"

/* '#' pared, 'J' donde empezas, 'T' el cofre */
static const char *MAPA =
    "####################\n"
    "#......#..........T#\n"
    "#......#...####....#\n"
    "#..##..#...#.......#\n"
    "#..##......#..##...#\n"
    "#..........#..##...#\n"
    "#.....######.......#\n"
    "#..................#\n"
    "#..####.....####...#\n"
    "#..#..........#....#\n"
    "#J.#..........#....#\n"
    "####################\n";

typedef struct Guardia {
    float      x, y;
    float      mira;                /* grados: 0 = derecha, 90 = abajo */
    FwBrain    cerebro;
    FwSenses   ojos;
    FwAnimator anim;
    int        ronda[4][2];         /* casillas de la patrulla */
    int        puntos;
    int        siguiente;
} Guardia;

static FwGrid     mapa;
static FwTexture  hoja_caballero;
static FwTexture  hoja_guardia;
static FwAnimator caballero;
static Guardia    guardias[GUARDIAS];
static float      jugador_x, jugador_y;
static float      hasta_el_paso;
static float      piedra_x, piedra_y;
static float      piedra_tiempo;     /* segundos que se ve la onda de la piedra */
static const char *cartel = "";
static float      cartel_tiempo;

static float centro(int casilla) { return casilla * BALDOSA + BALDOSA / 2.0f; }

static int es_pisable(float x, float y)
{
    return fw_grid_is(mapa, fw_grid_col_at(mapa, x, y), fw_grid_row_at(mapa, x, y), PISABLE);
}

/* El cerebro de un guardia: cuando pasa de un estado a otro */
static FwBrain armar_cerebro(void)
{
    FwBrain cerebro = fw_brain_create("patrulla");
    fw_brain_add_transition(cerebro, "patrulla", "persigue", "alerta >= 1");
    fw_brain_add_transition(cerebro, "patrulla", "sospecha", "alerta > 0.3 || oye");
    fw_brain_add_transition(cerebro, "sospecha", "persigue", "alerta >= 1");
    fw_brain_add_transition(cerebro, "sospecha", "patrulla", "alerta < 0.1 && time > 3");
    fw_brain_add_transition(cerebro, "persigue", "busca", "!ve");
    fw_brain_add_transition(cerebro, "busca", "persigue", "ve && alerta >= 1");
    fw_brain_add_transition(cerebro, "busca", "sospecha", "oye");
    fw_brain_add_transition(cerebro, "busca", "patrulla", "time > 6 || !recuerda");
    return cerebro;
}

static void agregar_guardia(int indice, const int ronda[][2], int puntos)
{
    Guardia *g = &guardias[indice];
    g->puntos = puntos;
    for (int i = 0; i < puntos; i++) {
        g->ronda[i][0] = ronda[i][0];
        g->ronda[i][1] = ronda[i][1];
    }
    g->cerebro = armar_cerebro();
    g->ojos = fw_senses_create(VISTA, ANGULO_VISTA, 1);
    fw_senses_set_walls(g->ojos, mapa, "#");
    fw_senses_set_near(g->ojos, 14);             /* pegado a el, te nota aunque no mire */
    fw_senses_set_memory(g->ojos, 10);
    fw_senses_set_alert_speed(g->ojos, 1.2f, 0.2f);
    g->anim = fw_anim_create(hoja_guardia, 16, 16);
    fw_anim_add(g->anim, "quieto", 0, 4, 5, FW_TRUE);
    fw_anim_add(g->anim, "correr", 4, 4, 9, FW_TRUE);
    fw_anim_set_origin(g->anim, 8, 14);
}

/* Todos a su lugar: al empezar, al ser atrapado o al llegar al cofre */
static void empezar(void)
{
    jugador_x = centro(fw_grid_find_col(mapa, "J"));
    jugador_y = centro(fw_grid_find_row(mapa, "J"));
    for (int i = 0; i < GUARDIAS; i++) {
        Guardia *g = &guardias[i];
        g->x = centro(g->ronda[0][0]);
        g->y = centro(g->ronda[0][1]);
        g->siguiente = 1;
        g->mira = 0;
        fw_senses_forget(g->ojos);
        fw_brain_go(g->cerebro, "patrulla");
    }
}

static void avisar(const char *texto)
{
    cartel = texto;
    cartel_tiempo = 2.5f;
}

/* ---- Jugador ---------------------------------------------------------------- */

static void mover_jugador(float dt)
{
    int corre = fw_is_key_down(FW_KEY_LSHIFT);
    float velocidad = corre ? CORRER : CAMINAR;
    float nuevo_x = jugador_x + fw_axis_x() * velocidad * dt;
    float nuevo_y = jugador_y + fw_axis_y() * velocidad * dt;
    if (es_pisable(nuevo_x, jugador_y))
        jugador_x = nuevo_x;
    if (es_pisable(jugador_x, nuevo_y))
        jugador_y = nuevo_y;

    int camina = fw_axis_x() != 0 || fw_axis_y() != 0;
    fw_anim_play(caballero, camina ? "correr" : "quieto");
    hasta_el_paso -= dt;
    if (camina && hasta_el_paso <= 0) {          /* cada paso hace ruido */
        hasta_el_paso = PASO;
        fw_senses_noise(jugador_x, jugador_y, corre ? RUIDO_CORRER : RUIDO_CAMINAR);
    }
}

static void tirar_piedra(void)
{
    piedra_x = fw_mouse_x();
    piedra_y = fw_mouse_y();
    piedra_tiempo = 0.6f;
    fw_senses_noise(piedra_x, piedra_y, RUIDO_PIEDRA);
}

/* ---- Guardias ---------------------------------------------------------------- */

/* Camina hacia un punto por el mapa (A*), girando de a poco. true = llego */
static int caminar_hacia(Guardia *g, float x, float y, float velocidad, float dt)
{
    float distancia = fw_distance(g->x, g->y, x, y);
    if (distancia < 2)
        return 1;
    float paso_x = x;
    float paso_y = y;
    int desde_col = fw_grid_col_at(mapa, g->x, g->y);
    int desde_fila = fw_grid_row_at(mapa, g->x, g->y);
    int hasta_col = fw_grid_col_at(mapa, x, y);
    int hasta_fila = fw_grid_row_at(mapa, x, y);
    int pasos = fw_grid_find_path(mapa, desde_col, desde_fila, hasta_col, hasta_fila,
                                  PISABLE, FW_FALSE);
    if (pasos > 1) {
        paso_x = centro(fw_path_col(0));
        paso_y = centro(fw_path_row(0));
    }
    float hacia = fw_angle_to(g->x, g->y, paso_x, paso_y);
    g->mira = fw_rotate_towards(g->mira, hacia, 360 * dt);
    float avance = fminf(velocidad * dt, fw_distance(g->x, g->y, paso_x, paso_y));
    g->x += fw_dir_x(hacia) * avance;
    g->y += fw_dir_y(hacia) * avance;
    return 0;
}

/* Lo que hace en cada estado */
static void actuar(Guardia *g, float dt)
{
    float ultimo_x = fw_senses_last_x(g->ojos);
    float ultimo_y = fw_senses_last_y(g->ojos);
    int camina = 1;

    if (fw_brain_is(g->cerebro, "patrulla")) {
        float x = centro(g->ronda[g->siguiente][0]);
        float y = centro(g->ronda[g->siguiente][1]);
        if (caminar_hacia(g, x, y, 25, dt))
            g->siguiente = (g->siguiente + 1) % g->puntos;
    } else if (fw_brain_is(g->cerebro, "sospecha")) {
        /* primero se da vuelta a mirar; despues se acerca despacio */
        float hacia = fw_angle_to(g->x, g->y, ultimo_x, ultimo_y);
        g->mira = fw_rotate_towards(g->mira, hacia, 180 * dt);
        camina = fw_brain_time(g->cerebro) > 1;
        if (camina)
            caminar_hacia(g, ultimo_x, ultimo_y, 15, dt);
    } else if (fw_brain_is(g->cerebro, "persigue")) {
        caminar_hacia(g, jugador_x, jugador_y, 52, dt);
    } else {                                      /* busca: va y mira alrededor */
        if (caminar_hacia(g, ultimo_x, ultimo_y, 32, dt)) {
            g->mira += 120 * dt;
            camina = 0;
        }
    }
    fw_anim_play(g->anim, camina ? "correr" : "quieto");

    /* al entrar a un estado: persiguiendo mira mas lejos y mas abierto */
    if (fw_brain_entered(g->cerebro)) {
        if (fw_brain_is(g->cerebro, "persigue")) {
            fw_senses_set_view(g->ojos, VISTA * 1.4f, 120);
            fw_camera_shake(1.5f, 0.2f);
        }
        if (fw_brain_is(g->cerebro, "patrulla"))
            fw_senses_set_view(g->ojos, VISTA, ANGULO_VISTA);
    }
}

static void pensar(Guardia *g, float dt)
{
    fw_senses_update(g->ojos, g->x, g->y, g->mira, jugador_x, jugador_y, dt);
    fw_brain_set_number(g->cerebro, "alerta", fw_senses_awareness(g->ojos));
    fw_brain_set_bool(g->cerebro, "ve", fw_senses_sees(g->ojos));
    fw_brain_set_bool(g->cerebro, "oye", fw_senses_heard(g->ojos));
    fw_brain_set_bool(g->cerebro, "recuerda", fw_senses_remembers(g->ojos));
    fw_brain_update(g->cerebro, dt);
    actuar(g, dt);
    if (fw_distance(g->x, g->y, jugador_x, jugador_y) < ATRAPA) {
        avisar("Te atraparon");
        empezar();
    }
}

/* ---- Dibujo ------------------------------------------------------------------ */

static void dibujar_mapa(void)
{
    for (int fila = 0; fila < fw_grid_rows(mapa); fila++) {
        for (int col = 0; col < fw_grid_cols(mapa); col++) {
            int tipo = fw_grid_get(mapa, col, fila);
            FwColor color = (col + fila) % 2 ? fw_rgb(44, 42, 50) : fw_rgb(40, 38, 46);
            if (tipo == '#')
                color = fw_rgb(84, 78, 92);
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color);
            if (tipo == 'T')
                fw_fill_rect(col * BALDOSA + 3, fila * BALDOSA + 5, 10, 8, fw_rgb(220, 170, 60));
        }
    }
}

/* El cono va de verde (tranquilo) a rojo (seguro de que te vio) */
static void dibujar_guardia(const Guardia *g)
{
    float alerta = fw_senses_awareness(g->ojos);
    FwColor color = fw_color_lerp(fw_rgba(90, 200, 120, 45), fw_rgba(240, 60, 40, 90), alerta);
    fw_senses_draw(g->ojos, g->x, g->y, g->mira, color);
    int espejo = fw_dir_x(g->mira) < 0 ? FW_FLIP_H : FW_FLIP_NONE;
    fw_anim_draw(g->anim, roundf(g->x), roundf(g->y), espejo);
    const char *icono = "";
    FwColor icono_color = FW_YELLOW;
    if (fw_brain_is(g->cerebro, "sospecha"))
        icono = "?";
    if (fw_brain_is(g->cerebro, "busca")) {
        icono = "?";
        icono_color = fw_rgb(255, 150, 40);
    }
    if (fw_brain_is(g->cerebro, "persigue")) {
        icono = "!";
        icono_color = fw_rgb(255, 60, 50);
    }
    fw_draw_debug_text(icono, roundf(g->x) - 3, roundf(g->y) - 26, icono_color);
}

/* Arriba, lo que piensa cada guardia */
static void dibujar_estado(int indice)
{
    const Guardia *g = &guardias[indice];
    char texto[96];
    double alerta = fw_brain_number(g->cerebro, "alerta");
    snprintf(texto, sizeof texto, "%d: %s <- %s %.2f", indice + 1, fw_brain_state(g->cerebro),
             fw_brain_previous(g->cerebro), alerta);
    FwColor color = fw_senses_alerted(g->ojos) ? fw_rgb(255, 90, 70) : fw_rgb(200, 200, 210);
    fw_draw_debug_text(texto, 4, 2 + indice * 9, color);
    if (fw_senses_remembers(g->ojos)) {
        snprintf(texto, sizeof texto, "hace %.1fs", fw_senses_last_age(g->ojos));
        fw_draw_debug_text(texto, 240, 2 + indice * 9, fw_rgb(150, 150, 160));
    }
}

static void dibujar_interfaz(void)
{
    for (int i = 0; i < GUARDIAS; i++)
        dibujar_estado(i);
    FwColor gris = fw_rgb(150, 150, 160);
    fw_draw_debug_text("Shift: correr  Click: piedra", 4, ALTO_PANTALLA - 10, gris);
    if (cartel_tiempo > 0)
        fw_draw_debug_text(cartel, ANCHO_PANTALLA / 2 - 48, ALTO_PANTALLA / 2, FW_WHITE);
    if (piedra_tiempo > 0) {                       /* la onda del ruido de la piedra */
        float radio = (0.6f - piedra_tiempo) * 60;
        fw_draw_circle(piedra_x, piedra_y, radio, fw_rgba(255, 255, 255, 140));
    }
}

int main(void)
{
    int ancho_ventana = ANCHO_PANTALLA * ZOOM_VENTANA;
    int alto_ventana = ALTO_PANTALLA * ZOOM_VENTANA;
    if (!fw_init("50 - Sigilo", ancho_ventana, alto_ventana, 0))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL);
    mapa = fw_grid_from_text(MAPA);
    fw_grid_set_cell_size(mapa, BALDOSA, BALDOSA);
    hoja_caballero = fw_texture_load("assets/caballero.png");
    hoja_guardia = fw_texture_load("assets/esqueleto.png");
    caballero = fw_anim_create(hoja_caballero, 16, 28);
    fw_anim_add(caballero, "quieto", 0, 4, 6, FW_TRUE);
    fw_anim_add(caballero, "correr", 4, 4, 12, FW_TRUE);
    fw_anim_set_origin(caballero, 8, 26);

    static const int ronda_pasillo[][2] = { { 4, 7 }, { 17, 7 } };
    static const int ronda_salas[][2] = { { 9, 1 }, { 16, 1 }, { 16, 5 }, { 9, 5 } };
    agregar_guardia(0, ronda_pasillo, 2);
    agregar_guardia(1, ronda_salas, 4);
    empezar();

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT))
            tirar_piedra();

        /* logica */
        mover_jugador(dt);
        for (int i = 0; i < GUARDIAS; i++)
            pensar(&guardias[i], dt);
        if (fw_grid_is(mapa, fw_grid_col_at(mapa, jugador_x, jugador_y),
                       fw_grid_row_at(mapa, jugador_x, jugador_y), "T")) {
            avisar("El cofre es tuyo!");
            empezar();
        }
        cartel_tiempo -= dt;
        piedra_tiempo -= dt;

        /* dibujo */
        fw_clear(FW_BLACK);
        dibujar_mapa();
        for (int i = 0; i < GUARDIAS; i++)
            dibujar_guardia(&guardias[i]);
        fw_anim_draw(caballero, roundf(jugador_x), roundf(jugador_y), FW_FLIP_NONE);

        /* interfaz */
        dibujar_interfaz();
    }

    for (int i = 0; i < GUARDIAS; i++) {
        fw_brain_free(guardias[i].cerebro);
        fw_senses_free(guardias[i].ojos);
    }
    fw_shutdown();
    return 0;
}
