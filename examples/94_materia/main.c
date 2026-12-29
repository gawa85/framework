/*
 * Ejemplo 94 - Materia: oxido, fuego, rayo y veneno
 *
 * Nadie programo "acero + rayo" ni "cuero + fuego": cada material tiene
 * propiedades (conduce, arde, se oxida, brilla) y cada cosa tiene estados
 * (mojada, oxidada, ardiendo, envenenada). Las leyes naturales del motor
 * hacen el resto. Bajo la lluvia, la espada de hierro se oxida rapido, la de
 * acero lento y la templada casi nada; oxidada brilla menos y refleja menos
 * la luz del brasero (aceitada no se oxida). El heroe camina por hongos que
 * confunden (las flechas se invierten), un charco de veneno y un brasero:
 * con cuero se prende fuego, con placas de acero no arde pero quema de
 * caliente. Un rayo electrocuta mucho mas con placas, y mojado peor.
 * Todo tiene remedio: el agua apaga, tirarse al piso apaga y descarga
 * (la tierra se lleva la electricidad), el antidoto cura, y casi todo
 * se va solo con el tiempo.
 * El tiempo corre rapido: cada cuadro pasan 0.125 segundos.
 *
 *   Izq Der    caminar (confundido, al reves; aturdido, no puede)
 *   L          lluvia si / no
 *   R          cae un rayo
 *   B          un balde de agua encima (apaga el fuego, lava)
 *   T          tirarse al piso (apaga el fuego, descarga el rayo)
 *   P          tomar un antidoto
 *   O          aceitar las espadas
 *   A          cambiar la armadura (cuero o placas de acero)
 *   Esc        salir
 *
 * Novedades: fw_matter_create, fw_matter_free, fw_matter_add_nature,
 * fw_matter_load, fw_matter_clear, fw_matter_set_property, fw_matter_property,
 * fw_matter_add_rule, fw_matter_add_block, fw_matter_add_change,
 * fw_matter_set_fade, fw_matter_thing, fw_matter_remove, fw_matter_material,
 * fw_matter_expose, fw_matter_hit, fw_matter_update, fw_matter_state,
 * fw_matter_set_state, fw_matter_rose, fw_matter_fell, fw_matter_value.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO           320
#define ALTO            180
#define ZOOM            4
#define PASO            0.125f  /* segundos que pasan en cada cuadro */
#define PISO            130     /* donde pisa el heroe */
#define SE_VE_AVISO     90      /* cuadros que se ve lo que paso */
#define HONGOS_DESDE    136     /* las zonas del piso, en x */
#define HONGOS_HASTA    164
#define VENENO_DESDE    188
#define VENENO_HASTA    216
#define BRASERO_DESDE   268
#define BRASERO_HASTA   296

static const char *METAL[] = { "iron", "steel", "tempered_steel" };
static const char *NOMBRE_METAL[] = { "hierro", "acero", "templado" };
static const char *MATERIAL_ARMADURA[] = { "leather", "steel" };
static const char *NOMBRE_ARMADURA[] = { "cuero", "placas" };

static FwMatter leyes;            /* las leyes naturales */
static int      espadas[3];       /* las cosas: una por metal */
static int      armadura;
static int      heroe;
static int      tipo_armadura;    /* indice en MATERIAL_ARMADURA */
static int      x = 120;          /* donde esta el heroe */
static int      llueve;
static int      cuadro;
static int      aviso_tiempo;
static char     aviso[64];

static void avisar(const char *texto)
{
    snprintf(aviso, sizeof aviso, "%s", texto);
    aviso_tiempo = SE_VE_AVISO;
}

static int cerca(int desde, int hasta)
{
    return x >= desde && x <= hasta;
}

/* Un estado en entero, de 0 a 100 */
static int cuanto(int cosa, const char *estado)
{
    return (int)(fw_matter_state(leyes, cosa, estado) * 100.0);
}

static void preparar(void)
{
    leyes = fw_matter_create();
    fw_matter_add_nature(leyes);
    for (int i = 0; i < 3; i++)
        espadas[i] = fw_matter_thing(leyes, METAL[i]);
    armadura = fw_matter_thing(leyes, MATERIAL_ARMADURA[tipo_armadura]);
    heroe = fw_matter_thing(leyes, "flesh");
}

/* Se saca una y se pone la otra: la nueva llega seca y limpia */
static void cambiar_armadura(void)
{
    fw_matter_remove(leyes, armadura);
    tipo_armadura = 1 - tipo_armadura;
    armadura = fw_matter_thing(leyes, MATERIAL_ARMADURA[tipo_armadura]);
}

/* El rayo cae en la armadura, y a la persona le llega lo que conduce */
static void rayo(void)
{
    fw_matter_hit(leyes, armadura, "lightning", 1);
    fw_matter_hit(leyes, heroe, "lightning", fw_matter_value(leyes, armadura, "conduct"));
}

