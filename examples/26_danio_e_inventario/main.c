/*
 * Ejemplo 26 - Numeros de dano e inventario con arrastrar y soltar (estilo Diablo)
 *
 * Tres esqueletos a la izquierda y, a la derecha, el equipo y la mochila.
 *
 *   Click en un esqueleto   pegarle
 *   Click en un objeto      agarrarlo (y otro click para soltarlo)
 *   Click derecho           tomar la pocion que esta bajo el mouse
 *
 * - El dano sale flotando (fw_popup); los criticos salen grandes y
 *   amarillos. El arma equipada cambia el dano.
 * - Al morir, el esqueleto tira un objeto al piso: click para agarrarlo y
 *   llevarlo a la mochila. Cada objeto ocupa su tamano en casillas (la
 *   espada 1x3).
 * - Ranuras de equipo (arma, escudo, anillo, casco) que solo aceptan su tipo.
 *   Soltar sobre otro objeto los cambia. Soltar en el piso lo tira.
 * - Los esqueletos tambien pegan; el escudo y el casco restan dano.
 *
 * Novedades: fw_popup_add/_ex/draw, fw_item_set_size/kind, fw_inv_create,
 * fw_inv_set_layout/single/accept, fw_inv_add, fw_inv_update, fw_inv_draw,
 * fw_inv_held/_x/_y, fw_inv_hold, fw_inv_release, fw_inv_hovered_item.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO_PANTALLA              480     /* pantalla logica */
#define ALTO_PANTALLA               270
#define PANEL_X                     260     /* de aca a la derecha: equipo y mochila */
#define CASILLA_HOJA                16      /* pixeles de una casilla en assets/objetos.png */
#define CASILLA_MOCHILA             20      /* pixeles de una casilla de la mochila */
#define MAX_OBJETOS                 512     /* los numeros de objeto van de 1 a 511 */
#define MAX_PISO                    64      /* objetos tirados en el piso */
#define CANTIDAD_ESQUELETOS         3
#define VIDA_ESQUELETO              40
#define REVIVE_EN                   3       /* segundos que tarda en volver un esqueleto */
#define ALCANCE                     22      /* pixeles: el click le pega si cae asi de cerca */
#define VIDA_MAXIMA                 100
#define CURA                        25      /* vida que da una pocion */
#define PROBABILIDAD_CRITICO        0.15f   /* un critico hace dano doble */
#define PROBABILIDAD_CRITICO_ANILLO 0.35f   /* y con el anillo puesto */
#define HEROE_X                     125     /* donde salen los numeros de dano del heroe */
#define HEROE_Y                     190

/* Clases: a que ranura de equipo puede ir cada objeto (0..31) */
enum { CLASE_VARIOS, CLASE_ARMA, CLASE_ESCUDO, CLASE_ANILLO, CLASE_CASCO, CLASE_POCION };

/* Tipos: lo que es cada objeto */
enum { ESPADA, HACHA, ESCUDO, POCION, ANILLO, CASCO, TIPOS_DE_OBJETO };

typedef struct {
    const char *nombre;     /* el que se ve con el mouse encima */
    int hoja_x;             /* donde empieza su icono en objetos.png */
    int columnas, filas;    /* lo que ocupa en la mochila */
    int clase;
} TipoDeObjeto;

static const TipoDeObjeto TIPOS[TIPOS_DE_OBJETO] = {
    { "Espada (6-10)",           0, 1, 3, CLASE_ARMA },
    { "Hacha (9-16)",           16, 2, 3, CLASE_ARMA },
    { "Escudo (-2 dano)",       48, 2, 2, CLASE_ESCUDO },
    { "Pocion (+25 vida)",      80, 1, 1, CLASE_POCION },
    { "Anillo (+20% critico)",  96, 1, 1, CLASE_ANILLO },
    { "Casco (-1 dano)",       112, 2, 2, CLASE_CASCO },
};

