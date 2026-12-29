/*
 * Ejemplo 90 - Vestir al portador: equipo por capas que se gasta y se repara
 *
 * El portador (arte LPC) y lo que lleva puesto: cada pieza es una capa que se
 * dibuja con el cuerpo, asi que cambiarla le cambia el aspecto. Las piezas se
 * gastan con los golpes (unas duran mas que otras), se rompen y se reparan.
 *
 *   Mouse          arrastrar piezas entre la mochila y lo puesto
 *   1 2 3 4 5      cambiar la pieza de cabeza, torso, piernas, espalda, arma
 *   G              recibir un golpe: se gasta lo que protege
 *   Espacio        pegar: se gasta el arma
 *   R              reparar todo
 *   Flechas        girar
 *   Esc            salir
 *
 * Una pieza gastada se ve mas oscura; rota, casi negra, y no protege.
 *
 * Novedades: fw_anim_attach, fw_anim_detach_all, fw_item_set_durability,
 * fw_item_wear, fw_item_repair, fw_item_durability, fw_item_max_durability,
 * fw_item_is_broken.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO          480
#define ALTO           270
#define LADO           28        /* pixeles de una casilla de inventario */
#define PORTADOR_X     120       /* los pies */
#define PORTADOR_Y     200
#define ESCALA         2.0f
#define ESCALA_ICONO   0.8f
#define DESTELLO       10        /* cuadros que brilla al recibir un golpe */
#define GASTO_ARMA     6         /* por golpe */

enum { CABEZA, TORSO, PIERNAS, ESPALDA, ARMA, RANURAS };

static const char *NOMBRES_RANURA[RANURAS] = { "Cabeza", "Torso", "Piernas", "Espalda", "Arma" };

/* En el icono se ve la parte de la figura que importa: los pies van mas abajo
 * de la casilla cuanto mas arriba esta la pieza (pixeles desde arriba) */
static const int PIES_ICONO[RANURAS] = { 46, 36, 22, 34, 29 };

/* Cada pieza: su hoja (y la de atras, si tiene), a que profundidad va cada una
 * (las de LPC), cuanto dura y cuanto protege */
typedef struct {
    const char *nombre;
    int         ranura;
    int         profundidad;
    int         profundidad_atras;   /* 0: no tiene hoja de atras */
    int         durabilidad;
    int         proteccion;
} Pieza;

static const Pieza PIEZAS[] = {
    { "capucha",      CABEZA,  130, 0,   30,  1 },
    { "capacete",     CABEZA,  130, 0,   90,  3 },
    { "yelmo",        CABEZA,  130, 0,   140, 4 },
    { "gran_yelmo",   CABEZA,  130, 0,   200, 5 },
    { "cuero",        TORSO,   60,  0,   80,  3 },
    { "cota",         TORSO,   55,  0,   150, 5 },
    { "coraza",       TORSO,   60,  0,   260, 8 },
    { "grebas",       PIERNAS, 15,  0,   180, 3 },
    { "capa",         ESPALDA, 85,  -5,  60,  1 },
    { "espada_vieja", ARMA,    140, -2,  60,  0 },
    { "espada_larga", ARMA,    140, -1,  160, 0 },
    { "hacha",        ARMA,    140, -2,  200, 0 },
    { "maza",         ARMA,    140, -2,  240, 0 },
    { "mayal",        ARMA,    140, -2,  120, 0 },
};
#define CUANTAS_PIEZAS ((int)(sizeof PIEZAS / sizeof PIEZAS[0]))

/* Lo que se ve de cada pieza: puesta (pegada al cuerpo) y como icono */
typedef struct {
    FwAnimator puesta, puesta_atras;
    FwAnimator icono, icono_atras;
} Dibujo;

static FwAnimator  portador;
static Dibujo      dibujos[CUANTAS_PIEZAS];
static FwInventory equipo[RANURAS];
static FwInventory mochila;
static float       angulo = 90;           /* hacia donde mira: 90 = abajo */
static bool        golpeando = false;
static int         brillo = 0;          /* cuadros que le quedan */
static char        aviso[80] = "";

