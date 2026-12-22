/*
 * Ejemplo 35 - Equipo y habilidades
 *
 * Oleadas de esqueletos en una arena isometrica. Lo que sueltan se equipa
 * al pisarlo y cambia las estadisticas del heroe; las habilidades tienen
 * tiempo de recarga y dos de ellas son mejoras que duran unos segundos.
 *
 *   WASD / flechas     moverse
 *   Mouse              hacia donde mira
 *   Click izquierdo    tajo
 *   1                  torbellino: pega a todos alrededor y los empuja
 *   2                  embestida: corre hacia adelante sin que lo toquen
 *   3                  grito de guerra: +50 % de fuerza por 6 segundos
 *   4                  piel de piedra: +40 % de armadura por 5 segundos
 *   Enter              empezar de nuevo
 *
 * Las estadisticas (fuerza, armadura, velocidad) salen de fw_stats: base +
 * equipo + mejoras. Cada frame se le pasan al luchador (ataque y armadura).
 *
 * Novedades: fw_stats_create, fw_stats_set_base, fw_stats_get, fw_stats_add,
 * fw_stats_remove, fw_stats_time_left, fw_stats_source_count,
 * fw_stats_source_name, fw_move_set_cooldown, fw_fighter_cooldown,
 * fw_move_set_knockback, fw_fighter_push_x, fw_fighter_push_y,
 * fw_fighter_set_attack_multiplier, fw_fighter_set_armor, fw_time_freeze.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO_PANTALLA      480     /* pantalla logica */
#define ALTO_PANTALLA       270
#define ANCHO_CASILLA       32      /* pixeles del rombo */
#define ALTO_CASILLA        16
#define LADO_ARENA          16      /* casillas, con la pared del borde */
#define MAX_ESQUELETOS      12
#define MAX_PISO            16      /* objetos tirados */
#define ALCANCE_TAJO        1.5f    /* casillas */
#define ALCANCE_TORBELLINO  1.8f
#define ALCANCE_ESQUELETO   1.2f
#define FRENTE              70      /* grados a cada lado: lo que alcanza un tajo */
#define VELOCIDAD_ESQUELETO 1.3f    /* casillas por segundo */
#define VELOCIDAD_EMBESTIDA 9.0f
#define SEPARACION          0.8f    /* casillas: no se pisan */
#define FUERZA_BASE         10      /* con 10 el ataque vale x1 */
#define IMPACTO             0.06f   /* segundos quieto al pegar fuerte */

/* Movimientos (de 0 a 63) */
enum { TAJO, TORBELLINO, EMBESTIDA, GRITO, PIEL, GOLPE_ESQUELETO };

/* Las habilidades de las teclas 1 a 4 */
#define HABILIDADES 4
static const int         HABILIDAD[HABILIDADES] = { TORBELLINO, EMBESTIDA, GRITO, PIEL };
static const char *const NOMBRE_HABILIDAD[HABILIDADES] = { "Torb", "Emb", "Grit", "Piel" };

/* Equipo: cada objeto va en una ranura y modifica una o dos estadisticas */
enum { ARMA, ARMADURA, ANILLO, RANURAS };
static const char *const NOMBRE_RANURA[RANURAS] = { "Arma", "Armadura", "Anillo" };

typedef struct {
    const char *nombre;     /* tambien es el nombre de la fuente en fw_stats */
    int         ranura;
    const char *estadistica;
    float       suma, porcentaje;
    const char *otra;       /* segunda estadistica (o NULL) */
    float       otra_porcentaje;
} Objeto;

#define TAMANO_CATALOGO 6
static const Objeto CATALOGO[TAMANO_CATALOGO] = {
    { "Espada oxidada",    ARMA,     "fuerza",    2,     0,     NULL,        0 },
    { "Hacha pesada",      ARMA,     "fuerza",    7,     0,     "velocidad", -0.15f },
    { "Cota de malla",     ARMADURA, "armadura",  0.15f, 0,     NULL,        0 },
    { "Peto de hierro",    ARMADURA, "armadura",  0.30f, 0,     "velocidad", -0.10f },
    { "Anillo del viento", ANILLO,   "velocidad", 0,     0.25f, NULL,        0 },
    { "Anillo de furia",   ANILLO,   "fuerza",    0,     0.20f, NULL,        0 },
};