/* Ranuras de equipo: cada una acepta una sola clase */
enum { RANURA_ARMA, RANURA_ESCUDO, RANURA_ANILLO, RANURA_CASCO, CANTIDAD_RANURAS };
static const char *TITULO_RANURA[CANTIDAD_RANURAS] = { "Arma", "Escudo", "Anillo", "Casco" };
static const int   CLASE_RANURA[CANTIDAD_RANURAS] = {
    CLASE_ARMA, CLASE_ESCUDO, CLASE_ANILLO, CLASE_CASCO
};

typedef struct {
    float x, y;             /* los pies, en pantalla */
    float vida;
    float revive_en;        /* segundos que faltan para que vuelva; 0 o menos: vivo */
} Esqueleto;

typedef struct {
    int objeto;
    float x, y;
} ObjetoEnElPiso;

static int            tipo_de[MAX_OBJETOS];   /* cada objeto es un numero; aca su tipo */
static int            siguiente_objeto = 1;
static FwTexture      iconos;                 /* hoja con los iconos de los objetos */
static FwTexture      hoja_heroe;
static FwTexture      hoja_esqueleto;
static FwInventory    mochila;
static FwInventory    ranuras[CANTIDAD_RANURAS];
static Esqueleto      esqueletos[CANTIDAD_ESQUELETOS] = {
    { 50, 100, VIDA_ESQUELETO, 0 },
    { 125, 80, VIDA_ESQUELETO, 0 },
    { 200, 100, VIDA_ESQUELETO, 0 },
};
static ObjetoEnElPiso piso[MAX_PISO];
static int            en_piso = 0;            /* cuantos hay en el piso */
static float          vida = VIDA_MAXIMA;     /* la del heroe */
static float          proximo_golpe = 2;      /* segundos hasta que pegue un esqueleto */

static float menor(float a, float b)
{
    return a < b ? a : b;
}

/* Al llegar a MAX_OBJETOS los numeros vuelven a empezar; el 0 es "ninguno" */
static int nuevo_objeto(int tipo)
{
    int objeto = siguiente_objeto % MAX_OBJETOS;
    if (objeto == 0) {
        siguiente_objeto++;
        objeto = siguiente_objeto % MAX_OBJETOS;
    }
    siguiente_objeto++;
    tipo_de[objeto] = tipo;
    fw_item_set_size(objeto, TIPOS[tipo].columnas, TIPOS[tipo].filas);
    fw_item_set_kind(objeto, TIPOS[tipo].clase);
    return objeto;
}

