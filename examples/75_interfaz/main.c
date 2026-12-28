/*
 * Ejemplo 75 - Interfaz: texto con formato, arrastrar y soltar y layout
 *
 * La mochila del caballero. Los objetos se arrastran a la barra rapida de
 * abajo; los de la barra se cambian de lugar arrastrandolos y se sacan
 * soltandolos afuera. Un click elige un objeto y el panel de la derecha
 * escribe su descripcion de a poco, con colores, negrita, iconos y letras
 * que ondulan o tiemblan; el cartel del mouse tambien tiene formato.
 * Todo se acomoda con recortes y anclas: Tab cambia el tamano de la
 * pantalla y la interfaz se reacomoda sola.
 *
 *   Mouse: arrastrar, click elige      Tab  otro tamano      Esc  salir
 *
 * Novedades: fw_rich_set_icon, fw_rich_draw, fw_rich_draw_partial,
 * fw_rich_length, fw_layout_screen, fw_layout_cut_top, fw_layout_cut_bottom,
 * fw_layout_cut_right, fw_layout_rest, fw_layout_inset, fw_layout_grid,
 * fw_layout_anchor, fw_layout_use, fw_layout_push, fw_layout_pop,
 * fw_layout_x/y/w/h, fw_drag_source, fw_drag_over, fw_drag_drop,
 * fw_drag_missed, fw_drag_active, fw_drag_kind, fw_drag_value, fw_drag_x/y,
 * y fw_tooltip con formato.
 */
#include <fw/fw.h>
#include <stdbool.h>

#define OBJETOS   6
#define CASILLAS  6
#define VACIA     -1
#define DE_MOCHILA 1                /* tipos de lo que se arrastra */
#define DE_BARRA   2
#define LETRAS_POR_CUADRO 2

static const int ANCHOS[3] = { 480, 400, 560 };
static const int ALTOS[3] = { 270, 300, 240 };

typedef struct {
    const char *icono;              /* nombre para [i=...] */
    float hoja_x, hoja_y, hoja_w, hoja_h;
    const char *cartel;             /* lo que dice el cartel del mouse */
    const char *descripcion;
} Objeto;

static const Objeto OBJETOS_MOCHILA[OBJETOS] = {
    { "espada", 0, 0, 16, 48, "[c=oro]Espada larga[/c]  danio [c=rojo]8-12[/c]",
      "[c=oro][b]Espada larga[/b][/c] [i=espada]\nDanio [c=rojo]8-12[/c], rapida.\n"
      "La uso el capitan de la guardia. [wave]Todavia tiene filo.[/wave]" },
    { "hacha", 16, 0, 32, 48, "[c=oro]Hacha de leniador[/c]  danio [c=rojo]14-20[/c]",
      "[c=oro][b]Hacha de leniador[/b][/c] [i=hacha]\nDanio [c=rojo]14-20[/c], "
      "[c=gris]lenta[/c].\nPesa como un cerdo y corta como dos." },
    { "escudo", 48, 0, 32, 32, "[c=azul]Escudo redondo[/c]  defensa [c=azul]+6[/c]",
      "[c=azul][b]Escudo redondo[/b][/c] [i=escudo]\nDefensa [c=azul]+6[/c].\n"
      "[shake]Tiene una abolladura enorme.[/shake]" },
    { "pocion", 80, 0, 16, 16, "[c=rojo]Pocion roja[/c]  cura [c=verde]40[/c]",
      "[c=rojo][b]Pocion roja[/b][/c] [i=pocion]\nCura [c=verde]40[/c] de vida.\n"
      "[c=gris]Se bebe de un trago. Sabe a hierro.[/c]" },
    { "anillo", 96, 0, 16, 16, "[c=violeta]Anillo de las ahogadas[/c]",
      "[c=violeta][b]Anillo de las ahogadas[/b][/c] [i=anillo]\nRespirar bajo el agua "
      "[c=amarillo]30 s[/c].\n[wave]Esta frio, aunque haga calor.[/wave]" },
    { "casco", 112, 0, 32, 32, "[c=gris]Yelmo cerrado[/c]  defensa [c=azul]+3[/c]",
      "[c=gris][b]Yelmo cerrado[/b][/c] [i=casco]\nDefensa [c=azul]+3[/c], "
      "vision [c=rojo]-20%[/c].\nSe escucha el propio aliento." },
};

static FwTexture objetos;
static int  barra[CASILLAS] = { VACIA, VACIA, VACIA, VACIA, VACIA, VACIA };
static int  elegido = 0;
static int  letras = 0;             /* maquina de escribir del panel */
static int  tamano = 0;

