/*
 * Ejemplo 26 - Numeros de dano e inventario con arrastrar y soltar (estilo Diablo)
 *  - Click sobre un esqueleto: le pegas. El dano sale flotando (fw_popup);
 *    los criticos salen grandes y amarillos. El arma equipada cambia el dano.
 *  - Al morir tira un objeto al piso: click para agarrarlo y llevalo a la
 *    mochila. Cada objeto ocupa su tamano en casillas (la espada 1x3).
 *  - Ranuras de equipo (arma, escudo, anillo, casco) que solo aceptan su tipo.
 *    Soltar sobre otro objeto los cambia. Soltar en el piso lo tira.
 *  - Click derecho en una pocion: te curas. Los esqueletos tambien pegan.
 * Novedades: fw_popup_add/_ex/draw, fw_item_set_size/kind, fw_inv_create,
 * fw_inv_set_layout/single/accept, fw_inv_add, fw_inv_update, fw_inv_draw,
 * fw_inv_held/_x/_y, fw_inv_hold, fw_inv_release, fw_inv_hovered_item.
 */
#include <fw/fw.h>
#include <stdio.h>

enum { VARIOS, ARMA, ESCUDO, ANILLO, CASCO, POCION };                 /* tipos (0..31) */
enum { T_ESPADA, T_HACHA, T_ESCUDO, T_POCION, T_ANILLO, T_CASCO, TIPOS };
static const char *k_nombre[TIPOS] = { "Espada (6-10)", "Hacha (9-16)", "Escudo (-2 dano)", "Pocion (+25 vida)", "Anillo (+20% critico)", "Casco (-1 dano)" };
static const int k_cols[TIPOS] = { 1, 2, 2, 1, 1, 2 }, k_filas[TIPOS] = { 3, 3, 2, 1, 1, 2 };
static const int k_hoja_x[TIPOS] = { 0, 16, 48, 80, 96, 112 };
static const int k_clase[TIPOS] = { ARMA, ARMA, ESCUDO, POCION, ANILLO, CASCO };

#define MAX_OBJ 512
static int tipo_de[MAX_OBJ];                  /* cada objeto es un numero; aca su tipo */
static int siguiente = 1;
static FwTexture iconos;

static int nuevo_objeto(int tipo)
{
    int id = siguiente++ % MAX_OBJ;
    if (id == 0) id = siguiente++;
    tipo_de[id] = tipo;
    fw_item_set_size(id, k_cols[tipo], k_filas[tipo]);
    fw_item_set_kind(id, k_clase[tipo]);
    return id;
}

static float menor(float a, float b) { return a < b ? a : b; }

