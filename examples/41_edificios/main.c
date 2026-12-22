/*
 * Ejemplo 41 - Edificios y produccion
 *
 * Una base: se colocan edificios en el campo y cada uno hace lo suyo. Las
 * minas dan oro, el cuartel entrena soldados y la fabrica arma tanques.
 * Las unidades salen por la puerta y se acomodan solas.
 *
 *   1 / 2 / 3       colocar cuartel / mina / fabrica
 *   Click           colocar (o elegir un edificio)
 *   Click derecho   dejar de colocar
 *   E               entrenar (en el edificio elegido)
 *   X               cancelar el ultimo de la cola (devuelve el oro)
 *   Esc             salir
 *
 * El motor lleva el oro, que se puede hacer y por que no, y las colas
 * (fw_production); la vista previa en verde o rojo (fw_grid_draw_footprint);
 * y que las unidades que quedan debajo de un edificio nuevo salgan y las
 * que caminaban lo rodeen (fw_crowd se entera solo de que el mapa cambio).
 *
 * Novedades: fw_production_create, fw_production_set_resource,
 * fw_production_resource, fw_production_add_resource, fw_production_define,
 * fw_production_require, fw_production_unlock, fw_production_unlocked,
 * fw_production_can_build, fw_production_missing, fw_production_cost,
 * fw_production_pay, fw_production_enqueue, fw_production_cancel,
 * fw_production_update, fw_production_poll, fw_production_poll_queue,
 * fw_production_progress, fw_production_queue_count, fw_grid_draw_footprint,
 * fw_crowd_find_spot, fw_crowd_spot_x, fw_crowd_spot_y.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define CASILLA        16        /* pixeles */
#define COLUMNAS       60
#define FILAS          30
#define MAX_EDIFICIOS  40
#define MAX_UNIDADES   200
#define ORO_POR_MINA   4         /* por segundo */
#define RADIO_UNIDAD   5

typedef struct {
    const char *nombre;
    char        letra;           /* como queda en el mapa */
    int         ancho, alto;     /* en casillas */
    const char *costo;
    const char *produce;         /* "" si no entrena nada */
} TipoEdificio;

static const TipoEdificio TIPOS[3] = {
    { "cuartel", 'C', 3, 3, "oro:150", "soldado" },
    { "mina",    'M', 2, 2, "oro:100", "" },
    { "fabrica", 'F', 4, 3, "oro:300", "tanque" },
};

typedef struct {
    int col, fila;
    int tipo;                    /* indice en TIPOS */
} Edificio;

static FwGrid       campo;
static FwCrowd      multitud;
static FwProduction produccion;
static Edificio     edificios[MAX_EDIFICIOS];
static int          num_edificios = 0;
static FwAgent      unidades[MAX_UNIDADES];
static float        radios[MAX_UNIDADES];
static int          num_unidades = 0;
static int          colocando = -1;      /* tipo que se esta colocando, -1 = ninguno */
static int          elegido = -1;        /* edificio elegido, -1 = ninguno */
static char         aviso[96] = "";      /* por que no se pudo */

static void preparar_produccion(void)
{
    produccion = fw_production_create(0);
    fw_production_set_resource(produccion, "oro", 600);
    for (int i = 0; i < 3; i++)
        fw_production_define(produccion, TIPOS[i].nombre, 0, TIPOS[i].costo);
    fw_production_require(produccion, "fabrica", "cuartel,mina");
    fw_production_define(produccion, "soldado", 3, "oro:50");
    fw_production_define(produccion, "tanque", 6, "oro:150");
}

static void preparar_campo(void)
{
    campo = fw_grid_create(COLUMNAS, FILAS, '.');
    fw_grid_set_cell_size(campo, CASILLA, CASILLA);
    fw_grid_set_color(campo, ".", fw_rgb(84, 116, 66));
    fw_grid_set_color(campo, "C", fw_rgb(150, 90, 70));
    fw_grid_set_color(campo, "M", fw_rgb(200, 170, 60));
    fw_grid_set_color(campo, "F", fw_rgb(110, 110, 130));
    multitud = fw_crowd_create(campo, ".");
}