static void balde(void)
{
    fw_matter_hit(leyes, armadura, "water", 1);
    fw_matter_hit(leyes, heroe, "water", 1);
}

/* Rodar por el piso: la tierra apaga el fuego y se lleva la electricidad */
static void tirarse_al_piso(void)
{
    fw_matter_hit(leyes, armadura, "ground", 1);
    fw_matter_hit(leyes, heroe, "ground", 1);
}

static void caminar(void)
{
    if (cuanto(heroe, "stunned") >= 30)
        return;
    int hacia = 0;
    if (fw_is_key_down(FW_KEY_LEFT))  hacia = -1;
    if (fw_is_key_down(FW_KEY_RIGHT)) hacia = 1;
    if (cuanto(heroe, "confused") >= 50)
        hacia = -hacia;
    x += hacia;
    if (x < 110) x = 110;
    if (x > 304) x = 304;
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    if (fw_was_key_pressed(FW_KEY_L))      llueve = 1 - llueve;
    if (fw_was_key_pressed(FW_KEY_R))      rayo();
    if (fw_was_key_pressed(FW_KEY_B))      balde();
    if (fw_was_key_pressed(FW_KEY_T))      tirarse_al_piso();
    if (fw_was_key_pressed(FW_KEY_P))      fw_matter_hit(leyes, heroe, "antidote", 1);
    if (fw_was_key_pressed(FW_KEY_A))      cambiar_armadura();
    if (fw_was_key_pressed(FW_KEY_O)) {
        for (int i = 0; i < 3; i++)
            fw_matter_set_state(leyes, espadas[i], "oiled", 1);
    }
    caminar();
}

/* Lo que tiene cerca cada cosa: lluvia, hongos, veneno, fuego */
static void exponer(void)
{
    if (llueve) {
        for (int i = 0; i < 3; i++)
            fw_matter_expose(leyes, espadas[i], "rain", 1);
        fw_matter_expose(leyes, armadura, "rain", 1);
        fw_matter_expose(leyes, heroe, "rain", 1);
    }
    if (cerca(HONGOS_DESDE, HONGOS_HASTA))
        fw_matter_expose(leyes, heroe, "spores", 1);
    if (cerca(VENENO_DESDE, VENENO_HASTA))
        fw_matter_expose(leyes, heroe, "poison", 1);
    if (cerca(BRASERO_DESDE, BRASERO_HASTA)) {
        fw_matter_expose(leyes, armadura, "fire", 1);
        fw_matter_expose(leyes, heroe, "fire", 0.3f);
    }
}

/* Lo que acaba de pasar, en palabras */
static void contar(void)
{
    char texto[64];
    if (fw_matter_rose(leyes, armadura, "burning", 0.5f)) {
        snprintf(texto, sizeof texto, "La armadura de %s se prende fuego",
                 NOMBRE_ARMADURA[tipo_armadura]);
        avisar(texto);
    }
    if (fw_matter_fell(leyes, armadura, "burning", 0.5f))
        avisar("Se apaga el fuego");
    if (fw_matter_rose(leyes, armadura, "hot", 0.5f)) {
        snprintf(texto, sizeof texto, "La armadura de %s quema de caliente",
                 NOMBRE_ARMADURA[tipo_armadura]);
        avisar(texto);
    }
    if (fw_matter_rose(leyes, heroe, "stunned", 0.3f))
        avisar("El rayo te aturde");
    if (fw_matter_rose(leyes, heroe, "confused", 0.5f))
        avisar("Confundido: las flechas van al reves");
    if (fw_matter_rose(leyes, heroe, "poisoned", 0.5f))
        avisar("Envenenado");
    if (fw_matter_fell(leyes, heroe, "poisoned", 0.5f))
        avisar("El veneno se va");
    if (fw_matter_fell(leyes, heroe, "shocked", 0.1f))
        avisar("Descargado");
    for (int i = 0; i < 3; i++) {
        if (fw_matter_rose(leyes, espadas[i], "rust", 0.3f)) {
            snprintf(texto, sizeof texto, "La espada de %s se oxida", NOMBRE_METAL[i]);
            avisar(texto);
        }
    }
}

static void actualizar(void)
{
    cuadro++;
    exponer();
    fw_matter_update(leyes, PASO);
    contar();
    if (aviso_tiempo > 0)
        aviso_tiempo--;
}

static void dibujar_lluvia(void)
{
    if (!llueve)
        return;
    for (int i = 0; i < 40; i++) {
        int gota_x = (i * 37 + cuadro * 3) % ANCHO;
        int gota_y = (i * 53 + cuadro * 7) % 150;
        fw_draw_line(gota_x, gota_y, gota_x - 2, gota_y + 6, fw_rgb(90, 100, 130));
    }
}

