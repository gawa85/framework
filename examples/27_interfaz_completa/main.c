/*
 * Ejemplo 27 - Interfaz completa
 *
 * Ventanas, listas con scroll, carteles, texto largo, iconos y marcos
 * nine-slice, sobre un "mundo" con pasto y un cofre.
 *
 *   Arrastrar el titulo   mover una ventana
 *   X de la ventana       cerrarla (la barra de abajo la vuelve a abrir)
 *   Rueda / flechas       recorrer la lista de misiones
 *
 * - Misiones: lista con scroll (rueda, barra o flechas) y la descripcion
 *   en varios renglones.
 * - Tienda: botones con icono y carteles con el precio.
 * - Registro: zona con scroll que se va al final con cada novedad.
 * - Opciones: con o sin marco de madera (assets/marco.png, generar_marco.py).
 * - El cofre del mundo tambien tiene cartel (fw_tooltip, fuera de la interfaz).
 *
 * Novedades: fw_ui_window_begin, fw_ui_list, fw_ui_scroll_begin/end,
 * fw_ui_scroll_to_bottom, fw_ui_paragraph, fw_ui_image, fw_ui_button_image,
 * fw_ui_tooltip, fw_tooltip, fw_ui_set_image, fw_draw_nine_slice,
 * fw_draw_text_wrapped, fw_text_wrap_height.
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_LINEAS  40     /* del registro: despues se olvidan las mas viejas */
#define LARGO_LINEA 64
#define PRODUCTOS   4
#define CASILLA     16     /* pixeles de una casilla en assets/objetos.png */
#define ORO_INICIAL 120

/* La lista de misiones va en un solo texto, separadas por '|' */
static const char *MISIONES =
    "El pozo maldito|Lobos en el camino|La carta perdida|Hierro para la herreria|"
    "El ladron de gallinas|Ruinas del norte|Hongos raros|El puente roto|"
    "Escolta al mercader|La torre del mago|Cazar al jabali|El faro apagado";
static const char *DESCRIPCIONES[12] = {
    "Del pozo de la aldea salen ruidos de noche. El alcalde paga bien a quien baje a ver que pasa.",
    "Una manada de lobos ataca a los viajeros. Limpia el camino del bosque antes del mercado.",
    "El cartero perdio una carta importante cerca del rio. Nadie sabe para quien era.",
    "La herrera necesita 10 barras de hierro. Las minas del este quedaron abandonadas hace anos.",
    "Alguien se lleva las gallinas de la granja. Las huellas son demasiado chicas para un zorro.",
    "Un explorador vio luces en las ruinas del norte.\n"
    "Lleva antorchas: dicen que la oscuridad alli no es normal.",
    "El alquimista paga por hongos azules que solo crecen en cuevas humedas.",
    "El puente sobre el barranco se cayo. Sin madera nueva, la aldea queda aislada.",
    "Un mercader necesita escolta hasta la ciudad. Paga la mitad al salir y la mitad al llegar.",
    "La torre del mago esta cerrada hace un mes. Su aprendiz pide ayuda para entrar.",
    "Un jabali enorme destroza los cultivos. Los cazadores del pueblo no se animan.",
    "El faro de la costa se apago y los barcos no encuentran el puerto.",
};

typedef struct {
    const char *nombre;
    int hoja_x;            /* donde empieza su icono en objetos.png */
    int columnas, filas;   /* tamano del icono, en casillas */
    int precio;
} Producto;

static const Producto TIENDA[PRODUCTOS] = {
    { "Espada",  0, 1, 3, 40 },
    { "Hacha",  16, 2, 3, 65 },
    { "Escudo", 48, 2, 2, 50 },
    { "Pocion", 80, 1, 1, 15 },
};

#define COFRE_X     300
#define COFRE_Y     160
#define COFRE_ANCHO 40
#define COFRE_ALTO  26
#define CARTEL_ANCHO 150   /* cartel de madera arriba del cofre, en pixeles */
#define CARTEL_BORDE 10    /* de la madera al texto: mas que el marco de 8 */

static const char *CARTEL = "Cofre de la aldea. Dicen que la llave esta en el fondo del pozo.";

