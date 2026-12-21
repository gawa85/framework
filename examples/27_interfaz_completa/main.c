/*
 * Ejemplo 27 - Interfaz completa: ventanas, listas con scroll, carteles,
 * texto largo, iconos y marcos nine-slice.
 *  - Ventanas que se arrastran por el titulo y se cierran con la X (la
 *    barra de abajo las vuelve a abrir).
 *  - Misiones: lista con scroll (rueda, barra o flechas) y la descripcion
 *    en varios renglones.
 *  - Tienda: botones con icono y carteles con el precio.
 *  - Registro: zona con scroll que se va al final con cada novedad.
 *  - Opciones: con o sin marco de madera (assets/marco.png, generar_marco.py).
 *  - El cofre del mundo tambien tiene cartel (fw_tooltip, fuera de la interfaz).
 * Novedades: fw_ui_window_begin, fw_ui_list, fw_ui_scroll_begin/end,
 * fw_ui_scroll_to_bottom, fw_ui_paragraph, fw_ui_image, fw_ui_button_image,
 * fw_ui_tooltip, fw_tooltip, fw_ui_set_image, fw_draw_nine_slice,
 * fw_draw_text_wrapped.
 */
#include <fw/fw.h>
#include <stdio.h>
#include <string.h>

static const char *k_misiones = "El pozo maldito|Lobos en el camino|La carta perdida|Hierro para la herreria|"
    "El ladron de gallinas|Ruinas del norte|Hongos raros|El puente roto|Escolta al mercader|La torre del mago|"
    "Cazar al jabali|El faro apagado";
static const char *k_texto[12] = {
    "Del pozo de la aldea salen ruidos de noche. El alcalde paga bien a quien baje a ver que pasa.",
    "Una manada de lobos ataca a los viajeros. Limpia el camino del bosque antes del mercado.",
    "El cartero perdio una carta importante cerca del rio. Nadie sabe para quien era.",
    "La herrera necesita 10 barras de hierro. Las minas del este quedaron abandonadas hace anos.",
    "Alguien se lleva las gallinas de la granja. Las huellas son demasiado chicas para un zorro.",
    "Un explorador vio luces en las ruinas del norte.\nLleva antorchas: dicen que la oscuridad alli no es normal.",
    "El alquimista paga por hongos azules que solo crecen en cuevas humedas.",
    "El puente sobre el barranco se cayo. Sin madera nueva, la aldea queda aislada.",
    "Un mercader necesita escolta hasta la ciudad. Paga la mitad al salir y la mitad al llegar.",
    "La torre del mago esta cerrada hace un mes. Su aprendiz pide ayuda para entrar.",
    "Un jabali enorme destroza los cultivos. Los cazadores del pueblo no se animan.",
    "El faro de la costa se apago y los barcos no encuentran el puerto.",
};

typedef struct { const char *nombre; int x, cols, filas, precio; } Producto;
static const Producto k_tienda[4] = {
    { "Espada", 0, 1, 3, 40 }, { "Hacha", 16, 2, 3, 65 }, { "Escudo", 48, 2, 2, 50 }, { "Pocion", 80, 1, 1, 15 },
};

static char registro[40][64];
static int lineas = 0;
static bool registro_nuevo = false;

static void anotar(const char *texto)
{
    if (lineas == 40) { memmove(registro[0], registro[1], sizeof registro[0] * 39); lineas--; }
    snprintf(registro[lineas++], sizeof registro[0], "%s", texto);
    registro_nuevo = true;
}

