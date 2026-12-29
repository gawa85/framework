/*
 * Ejemplo 98 - Tienda
 *
 * Un herrero de pueblo: a la izquierda lo que vende, a la derecha la mochila.
 * Un click en algo suyo lo compra; un click en algo tuyo se lo vende. Paga
 * menos de lo que cobra, menos todavia por lo gastado, y no compra cualquier
 * cosa: frascos no. Lo que le vendes queda a la venta al mismo precio que te
 * pago, por si fue sin querer (recompra).
 *
 *   Click     comprar o vender
 *   F         tener fe o no: el herrero es devoto y le hace precio al que reza
 *   R         renovar la mercaderia
 *   Esc       salir
 *
 * Novedades: fw_shop_create, fw_shop_stock, fw_shop_set_rates, fw_shop_set_buys,
 * fw_shop_set_discount, fw_shop_add, fw_shop_clear, fw_shop_price, fw_shop_offer,
 * fw_shop_is_buyback, fw_shop_buy, fw_shop_sell, fw_item_set_value.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO        320
#define ALTO         180
#define ZOOM         4
#define CASILLA      16          /* pixeles */
#define ORO_INICIAL  150
#define DESCUENTO_FE 0.2f

enum { ARMA = 1, DEFENSA = 2, FRASCO = 3 };

typedef struct {
    const char *nombre;
    int tipo;
    int ancho, alto;            /* casillas */
    int valor;
    int durabilidad;            /* 0: no se gasta */
    int gastado;                /* cuanto le falta al empezar */
    int rojo, verde, azul;
} Objeto;

static const Objeto OBJETOS[] = {
    /* nombre         tipo     ancho alto valor dura gastado  color */
    { "espada",       ARMA,    1,    3,   120,  100, 0,       170, 175, 190 },
    { "hacha",        ARMA,    2,    3,   160,  100, 0,       150, 120, 100 },
    { "escudo",       DEFENSA, 2,    2,   90,   100, 0,       120, 90,  60 },
    { "yelmo",        DEFENSA, 2,    2,   110,  100, 0,       140, 140, 150 },
    { "frasco",       FRASCO,  1,    1,   25,   0,   0,       170, 40,  50 },
    { "daga gastada", ARMA,    1,    2,   60,   100, 70,      110, 105, 100 },
    { "maza vieja",   ARMA,    1,    3,   80,   100, 40,      100, 100, 110 },
};
#define CUANTOS ((int)(sizeof OBJETOS / sizeof OBJETOS[0]))

static FwShop      herrero;
static FwInventory mochila;
static int         oro = ORO_INICIAL;
static int         con_fe = 0;
static char        aviso[64] = "";

/* Los objetos son el numero de su fila + 1 */
static void preparar(void)
{
    for (int i = 0; i < CUANTOS; i++) {
        const Objeto *o = &OBJETOS[i];
        int numero = i + 1;
        fw_item_set_size(numero, o->ancho, o->alto);
        fw_item_set_kind(numero, o->tipo);
        fw_item_set_value(numero, o->valor);
        if (o->durabilidad > 0) {
            fw_item_set_durability(numero, (float)o->durabilidad);
            fw_item_wear(numero, (float)o->gastado);
        }
    }
    herrero = fw_shop_create(6, 6);
    fw_shop_set_rates(herrero, 1.0f, 0.4f);                     /* cobra el valor, paga 40% */
    fw_shop_set_buys(herrero, (1u << ARMA) | (1u << DEFENSA));  /* frascos no */
    fw_inv_set_layout(fw_shop_stock(herrero), 16, 40, CASILLA);
    mochila = fw_inv_create(6, 6);
    fw_inv_set_layout(mochila, 208, 40, CASILLA);
}

/* Lo de siempre a la venta; lo gastado y el frasco ya estan en la mochila */
static void renovar(void)
{
    fw_shop_clear(herrero);
    for (int numero = 1; numero <= 4; numero++) {
        if (!fw_inv_contains(mochila, numero))
            fw_shop_add(herrero, numero);
    }
}

