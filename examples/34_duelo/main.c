/*
 * Ejemplo 34 - Duelo en la cripta (combate de accion)
 *
 * Un duelo contra el Centinela de ceniza en una cripta isometrica. Cada
 * ataque suyo se ve venir (se ilumina) y se contrarresta distinto.
 *
 *   WASD / flechas     moverse
 *   Mouse              hacia donde mira
 *   Click izquierdo    tajo
 *   R                  golpe especial (lento, rompe el equilibrio)
 *   Click derecho      guardia (mantener)
 *   Q                  desviar (parry) justo antes del golpe
 *   Espacio            rodar (no te toca nada)
 *   F                  saltar (los barridos pasan por abajo)
 *   E                  bola de fuego (gasta mana)
 *   1                  tomar un frasco de vida
 *   Enter              empezar de nuevo
 *
 * Tajo amarillo: se desvia o se bloquea. Mazazo rojo: no se bloquea, hay que
 * rodar. Barrido azul: se salta. La espalda del Centinela es su punto debil
 * y, aturdido (desviado o sin equilibrio), recibe golpes criticos.
 *
 * Novedades: fw_move_set, fw_move_set_cost, fw_move_set_damage,
 * fw_move_set_low, fw_move_set_unblockable, fw_fighter_create,
 * fw_fighter_free, fw_fighter_set_position, fw_fighter_set_facing,
 * fw_fighter_facing, fw_fighter_set_resource, fw_fighter_resource,
 * fw_fighter_resource_max, fw_fighter_start, fw_fighter_phase,
 * fw_fighter_move, fw_fighter_phase_progress, fw_fighter_entered,
 * fw_fighter_is_free, fw_fighter_set_blocking, fw_fighter_is_blocking,
 * fw_fighter_set_guard, fw_fighter_set_weak_spot, fw_fighter_set_stagger,
 * fw_fighter_hit, fw_fighter_damage, fw_fighter_last_damage,
 * fw_fighter_last_multiplier, fw_fighter_health, fw_fighter_max_health,
 * fw_fighter_heal, fw_fighter_is_dead, fw_angle_difference, fw_rotate_towards.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO_PANTALLA     480     /* pantalla logica */
#define ALTO_PANTALLA      270
#define ANCHO_CASILLA      32      /* pixeles del rombo */
#define ALTO_CASILLA       16
#define LADO_ARENA         14      /* casillas, con la pared del borde */
#define VELOCIDAD_HEROE    3.2f    /* casillas por segundo */
#define VELOCIDAD_RODANDO  7.0f
#define VELOCIDAD_JEFE     1.5f
#define GIRO_JEFE          110     /* grados por segundo: por eso se le llega a la espalda */
#define ALCANCE_HEROE      1.5f    /* casillas */
#define ALCANCE_JEFE       1.8f
#define FRENTE             70      /* grados a cada lado: lo que alcanza un golpe */
#define SEPARACION         0.9f    /* casillas: no se pisan */
#define FRASCOS            3
#define CURA_FRASCO        45
#define MAX_BOLAS          8
#define VELOCIDAD_BOLA     6.0f
#define DANO_BOLA          25
#define ALTO_SALTO         18      /* pixeles */
#define PI                 3.14159265f

/* Movimientos: el numero es del juego, de 0 a 63 */
enum {
    TAJO, ESPECIAL, RODAR, DESVIAR, SALTAR, HECHIZO,    /* del heroe */
    JEFE_TAJO, JEFE_MAZAZO, JEFE_BARRIDO                /* del Centinela */
};

typedef struct {
    float col, fila;
    float paso_col, paso_fila;    /* casillas por segundo */
    bool  activa;
} Bola;

static FwGrid    arena;
static FwFighter heroe;
static FwFighter jefe;
static float     heroe_col, heroe_fila;
static float     jefe_col, jefe_fila;
static float     rodar_col, rodar_fila;    /* hacia donde rueda */
static float     pausa_jefe;               /* segundos hasta su proximo ataque */
static int       frascos_quedan;
static Bola      bolas[MAX_BOLAS];

