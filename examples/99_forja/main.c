/*
 * Ejemplo 99 - Forja
 *
 * Una espada en el yunque. El hierro se martilla caliente: con el fuelle se
 * calienta y solo se enfria. Martillado al rojo cereza o naranja, la hoja gana
 * filo; frio, se agrieta; blanco de caliente, se quema y pierde filo. Al
 * templarla se fija lo hecho: si quedo muy buena y sin grietas, tiene nombre.
 *
 * Lo que le pasa a ESA espada se anota en sus propiedades (filo, grietas,
 * golpes, temple) y en su nombre: son del objeto, no de su tipo, y se
 * guardarian con el inventario.
 *
 *   F (mantener)   fuelle: calienta
 *   Espacio        martillar
 *   T              templar (termina)
 *   R              otra espada
 *   Esc            salir
 *
 * Novedades: fw_item_set_prop, fw_item_add_prop, fw_item_prop, fw_item_prop_count,
 * fw_item_prop_name, fw_item_clear_props, fw_item_set_name, fw_item_name.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO        320
#define ALTO         180
#define ZOOM         4
#define ESPADA       1           /* el numero del objeto */
#define FRIO         40          /* por debajo, el hierro se agrieta */
#define QUEMA        80          /* por encima, se quema */
#define SUBE_FUELLE  2           /* calor por cuadro con el fuelle */
#define ENFRIA_GOLPE 12

static int  calor = 0;           /* 0 a 100 */
static int  templada = 0;
static char aviso[64] = "";

static void otra_espada(void)
{
    fw_item_clear_props(ESPADA);
    fw_item_set_prop(ESPADA, "filo", 1.0f);
    calor = 0;
    templada = 0;
    snprintf(aviso, sizeof aviso, "una hoja nueva, fria");
}

static void martillar(void)
{
    fw_item_add_prop(ESPADA, "golpes", 1);
    if (calor < FRIO) {
        fw_item_add_prop(ESPADA, "grietas", 1);
        snprintf(aviso, sizeof aviso, "frio: se agrieta");
    } else if (calor >= QUEMA) {
        fw_item_add_prop(ESPADA, "filo", -0.05f);
        snprintf(aviso, sizeof aviso, "blanco: se quema");
    } else {
        fw_item_add_prop(ESPADA, "filo", 0.05f);
        snprintf(aviso, sizeof aviso, "justo: gana filo");
    }
    calor -= ENFRIA_GOLPE;
    if (calor < 0)
        calor = 0;
}

/* Templar fija lo hecho; muy buena y sana, se gana un nombre */
static void templar(void)
{
    templada = 1;
    fw_item_set_prop(ESPADA, "temple", 1);
    int filo = (int)(fw_item_prop(ESPADA, "filo", 1.0f) * 100 + 0.5f);   /* centesimos */
    int grietas = (int)fw_item_prop(ESPADA, "grietas", 0);
    if (filo >= 130 && grietas == 0) {
        fw_item_set_name(ESPADA, "Hoja de Vado Gris");
        snprintf(aviso, sizeof aviso, "una hoja que se va a recordar");
    } else {
        snprintf(aviso, sizeof aviso, "templada");
    }
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    if (fw_was_key_pressed(FW_KEY_R)) otra_espada();
    if (templada)
        return;
    if (fw_is_key_down(FW_KEY_F))
        calor += SUBE_FUELLE;
    else if (fw_frame_count() % 3 == 0)
        calor -= 1;                                 /* se enfria sola, despacio */
    if (calor > 100) calor = 100;
    if (calor < 0) calor = 0;
    if (fw_was_key_pressed(FW_KEY_SPACE)) martillar();
    if (fw_was_key_pressed(FW_KEY_T)) templar();
}

/* Del negro al rojo, al naranja, al amarillo y al blanco */
static FwColor color_del_hierro(void)
{
    if (calor < FRIO)
        return fw_rgb(70 + calor * 3, 60, 60);
    if (calor < 60)
        return fw_rgb(190 + calor, 50 + (calor - FRIO) * 2, 30);
    if (calor < QUEMA)
        return fw_rgb(250, 90 + (calor - 60) * 5, 30);
    return fw_rgb(255, 230, 150 + (calor - QUEMA) * 5);
}

static void dibujar(void)
{
    char texto[64];
    fw_clear(fw_rgb(20, 16, 16));
    fw_fill_rect(90, 120, 140, 16, fw_rgb(50, 50, 56));            /* el yunque */
    fw_fill_rect(120, 136, 80, 24, fw_rgb(40, 40, 46));
    fw_fill_rect(70, 110, 150, 8, color_del_hierro());              /* la hoja */
    fw_fill_rect(220, 108, 6, 12, fw_rgb(90, 70, 50));              /* la guarda */
    fw_fill_rect(226, 111, 24, 6, fw_rgb(60, 40, 30));              /* el mango */
    /* el calor, con las marcas de lo justo */
    fw_fill_rect(20, 20, 100, 6, fw_rgb(40, 34, 34));
    fw_fill_rect(20, 20, calor, 6, color_del_hierro());
    fw_fill_rect(20 + FRIO, 18, 1, 10, fw_rgb(200, 200, 200));
    fw_fill_rect(20 + QUEMA, 18, 1, 10, fw_rgb(200, 200, 200));
    fw_draw_debug_text("calor", 20, 8, fw_rgb(200, 180, 150));
    /* lo que tiene esta espada */
    const char *nombre = fw_item_name(ESPADA);
    fw_draw_debug_text(nombre[0] ? nombre : "espada sin nombre", 150, 8, fw_rgb(240, 210, 120));
    for (int i = 0; i < fw_item_prop_count(ESPADA); i++) {
        const char *propiedad = fw_item_prop_name(ESPADA, i);
        snprintf(texto, sizeof texto, "%s %.2f", propiedad, fw_item_prop(ESPADA, propiedad, 0));
        fw_draw_debug_text(texto, 150, 22 + i * 10, fw_rgb(190, 190, 200));
    }
    fw_draw_debug_text(aviso, 20, 166, fw_rgb(220, 220, 220));
}

int main(void)
{
    if (!fw_init("99 - Forja", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    otra_espada();

    while (fw_frame()) {
        teclas();
        dibujar();
    }

    fw_shutdown();
    return 0;
}