/* La esquina del edificio queda centrada en el mouse */
static int col_colocar(void)
{
    return fw_grid_mouse_col(campo) - TIPOS[colocando].ancho / 2;
}

static int fila_colocar(void)
{
    return fw_grid_mouse_row(campo) - TIPOS[colocando].alto / 2;
}

static void construir(int numero_tipo, int col, int fila)
{
    const TipoEdificio *tipo = &TIPOS[numero_tipo];
    if (num_edificios == MAX_EDIFICIOS)
        return;
    if (!fw_grid_area_is(campo, col, fila, tipo->ancho, tipo->alto, "."))
        return;
    if (!fw_production_can_build(produccion, tipo->nombre)) {
        snprintf(aviso, sizeof aviso, "%s: %s", tipo->nombre,
                 fw_production_missing(produccion, tipo->nombre));
        return;
    }
    fw_production_pay(produccion, fw_production_cost(produccion, tipo->nombre));
    fw_grid_fill_area(campo, col, fila, tipo->ancho, tipo->alto, tipo->letra);
    fw_production_unlock(produccion, tipo->nombre);   /* habilita lo que lo requiere */
    edificios[num_edificios].col = col;
    edificios[num_edificios].fila = fila;
    edificios[num_edificios].tipo = numero_tipo;
    num_edificios++;
    aviso[0] = '\0';
}

static int edificio_bajo_el_mouse(void)
{
    int col = fw_grid_mouse_col(campo);
    int fila = fw_grid_mouse_row(campo);
    for (int i = 0; i < num_edificios; i++) {
        const Edificio *edificio = &edificios[i];
        const TipoEdificio *tipo = &TIPOS[edificio->tipo];
        bool dentro_col = col >= edificio->col && col < edificio->col + tipo->ancho;
        bool dentro_fila = fila >= edificio->fila && fila < edificio->fila + tipo->alto;
        if (dentro_col && dentro_fila)
            return i;
    }
    return -1;
}

/* La cola de cada edificio es su numero */
static void entrenar(void)
{
    if (elegido < 0)
        return;
    const char *unidad = TIPOS[edificios[elegido].tipo].produce;
    if (!unidad[0])
        return;
    if (!fw_production_enqueue(produccion, elegido, unidad))
        snprintf(aviso, sizeof aviso, "%s: %s", unidad, fw_production_missing(produccion, unidad));
}

static void cancelar(void)
{
    if (elegido < 0)
        return;
    int cuantos = fw_production_queue_count(produccion, elegido);
    if (cuantos > 0)
        fw_production_cancel(produccion, elegido, cuantos - 1);
}

/* Sale por la puerta (abajo al medio) al lugar libre mas cercano y camina
 * un poco para no tapar la salida. */
static void sacar_unidad(int numero_edificio, const char *nombre)
{
    if (num_unidades == MAX_UNIDADES)
        return;
    const Edificio *edificio = &edificios[numero_edificio];
    const TipoEdificio *tipo = &TIPOS[edificio->tipo];
    float puerta_x = (float)(edificio->col * CASILLA) + (float)(tipo->ancho * CASILLA) / 2;
    float puerta_y = (float)((edificio->fila + tipo->alto) * CASILLA) + RADIO_UNIDAD + 1;
    float radio = RADIO_UNIDAD;
    float velocidad = 60;
    if (nombre[0] == 't') {
        radio = 8;
        velocidad = 40;
    }
    if (!fw_crowd_find_spot(multitud, puerta_x, puerta_y, radio))
        return;
    float salida_x = fw_crowd_spot_x();
    float salida_y = fw_crowd_spot_y();
    FwAgent unidad = fw_agent_create(multitud, salida_x, salida_y, radio, velocidad);
    fw_agent_move_to(unidad, puerta_x, puerta_y + 3 * CASILLA);
    unidades[num_unidades] = unidad;
    radios[num_unidades] = radio;
    num_unidades++;
}