/* El icono entra en el rectangulo, centrado y sin deformarse */
static void dibujar_icono(int objeto, float x, float y, float ancho, float alto)
{
    const TipoDeObjeto *tipo = &TIPOS[tipo_de[objeto]];
    float ancho_hoja = (float)tipo->columnas * CASILLA_HOJA;
    float alto_hoja = (float)tipo->filas * CASILLA_HOJA;
    float escala = menor(ancho / ancho_hoja, alto / alto_hoja);
    float ancho_final = ancho_hoja * escala;
    float alto_final = alto_hoja * escala;
    float izquierda = x + (ancho - ancho_final) / 2;
    float arriba = y + (alto - alto_final) / 2;
    fw_draw_texture_ex(iconos, (float)tipo->hoja_x, 0, ancho_hoja, alto_hoja,
                       izquierda, arriba, ancho_final, alto_final, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

/* El tipo de lo que esta puesto en una ranura (-1 si esta vacia) */
static int equipado(int ranura)
{
    int objeto = fw_inv_item(ranuras[ranura], 0);
    if (objeto == 0)
        return -1;
    return tipo_de[objeto];
}

static bool mouse_en_panel(void)
{
    return fw_mouse_x() >= PANEL_X;
}

/* El mouse apunta al cuerpo del esqueleto (que esta un poco arriba de los pies) */
static bool apunta_a(const Esqueleto *esqueleto)
{
    return fw_distance(fw_mouse_x(), fw_mouse_y(), esqueleto->x, esqueleto->y - 24) <= ALCANCE;
}

/* Quien llama se fija antes que haya lugar */
static void tirar_al_piso(int objeto, float x, float y)
{
    piso[en_piso].objeto = objeto;
    piso[en_piso].x = x;
    piso[en_piso].y = y;
    en_piso++;
}

static void preparar_inventario(void)
{
    mochila = fw_inv_create(10, 6);
    fw_inv_set_layout(mochila, 270, 140, CASILLA_MOCHILA);
    for (int i = 0; i < CANTIDAD_RANURAS; i++) {
        ranuras[i] = fw_inv_create(1, 1);
        fw_inv_set_layout(ranuras[i], 272 + (float)i * 52, 40, 40);
        fw_inv_set_single(ranuras[i], FW_TRUE);             /* un objeto, de cualquier tamano */
        fw_inv_set_accept(ranuras[i], 1u << CLASE_RANURA[i]);
    }
    fw_inv_add(ranuras[RANURA_ARMA], nuevo_objeto(ESPADA));
    fw_inv_add(mochila, nuevo_objeto(POCION));
    fw_inv_add(mochila, nuevo_objeto(POCION));
    fw_inv_add(mochila, nuevo_objeto(ESCUDO));
}

static void usar_pocion(int objeto)
{
    if (objeto == 0 || tipo_de[objeto] != POCION)
        return;
    fw_inv_remove(mochila, objeto);
    vida = menor(VIDA_MAXIMA, vida + CURA);
    fw_popup_add(HEROE_X, HEROE_Y, "+25", fw_rgb(90, 230, 110));
}

/* Levanta el objeto del piso que esta bajo el mouse (el de mas arriba) */
static bool levantar_del_piso(void)
{
    for (int i = en_piso - 1; i >= 0; i--) {
        if (fw_distance(fw_mouse_x(), fw_mouse_y(), piso[i].x, piso[i].y) < 12) {
            fw_inv_hold(piso[i].objeto);
            en_piso--;
            piso[i] = piso[en_piso];          /* el ultimo ocupa su lugar */
            return true;
        }
    }
    return false;
}

static void golpear(Esqueleto *esqueleto)
{
    int arma = equipado(RANURA_ARMA);
    int dano;
    if (arma == HACHA)
        dano = fw_random_int(9, 16);
    else if (arma == ESPADA)
        dano = fw_random_int(6, 10);
    else
        dano = fw_random_int(1, 3);           /* a pinas */

    float probabilidad = PROBABILIDAD_CRITICO;
    if (equipado(RANURA_ANILLO) == ANILLO)
        probabilidad = PROBABILIDAD_CRITICO_ANILLO;
    bool critico = fw_random_float(0, 1) < probabilidad;

    char texto[16];
    if (critico) {
        dano *= 2;
        snprintf(texto, sizeof texto, "%d!", dano);
        fw_popup_add_ex(esqueleto->x, esqueleto->y - 40, texto, FW_YELLOW, 2);
    } else {
        snprintf(texto, sizeof texto, "%d", dano);
        fw_popup_add(esqueleto->x, esqueleto->y - 40, texto, FW_WHITE);
    }

    esqueleto->vida -= (float)dano;
    if (esqueleto->vida <= 0) {
        esqueleto->revive_en = REVIVE_EN;
        if (en_piso < MAX_PISO) {
            int objeto = nuevo_objeto(fw_random_int(0, TIPOS_DE_OBJETO - 1));
            tirar_al_piso(objeto, esqueleto->x, esqueleto->y - 6);
        }
    }
}

/* Le pega al primer esqueleto vivo que esta bajo el mouse */
static bool pegar(void)
{
    for (int i = 0; i < CANTIDAD_ESQUELETOS; i++) {
        Esqueleto *esqueleto = &esqueletos[i];
        if (esqueleto->revive_en <= 0 && apunta_a(esqueleto)) {
            golpear(esqueleto);
            return true;
        }
    }
    return false;
}

/* Un click fuera del panel: tirar lo que esta en la mano, levantar o pegar */
static void click_en_el_mundo(void)
{
    if (fw_inv_held()) {
        if (en_piso < MAX_PISO)
            tirar_al_piso(fw_inv_release(), fw_mouse_x(), fw_mouse_y());
        else
            fw_inv_return_held();             /* piso lleno: vuelve a donde estaba */
        return;
    }
    if (!levantar_del_piso())
        pegar();
}

/* De vez en cuando pega un esqueleto al azar, si esta vivo */
static void esqueletos_pegan(float dt)
{
    proximo_golpe -= dt;
    if (proximo_golpe > 0)
        return;
    proximo_golpe = fw_random_float(1.2f, 2.5f);
    int i = fw_random_int(0, CANTIDAD_ESQUELETOS - 1);
    if (esqueletos[i].revive_en > 0)
        return;

    int dano = fw_random_int(3, 7);
    if (equipado(RANURA_ESCUDO) == ESCUDO)
        dano -= 2;
    if (equipado(RANURA_CASCO) == CASCO)
        dano -= 1;
    if (dano < 1)
        dano = 1;
    vida -= (float)dano;

    char texto[16];
    snprintf(texto, sizeof texto, "-%d", dano);
    fw_popup_add(HEROE_X, HEROE_Y, texto, FW_RED);
    if (vida <= 0) {
        vida = VIDA_MAXIMA;
        fw_popup_add_ex(HEROE_X, HEROE_Y - 20, "De nuevo!", fw_rgb(150, 200, 255), 2);
    }
}

static void revivir_esqueletos(float dt)
{
    for (int i = 0; i < CANTIDAD_ESQUELETOS; i++) {
        if (esqueletos[i].revive_en <= 0)
            continue;
        esqueletos[i].revive_en -= dt;
        if (esqueletos[i].revive_en <= 0)
            esqueletos[i].vida = VIDA_ESQUELETO;
    }
}

/* El piso, los esqueletos, el heroe y su vida */
static void dibujar_mundo(void)
{
    fw_clear(fw_rgb(70, 88, 60));
    for (int i = 0; i < en_piso; i++) {
        fw_fill_circle(piso[i].x, piso[i].y + 6, 9, fw_rgba(0, 0, 0, 60));      /* sombra */
        dibujar_icono(piso[i].objeto, piso[i].x - 10, piso[i].y - 12, 20, 20);
    }

    for (int i = 0; i < CANTIDAD_ESQUELETOS; i++) {
        const Esqueleto *esqueleto = &esqueletos[i];
        if (esqueleto->revive_en > 0)
            continue;
        FwColor tinte = FW_WHITE;
        if (!mouse_en_panel() && apunta_a(esqueleto))
            tinte = fw_rgb(255, 200, 200);    /* rojizo: se le puede pegar */
        float x = esqueleto->x;
        float y = esqueleto->y;
        fw_draw_texture_ex(hoja_esqueleto, 0, 0, 24, 32, x - 24, y - 58, 48, 64,
                           0, 0, 0, FW_FLIP_NONE, tinte);
        fw_fill_rect(x - 15, y + 8, 30, 3, fw_rgb(60, 20, 20));
        fw_fill_rect(x - 15, y + 8, 30 * esqueleto->vida / VIDA_ESQUELETO, 3, FW_RED);
    }

    /* el heroe, de espaldas (fila 4 de la hoja: mirando al norte) */
    fw_draw_texture_ex(hoja_heroe, 0, 4 * 32, 24, 32, HEROE_X - 24, HEROE_Y - 18, 48, 64,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE);
    fw_fill_rect(10, 255, VIDA_MAXIMA, 8, fw_rgb(60, 20, 20));
    fw_fill_rect(10, 255, vida, 8, FW_RED);
    fw_draw_debug_text("Vida", 114, 255, FW_WHITE);
    fw_popup_draw();
}

/* Equipo y mochila, con el icono de cada objeto encima de su casilla */
static void dibujar_panel(void)
{
    fw_fill_rect(PANEL_X, 0, ANCHO_PANTALLA - PANEL_X, ALTO_PANTALLA, fw_rgb(40, 34, 46));
    fw_draw_debug_text("Equipo", 270, 10, FW_WHITE);
    for (int i = 0; i < CANTIDAD_RANURAS; i++) {
        fw_inv_draw(ranuras[i]);
        const char *titulo = TITULO_RANURA[i];
        float centro = 292 + (float)i * 52;
        fw_draw_debug_text(titulo, centro - (float)fw_text_width(FW_NONE, titulo) / 2, 86,
                           fw_rgb(170, 160, 180));
        int objeto = fw_inv_item(ranuras[i], 0);
        if (objeto) {
            float x = fw_inv_item_x(ranuras[i], objeto);
            float y = fw_inv_item_y(ranuras[i], objeto);
            dibujar_icono(objeto, x + 3, y + 3, 34, 34);
        }
    }

    fw_draw_debug_text("Mochila", 270, 124, FW_WHITE);
    fw_inv_draw(mochila);
    for (int i = 0; i < fw_inv_count(mochila); i++) {
        int objeto = fw_inv_item(mochila, i);
        dibujar_icono(objeto, fw_inv_item_x(mochila, objeto), fw_inv_item_y(mochila, objeto),
                      fw_inv_item_w(mochila, objeto), fw_inv_item_h(mochila, objeto));
    }
}

/* El nombre en un recuadro junto al mouse, sin salirse por la derecha */
static void dibujar_nombre(int objeto)
{
    const char *nombre = TIPOS[tipo_de[objeto]].nombre;
    float ancho = (float)fw_text_width(FW_NONE, nombre) + 6;
    float x = menor(fw_mouse_x() + 8, ANCHO_PANTALLA - ancho);
    float y = fw_mouse_y();
    fw_fill_rect(x, y + 10, ancho, 12, fw_rgba(0, 0, 0, 200));
    fw_draw_debug_text(nombre, x + 3, y + 12, FW_YELLOW);
}

/* Lo que esta en la mano, o si no el nombre de lo que esta bajo el mouse */
static void dibujar_mano(int bajo_mouse)
{
    int en_la_mano = fw_inv_held();
    if (en_la_mano) {
        const TipoDeObjeto *tipo = &TIPOS[tipo_de[en_la_mano]];
        float ancho = (float)tipo->columnas * CASILLA_MOCHILA;
        float alto = (float)tipo->filas * CASILLA_MOCHILA;
        dibujar_icono(en_la_mano, fw_inv_held_x(), fw_inv_held_y(), ancho, alto);
        return;
    }

    int encima = bajo_mouse;
    for (int i = 0; i < CANTIDAD_RANURAS && encima == 0; i++)
        encima = fw_inv_hovered_item(ranuras[i]);
    if (encima)
        dibujar_nombre(encima);
}

int main(void)
{
    if (!fw_init("26 - Dano e inventario", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_LETTERBOX);
    iconos = fw_texture_load("assets/objetos.png");
    hoja_heroe = fw_texture_load("assets/heroe.png");
    hoja_esqueleto = fw_texture_load("assets/esqueleto.png");
    if (!iconos || !hoja_heroe || !hoja_esqueleto) {
        printf("Faltan imagenes: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    preparar_inventario();

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada: primero el inventario (agarrar, soltar, cambiar) */
        fw_inv_update(mochila);
        for (int i = 0; i < CANTIDAD_RANURAS; i++)
            fw_inv_update(ranuras[i]);
        int bajo_mouse = fw_inv_hovered_item(mochila);
        if (fw_was_mouse_pressed(FW_MOUSE_RIGHT))
            usar_pocion(bajo_mouse);
        if (!mouse_en_panel() && fw_was_mouse_pressed(FW_MOUSE_LEFT))
            click_en_el_mundo();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();

        /* logica */
        esqueletos_pegan(dt);
        revivir_esqueletos(dt);

        /* dibujo */
        dibujar_mundo();

        /* interfaz */
        dibujar_panel();
        dibujar_mano(bajo_mouse);
        fw_draw_debug_text("Click: pegar / agarrar", 4, 4, fw_rgb(220, 230, 210));
        fw_draw_debug_text("Der: tomar pocion", 4, 14, fw_rgb(220, 230, 210));
    }

    fw_shutdown();
    return 0;
}