static void preparar_movimientos(void)
{
    /*                     tipo                 prepara activo recupera (segundos) */
    fw_move_set(TAJO,      FW_MOVE_ATTACK,      0.12f, 0.12f, 0.30f);
    fw_move_set(ESPECIAL,  FW_MOVE_ATTACK,      0.45f, 0.15f, 0.50f);
    fw_move_set(RODAR,     FW_MOVE_DODGE,       0.00f, 0.35f, 0.15f);
    fw_move_set(DESVIAR,   FW_MOVE_PARRY,       0.05f, 0.20f, 0.40f);
    fw_move_set(SALTAR,    FW_MOVE_JUMP,        0.05f, 0.45f, 0.10f);
    fw_move_set(HECHIZO,   FW_MOVE_CAST,        0.30f, 0.05f, 0.30f);
    fw_move_set_cost(TAJO, FW_RES_STAMINA, 18);
    fw_move_set_cost(ESPECIAL, FW_RES_STAMINA, 40);
    fw_move_set_cost(RODAR, FW_RES_STAMINA, 20);
    fw_move_set_cost(DESVIAR, FW_RES_STAMINA, 10);
    fw_move_set_cost(SALTAR, FW_RES_STAMINA, 15);
    fw_move_set_cost(HECHIZO, FW_RES_MANA, 30);
    fw_move_set_damage(TAJO, 12, 15);              /* dano y dano al equilibrio */
    fw_move_set_damage(ESPECIAL, 30, 45);

    fw_move_set(JEFE_TAJO,    FW_MOVE_ATTACK, 0.60f, 0.15f, 0.60f);
    fw_move_set(JEFE_MAZAZO,  FW_MOVE_ATTACK, 1.00f, 0.20f, 0.90f);
    fw_move_set(JEFE_BARRIDO, FW_MOVE_ATTACK, 0.70f, 0.25f, 0.70f);
    fw_move_set_damage(JEFE_TAJO, 18, 20);
    fw_move_set_damage(JEFE_MAZAZO, 35, 40);
    fw_move_set_damage(JEFE_BARRIDO, 22, 20);
    fw_move_set_unblockable(JEFE_MAZAZO, FW_TRUE);
    fw_move_set_low(JEFE_BARRIDO, FW_TRUE);
}

/* Una sala cuadrada con cuatro columnas */
static void preparar_arena(void)
{
    arena = fw_grid_create(LADO_ARENA, LADO_ARENA, '#');
    fw_grid_set_shape(arena, FW_GRID_ISO);
    fw_grid_set_cell_size(arena, ANCHO_CASILLA, ALTO_CASILLA);
    fw_grid_fill_area(arena, 1, 1, LADO_ARENA - 2, LADO_ARENA - 2, '.');
    fw_grid_set(arena, 4, 4, '#');
    fw_grid_set(arena, 9, 4, '#');
    fw_grid_set(arena, 4, 9, '#');
    fw_grid_set(arena, 9, 9, '#');
    fw_grid_set_color(arena, ".", fw_rgb(62, 58, 66));
    fw_grid_set_color(arena, "#", fw_rgb(30, 28, 34));
}

static void empezar_duelo(void)
{
    if (heroe) {
        fw_fighter_free(heroe);
        fw_fighter_free(jefe);
    }
    heroe = fw_fighter_create(100);
    fw_fighter_set_resource(heroe, FW_RES_STAMINA, 100, 45, 0.5f);   /* max, por segundo, espera */
    fw_fighter_set_resource(heroe, FW_RES_MANA, 100, 6, 1);
    fw_fighter_set_resource(heroe, FW_RES_POISE, 30, 20, 1);
    fw_fighter_set_stagger(heroe, 0.8f, 1.5f);
    fw_fighter_set_guard(heroe, 140, 0.15f);       /* arco de la guardia y cuanto dano pasa */

    jefe = fw_fighter_create(300);
    fw_fighter_set_resource(jefe, FW_RES_POISE, 100, 15, 2);
    fw_fighter_set_stagger(jefe, 2.0f, 3.0f);      /* aturdido 2 s, golpes por 3 */
    fw_fighter_set_weak_spot(jefe, 180, 100, 2);   /* la espalda: dano doble */

    heroe_col = 3;
    heroe_fila = 10;
    jefe_col = 9.5f;
    jefe_fila = 3.5f;
    fw_fighter_set_facing(jefe, fw_angle_to(jefe_col, jefe_fila, heroe_col, heroe_fila));
    pausa_jefe = 1.5f;
    frascos_quedan = FRASCOS;
    for (int i = 0; i < MAX_BOLAS; i++)
        bolas[i].activa = false;
}

/* Los numeros y avisos salen arriba de quien recibe */
static void mostrar(float col, float fila, const char *texto, FwColor color, float escala)
{
    float x = fw_iso_to_world_x(col, fila, 0);
    float y = fw_iso_to_world_y(col, fila, 34);
    fw_popup_add_ex(x, y, texto, color, escala);
}