static void producir(float dt)
{
    int minas = fw_production_unlocked(produccion, "mina");
    fw_production_add_resource(produccion, "oro", (float)(minas * ORO_POR_MINA) * dt);
    fw_production_update(produccion, dt);
    const char *hecho = fw_production_poll(produccion);
    while (hecho[0]) {
        sacar_unidad(fw_production_poll_queue(produccion), hecho);
        hecho = fw_production_poll(produccion);
    }
}

static void dibujar_edificios(void)
{
    for (int i = 0; i < num_edificios; i++) {
        const Edificio *edificio = &edificios[i];
        const TipoEdificio *tipo = &TIPOS[edificio->tipo];
        float x = (float)(edificio->col * CASILLA);
        float y = (float)(edificio->fila * CASILLA);
        float ancho = (float)(tipo->ancho * CASILLA);
        float alto = (float)(tipo->alto * CASILLA);
        FwColor borde = fw_rgb(30, 30, 30);
        if (i == elegido)
            borde = fw_rgb(140, 255, 140);
        fw_draw_rect(x, y, ancho, alto, borde);
        fw_draw_debug_text(tipo->nombre, x + 3, y + 3, FW_WHITE);
        if (fw_production_queue_count(produccion, i) > 0) {   /* barra de progreso */
            float progreso = fw_production_progress(produccion, i);
            fw_fill_rect(x + 2, y + alto - 6, (ancho - 4) * progreso, 4, fw_rgb(120, 230, 120));
            char cola[8];
            snprintf(cola, sizeof cola, "%d", fw_production_queue_count(produccion, i));
            fw_draw_debug_text(cola, x + ancho - 10, y + 3, fw_rgb(255, 230, 120));
        }
    }
}

static void dibujar_unidades(void)
{
    for (int i = 0; i < num_unidades; i++)
        fw_fill_circle(fw_agent_x(unidades[i]), fw_agent_y(unidades[i]), radios[i],
                       fw_rgb(90, 140, 230));
}

static void dibujar_interfaz(void)
{
    char texto[96];
    fw_fill_rect(0, 480, 960, 60, fw_rgb(30, 30, 36));
    snprintf(texto, sizeof texto, "Oro: %d   Minas: %d   Unidades: %d",
             (int)fw_production_resource(produccion, "oro"),
             fw_production_unlocked(produccion, "mina"), num_unidades);
    fw_draw_debug_text(texto, 8, 488, fw_rgb(255, 230, 120));
    fw_draw_debug_text("1 cuartel 150  2 mina 100  3 fabrica 300  E entrenar  X cancelar",
                       8, 504, FW_WHITE);
    fw_draw_debug_text(aviso, 8, 520, fw_rgb(255, 140, 120));
}

int main(void)
{
    if (!fw_init("41 - Edificios y produccion", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(960, 540, FW_SCALE_LETTERBOX);
    preparar_produccion();
    preparar_campo();
    construir(0, 10, 8);                 /* un cuartel y una mina para empezar */
    construir(1, 20, 8);

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        for (int i = 0; i < 3; i++) {
            if (fw_was_key_pressed(FW_KEY_1 + i))
                colocando = i;
        }
        if (fw_was_mouse_pressed(FW_MOUSE_RIGHT)) colocando = -1;
        if (fw_was_key_pressed(FW_KEY_E))         entrenar();
        if (fw_was_key_pressed(FW_KEY_X))         cancelar();
        if (fw_was_key_pressed(FW_KEY_ESCAPE))    fw_quit();
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
            if (colocando >= 0)
                construir(colocando, col_colocar(), fila_colocar());
            else
                elegido = edificio_bajo_el_mouse();
        }

        /* logica */
        producir(dt);
        fw_crowd_update(multitud, dt);

        /* dibujo */
        fw_grid_draw(campo);
        dibujar_edificios();
        dibujar_unidades();
        if (colocando >= 0) {
            const TipoEdificio *tipo = &TIPOS[colocando];
            fw_grid_draw_footprint(campo, col_colocar(), fila_colocar(), tipo->ancho, tipo->alto,
                                   ".", fw_rgba(80, 255, 80, 110), fw_rgba(255, 60, 60, 130));
        }

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