static FwTexture marco;                              /* madera para paneles y botones */
static FwTexture iconos;                             /* los objetos de la tienda */
static char      registro[MAX_LINEAS][LARGO_LINEA];  /* lo que fue pasando */
static int       lineas = 0;
static bool      registro_nuevo = false;             /* para bajar el scroll hasta el final */
static bool      ver_misiones = true;                /* ventanas abiertas */
static bool      ver_tienda = true;
static bool      ver_registro = true;
static bool      ver_opciones = true;
static bool      con_marco = true;                   /* lo que dice la casilla de Opciones */
static bool      marco_puesto = false;               /* lo que tiene puesto la interfaz */
static int       mision = 0;                         /* la elegida en la lista (-1 ninguna) */
static int       oro = ORO_INICIAL;
static int       aceptadas = 0;
static int       ultima_compra = -1;                 /* producto de la tienda (-1 ninguno) */
static float     volumen = 0.7f;

static void anotar(const char *texto)
{
    if (lineas == MAX_LINEAS) {        /* lleno: se olvida la mas vieja */
        memmove(registro[0], registro[1], sizeof registro[0] * (MAX_LINEAS - 1));
        lineas--;
    }
    snprintf(registro[lineas], sizeof registro[0], "%s", texto);
    lineas++;
    registro_nuevo = true;
}

/* Marco de madera o plano: se cambia solo cuando cambia la casilla */
static void aplicar_aspecto(void)
{
    if (con_marco == marco_puesto)
        return;
    marco_puesto = con_marco;
    FwTexture imagen = con_marco ? marco : FW_NONE;     /* FW_NONE: el aspecto plano */
    fw_ui_set_image(FW_UI_IMAGE_PANEL, imagen, 0, 0, 24, 24, 8);
    fw_ui_set_image(FW_UI_IMAGE_WIDGET, imagen, 24, 0, 16, 16, 4);
    fw_ui_set_image(FW_UI_IMAGE_HOVER, imagen, 40, 0, 16, 16, 4);
}

/* Cartel de madera arriba del cofre: fw_draw_nine_slice estira la madera sin
 * deformar las esquinas y fw_draw_text_wrapped corta el texto en renglones. */
static void dibujar_cartel(void)
{
    float ancho_texto = CARTEL_ANCHO - 2 * CARTEL_BORDE;
    float alto = fw_text_wrap_height(FW_NONE, CARTEL, ancho_texto) + 2 * CARTEL_BORDE;
    float x = COFRE_X + COFRE_ANCHO / 2 - CARTEL_ANCHO / 2;
    float y = COFRE_Y - alto - 6;
    fw_draw_nine_slice(marco, 0, 0, 24, 24, 8, x, y, CARTEL_ANCHO, alto, FW_WHITE);
    fw_draw_text_wrapped(FW_NONE, CARTEL, x + CARTEL_BORDE, y + CARTEL_BORDE, ancho_texto,
                         FW_ALIGN_CENTER, FW_WHITE);
}

/* El "mundo": pasto y un cofre con cartel propio */
static void dibujar_mundo(void)
{
    fw_clear(fw_rgb(64, 92, 60));
    for (int i = 0; i < 40; i++) {               /* matas de pasto, siempre en el mismo lugar */
        float x = (float)((i * 97) % 640);
        float y = (float)((i * 53) % 330);
        fw_fill_circle(x, y, 3, fw_rgb(74, 104, 66));
    }
    fw_fill_rect(COFRE_X, COFRE_Y, COFRE_ANCHO, COFRE_ALTO, fw_rgb(120, 80, 40));
    fw_fill_rect(COFRE_X, COFRE_Y + 8, COFRE_ANCHO, 4, fw_rgb(220, 180, 70));
    dibujar_cartel();

    /* el cartel solo si el mouse no esta sobre una ventana */
    bool sobre_cofre = fw_point_in_rect(fw_mouse_x(), fw_mouse_y(),
                                        COFRE_X, COFRE_Y, COFRE_ANCHO, COFRE_ALTO);
    if (!fw_ui_is_hovered() && sobre_cofre)
        fw_tooltip("Cofre cerrado\nNecesitas una llave.");
}

/* fw_ui_window_begin devuelve falso cuando se cierra con la X */
static void ventana_misiones(void)
{
    if (!ver_misiones)
        return;
    if (!fw_ui_window_begin("Misiones", 10, 10, 220)) {
        ver_misiones = false;
        return;
    }
    mision = fw_ui_list(mision, MISIONES, 6);
    fw_ui_separator();
    if (mision >= 0)
        fw_ui_paragraph(DESCRIPCIONES[mision]);
    if (fw_ui_button("Aceptar")) {
        aceptadas++;
        char texto[96];
        snprintf(texto, sizeof texto, "Mision aceptada (%d).", aceptadas);
        anotar(texto);
    }
    fw_ui_tooltip("Se anota en el registro");
    fw_ui_end();
}