static void comprar_o_vender(void)
{
    int de_el = fw_inv_hovered_item(fw_shop_stock(herrero));
    int mio = fw_inv_hovered_item(mochila);
    if (de_el) {
        int queda = fw_shop_buy(herrero, de_el, mochila, oro);
        if (queda < 0)
            snprintf(aviso, sizeof aviso, "no alcanza o no entra");
        else
            snprintf(aviso, sizeof aviso, "compraste %s por %d", OBJETOS[de_el - 1].nombre,
                     oro - queda);
        if (queda >= 0)
            oro = queda;
    }
    if (mio) {
        int ahora = fw_shop_sell(herrero, mio, mochila, oro);
        if (ahora < 0)
            snprintf(aviso, sizeof aviso, "eso no lo compra");
        else
            snprintf(aviso, sizeof aviso, "vendiste %s por %d", OBJETOS[mio - 1].nombre,
                     ahora - oro);
        if (ahora >= 0)
            oro = ahora;
    }
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    if (fw_was_key_pressed(FW_KEY_R)) renovar();
    if (fw_was_key_pressed(FW_KEY_F)) {
        con_fe = 1 - con_fe;
        fw_shop_set_discount(herrero, con_fe ? DESCUENTO_FE : 0);
    }
    if (fw_was_mouse_pressed(FW_MOUSE_LEFT))
        comprar_o_vender();
}

/* Cada objeto: un rectangulo de su color; lo gastado, mas oscuro */
static void dibujar_objetos(FwInventory inv)
{
    for (int i = 0; i < fw_inv_count(inv); i++) {
        int numero = fw_inv_item(inv, i);
        const Objeto *o = &OBJETOS[numero - 1];
        int luz = 40 + (int)(60 * fw_item_condition(numero));
        float x = fw_inv_item_x(inv, numero);
        float y = fw_inv_item_y(inv, numero);
        fw_fill_rect(x + 2, y + 2, fw_inv_item_w(inv, numero) - 4, fw_inv_item_h(inv, numero) - 4,
                     fw_rgb(o->rojo * luz / 100, o->verde * luz / 100, o->azul * luz / 100));
    }
}

/* Abajo: que es lo que esta bajo el mouse y cuanto vale */
static void dibujar_precio(void)
{
    char texto[80];
    int de_el = fw_inv_hovered_item(fw_shop_stock(herrero));
    int mio = fw_inv_hovered_item(mochila);
    if (de_el) {
        snprintf(texto, sizeof texto, "%s: cuesta %d%s", OBJETOS[de_el - 1].nombre,
                 fw_shop_price(herrero, de_el),
                 fw_shop_is_buyback(herrero, de_el) ? " (recompra)" : "");
        fw_draw_debug_text(texto, 16, 152, fw_rgb(230, 210, 160));
    }
    if (mio) {
        int oferta = fw_shop_offer(herrero, mio);
        if (oferta > 0)
            snprintf(texto, sizeof texto, "%s: te paga %d", OBJETOS[mio - 1].nombre, oferta);
        else
            snprintf(texto, sizeof texto, "%s: no lo compra", OBJETOS[mio - 1].nombre);
        fw_draw_debug_text(texto, 16, 152, fw_rgb(160, 210, 230));
    }
}

static void dibujar(void)
{
    char texto[64];
    fw_clear(fw_rgb(24, 20, 22));
    fw_draw_debug_text("el herrero", 16, 26, fw_rgb(200, 180, 150));
    fw_draw_debug_text("tu mochila", 208, 26, fw_rgb(200, 180, 150));
    fw_inv_draw(fw_shop_stock(herrero));
    fw_inv_draw(mochila);
    dibujar_objetos(fw_shop_stock(herrero));
    dibujar_objetos(mochila);
    snprintf(texto, sizeof texto, "oro %d   fe: %s", oro, con_fe ? "si" : "no");
    fw_draw_debug_text(texto, 16, 6, fw_rgb(240, 200, 90));
    dibujar_precio();
    fw_draw_debug_text(aviso, 16, 164, fw_rgb(200, 200, 200));
}

int main(void)
{
    if (!fw_init("98 - Tienda", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    preparar();
    renovar();
    fw_inv_add(mochila, 5);
    fw_inv_add(mochila, 6);
    fw_inv_add(mochila, 7);

    while (fw_frame()) {
        teclas();
        dibujar();
    }

    fw_shop_free(herrero);
    fw_inv_free(mochila);
    fw_shutdown();
    return 0;
}