/* El numero de objeto de una pieza (los objetos van de 1 en adelante) */
static int objeto(int pieza)
{
    return pieza + 1;
}

static FwAnimator cargar_hoja(const char *nombre, const char *sufijo)
{
    char ruta[96];
    snprintf(ruta, sizeof ruta, "assets/%s%s.json", nombre, sufijo);
    FwAnimator hoja = fw_anim_load_aseprite(ruta);
    fw_anim_play(hoja, "quieto");
    return hoja;
}

static void preparar_piezas(void)
{
    for (int i = 0; i < CUANTAS_PIEZAS; i++) {
        const Pieza *pieza = &PIEZAS[i];
        Dibujo *dibujo = &dibujos[i];
        dibujo->puesta = cargar_hoja(pieza->nombre, "");
        dibujo->icono = fw_anim_copy(dibujo->puesta);
        fw_anim_set_scale(dibujo->icono, ESCALA_ICONO);
        fw_anim_play(dibujo->icono, "quieto");
        fw_anim_set_angle(dibujo->icono, 90);
        dibujo->puesta_atras = 0;
        dibujo->icono_atras = 0;
        if (pieza->profundidad_atras != 0) {
            dibujo->puesta_atras = cargar_hoja(pieza->nombre, "_atras");
            dibujo->icono_atras = fw_anim_copy(dibujo->puesta_atras);
            fw_anim_attach(dibujo->icono, dibujo->icono_atras, pieza->profundidad_atras);
        }
        fw_item_set_kind(objeto(i), pieza->ranura);
        fw_item_set_durability(objeto(i), (float)pieza->durabilidad);
    }
}

static void preparar_inventarios(void)
{
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        equipo[ranura] = fw_inv_create(1, 1);
        fw_inv_set_single(equipo[ranura], FW_TRUE);
        fw_inv_set_accept(equipo[ranura], 1u << ranura);
        fw_inv_set_layout(equipo[ranura], 250, (float)(24 + ranura * (LADO + 8)), LADO);
    }
    fw_inv_set_colors(fw_rgb(34, 32, 38), fw_rgb(52, 48, 56), fw_rgba(90, 160, 90, 120),
                      fw_rgba(170, 60, 60, 120));
    mochila = fw_inv_create(3, 5);
    fw_inv_set_layout(mochila, 370, 24, LADO);
    /* empieza con capucha, cuero y espada vieja; lo demas, en la mochila */
    fw_inv_add(equipo[CABEZA], objeto(0));
    fw_inv_add(equipo[TORSO], objeto(4));
    fw_inv_add(equipo[ARMA], objeto(9));
    for (int i = 0; i < CUANTAS_PIEZAS; i++) {
        if (i != 0 && i != 4 && i != 9)
            fw_inv_add(mochila, objeto(i));
    }
}

/* Lo que se gasto se ve: de su color a oscuro; rota, casi negra */
static FwColor color_de(int item)
{
    if (fw_item_is_broken(item))
        return fw_rgb(110, 70, 60);
    int queda = (int)fw_item_durability(item);
    int maximo = (int)fw_item_max_durability(item);
    int porciento = queda * 100 / maximo;
    return fw_rgb(150 + porciento, 130 + porciento * 125 / 100, 120 + porciento * 135 / 100);
}

/* La pieza puesta en una ranura; 0 si esta vacia */
static int puesta_en(int ranura)
{
    if (fw_inv_count(equipo[ranura]) == 0)
        return 0;
    return fw_inv_item(equipo[ranura], 0);
}

/* Se arma de nuevo cada cuadro: el cuerpo y encima (o detras) lo que lleva */
static void vestir(void)
{
    fw_anim_detach_all(portador);
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        int item = puesta_en(ranura);
        if (item == 0)
            continue;
        const Pieza *pieza = &PIEZAS[item - 1];
        const Dibujo *dibujo = &dibujos[item - 1];
        fw_anim_set_tint(dibujo->puesta, color_de(item));
        fw_anim_attach(portador, dibujo->puesta, pieza->profundidad);
        if (dibujo->puesta_atras != 0) {
            fw_anim_set_tint(dibujo->puesta_atras, color_de(item));
            fw_anim_attach(portador, dibujo->puesta_atras, pieza->profundidad_atras);
        }
    }
}