typedef struct {
    FwFighter luchador;
    float     col, fila;
    float     pausa;        /* segundos hasta que pueda volver a atacar */
} Esqueleto;

typedef struct {
    int   objeto;
    float col, fila;
} ObjetoEnElPiso;

static FwGrid         arena;
static FwFighter      heroe;
static FwStats        estadisticas;
static float          heroe_col, heroe_fila;
static int            equipado[RANURAS];        /* numero de objeto, -1 si nada */
static Esqueleto      esqueletos[MAX_ESQUELETOS];
static int            cantidad_esqueletos;
static ObjetoEnElPiso piso[MAX_PISO];
static int            en_piso;
static int            oleada;

static void preparar_movimientos(void)
{
    /*                          tipo               prepara activo recupera (segundos) */
    fw_move_set(TAJO,            FW_MOVE_ATTACK,   0.10f, 0.12f, 0.25f);
    fw_move_set(TORBELLINO,      FW_MOVE_ATTACK,   0.15f, 0.40f, 0.30f);
    fw_move_set(EMBESTIDA,       FW_MOVE_DODGE,    0.00f, 0.25f, 0.10f);
    fw_move_set(GRITO,           FW_MOVE_CAST,     0.20f, 0.05f, 0.20f);
    fw_move_set(PIEL,            FW_MOVE_CAST,     0.20f, 0.05f, 0.20f);
    fw_move_set(GOLPE_ESQUELETO, FW_MOVE_ATTACK,   0.50f, 0.10f, 0.60f);
    fw_move_set_damage(TAJO, 10, 20);
    fw_move_set_damage(TORBELLINO, 14, 40);
    fw_move_set_damage(GOLPE_ESQUELETO, 8, 10);
    fw_move_set_knockback(TAJO, 0.4f);              /* casillas que empuja */
    fw_move_set_knockback(TORBELLINO, 1.8f);
    fw_move_set_cooldown(TORBELLINO, 4);            /* segundos hasta poder repetirla */
    fw_move_set_cooldown(EMBESTIDA, 2.5f);
    fw_move_set_cooldown(GRITO, 12);
    fw_move_set_cooldown(PIEL, 15);
}

/* Una sala cuadrada con cuatro columnas */
static void preparar_arena(void)
{
    arena = fw_grid_create(LADO_ARENA, LADO_ARENA, '#');
    fw_grid_set_shape(arena, FW_GRID_ISO);
    fw_grid_set_cell_size(arena, ANCHO_CASILLA, ALTO_CASILLA);
    fw_grid_fill_area(arena, 1, 1, LADO_ARENA - 2, LADO_ARENA - 2, '.');
    fw_grid_set(arena, 5, 5, '#');
    fw_grid_set(arena, 10, 5, '#');
    fw_grid_set(arena, 5, 10, '#');
    fw_grid_set(arena, 10, 10, '#');
    fw_grid_set_color(arena, ".", fw_rgb(66, 62, 56));
    fw_grid_set_color(arena, "#", fw_rgb(30, 28, 26));
}

/* Los numeros y avisos salen arriba de quien recibe */
static void mostrar(float col, float fila, const char *texto, FwColor color)
{
    float x = fw_iso_to_world_x(col, fila, 0);
    float y = fw_iso_to_world_y(col, fila, 30);
    fw_popup_add(x, y, texto, color);
}