static void dibujar_objeto(int objeto, float x, float y, float w, float h)
{
    const Objeto *o = &OBJETOS_MOCHILA[objeto];
    float escala = (h - 6) / o->hoja_h;
    float ancho = o->hoja_w * escala;
    float alto = o->hoja_h * escala;
    float izquierda = x + (w - ancho) / 2;
    float arriba = y + (h - alto) / 2;
    fw_draw_texture_ex(objetos, o->hoja_x, o->hoja_y, o->hoja_w, o->hoja_h, izquierda, arriba,
                       ancho, alto, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

static void elegir(int objeto)
{
    elegido = objeto;
    letras = 0;
}

static void caja(float x, float y, float w, float h, bool resaltada)
{
    FwColor fondo = resaltada ? fw_rgb(70, 60, 40) : fw_rgb(34, 30, 36);
    fw_fill_rect(x + 2, y + 2, w - 4, h - 4, fondo);
    fw_draw_rect(x + 2, y + 2, w - 4, h - 4, fw_rgb(90, 80, 70));
}

static void barra_de_arriba(void)
{
    fw_layout_cut_top(18);
    fw_fill_rect(fw_layout_x(), fw_layout_y(), fw_layout_w(), fw_layout_h(), fw_rgb(20, 16, 20));
    fw_rich_draw(0, "[c=oro]Mochila[/c] del [b]caballero[/b]  -  arrastrar a la barra",
                 fw_layout_x() + 6, fw_layout_y() + 5, 0, FW_ALIGN_LEFT, FW_WHITE);
}

static void panel_de_detalle(void)
{
    fw_layout_cut_right(170);
    fw_layout_push();
    fw_layout_use();
    fw_fill_rect(fw_layout_x(), fw_layout_y(), fw_layout_w(), fw_layout_h(), fw_rgb(24, 20, 26));
    fw_layout_inset(8);
    fw_layout_rest();
    const char *texto = OBJETOS_MOCHILA[elegido].descripcion;
    fw_rich_draw_partial(0, texto, fw_layout_x(), fw_layout_y(), fw_layout_w(), FW_ALIGN_LEFT,
                         fw_rgb(210, 200, 190), letras);
    if (letras < fw_rich_length(texto))
        letras += LETRAS_POR_CUADRO;
    fw_layout_pop();
}

/* Algo se solto sobre la casilla i: de la mochila se copia; de la barra, se cambian */
static void soltar_en(int i)
{
    if (fw_drag_kind() == DE_MOCHILA) {
        barra[i] = fw_drag_value();
        return;
    }
    int otra = fw_drag_value();
    int guardado = barra[i];
    barra[i] = barra[otra];
    barra[otra] = guardado;
}

static void barra_rapida(void)
{
    fw_layout_cut_bottom(44);
    fw_fill_rect(fw_layout_x(), fw_layout_y(), fw_layout_w(), fw_layout_h(), fw_rgb(18, 14, 18));
    fw_layout_push();
    fw_layout_use();
    fw_layout_anchor(FW_ANCHOR_CENTER, CASILLAS * 40, 40, 0);
    fw_layout_use();
    for (int i = 0; i < CASILLAS; i++) {
        fw_layout_grid(CASILLAS, 1, i);
        float x = fw_layout_x();
        float y = fw_layout_y();
        float w = fw_layout_w();
        float h = fw_layout_h();
        caja(x, y, w, h, fw_drag_over(x, y, w, h));
        if (barra[i] != VACIA && !(fw_drag_active() && fw_drag_kind() == DE_BARRA &&
                                   fw_drag_value() == i))
            dibujar_objeto(barra[i], x, y, w, h);
        if (barra[i] != VACIA && fw_drag_source(x, y, w, h, DE_BARRA, i))
            elegir(barra[i]);
        if (fw_drag_drop(x, y, w, h))
            soltar_en(i);
    }
    fw_layout_pop();
}

static void mochila(void)
{
    fw_layout_rest();
    fw_layout_inset(6);
    for (int i = 0; i < OBJETOS; i++) {
        fw_layout_grid(3, 2, i);
        float x = fw_layout_x();
        float y = fw_layout_y();
        float w = fw_layout_w();
        float h = fw_layout_h();
        caja(x, y, w, h, i == elegido);
        dibujar_objeto(i, x, y, w, h);
        if (fw_drag_source(x, y, w, h, DE_MOCHILA, i))
            elegir(i);
        if (fw_layout_hovered() && !fw_drag_active())
            fw_tooltip(OBJETOS_MOCHILA[i].cartel);
    }
}

/* Lo que se lleva va arriba de todo; si se suelta en ningun lado, sale de la barra */
static void lo_que_se_arrastra(void)
{
    if (fw_drag_active() && fw_drag_kind() == DE_MOCHILA)
        dibujar_objeto(fw_drag_value(), fw_drag_x(), fw_drag_y(), 40, 40);
    if (fw_drag_active() && fw_drag_kind() == DE_BARRA)
        dibujar_objeto(barra[fw_drag_value()], fw_drag_x(), fw_drag_y(), 40, 40);
    if (fw_drag_missed() && fw_drag_kind() == DE_BARRA)
        barra[fw_drag_value()] = VACIA;
}

int main(void)
{
    if (!fw_init("75 - Interfaz", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHOS[0], ALTOS[0], FW_SCALE_PIXEL);
    objetos = fw_texture_load("assets/objetos.png");
    for (int i = 0; i < OBJETOS; i++) {
        const Objeto *o = &OBJETOS_MOCHILA[i];
        fw_rich_set_icon(o->icono, objetos, o->hoja_x, o->hoja_y, o->hoja_w, o->hoja_h);
    }

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_TAB)) {
            tamano = (tamano + 1) % 3;
            fw_set_logical_size(ANCHOS[tamano], ALTOS[tamano], FW_SCALE_PIXEL);
        }
        fw_clear(fw_rgb(12, 10, 14));
        fw_layout_screen();
        barra_de_arriba();
        barra_rapida();
        panel_de_detalle();
        mochila();
        lo_que_se_arrastra();
    }

    fw_shutdown();
    return 0;
}