/* Que paso con un golpe, en pantalla */
static void avisar(int resultado, FwFighter quien, float col, float fila)
{
    char texto[32];
    int dano = (int)(fw_fighter_last_damage(quien) + 0.5f);
    FwColor color = quien == heroe ? FW_RED : FW_WHITE;
    switch (resultado) {
    case FW_HIT_DODGED:
        mostrar(col, fila, "esquivado", fw_rgb(170, 170, 190), 1);
        break;
    case FW_HIT_PARRIED:
        mostrar(col, fila, "desviado!", FW_YELLOW, 1.5f);
        fw_camera_shake(3, 0.15f);
        break;
    case FW_HIT_BLOCKED:
        snprintf(texto, sizeof texto, "bloqueado %d", dano);
        mostrar(col, fila, texto, fw_rgb(140, 190, 255), 1);
        break;
    case FW_HIT_TAKEN:
    case FW_HIT_STAGGERED:
    case FW_HIT_KILLED:
        snprintf(texto, sizeof texto, "%d", dano);
        if (fw_fighter_last_multiplier(quien) > 1) {
            snprintf(texto, sizeof texto, "%d critico!", dano);
            color = fw_rgb(255, 150, 40);
        }
        mostrar(col, fila, texto, color, resultado == FW_HIT_TAKEN ? 1 : 1.5f);
        if (resultado == FW_HIT_STAGGERED)
            mostrar(col, fila - 0.6f, "aturdido", fw_rgb(200, 200, 255), 1);
        fw_camera_shake(resultado == FW_HIT_TAKEN ? 2 : 5, 0.2f);
        break;
    default:
        break;
    }
}

/* Mueve si la casilla de destino es piso: primero en columnas, despues en filas */
static void mover(float *col, float *fila, float paso_col, float paso_fila)
{
    if (fw_grid_is(arena, (int)floorf(*col + paso_col), (int)floorf(*fila), "."))
        *col += paso_col;
    if (fw_grid_is(arena, (int)floorf(*col), (int)floorf(*fila + paso_fila), "."))
        *fila += paso_fila;
}

/* Las flechas mueven en la pantalla: hay que pasarlas a columnas y filas */
static void mover_heroe(float dt)
{
    float derecha = fw_axis_x();
    float abajo = fw_axis_y();
    float paso_col = derecha + abajo;
    float paso_fila = abajo - derecha;
    float largo = sqrtf(paso_col * paso_col + paso_fila * paso_fila);
    if (largo > 0) {
        paso_col /= largo;
        paso_fila /= largo;
    }
    if (fw_fighter_move(heroe) == RODAR) {
        float paso = VELOCIDAD_RODANDO * dt;
        mover(&heroe_col, &heroe_fila, rodar_col * paso, rodar_fila * paso);
        return;
    }
    float velocidad = VELOCIDAD_HEROE;
    if (fw_fighter_is_blocking(heroe))
        velocidad = VELOCIDAD_HEROE / 2;           /* con la guardia, despacio */
    else if (!fw_fighter_is_free(heroe))
        return;
    mover(&heroe_col, &heroe_fila, paso_col * velocidad * dt, paso_fila * velocidad * dt);

    /* para rodar: hacia donde camina o, quieto, hacia donde mira */
    if (largo > 0) {
        rodar_col = paso_col;
        rodar_fila = paso_fila;
    } else {
        rodar_col = fw_dir_x(fw_fighter_facing(heroe));
        rodar_fila = fw_dir_y(fw_fighter_facing(heroe));
    }
}

/* Mira hacia el mouse (no se puede girar en medio de un golpe) */
static void apuntar_heroe(void)
{
    if (!fw_fighter_is_free(heroe))
        return;
    float mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
    float mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
    float col = fw_iso_col_at(mouse_x, mouse_y);
    float fila = fw_iso_row_at(mouse_x, mouse_y);
    fw_fighter_set_facing(heroe, fw_angle_to(heroe_col, heroe_fila, col, fila));
}

static void tomar_frasco(void)
{
    if (frascos_quedan == 0 || !fw_fighter_is_free(heroe))
        return;
    frascos_quedan--;
    fw_fighter_heal(heroe, CURA_FRASCO);
    mostrar(heroe_col, heroe_fila, "+45", fw_rgb(90, 230, 110), 1);
}