static void equipar(int objeto)
{
    const Objeto *nuevo = &CATALOGO[objeto];
    int anterior = equipado[nuevo->ranura];
    if (anterior >= 0)
        fw_stats_remove(estadisticas, CATALOGO[anterior].nombre);    /* todo lo del anterior */
    fw_stats_add(estadisticas, nuevo->nombre, nuevo->estadistica,
                 nuevo->suma, nuevo->porcentaje, 0);                /* 0 segundos: para siempre */
    if (nuevo->otra)
        fw_stats_add(estadisticas, nuevo->nombre, nuevo->otra, 0, nuevo->otra_porcentaje, 0);
    equipado[nuevo->ranura] = objeto;
    mostrar(heroe_col, heroe_fila, nuevo->nombre, fw_rgb(240, 210, 120));
}

static void nueva_oleada(void)
{
    oleada++;
    cantidad_esqueletos = 1 + oleada;
    if (cantidad_esqueletos > MAX_ESQUELETOS)
        cantidad_esqueletos = MAX_ESQUELETOS;
    for (int i = 0; i < cantidad_esqueletos; i++) {
        Esqueleto *esqueleto = &esqueletos[i];
        if (esqueleto->luchador)
            fw_fighter_free(esqueleto->luchador);
        esqueleto->luchador = fw_fighter_create(25 + 5 * (float)oleada);
        /* entran por los cuatro lados */
        float a_lo_largo = 2 + (float)((i * 5) % (LADO_ARENA - 4));
        float lados_col[4] = { a_lo_largo, a_lo_largo, 1.5f, LADO_ARENA - 1.5f };
        float lados_fila[4] = { 1.5f, LADO_ARENA - 1.5f, a_lo_largo, a_lo_largo };
        esqueleto->col = lados_col[i % 4];
        esqueleto->fila = lados_fila[i % 4];
        esqueleto->pausa = fw_random_float(0.5f, 1.5f);
    }
}

static void empezar(void)
{
    if (heroe) {
        fw_fighter_free(heroe);
        fw_stats_free(estadisticas);
    }
    heroe = fw_fighter_create(100);
    fw_fighter_set_resource(heroe, FW_RES_POISE, 40, 20, 1);
    estadisticas = fw_stats_create();
    fw_stats_set_base(estadisticas, "fuerza", FUERZA_BASE);
    fw_stats_set_base(estadisticas, "armadura", 0);
    fw_stats_set_base(estadisticas, "velocidad", 3.2f);      /* casillas por segundo */
    for (int i = 0; i < RANURAS; i++)
        equipado[i] = -1;
    equipar(0);                                             /* arranca con la espada oxidada */
    heroe_col = LADO_ARENA / 2.0f;
    heroe_fila = LADO_ARENA / 2.0f;
    en_piso = 0;
    oleada = 0;
    nueva_oleada();
}

/* Las estadisticas mandan: ataque y armadura del luchador */
static void aplicar_estadisticas(void)
{
    float fuerza = fw_stats_get(estadisticas, "fuerza");
    fw_fighter_set_attack_multiplier(heroe, fuerza / FUERZA_BASE);
    fw_fighter_set_armor(heroe, fw_stats_get(estadisticas, "armadura"));
}

/* Mueve si la casilla de destino es piso: primero en columnas, despues en filas */
static void mover(float *col, float *fila, float paso_col, float paso_fila)
{
    if (fw_grid_is(arena, (int)floorf(*col + paso_col), (int)floorf(*fila), "."))
        *col += paso_col;
    if (fw_grid_is(arena, (int)floorf(*col), (int)floorf(*fila + paso_fila), "."))
        *fila += paso_fila;
}

static void usar_habilidad(int numero)
{
    int movimiento = HABILIDAD[numero];
    if (!fw_fighter_start(heroe, movimiento))
        return;                                     /* ocupado o recargando */
    if (movimiento == GRITO) {
        fw_stats_add(estadisticas, "Grito de guerra", "fuerza", 0, 0.5f, 6);
        mostrar(heroe_col, heroe_fila, "+50% fuerza", FW_YELLOW);
    }
    if (movimiento == PIEL) {
        fw_stats_add(estadisticas, "Piel de piedra", "armadura", 0.4f, 0, 5);
        mostrar(heroe_col, heroe_fila, "+40% armadura", fw_rgb(160, 200, 255));
    }
}