int main(void)
{
    if (!fw_init("27 - Interfaz completa", 1280, 720, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(640, 360, FW_SCALE_LETTERBOX);
    FwTexture marco = fw_texture_load("assets/marco.png"), iconos = fw_texture_load("assets/objetos.png");
    if (!marco || !iconos) { printf("Faltan imagenes: %s\n", fw_last_error()); fw_shutdown(); return 1; }

    bool ver_misiones = true, ver_tienda = true, ver_registro = true, ver_opciones = true;
    bool con_marco = true, marco_puesto = false;
    int mision = 0, oro = 120, aceptadas = 0;
    float volumen = 0.7f;
    char texto[96];
    anotar("Bienvenido a la aldea.");

    while (fw_frame()) {
        if (con_marco != marco_puesto) {                      /* aspecto: marco de madera o plano */
            marco_puesto = con_marco;
            fw_ui_set_image(FW_UI_IMAGE_PANEL, con_marco ? marco : FW_NONE, 0, 0, 24, 24, 8);
            fw_ui_set_image(FW_UI_IMAGE_WIDGET, con_marco ? marco : FW_NONE, 24, 0, 16, 16, 4);
            fw_ui_set_image(FW_UI_IMAGE_HOVER, con_marco ? marco : FW_NONE, 40, 0, 16, 16, 4);
        }

        /* El "mundo": pasto y un cofre con cartel propio */
        fw_clear(fw_rgb(64, 92, 60));
        for (int i = 0; i < 40; i++) fw_fill_circle((float)((i * 97) % 640), (float)((i * 53) % 330), 3, fw_rgb(74, 104, 66));
        fw_fill_rect(300, 160, 40, 26, fw_rgb(120, 80, 40));
        fw_fill_rect(300, 168, 40, 4, fw_rgb(220, 180, 70));
        if (!fw_ui_is_hovered() && fw_point_in_rect(fw_mouse_x(), fw_mouse_y(), 300, 160, 40, 26))
            fw_tooltip("Cofre cerrado\nNecesitas una llave.");

        /* Misiones */
        if (ver_misiones && !fw_ui_window_begin("Misiones", 10, 10, 220)) ver_misiones = false;
        else if (ver_misiones) {
            mision = fw_ui_list(mision, k_misiones, 6);
            fw_ui_separator();
            if (mision >= 0) fw_ui_paragraph(k_texto[mision]);
            if (fw_ui_button("Aceptar")) {
                snprintf(texto, sizeof texto, "Mision aceptada (%d).", ++aceptadas);
                anotar(texto);
            }
            fw_ui_tooltip("Se anota en el registro");
            fw_ui_end();
        }

        /* Tienda: botones con icono */
        if (ver_tienda && !fw_ui_window_begin("Tienda", 410, 10, 220)) ver_tienda = false;
        else if (ver_tienda) {
            snprintf(texto, sizeof texto, "Oro: %d", oro);
            fw_ui_label(texto);
            fw_ui_columns(2);
            for (int i = 0; i < 4; i++) {
                const Producto *p = &k_tienda[i];
                if (fw_ui_button_image(iconos, (float)p->x, 0, (float)p->cols * 16, (float)p->filas * 16, p->nombre)) {
                    if (oro >= p->precio) { oro -= p->precio; snprintf(texto, sizeof texto, "Compraste: %s.", p->nombre); }
                    else snprintf(texto, sizeof texto, "No alcanza el oro para %s.", p->nombre);
                    anotar(texto);
                }
                snprintf(texto, sizeof texto, "%s\nPrecio: %d de oro", p->nombre, p->precio);
                fw_ui_tooltip(texto);
                if (i == 1) fw_ui_columns(2);
            }
            fw_ui_end();
        }

        /* Registro: se va al final con cada novedad */
        if (ver_registro && !fw_ui_window_begin("Registro", 410, 180, 220)) ver_registro = false;
        else if (ver_registro) {
            fw_ui_scroll_begin(90);
            for (int i = 0; i < lineas; i++) fw_ui_label(registro[i]);
            if (registro_nuevo) { fw_ui_scroll_to_bottom(); registro_nuevo = false; }
            fw_ui_scroll_end();
            fw_ui_end();
        }

        /* Opciones */
        if (ver_opciones && !fw_ui_window_begin("Opciones", 10, 240, 220)) ver_opciones = false;
        else if (ver_opciones) {
            con_marco = fw_ui_checkbox("Marco de madera", con_marco);
            fw_ui_tooltip("Paneles y botones con imagenes nine-slice");
            volumen = fw_ui_slider("Volumen", volumen, 0, 1);
            fw_ui_end();
        }

        /* Barra de abajo: volver a abrir lo que se cerro */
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

        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