/* Teclas 1 a 5: la siguiente pieza de esa ranura que haya en la mochila */
static void cambiar_pieza(int ranura)
{
    int antes = puesta_en(ranura);
    int siguiente = 0;
    for (int paso = 1; paso <= CUANTAS_PIEZAS && siguiente == 0; paso++) {
        int item = (antes + paso - 1) % CUANTAS_PIEZAS + 1;
        if (PIEZAS[item - 1].ranura == ranura && fw_inv_contains(mochila, item))
            siguiente = item;
    }
    if (siguiente == 0)
        return;
    fw_inv_remove(mochila, siguiente);
    if (antes != 0) {
        fw_inv_remove(equipo[ranura], antes);
        fw_inv_add(mochila, antes);
    }
    fw_inv_add(equipo[ranura], siguiente);
}

static int proteccion_total(void)
{
    int total = 0;
    for (int ranura = 0; ranura < ARMA; ranura++) {
        int item = puesta_en(ranura);
        if (item != 0 && !fw_item_is_broken(item))
            total += PIEZAS[item - 1].proteccion;
    }
    return total;
}

/* Cada pieza que protege se gasta un poco; la que se rompe avisa */
static void recibir_golpe(void)
{
    brillo = DESTELLO;
    for (int ranura = 0; ranura < ARMA; ranura++) {
        int item = puesta_en(ranura);
        if (item == 0)
            continue;
        int gasto = fw_random_int(6, 14);
        if (fw_item_wear(item, (float)gasto))
            snprintf(aviso, sizeof aviso, "Se rompio: %s", PIEZAS[item - 1].nombre);
    }
}

static void pegar(void)
{
    if (golpeando)
        return;
    golpeando = true;
    fw_anim_play(portador, "golpe");
    fw_anim_restart(portador);
    int arma_puesta = puesta_en(ARMA);
    if (arma_puesta != 0 && fw_item_wear(arma_puesta, GASTO_ARMA))
        snprintf(aviso, sizeof aviso, "Se rompio: %s", PIEZAS[arma_puesta - 1].nombre);
}

static void reparar_todo(void)
{
    for (int i = 0; i < CUANTAS_PIEZAS; i++)
        fw_item_repair(objeto(i), 0);
    snprintf(aviso, sizeof aviso, "Todo reparado");
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    if (fw_was_key_pressed(FW_KEY_1))      cambiar_pieza(CABEZA);
    if (fw_was_key_pressed(FW_KEY_2))      cambiar_pieza(TORSO);
    if (fw_was_key_pressed(FW_KEY_3))      cambiar_pieza(PIERNAS);
    if (fw_was_key_pressed(FW_KEY_4))      cambiar_pieza(ESPALDA);
    if (fw_was_key_pressed(FW_KEY_5))      cambiar_pieza(ARMA);
    if (fw_was_key_pressed(FW_KEY_G))      recibir_golpe();
    if (fw_was_key_pressed(FW_KEY_SPACE))  pegar();
    if (fw_was_key_pressed(FW_KEY_R))      reparar_todo();
    if (fw_was_key_pressed(FW_KEY_LEFT))   angulo -= 90;
    if (fw_was_key_pressed(FW_KEY_RIGHT))  angulo += 90;
}

static void mover_portador(void)
{
    if (golpeando && fw_anim_finished(portador)) {
        golpeando = false;
        fw_anim_play(portador, "quieto");
    }
    fw_anim_set_angle(portador, angulo);
    FwColor tinte = FW_WHITE;
    if (brillo > 0) {
        brillo--;
        tinte = fw_rgb(255, 150, 140);
    }
    fw_anim_set_tint(portador, tinte);
}