/* El brillo pinta la hoja; el oxido la tine de rojizo; con el brasero, refleja */
static void dibujar_espadas(void)
{
    for (int i = 0; i < 3; i++) {
        int brillo = (int)(fw_matter_value(leyes, espadas[i], "shine") * 100.0);
        int oxido = cuanto(espadas[i], "rust");
        int hoja_x = 24 + i * 26;
        fw_fill_rect(hoja_x - 6, 112, 16, 4, fw_rgb(90, 70, 50));
        fw_fill_rect(hoja_x, 116, 4, 14, fw_rgb(70, 50, 36));
        fw_fill_rect(hoja_x, 50, 4, 62,
                     fw_rgb(60 + brillo + oxido / 2, 60 + brillo - oxido / 4,
                            70 + brillo - oxido / 2));
        fw_fill_rect(hoja_x + 1, 54, 1, brillo / 2, fw_rgb(255, 220, 160));   /* el reflejo */
        char texto[32];
        snprintf(texto, sizeof texto, "%-8s oxido %d", NOMBRE_METAL[i], oxido);
        fw_draw_debug_text(texto, 4, 136 + i * 10, fw_rgb(200, 170, 140));
    }
}

static void dibujar_piso(void)
{
    fw_fill_rect(106, PISO + 14, 210, 4, fw_rgb(50, 46, 44));
    fw_fill_rect(HONGOS_DESDE, PISO + 10, HONGOS_HASTA - HONGOS_DESDE, 4, fw_rgb(150, 90, 160));
    fw_fill_rect(VENENO_DESDE, PISO + 12, VENENO_HASTA - VENENO_DESDE, 2, fw_rgb(80, 160, 60));
    int llama = 6 + cuadro % 4;
    fw_fill_rect(BRASERO_DESDE + 8, PISO + 6, 12, 8, fw_rgb(80, 70, 60));
    fw_fill_rect(BRASERO_DESDE + 10, PISO + 6 - llama, 8, llama, fw_rgb(240, 140, 40));
}

/* El color dice como esta: ardiendo, electrizado, envenenado */
static void dibujar_heroe(void)
{
    FwColor piel = fw_rgb(220, 190, 150);
    if (cuanto(heroe, "poisoned") >= 50) piel = fw_rgb(150, 190, 120);
    FwColor color_armadura = tipo_armadura == 0 ? fw_rgb(110, 80, 50) : fw_rgb(150, 150, 160);
    if (cuanto(armadura, "hot") >= 50)     color_armadura = fw_rgb(200, 90, 60);
    if (cuanto(armadura, "burning") >= 50) color_armadura = fw_rgb(250, 150, 40);
    if (cuanto(heroe, "shocked") >= 30)    color_armadura = fw_rgb(250, 250, 150);
    fw_fill_rect(x - 3, PISO - 22, 6, 6, piel);
    fw_fill_rect(x - 5, PISO - 16, 10, 16, color_armadura);
    fw_fill_rect(x - 4, PISO, 3, 14, color_armadura);
    fw_fill_rect(x + 1, PISO, 3, 14, color_armadura);
    if (cuanto(heroe, "confused") >= 50)
        fw_draw_debug_text("?", x - 3, PISO - 32, fw_rgb(240, 220, 120));
}

static void dibujar_interfaz(void)
{
    char texto[96];
    snprintf(texto, sizeof texto, "%s  mojada %d  calor %d  fuego %d",
             NOMBRE_ARMADURA[tipo_armadura], cuanto(armadura, "wet"), cuanto(armadura, "hot"),
             cuanto(armadura, "burning"));
    fw_draw_debug_text(texto, 4, 4, fw_rgb(220, 220, 230));
    snprintf(texto, sizeof texto, "heroe  rayo %d  aturdido %d", cuanto(heroe, "shocked"),
             cuanto(heroe, "stunned"));
    fw_draw_debug_text(texto, 4, 14, fw_rgb(220, 220, 230));
    snprintf(texto, sizeof texto, "veneno %d  confundido %d", cuanto(heroe, "poisoned"),
             cuanto(heroe, "confused"));
    fw_draw_debug_text(texto, 4, 24, fw_rgb(220, 220, 230));
    if (llueve)
        fw_draw_debug_text("lluvia", ANCHO - 52, 14, fw_rgb(140, 160, 220));
    if (aviso_tiempo > 0)
        fw_draw_debug_text(aviso, 4, ALTO - 12, fw_rgb(240, 200, 120));
}

int main(void)
{
    if (!fw_init("94 - Materia", ANCHO * ZOOM, ALTO * ZOOM, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    preparar();

    while (fw_frame()) {
        /* entrada */
        teclas();

        /* logica */
        actualizar();

        /* dibujo */
        fw_clear(fw_rgb(16, 14, 20));
        dibujar_piso();
        dibujar_espadas();
        dibujar_heroe();
        dibujar_lluvia();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_matter_free(leyes);
    fw_shutdown();
    return 0;
}