static void acciones_del_heroe(void)
{
    if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) fw_fighter_start(heroe, TAJO);
    if (fw_was_key_pressed(FW_KEY_R))        fw_fighter_start(heroe, ESPECIAL);
    if (fw_was_key_pressed(FW_KEY_Q))        fw_fighter_start(heroe, DESVIAR);
    if (fw_was_key_pressed(FW_KEY_SPACE))    fw_fighter_start(heroe, RODAR);
    if (fw_was_key_pressed(FW_KEY_F))        fw_fighter_start(heroe, SALTAR);
    if (fw_was_key_pressed(FW_KEY_E))        fw_fighter_start(heroe, HECHIZO);
    if (fw_was_key_pressed(FW_KEY_1))        tomar_frasco();
    fw_fighter_set_blocking(heroe, fw_is_mouse_down(FW_MOUSE_RIGHT));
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

static void lanzar_bola(void)
{
    for (int i = 0; i < MAX_BOLAS; i++) {
        if (bolas[i].activa)
            continue;
        float mira = fw_fighter_facing(heroe);
        bolas[i].col = heroe_col + fw_dir_x(mira) * 0.5f;
        bolas[i].fila = heroe_fila + fw_dir_y(mira) * 0.5f;
        bolas[i].paso_col = fw_dir_x(mira) * VELOCIDAD_BOLA;
        bolas[i].paso_fila = fw_dir_y(mira) * VELOCIDAD_BOLA;
        bolas[i].activa = true;
        return;
    }
}

static void golpes_del_heroe(void)
{
    if (fw_fighter_entered(heroe, FW_PHASE_ACTIVE) && fw_fighter_move(heroe) == HECHIZO)
        lanzar_bola();
    if (!alcanza(heroe_col, heroe_fila, heroe, jefe_col, jefe_fila, ALCANCE_HEROE))
        return;
    int resultado = fw_fighter_hit(heroe, jefe);    /* nada si no esta pegando o ya le pego */
    avisar(resultado, jefe, jefe_col, jefe_fila);
}

static void mover_bolas(float dt)
{
    for (int i = 0; i < MAX_BOLAS; i++) {
        Bola *bola = &bolas[i];
        if (!bola->activa)
            continue;
        bola->col += bola->paso_col * dt;
        bola->fila += bola->paso_fila * dt;
        if (!fw_grid_is(arena, (int)floorf(bola->col), (int)floorf(bola->fila), ".")) {
            bola->activa = false;                  /* choco con una pared */
            continue;
        }
        if (fw_distance(bola->col, bola->fila, jefe_col, jefe_fila) < 0.6f) {
            int resultado = fw_fighter_damage(jefe, bola->col, bola->fila, DANO_BOLA, 30, FW_FALSE);
            avisar(resultado, jefe, jefe_col, jefe_fila);
            bola->activa = false;
        }
    }
}

/* Gira de a poco hacia el heroe, se acerca y ataca cada tanto */
static void pensar_jefe(float dt)
{
    if (fw_fighter_is_dead(jefe) || fw_fighter_is_dead(heroe))
        return;
    float hacia_heroe = fw_angle_to(jefe_col, jefe_fila, heroe_col, heroe_fila);
    int fase = fw_fighter_phase(jefe);
    if (fase == FW_PHASE_NONE || fase == FW_PHASE_WINDUP) {
        float mira = fw_rotate_towards(fw_fighter_facing(jefe), hacia_heroe, GIRO_JEFE * dt);
        fw_fighter_set_facing(jefe, mira);
    }
    pausa_jefe -= dt;
    if (!fw_fighter_is_free(jefe))
        return;
    float distancia = fw_distance(jefe_col, jefe_fila, heroe_col, heroe_fila);
    if (distancia > ALCANCE_JEFE - 0.3f) {
        float paso = VELOCIDAD_JEFE * dt;
        mover(&jefe_col, &jefe_fila, fw_dir_x(hacia_heroe) * paso, fw_dir_y(hacia_heroe) * paso);
        return;
    }
    if (pausa_jefe > 0)
        return;
    int ataque = fw_random_pick("50,25,25");       /* tajo, mazazo, barrido */
    fw_fighter_start(jefe, JEFE_TAJO + ataque);
    pausa_jefe = fw_random_float(0.3f, 1.2f);
}

static void golpes_del_jefe(void)
{
    if (!alcanza(jefe_col, jefe_fila, jefe, heroe_col, heroe_fila, ALCANCE_JEFE))
        return;
    int resultado = fw_fighter_hit(jefe, heroe);
    avisar(resultado, heroe, heroe_col, heroe_fila);
    if (resultado == FW_HIT_PARRIED)
        avisar(resultado, jefe, jefe_col, jefe_fila);
}