/* Las flechas mueven en la pantalla: hay que pasarlas a columnas y filas */
static void mover_heroe(float dt)
{
    float mira = fw_fighter_facing(heroe);
    if (fw_fighter_move(heroe) == EMBESTIDA) {
        float paso = VELOCIDAD_EMBESTIDA * dt;
        float paso_col = fw_dir_x(mira) * paso;
        float paso_fila = fw_dir_y(mira) * paso;
        mover(&heroe_col, &heroe_fila, paso_col, paso_fila);
        return;
    }
    if (!fw_fighter_is_free(heroe))
        return;
    float derecha = fw_axis_x();
    float abajo = fw_axis_y();
    float paso_col = derecha + abajo;
    float paso_fila = abajo - derecha;
    float largo = sqrtf(paso_col * paso_col + paso_fila * paso_fila);
    if (largo == 0)
        return;
    float paso = fw_stats_get(estadisticas, "velocidad") * dt / largo;
    mover(&heroe_col, &heroe_fila, paso_col * paso, paso_fila * paso);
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

static void soltar_botin(float col, float fila)
{
    if (en_piso == MAX_PISO || fw_random_pick("60,40") == 0)
        return;                                     /* 40 % de las veces suelta algo */
    piso[en_piso].objeto = fw_random_int(0, TAMANO_CATALOGO - 1);
    piso[en_piso].col = col;
    piso[en_piso].fila = fila;
    en_piso++;
}

static void levantar_objetos(void)
{
    for (int i = en_piso - 1; i >= 0; i--) {
        if (fw_distance(heroe_col, heroe_fila, piso[i].col, piso[i].fila) > 0.6f)
            continue;
        equipar(piso[i].objeto);
        en_piso--;
        piso[i] = piso[en_piso];                    /* el ultimo ocupa su lugar */
    }
}

/* Pega si corresponde y muestra el resultado */
static void golpear(Esqueleto *esqueleto)
{
    int resultado = fw_fighter_hit(heroe, esqueleto->luchador);
    if (resultado == FW_HIT_NONE)
        return;
    char texto[16];
    snprintf(texto, sizeof texto, "%d", (int)(fw_fighter_last_damage(esqueleto->luchador) + 0.5f));
    mostrar(esqueleto->col, esqueleto->fila, texto, FW_WHITE);
    if (resultado == FW_HIT_STAGGERED || fw_fighter_move(heroe) == TORBELLINO)
        fw_time_freeze(IMPACTO);                    /* los golpes fuertes se sienten */
    if (resultado == FW_HIT_KILLED)
        soltar_botin(esqueleto->col, esqueleto->fila);
}

static void golpes_del_heroe(void)
{
    int movimiento = fw_fighter_move(heroe);
    for (int i = 0; i < cantidad_esqueletos; i++) {
        Esqueleto *esqueleto = &esqueletos[i];
        if (fw_fighter_is_dead(esqueleto->luchador))
            continue;
        float distancia = fw_distance(heroe_col, heroe_fila, esqueleto->col, esqueleto->fila);
        if (movimiento == TORBELLINO && distancia <= ALCANCE_TORBELLINO)
            golpear(esqueleto);                     /* para todos lados */
        if (movimiento != TAJO || distancia > ALCANCE_TAJO)
            continue;
        float hacia_el = fw_angle_to(heroe_col, heroe_fila, esqueleto->col, esqueleto->fila);
        if (fabsf(fw_angle_difference(fw_fighter_facing(heroe), hacia_el)) <= FRENTE)
            golpear(esqueleto);
    }
}

/* Se acerca, ataca cada tanto y vuela si lo empujan */
static void pensar_esqueleto(Esqueleto *esqueleto, float dt)
{
    FwFighter luchador = esqueleto->luchador;
    float empuje_col = fw_fighter_push_x(luchador);
    float empuje_fila = fw_fighter_push_y(luchador);
    mover(&esqueleto->col, &esqueleto->fila, empuje_col, empuje_fila);
    if (fw_fighter_is_dead(luchador) || fw_fighter_is_dead(heroe))
        return;
    float hacia_heroe = fw_angle_to(esqueleto->col, esqueleto->fila, heroe_col, heroe_fila);
    float distancia = fw_distance(esqueleto->col, esqueleto->fila, heroe_col, heroe_fila);
    esqueleto->pausa -= dt;
    if (fw_fighter_phase(luchador) == FW_PHASE_ACTIVE && distancia <= ALCANCE_ESQUELETO + 0.3f) {
        int resultado = fw_fighter_hit(luchador, heroe);
        if (resultado == FW_HIT_TAKEN || resultado == FW_HIT_STAGGERED) {
            char texto[16];
            snprintf(texto, sizeof texto, "-%d", (int)(fw_fighter_last_damage(heroe) + 0.5f));
            mostrar(heroe_col, heroe_fila, texto, FW_RED);
        }
    }
    if (!fw_fighter_is_free(luchador))
        return;
    fw_fighter_set_facing(luchador, hacia_heroe);
    if (distancia > ALCANCE_ESQUELETO) {
        float paso = VELOCIDAD_ESQUELETO * dt;
        float paso_col = fw_dir_x(hacia_heroe) * paso;
        float paso_fila = fw_dir_y(hacia_heroe) * paso;
        mover(&esqueleto->col, &esqueleto->fila, paso_col, paso_fila);
        return;
    }
    if (esqueleto->pausa > 0)
        return;
    fw_fighter_start(luchador, GOLPE_ESQUELETO);
    esqueleto->pausa = fw_random_float(0.8f, 1.8f);
}

/* Nadie se pisa: cada esqueleto se corre del heroe y de los otros */
static void separar(void)
{
    for (int i = 0; i < cantidad_esqueletos; i++) {
        Esqueleto *uno = &esqueletos[i];
        if (fw_fighter_is_dead(uno->luchador))
            continue;
        for (int k = -1; k < cantidad_esqueletos; k++) {
            float otro_col = heroe_col;
            float otro_fila = heroe_fila;
            if (k >= 0) {
                if (k == i || fw_fighter_is_dead(esqueletos[k].luchador))
                    continue;
                otro_col = esqueletos[k].col;
                otro_fila = esqueletos[k].fila;
            }
            float distancia = fw_distance(uno->col, uno->fila, otro_col, otro_fila);
            if (distancia >= SEPARACION || distancia == 0)
                continue;
            float falta = (SEPARACION - distancia) / 2;
            float afuera = fw_angle_to(otro_col, otro_fila, uno->col, uno->fila);
            float paso_col = fw_dir_x(afuera) * falta;
            float paso_fila = fw_dir_y(afuera) * falta;
            mover(&uno->col, &uno->fila, paso_col, paso_fila);
        }
    }
}

static bool oleada_terminada(void)
{
    for (int i = 0; i < cantidad_esqueletos; i++) {
        if (!fw_fighter_is_dead(esqueletos[i].luchador))
            return false;
    }
    return true;
}

static void dibujar_arena(void)
{
    fw_clear(FW_BLACK);
    fw_grid_draw(arena);
    for (int fila = 0; fila < LADO_ARENA; fila++) {
        for (int col = 0; col < LADO_ARENA; col++) {
            if (fw_grid_is(arena, col, fila, "#"))
                fw_iso_draw_box((float)col, (float)fila, 0, 1, 14, fw_rgb(90, 82, 72));
        }
    }
    const FwColor color_ranura[RANURAS] = { fw_rgb(220, 220, 230), fw_rgb(120, 160, 220),
                                            fw_rgb(240, 200, 60) };
    for (int i = 0; i < en_piso; i++) {
        FwColor color = color_ranura[CATALOGO[piso[i].objeto].ranura];
        fw_iso_draw_box(piso[i].col - 0.5f, piso[i].fila - 0.5f, 0, 0.25f, 5, color);
    }
    for (int i = 0; i < cantidad_esqueletos; i++) {
        const Esqueleto *esqueleto = &esqueletos[i];
        if (fw_fighter_is_dead(esqueleto->luchador))
            continue;
        FwColor color = fw_rgb(215, 208, 190);
        if (fw_fighter_phase(esqueleto->luchador) == FW_PHASE_WINDUP) {
            float avance = fw_fighter_phase_progress(esqueleto->luchador);
            color = fw_color_lerp(color, FW_RED, avance);     /* avisa que va a pegar */
        }
        fw_iso_draw_box(esqueleto->col - 0.5f, esqueleto->fila - 0.5f, 0, 0.35f, 20, color);
    }

    /* el heroe, y si gira, ocho cuchillas alrededor */
    FwColor color_heroe = fw_rgb(70, 120, 230);
    if (fw_stats_time_left(estadisticas, "Piel de piedra") > 0)
        color_heroe = fw_rgb(150, 150, 160);
    fw_iso_draw_box(heroe_col - 0.5f, heroe_fila - 0.5f, 0, 0.4f, 22, color_heroe);
    if (fw_fighter_move(heroe) == TORBELLINO && fw_fighter_phase(heroe) == FW_PHASE_ACTIVE) {
        float giro = fw_fighter_phase_progress(heroe) * 360;
        for (int k = 0; k < 8; k++) {
            float angulo = giro + (float)k * 45;
            float col = heroe_col + fw_dir_x(angulo) * 1.2f - 0.5f;
            float fila = heroe_fila + fw_dir_y(angulo) * 1.2f - 0.5f;
            fw_iso_draw_box(col, fila, 8, 0.15f, 4, fw_rgb(230, 230, 240));
        }
    }
    fw_popup_draw();                                /* tambien vacia la cola de cajas */
}

/* Las cuatro habilidades: oscuras mientras se recargan */
static void dibujar_habilidades(void)
{
    const float lado = 36;
    float x = ANCHO_PANTALLA / 2 - 2 * (lado + 4);
    float y = ALTO_PANTALLA - lado - 6;
    char texto[16];
    for (int i = 0; i < HABILIDADES; i++) {
        float casilla_x = x + (float)i * (lado + 4);
        fw_fill_rect(casilla_x, y, lado, lado, fw_rgb(60, 50, 40));
        float falta = fw_fighter_cooldown(heroe, HABILIDAD[i]);
        if (falta > 0) {
            fw_fill_rect(casilla_x, y, lado, lado, fw_rgba(0, 0, 0, 170));
            snprintf(texto, sizeof texto, "%.0f", ceilf(falta));
            fw_draw_debug_text(texto, casilla_x + 14, y + 16, fw_rgb(200, 200, 200));
        } else {
            fw_draw_debug_text(NOMBRE_HABILIDAD[i], casilla_x + 2, y + 16, FW_WHITE);
        }
        snprintf(texto, sizeof texto, "%d", i + 1);
        fw_draw_debug_text(texto, casilla_x + 2, y + 2, FW_YELLOW);
        fw_draw_rect(casilla_x, y, lado, lado, fw_rgb(150, 130, 100));
    }
}

/* Estadisticas, equipo y mejoras activas, a la izquierda */
static void dibujar_panel(void)
{
    char texto[64];
    float y = 8;
    snprintf(texto, sizeof texto, "Oleada %d", oleada);
    fw_draw_debug_text(texto, 8, y, fw_rgb(230, 210, 160));
    y += 14;
    snprintf(texto, sizeof texto, "Vida %.0f", fw_fighter_health(heroe));
    fw_draw_debug_text(texto, 8, y, FW_RED);
    y += 10;
    snprintf(texto, sizeof texto, "Fuerza %.1f", fw_stats_get(estadisticas, "fuerza"));
    fw_draw_debug_text(texto, 8, y, FW_WHITE);
    y += 10;
    snprintf(texto, sizeof texto, "Armadura %.0f%%", fw_stats_get(estadisticas, "armadura") * 100);
    fw_draw_debug_text(texto, 8, y, FW_WHITE);
    y += 10;
    snprintf(texto, sizeof texto, "Velocidad %.1f", fw_stats_get(estadisticas, "velocidad"));
    fw_draw_debug_text(texto, 8, y, FW_WHITE);
    y += 14;
    for (int i = 0; i < RANURAS; i++) {
        const char *nombre = "-";
        if (equipado[i] >= 0)
            nombre = CATALOGO[equipado[i]].nombre;
        snprintf(texto, sizeof texto, "%s: %s", NOMBRE_RANURA[i], nombre);
        fw_draw_debug_text(texto, 8, y, fw_rgb(200, 190, 170));
        y += 10;
    }
    /* las fuentes con tiempo son las mejoras de las habilidades */
    y += 4;
    for (int i = 0; i < fw_stats_source_count(estadisticas); i++) {
        const char *fuente = fw_stats_source_name(estadisticas, i);
        float falta = fw_stats_time_left(estadisticas, fuente);
        if (falta <= 0)
            continue;
        snprintf(texto, sizeof texto, "%s %.1f s", fuente, falta);
        fw_draw_debug_text(texto, 8, y, FW_YELLOW);
        y += 10;
    }
}

static void dibujar_interfaz(void)
{
    fw_camera_reset();
    dibujar_panel();
    dibujar_habilidades();
    if (fw_fighter_is_dead(heroe)) {
        const char *final = "CAISTE  -  Enter: otra vez";
        float ancho = (float)fw_text_width(FW_NONE, final);
        fw_draw_debug_text(final, (ANCHO_PANTALLA - ancho) / 2, ALTO_PANTALLA / 2 - 4, FW_WHITE);
    }
}

int main(void)
{
    if (!fw_init("35 - Equipo y habilidades", ANCHO_PANTALLA * 2, ALTO_PANTALLA * 2, 0))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
    fw_iso_setup(ANCHO_CASILLA, ALTO_CASILLA);      /* el mismo rombo que la grilla */
    fw_random_randomize();
    preparar_movimientos();
    preparar_arena();
    empezar();

    while (fw_frame()) {
        float dt = fw_delta();

        /* camara: la arena entera, corrida a la derecha (a la izquierda va el panel) */
        float centro_x = fw_iso_to_world_x(LADO_ARENA / 2.0f, LADO_ARENA / 2.0f, 0);
        float centro_y = fw_iso_to_world_y(LADO_ARENA / 2.0f, LADO_ARENA / 2.0f, 0);
        fw_camera_set(centro_x - 40, centro_y + 6, 0.9f, 0);

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ENTER))  empezar();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
        if (!fw_fighter_is_dead(heroe)) {
            apuntar_heroe();
            if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) fw_fighter_start(heroe, TAJO);
            if (fw_was_key_pressed(FW_KEY_1))        usar_habilidad(0);
            if (fw_was_key_pressed(FW_KEY_2))        usar_habilidad(1);
            if (fw_was_key_pressed(FW_KEY_3))        usar_habilidad(2);
            if (fw_was_key_pressed(FW_KEY_4))        usar_habilidad(3);
        }

        /* logica */
        aplicar_estadisticas();
        if (!fw_fighter_is_dead(heroe))
            mover_heroe(dt);
        for (int i = 0; i < cantidad_esqueletos; i++)
            pensar_esqueleto(&esqueletos[i], dt);
        separar();
        fw_fighter_set_position(heroe, heroe_col, heroe_fila);
        for (int i = 0; i < cantidad_esqueletos; i++)
            fw_fighter_set_position(esqueletos[i].luchador, esqueletos[i].col, esqueletos[i].fila);
        golpes_del_heroe();
        levantar_objetos();
        if (oleada_terminada())
            nueva_oleada();

        /* dibujo */
        dibujar_arena();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
