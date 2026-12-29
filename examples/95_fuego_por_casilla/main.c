/*
 * Ejemplo 95 - Fuego por casilla
 *
 * Cada casilla del mapa es de un material: pasto, enredadera, madera,
 * agua o piedra. El fuego pasa a las casillas vecinas que pueden arder: el
 * pasto prende enseguida, la piedra y el agua no, asi que un camino de piedra
 * o un rio lo cortan (salvo por un hueco, o por el puente de madera). El
 * viento lo empuja: a favor corre el doble, en contra no avanza. Lo que se
 * quema se vuelve ceniza, y el puente quemado se cae al agua: el mapa cambia
 * de verdad. La lluvia moja, y lo mojado no prende. Un rayo en el rio
 * electriza todo el rio (cada vez menos lejos de donde cae), pero no el
 * charco de al lado. Todo tiene intensidad: la llovizna apenas moja y la
 * tormenta apaga; la brisa empuja el fuego y el viento fuerte lo vuela.
 *
 *   Flechas    mover el cursor
 *   F          prender fuego en el cursor
 *   R          cae un rayo en el cursor
 *   L          lluvia: nada, llovizna, lluvia, tormenta
 *   V          viento: nada, brisa y fuerte al este, brisa y fuerte al oeste
 *   Esc        salir
 *
 * Novedades: fw_matter_set_cell, fw_matter_attach, fw_matter_cell,
 * fw_matter_add_spread, fw_matter_set_wind, fw_matter_add_transform,
 * fw_matter_expose_all, fw_matter_hit_connected.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO           320
#define ALTO            180
#define ZOOM            4
#define LADO            16      /* pixeles de una casilla */
#define PASO            0.05f   /* segundos que pasan en cada cuadro */
#define SE_VE_AVISO     90      /* cuadros que se ve lo que paso */

/* # pared, . piedra, " pasto, % enredadera, - puente de madera, ~ agua, , ceniza */
static const char *CAMPO =
    "####################\n"
    "#\"\"\".\"\"\"\"~~~...%%%%#\n"
    "#\"\"\"\"\"\"\"\"~~~...%%%%#\n"
    "#\"\"\".\"\"\"\"~~~...%%%%#\n"
    "#\"\"\".\"\"\"\"---.......#\n"
    "#\"\"\".\"\"\"\"~~~.......#\n"
    "#\"\"\".\"\"\"\"~~~.~.....#\n"
    "#\"\"\".\"\"\"\"~~~.......#\n"
    "####################\n";

static const char  *NOMBRE_LLUVIA[] = { "", ", llovizna", ", lluvia", ", tormenta" };
static const float  FUERZA_LLUVIA[] = { 0, 0.3f, 0.6f, 1 };
static const char  *NOMBRE_VIENTO[] = { "sin viento", "brisa al este", "viento al este",
                                        "brisa al oeste", "viento al oeste" };
static const float  VIENTO_X[] = { 0, 0.5f, 1, -0.5f, -1 };

static FwGrid   campo;            /* el mapa */
static FwMatter leyes;            /* las leyes naturales */
static int      cursor_col = 2;
static int      cursor_fila = 4;
static int      lluvia;           /* indice en NOMBRE_LLUVIA */
static int      viento;           /* indice en NOMBRE_VIENTO */
static int      cuadro;
static int      aviso_tiempo;
static char     aviso[64];

static void avisar(const char *texto)
{
    snprintf(aviso, sizeof aviso, "%s", texto);
    aviso_tiempo = SE_VE_AVISO;
}

/* Un estado de la casilla en entero, de 0 a 100 (0 si no es de ningun material) */
static int cuanto(int col, int fila, const char *estado)
{
    int casilla = fw_matter_cell(leyes, col, fila);
    if (casilla == 0)
        return 0;
    return (int)(fw_matter_state(leyes, casilla, estado) * 100.0);
}

static void preparar(void)
{
    campo = fw_grid_from_text(CAMPO);
    leyes = fw_matter_create();
    fw_matter_add_nature(leyes);
    fw_matter_set_cell(leyes, "\"", "grass");
    fw_matter_set_cell(leyes, "%", "vine");
    fw_matter_set_cell(leyes, "-", "wood");
    fw_matter_set_cell(leyes, "~", "water");
    fw_matter_add_transform(leyes, "grass", "charred", 0.9f, ",");    /* ceniza */
    fw_matter_add_transform(leyes, "vine", "charred", 0.9f, ",");
    fw_matter_add_transform(leyes, "wood", "charred", 0.9f, "~");     /* el puente se cae */
    fw_matter_attach(leyes, campo);
}

static void prender(void)
{
    int casilla = fw_matter_cell(leyes, cursor_col, cursor_fila);
    if (casilla == 0) {
        avisar("Eso no arde");
        return;
    }
    fw_matter_hit(leyes, casilla, "fire", 1);
    if (cuanto(cursor_col, cursor_fila, "burning") < 50)
        avisar("No prende");
}