/* No se pisan: el heroe se corre */
static void separar(void)
{
    float distancia = fw_distance(heroe_col, heroe_fila, jefe_col, jefe_fila);
    if (distancia >= SEPARACION || distancia == 0)
        return;
    float falta = SEPARACION - distancia;
    float hacia_afuera = fw_angle_to(jefe_col, jefe_fila, heroe_col, heroe_fila);
    mover(&heroe_col, &heroe_fila, fw_dir_x(hacia_afuera) * falta, fw_dir_y(hacia_afuera) * falta);
}

/* El color del Centinela avisa que ataque prepara */
static FwColor color_del_jefe(void)
{
    FwColor normal = fw_rgb(120, 40, 40);
    int fase = fw_fighter_phase(jefe);
    if (fw_fighter_is_dead(jefe))
        return fw_rgb(50, 45, 45);
    if (fase == FW_PHASE_STAGGER)
        return fw_rgb(130, 130, 170);
    if (fase != FW_PHASE_WINDUP)
        return normal;
    FwColor aviso = FW_YELLOW;
    if (fw_fighter_move(jefe) == JEFE_MAZAZO)
        aviso = FW_RED;
    if (fw_fighter_move(jefe) == JEFE_BARRIDO)
        aviso = fw_rgb(70, 140, 255);
    return fw_color_lerp(normal, aviso, fw_fighter_phase_progress(jefe));
}

/* El arma (o el escudo) delante del luchador */
static void dibujar_arma(float col, float fila, FwFighter luchador, float z, FwColor color)
{
    float mira = fw_fighter_facing(luchador);
    float distancia = 0.35f;
    if (fw_fighter_phase(luchador) == FW_PHASE_ACTIVE)
        distancia = 0.7f;                         /* estocada */
    float arma_col = col + fw_dir_x(mira) * distancia - 0.5f;
    float arma_fila = fila + fw_dir_y(mira) * distancia - 0.5f;
    fw_iso_draw_box(arma_col, arma_fila, z + 8, 0.18f, 6, color);
}

static void dibujar_duelo(void)
{
    fw_clear(FW_BLACK);
    fw_grid_draw(arena);
    for (int fila = 0; fila < LADO_ARENA; fila++) {
        for (int col = 0; col < LADO_ARENA; col++) {
            if (fw_grid_is(arena, col, fila, "#"))
                fw_iso_draw_box((float)col, (float)fila, 0, 1, 14, fw_rgb(84, 76, 90));
        }
    }

    /* el heroe salta con una curva: arriba a la mitad del salto */
    float z = 0;
    if (fw_fighter_move(heroe) == SALTAR && fw_fighter_phase(heroe) == FW_PHASE_ACTIVE)
        z = sinf(fw_fighter_phase_progress(heroe) * PI) * ALTO_SALTO;
    FwColor color_heroe = fw_rgb(70, 120, 230);
    if (fw_fighter_move(heroe) == RODAR)
        color_heroe = fw_rgb(140, 170, 240);
    if (fw_fighter_phase(heroe) == FW_PHASE_STAGGER)
        color_heroe = fw_rgb(130, 130, 170);
    if (fw_fighter_is_dead(heroe))
        color_heroe = fw_rgb(40, 50, 80);
    /* las cajas se dibujan desde el centro de la casilla: se corre media */
    fw_iso_draw_box(heroe_col - 0.5f, heroe_fila - 0.5f, z, 0.4f, 22, color_heroe);
    FwColor color_arma = fw_rgb(210, 210, 220);
    if (fw_fighter_is_blocking(heroe) || fw_fighter_move(heroe) == DESVIAR)
        color_arma = fw_rgb(120, 200, 255);       /* el escudo levantado */
    dibujar_arma(heroe_col, heroe_fila, heroe, z, color_arma);

    fw_iso_draw_box(jefe_col - 0.5f, jefe_fila - 0.5f, 0, 0.7f, 36, color_del_jefe());
    dibujar_arma(jefe_col, jefe_fila, jefe, 12, fw_rgb(90, 80, 70));

    for (int i = 0; i < MAX_BOLAS; i++) {
        if (!bolas[i].activa)
            continue;
        fw_iso_draw_box(bolas[i].col - 0.5f, bolas[i].fila - 0.5f, 10, 0.2f, 6, fw_rgb(255, 140, 40));
    }
    fw_popup_draw();                               /* tambien vacia la cola de cajas */
}