/* Icono entrando en el rectangulo sin deformarse */
static void icono(int id, float x, float y, float w, float h)
{
    int t = tipo_de[id];
    float sw = (float)k_cols[t] * 16, sh = (float)k_filas[t] * 16, s = menor(w / sw, h / sh);
    fw_draw_texture_ex(iconos, (float)k_hoja_x[t], 0, sw, sh, x + (w - sw * s) / 2, y + (h - sh * s) / 2, sw * s, sh * s, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

static int equipado(FwInventory ranura) { int id = fw_inv_item(ranura, 0); return id ? tipo_de[id] : -1; }

typedef struct { float x, y, vida, muerto; } Esqueleto;
typedef struct { int id; float x, y; } EnElPiso;

int main(void)
{
    if (!fw_init("26 - Dano e inventario", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(480, 270, FW_SCALE_LETTERBOX);
    iconos = fw_texture_load("assets/objetos.png");
    FwTexture hoja_heroe = fw_texture_load("assets/heroe.png"), hoja_esq = fw_texture_load("assets/esqueleto.png");
    if (!iconos || !hoja_heroe || !hoja_esq) { printf("Faltan imagenes: %s\n", fw_last_error()); fw_shutdown(); return 1; }

    FwInventory mochila = fw_inv_create(10, 6);
    fw_inv_set_layout(mochila, 270, 140, 20);
    FwInventory ranura[4];
    const char *titulo[4] = { "Arma", "Escudo", "Anillo", "Casco" };
    const int acepta[4] = { ARMA, ESCUDO, ANILLO, CASCO };
    for (int i = 0; i < 4; i++) {
        ranura[i] = fw_inv_create(1, 1);
        fw_inv_set_layout(ranura[i], 272 + (float)i * 52, 40, 40);
        fw_inv_set_single(ranura[i], FW_TRUE);                    /* un objeto, de cualquier tamano */
        fw_inv_set_accept(ranura[i], 1u << acepta[i]);
    }
    fw_inv_add(ranura[0], nuevo_objeto(T_ESPADA));
    fw_inv_add(mochila, nuevo_objeto(T_POCION));
    fw_inv_add(mochila, nuevo_objeto(T_POCION));
    fw_inv_add(mochila, nuevo_objeto(T_ESCUDO));

    Esqueleto esq[3] = { { 50, 100, 40, 0 }, { 125, 80, 40, 0 }, { 200, 100, 40, 0 } };
    EnElPiso piso[64];
    int en_piso = 0;
    float vida = 100, proximo_golpe = 2;
    char texto[64];

    while (fw_frame()) {
        float dt = fw_delta(), mx = fw_mouse_x(), my = fw_mouse_y();
        bool en_panel = mx >= 260;

        /* Inventario: agarrar, soltar, cambiar */
        fw_inv_update(mochila);
        for (int i = 0; i < 4; i++) fw_inv_update(ranura[i]);
        int bajo_mouse = fw_inv_hovered_item(mochila);
        if (fw_was_mouse_pressed(FW_MOUSE_RIGHT) && bajo_mouse && tipo_de[bajo_mouse] == T_POCION) {
            fw_inv_remove(mochila, bajo_mouse);
            vida = menor(100, vida + 25);
            fw_popup_add(125, 190, "+25", fw_rgb(90, 230, 110));
        }

        if (!en_panel && fw_was_mouse_pressed(FW_MOUSE_LEFT)) {
            if (fw_inv_held()) {                                   /* tirarlo al piso */
                if (en_piso < 64) piso[en_piso++] = (EnElPiso){ fw_inv_release(), mx, my };
                else fw_inv_return_held();
            } else {
                bool hecho = false;
                for (int i = en_piso - 1; i >= 0 && !hecho; i--)     /* levantar del piso */
                    if (fw_distance(mx, my, piso[i].x, piso[i].y) < 12) {
                        fw_inv_hold(piso[i].id);
                        piso[i] = piso[--en_piso];
                        hecho = true;
                    }
                for (int i = 0; i < 3 && !hecho; i++) {               /* pegar */
                    Esqueleto *e = &esq[i];
                    if (e->muerto > 0 || fw_distance(mx, my, e->x, e->y - 24) > 22) continue;
                    int arma = equipado(ranura[0]);
                    int dano = arma == T_HACHA ? fw_random_int(9, 16) : arma == T_ESPADA ? fw_random_int(6, 10) : fw_random_int(1, 3);
                    bool critico = fw_random_float(0, 1) < (equipado(ranura[2]) == T_ANILLO ? 0.35f : 0.15f);
                    if (critico) dano *= 2;
                    snprintf(texto, sizeof texto, critico ? "%d!" : "%d", dano);
                    if (critico) fw_popup_add_ex(e->x, e->y - 40, texto, FW_YELLOW, 2);
                    else fw_popup_add(e->x, e->y - 40, texto, FW_WHITE);
                    e->vida -= (float)dano;
                    if (e->vida <= 0) {
                        e->muerto = 3;
                        if (en_piso < 64) piso[en_piso++] = (EnElPiso){ nuevo_objeto(fw_random_int(0, TIPOS - 1)), e->x, e->y - 6 };
                    }
                    hecho = true;
                }
            }
        }

        /* Los esqueletos pegan de vez en cuando */
        if ((proximo_golpe -= dt) <= 0) {
            proximo_golpe = fw_random_float(1.2f, 2.5f);
            int i = fw_random_int(0, 2);
            if (esq[i].muerto <= 0) {
                int dano = fw_random_int(3, 7) - (equipado(ranura[1]) == T_ESCUDO ? 2 : 0) - (equipado(ranura[3]) == T_CASCO ? 1 : 0);
                if (dano < 1) dano = 1;
                vida -= (float)dano;
                snprintf(texto, sizeof texto, "-%d", dano);
                fw_popup_add(125, 190, texto, FW_RED);
                if (vida <= 0) { vida = 100; fw_popup_add_ex(125, 170, "De nuevo!", fw_rgb(150, 200, 255), 2); }
            }
        }
        for (int i = 0; i < 3; i++)
            if (esq[i].muerto > 0 && (esq[i].muerto -= dt) <= 0) esq[i].vida = 40;   /* vuelve */

        /* --- Dibujo --- */
        fw_clear(fw_rgb(70, 88, 60));
        for (int i = 0; i < en_piso; i++) {
            fw_fill_circle(piso[i].x, piso[i].y + 6, 9, fw_rgba(0, 0, 0, 60));
            icono(piso[i].id, piso[i].x - 10, piso[i].y - 12, 20, 20);
        }
        for (int i = 0; i < 3; i++) {
            Esqueleto *e = &esq[i];
            if (e->muerto > 0) continue;
            bool sobre = !en_panel && fw_distance(mx, my, e->x, e->y - 24) <= 22;
            fw_draw_texture_ex(hoja_esq, 0, 0, 24, 32, e->x - 24, e->y - 58, 48, 64, 0, 0, 0, FW_FLIP_NONE, sobre ? fw_rgb(255, 200, 200) : FW_WHITE);
            fw_fill_rect(e->x - 15, e->y + 8, 30, 3, fw_rgb(60, 20, 20));
            fw_fill_rect(e->x - 15, e->y + 8, 30 * e->vida / 40, 3, FW_RED);
        }
        fw_draw_texture_ex(hoja_heroe, 0, 4 * 32, 24, 32, 101, 172, 48, 64, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);   /* mirando al norte */
        fw_fill_rect(10, 255, 100, 8, fw_rgb(60, 20, 20));
        fw_fill_rect(10, 255, vida, 8, FW_RED);
        fw_draw_debug_text("Vida", 114, 255, FW_WHITE);
        fw_popup_draw();

        /* Panel */
        fw_fill_rect(260, 0, 220, 270, fw_rgb(40, 34, 46));
        fw_draw_debug_text("Equipo", 270, 10, FW_WHITE);
        for (int i = 0; i < 4; i++) {
            fw_inv_draw(ranura[i]);
            fw_draw_debug_text(titulo[i], 292 + (float)i * 52 - (float)fw_text_width(FW_NONE, titulo[i]) / 2, 86, fw_rgb(170, 160, 180));
            int id = fw_inv_item(ranura[i], 0);
            if (id) icono(id, fw_inv_item_x(ranura[i], id) + 3, fw_inv_item_y(ranura[i], id) + 3, 34, 34);
        }
        fw_draw_debug_text("Mochila", 270, 124, FW_WHITE);
        fw_inv_draw(mochila);
        for (int i = 0; i < fw_inv_count(mochila); i++) {
            int id = fw_inv_item(mochila, i);
            icono(id, fw_inv_item_x(mochila, id), fw_inv_item_y(mochila, id), fw_inv_item_w(mochila, id), fw_inv_item_h(mochila, id));
        }

        /* Lo que esta en la mano, y el nombre de lo que esta bajo el mouse */
        int mano = fw_inv_held();
        if (mano) icono(mano, fw_inv_held_x(), fw_inv_held_y(), (float)k_cols[tipo_de[mano]] * 20, (float)k_filas[tipo_de[mano]] * 20);
        int nombre = bajo_mouse;
        for (int i = 0; i < 4; i++) if (!nombre) nombre = fw_inv_hovered_item(ranura[i]);
        if (nombre && !mano) {
            const char *n = k_nombre[tipo_de[nombre]];
            float w = (float)fw_text_width(FW_NONE, n) + 6;
            float tx = menor(mx + 8, 480 - w);
            fw_fill_rect(tx, my + 10, w, 12, fw_rgba(0, 0, 0, 200));
            fw_draw_debug_text(n, tx + 3, my + 12, FW_YELLOW);
        }
        fw_draw_debug_text("Click: pegar / agarrar", 4, 4, fw_rgb(220, 230, 210));
        fw_draw_debug_text("Der: tomar pocion", 4, 14, fw_rgb(220, 230, 210));
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