/* En lo que conduce (el agua) pasa a todo lo que este unido */
static void rayo(void)
{
    char texto[64];
    int tocadas = fw_matter_hit_connected(leyes, cursor_col, cursor_fila, "lightning", 1,
                                          "conduct", 0.5f, 0.85f);
    if (tocadas == 0) {
        int casilla = fw_matter_cell(leyes, cursor_col, cursor_fila);
        if (casilla != 0)
            fw_matter_hit(leyes, casilla, "lightning", 1);
        avisar("El rayo cae y no pasa a nada mas");
        return;
    }
    snprintf(texto, sizeof texto, "El rayo electriza %d casillas de agua", tocadas);
    avisar(texto);
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    if (fw_was_key_pressed(FW_KEY_LEFT))   cursor_col--;
    if (fw_was_key_pressed(FW_KEY_RIGHT))  cursor_col++;
    if (fw_was_key_pressed(FW_KEY_UP))     cursor_fila--;
    if (fw_was_key_pressed(FW_KEY_DOWN))   cursor_fila++;
    if (fw_was_key_pressed(FW_KEY_F))      prender();
    if (fw_was_key_pressed(FW_KEY_R))      rayo();
    if (fw_was_key_pressed(FW_KEY_L))      lluvia = (lluvia + 1) % 4;
    if (fw_was_key_pressed(FW_KEY_V)) {
        viento = (viento + 1) % 5;
        fw_matter_set_wind(leyes, VIENTO_X[viento], 0);
    }
    if (cursor_col < 1)  cursor_col = 1;
    if (cursor_col > 18) cursor_col = 18;
    if (cursor_fila < 1) cursor_fila = 1;
    if (cursor_fila > 7) cursor_fila = 7;
}

static void actualizar(void)
{
    cuadro++;
    if (lluvia > 0)
        fw_matter_expose_all(leyes, "rain", FUERZA_LLUVIA[lluvia]);
    fw_matter_update(leyes, PASO);
    if (aviso_tiempo > 0)
        aviso_tiempo--;
}

static FwColor color_de(int letra)
{
    if (letra == '#')  return fw_rgb(60, 56, 64);
    if (letra == '"')  return fw_rgb(70, 110, 45);
    if (letra == '%')  return fw_rgb(40, 95, 55);
    if (letra == '-')  return fw_rgb(120, 85, 50);
    if (letra == '~')  return fw_rgb(30, 60, 110);
    if (letra == ',')  return fw_rgb(48, 44, 42);
    return fw_rgb(34, 34, 40);
}

/* Quemado oscurece, mojado azula, electrizado amarillea, y encima las llamas */
static void dibujar_casilla(int col, int fila)
{
    int x = col * LADO;
    int y = fila * LADO;
    int letra = fw_grid_get(campo, col, fila);
    fw_fill_rect(x, y, LADO, LADO, color_de(letra));
    int quemado = cuanto(col, fila, "charred");
    int mojado = cuanto(col, fila, "wet");
    int electrizado = cuanto(col, fila, "shocked");
    int fuego = cuanto(col, fila, "burning");
    if (quemado > 0)
        fw_fill_rect(x, y, LADO, LADO, fw_rgba(20, 14, 10, quemado * 2));
    if (mojado > 0 && letra != '~')
        fw_fill_rect(x, y, LADO, LADO, fw_rgba(40, 70, 160, mojado / 2));
    if (electrizado > 0)
        fw_fill_rect(x, y, LADO, LADO, fw_rgba(250, 240, 120, electrizado * 2));
    if (fuego > 0) {
        int alto = fuego * 12 / 100 + (cuadro + col * 3 + fila * 5) % 3;
        fw_fill_rect(x + 3, y + LADO - alto, 10, alto, fw_rgb(240, 130, 40));
        fw_fill_rect(x + 6, y + LADO - alto / 2, 4, alto / 2, fw_rgb(255, 220, 120));
    }
}

static void dibujar_campo(void)
{
    for (int fila = 0; fila < fw_grid_rows(campo); fila++) {
        for (int col = 0; col < fw_grid_cols(campo); col++)
            dibujar_casilla(col, fila);
    }
}

static void dibujar_lluvia(void)
{
    for (int i = 0; i < lluvia * 25; i++) {
        int gota_x = (i * 37 + cuadro * 3) % ANCHO;
        int gota_y = (i * 53 + cuadro * 7) % 144;
        fw_draw_line(gota_x, gota_y, gota_x - 2, gota_y + 6, fw_rgb(90, 100, 130));
    }
}

static void dibujar_cursor(void)
{
    int x = cursor_col * LADO;
    int y = cursor_fila * LADO;
    FwColor blanco = fw_rgb(240, 240, 240);
    fw_draw_line(x, y, x + LADO - 1, y, blanco);
    fw_draw_line(x, y + LADO - 1, x + LADO - 1, y + LADO - 1, blanco);
    fw_draw_line(x, y, x, y + LADO - 1, blanco);
    fw_draw_line(x + LADO - 1, y, x + LADO - 1, y + LADO - 1, blanco);
}

static void dibujar_interfaz(void)
{
    char texto[80];
    snprintf(texto, sizeof texto, "%s%s", NOMBRE_VIENTO[viento], NOMBRE_LLUVIA[lluvia]);
    fw_draw_debug_text(texto, 4, 148, fw_rgb(220, 220, 230));
    if (aviso_tiempo > 0)
        fw_draw_debug_text(aviso, 4, 160, fw_rgb(240, 200, 120));
}

int main(void)
{
    if (!fw_init("95 - Fuego por casilla", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    preparar();

    while (fw_frame()) {
        /* entrada */
        teclas();

        /* logica */
        actualizar();

        /* dibujo */
        fw_clear(fw_rgb(12, 12, 16));
        dibujar_campo();
        dibujar_lluvia();
        dibujar_cursor();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_matter_free(leyes);
    fw_grid_free(campo);
    fw_shutdown();
    return 0;
}