/* Un circulo lleno hasta la altura del valor: se recorta con fw_clip_set */
static void dibujar_orbe(int centro_x, float valor, float maximo, FwColor color)
{
    const int radio = 24;
    const int centro_y = ALTO_PANTALLA - 30;
    int alto_lleno = (int)(2 * radio * valor / maximo);
    fw_fill_circle(centro_x, centro_y, radio, fw_color_lerp(color, FW_BLACK, 0.8f));
    fw_clip_set(centro_x - radio, centro_y + radio - alto_lleno, 2 * radio, alto_lleno);
    fw_fill_circle(centro_x, centro_y, radio, color);
    fw_clip_reset();
    fw_draw_circle(centro_x, centro_y, radio, fw_rgb(150, 130, 100));
}

static void dibujar_barra(float x, float y, float ancho, float valor, float maximo, FwColor color)
{
    fw_fill_rect(x, y, ancho, 5, fw_rgb(30, 30, 30));
    fw_fill_rect(x, y, ancho * valor / maximo, 5, color);
}

static void dibujar_interfaz(void)
{
    fw_camera_reset();
    dibujar_orbe(32, fw_fighter_health(heroe), fw_fighter_max_health(heroe), fw_rgb(200, 30, 40));
    float mana = fw_fighter_resource(heroe, FW_RES_MANA);
    float mana_maximo = fw_fighter_resource_max(heroe, FW_RES_MANA);
    dibujar_orbe(ANCHO_PANTALLA - 32, mana, mana_maximo, fw_rgb(40, 70, 210));

    float aguante = fw_fighter_resource(heroe, FW_RES_STAMINA);
    float aguante_maximo = fw_fighter_resource_max(heroe, FW_RES_STAMINA);
    dibujar_barra(ANCHO_PANTALLA / 2 - 80, ALTO_PANTALLA - 18, 160, aguante, aguante_maximo,
                  fw_rgb(80, 200, 90));
    char texto[64];
    snprintf(texto, sizeof texto, "Frascos %d (1)", frascos_quedan);
    fw_draw_debug_text(texto, ANCHO_PANTALLA / 2 - 56, ALTO_PANTALLA - 32, FW_WHITE);

    fw_draw_debug_text("Centinela de ceniza", ANCHO_PANTALLA / 2 - 76, 8, fw_rgb(230, 210, 160));
    dibujar_barra(ANCHO_PANTALLA / 2 - 100, 20, 200, fw_fighter_health(jefe),
                  fw_fighter_max_health(jefe), fw_rgb(190, 40, 40));
    fw_draw_debug_text("amarillo: Q o guardia   rojo: rodar   azul: saltar", 44, 32,
                       fw_rgb(150, 150, 160));

    const char *final = NULL;
    if (fw_fighter_is_dead(jefe))
        final = "VICTORIA  -  Enter: otra vez";
    if (fw_fighter_is_dead(heroe))
        final = "MORISTE  -  Enter: otra vez";
    if (final) {
        float ancho = (float)fw_text_width(FW_NONE, final);
        fw_draw_debug_text(final, (ANCHO_PANTALLA - ancho) / 2, ALTO_PANTALLA / 2 - 4, FW_WHITE);
    }
}

int main(void)
{
    if (!fw_init("34 - Duelo en la cripta", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
    fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA);      /* el mismo rombo que la grilla */
    fw_random_randomize();
    preparar_movimientos();
    preparar_arena();
    empezar_duelo();

    while (fw_frame()) {
        float dt = fw_delta();

        /* camara: la arena entera, centrada (antes de leer el mouse) */
        float centro_x = fw_iso_to_world_x(LADO_ARENA / 2.0f, LADO_ARENA / 2.0f, 0);
        float centro_y = fw_iso_to_world_y(LADO_ARENA / 2.0f, LADO_ARENA / 2.0f, 0);
        fw_camera_set(centro_x, centro_y + 10, 1, 0);

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ENTER))  empezar_duelo();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
        if (!fw_fighter_is_dead(heroe)) {
            apuntar_heroe();
            acciones_del_heroe();
        }

        /* logica */
        if (!fw_fighter_is_dead(heroe))
            mover_heroe(dt);
        pensar_jefe(dt);
        separar();
        fw_fighter_set_position(heroe, heroe_col, heroe_fila);
        fw_fighter_set_position(jefe, jefe_col, jefe_fila);
        golpes_del_heroe();
        golpes_del_jefe();
        mover_bolas(dt);

        /* dibujo */
        dibujar_duelo();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