/* Verdadero si alcanzo el oro */
static bool comprar(const Producto *producto)
{
    char texto[96];
    bool alcanza = oro >= producto->precio;
    if (alcanza) {
        oro -= producto->precio;
        snprintf(texto, sizeof texto, "Compraste: %s.", producto->nombre);
    } else {
        snprintf(texto, sizeof texto, "No alcanza el oro para %s.", producto->nombre);
    }
    anotar(texto);
    return alcanza;
}

static void ventana_tienda(void)
{
    if (!ver_tienda)
        return;
    if (!fw_ui_window_begin("Tienda", 410, 10, 220)) {
        ver_tienda = false;
        return;
    }
    char texto[96];
    snprintf(texto, sizeof texto, "Oro: %d", oro);
    fw_ui_label(texto);

    fw_ui_columns(2);                            /* los botones van de a dos por fila */
    for (int i = 0; i < PRODUCTOS; i++) {
        const Producto *producto = &TIENDA[i];
        float ancho = (float)(producto->columnas * CASILLA);
        float alto = (float)(producto->filas * CASILLA);
        bool apretado = fw_ui_button_image(iconos, (float)producto->hoja_x, 0, ancho, alto,
                                           producto->nombre);
        if (apretado && comprar(producto))
            ultima_compra = i;
        snprintf(texto, sizeof texto, "%s\nPrecio: %d de oro", producto->nombre, producto->precio);
        fw_ui_tooltip(texto);
        if (i == 1)
            fw_ui_columns(2);                    /* la segunda fila */
    }

    /* fw_ui_image: una imagen suelta, sin boton (alto 24, el ancho proporcional) */
    if (ultima_compra >= 0) {
        const Producto *producto = &TIENDA[ultima_compra];
        float ancho = (float)(producto->columnas * CASILLA);
        float alto = (float)(producto->filas * CASILLA);
        fw_ui_columns(2);
        fw_ui_label("Ultima compra:");
        fw_ui_image(iconos, (float)producto->hoja_x, 0, ancho, alto, 0, 24);
    }
    fw_ui_end();
}

/* Se va al final con cada novedad */
static void ventana_registro(void)
{
    if (!ver_registro)
        return;
    if (!fw_ui_window_begin("Registro", 410, 180, 220)) {
        ver_registro = false;
        return;
    }
    fw_ui_scroll_begin(90);
    for (int i = 0; i < lineas; i++)
        fw_ui_label(registro[i]);
    if (registro_nuevo) {
        fw_ui_scroll_to_bottom();
        registro_nuevo = false;
    }
    fw_ui_scroll_end();
    fw_ui_end();
}

static void ventana_opciones(void)
{
    if (!ver_opciones)
        return;
    if (!fw_ui_window_begin("Opciones", 10, 240, 220)) {
        ver_opciones = false;
        return;
    }
    con_marco = fw_ui_checkbox("Marco de madera", con_marco);
    fw_ui_tooltip("Paneles y botones con imagenes nine-slice");
    volumen = fw_ui_slider("Volumen", volumen, 0, 1);
    fw_ui_end();
}

/* Barra de abajo: vuelve a abrir lo que se cerro */
static void barra_de_abajo(void)
{
    fw_ui_begin("", 240, 326, 160);
    fw_ui_columns(4);
    if (fw_ui_button("M")) ver_misiones = true;
    fw_ui_tooltip("Misiones");
    if (fw_ui_button("T")) ver_tienda = true;
    fw_ui_tooltip("Tienda");
    if (fw_ui_button("R")) ver_registro = true;
    fw_ui_tooltip("Registro");
    if (fw_ui_button("O")) ver_opciones = true;
    fw_ui_tooltip("Opciones");
    fw_ui_end();
}

int main(void)
{
    if (!fw_init("27 - Interfaz completa", 1280, 720, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(640, 360, FW_SCALE_LETTERBOX);
    marco = fw_texture_load("assets/marco.png");
    iconos = fw_texture_load("assets/objetos.png");
    if (!marco || !iconos) {
        printf("Faltan imagenes: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    anotar("Bienvenido a la aldea.");

    while (fw_frame()) {
        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();

        /* dibujo */
        aplicar_aspecto();
        dibujar_mundo();

        /* interfaz: cada ventana se dibuja y atiende sus clicks */
        ventana_misiones();
        ventana_tienda();
        ventana_registro();
        ventana_opciones();
        barra_de_abajo();
    }

    fw_shutdown();
    return 0;
}