static void dibujar_portador(void)
{
    fw_fill_rect(20, PORTADOR_Y - 6, 200, 12, fw_rgb(36, 34, 40));     /* el piso */
    vestir();
    fw_anim_draw(portador, PORTADOR_X, PORTADOR_Y, FW_FLIP_NONE);
    char linea[48];
    snprintf(linea, sizeof linea, "Proteccion %d", proteccion_total());
    fw_draw_debug_text(linea, 20, 216, fw_rgb(200, 190, 170));
}

/* El icono de cada pieza (su hoja, sola, recortada a la casilla) y lo que le queda */
static void dibujar_icono(int item, float x, float y)
{
    int ranura = PIEZAS[item - 1].ranura;
    fw_anim_set_tint(dibujos[item - 1].icono, color_de(item));
    fw_clip_set((int)x, (int)y, LADO, LADO);
    fw_anim_draw(dibujos[item - 1].icono, x + LADO / 2, y + PIES_ICONO[ranura], FW_FLIP_NONE);
    fw_clip_reset();
    int queda = (int)fw_item_durability(item);
    int maximo = (int)fw_item_max_durability(item);
    int lleno = (LADO - 4) * queda / maximo;
    fw_fill_rect(x + 2, y + LADO - 3, LADO - 4, 2, fw_rgb(50, 20, 20));
    fw_fill_rect(x + 2, y + LADO - 3, (float)lleno, 2, fw_rgb(200, 170, 80));
}

static void dibujar_inventario(FwInventory inventario)
{
    fw_inv_draw(inventario);
    for (int i = 0; i < fw_inv_count(inventario); i++) {
        int item = fw_inv_item(inventario, i);
        dibujar_icono(item, fw_inv_item_x(inventario, item), fw_inv_item_y(inventario, item));
    }
}

static void dibujar_equipo(void)
{
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        dibujar_inventario(equipo[ranura]);
        float y = (float)(24 + ranura * (LADO + 8) + 10);
        fw_draw_debug_text(NOMBRES_RANURA[ranura], 284, y, fw_rgb(170, 160, 150));
    }
    fw_draw_debug_text("Mochila", 370, 10, fw_rgb(170, 160, 150));
    dibujar_inventario(mochila);
    int en_la_mano = fw_inv_held();
    if (en_la_mano != 0)
        dibujar_icono(en_la_mano, fw_inv_held_x(), fw_inv_held_y());
    int encima = fw_inv_hovered_item(mochila);
    for (int ranura = 0; ranura < RANURAS; ranura++) {
        if (encima == 0)
            encima = fw_inv_hovered_item(equipo[ranura]);
    }
    if (encima != 0) {
        char linea[64];
        snprintf(linea, sizeof linea, "%s  %d/%d", PIEZAS[encima - 1].nombre,
                 (int)fw_item_durability(encima), (int)fw_item_max_durability(encima));
        fw_draw_debug_text(linea, 250, 210, FW_WHITE);
    }
}

int main(void)
{
    if (!fw_init("90 - Vestir al portador", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    portador = fw_anim_load_aseprite("assets/cuerpo.json");
    fw_anim_set_scale(portador, ESCALA);
    fw_anim_play(portador, "quieto");
    preparar_piezas();
    preparar_inventarios();

    while (fw_frame()) {
        /* entrada */
        teclas();
        for (int ranura = 0; ranura < RANURAS; ranura++)
            fw_inv_update(equipo[ranura]);
        fw_inv_update(mochila);

        /* logica */
        mover_portador();

        /* dibujo */
        fw_clear(fw_rgb(16, 15, 18));
        dibujar_portador();
        dibujar_equipo();

        /* interfaz */
        fw_draw_debug_text(aviso, 20, 10, fw_rgb(230, 150, 120));
        fw_draw_debug_text("G golpe   Espacio pegar   R reparar   1-5 cambiar",
                           20, ALTO - 14, fw_rgb(130, 130, 150));
    }

    fw_shutdown();
    return 0;
}
