/*
 * Ejemplo 54 - Todos los recursos en un solo archivo
 *
 * La primera vez arma datos.pak con la carpeta assets/ entera (imagen,
 * fuente, sonido y datos). Despues lo monta y carga todo con las rutas de
 * siempre: el motor busca primero en el paquete. Para repartir el juego
 * alcanza con el programa y datos.pak, sin la carpeta assets/.
 *
 *   Espacio    sonido (sale del paquete)
 *   M          montar / desmontar el paquete
 *   P          armar el paquete de nuevo
 *   Esc        salir
 *
 * Novedades: fw_pack_build, fw_pack_mount, fw_pack_unmount,
 * fw_pack_unmount_all, fw_pack_count, fw_pack_files, fw_pack_has.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO_PANTALLA  640
#define ALTO_PANTALLA   360
#define PAQUETE         "datos.pak"

static const char *RECURSOS[] = {
    "assets/caballero.png",
    "assets/DejaVuSans.ttf",
    "assets/moneda.wav",
    "assets/nivel.json",
};
#define CANTIDAD_RECURSOS 4

static FwFont    letra;
static FwTexture caballero;
static FwSound   moneda;
static FwData    nivel;
static char      aviso[96];

static void armar_paquete(void)
{
    int archivos = fw_pack_build("assets", PAQUETE);
    if (archivos < 0)
        snprintf(aviso, sizeof aviso, "No se pudo armar: %s", fw_last_error());
    else
        snprintf(aviso, sizeof aviso, "%s armado con %d archivos", PAQUETE, archivos);
}

/* Con el paquete montado, todo esto sale de ahi (mismas rutas de siempre) */
static void cargar_recursos(void)
{
    letra = fw_font_load("assets/DejaVuSans.ttf", 16);
    caballero = fw_texture_load("assets/caballero.png");
    moneda = fw_sound_load("assets/moneda.wav");
    nivel = fw_data_load("assets/nivel.json");
}

static void cambiar_montado(void)
{
    if (fw_pack_count() > 0) {
        fw_pack_unmount(PAQUETE);
        snprintf(aviso, sizeof aviso, "Desmontado: lo que se cargue sale del disco");
    } else if (fw_pack_mount(PAQUETE)) {
        snprintf(aviso, sizeof aviso, "Montado: %d archivos", fw_pack_files());
    }
}

/* Cada recurso y de donde saldria si se cargara ahora */
static void dibujar_origenes(void)
{
    for (int i = 0; i < CANTIDAD_RECURSOS; i++) {
        bool en_paquete = fw_pack_has(RECURSOS[i]);
        FwColor color = en_paquete ? fw_rgb(120, 220, 140) : fw_rgb(200, 160, 120);
        float y = 90 + i * 24;
        fw_draw_text(letra, RECURSOS[i], 300, y, color);
        fw_draw_text(letra, en_paquete ? "paquete" : "disco", 520, y, color);
    }
}

int main(void)
{
    if (!fw_init("54 - Paquete de recursos", ANCHO_PANTALLA, ALTO_PANTALLA, 0))
        return 1;
    if (!fw_file_exists(PAQUETE))
        armar_paquete();
    fw_pack_mount(PAQUETE);
    cargar_recursos();
    FwColor color_moneda = fw_rgb(240, 200, 60);
    if (nivel)
        color_moneda = fw_rgb((int)fw_data_get_number(nivel, "color[0]", 240),
                              (int)fw_data_get_number(nivel, "color[1]", 200),
                              (int)fw_data_get_number(nivel, "color[2]", 60));

    while (fw_frame()) {
        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_SPACE))
            fw_sound_play(moneda);
        if (fw_was_key_pressed(FW_KEY_M))
            cambiar_montado();
        if (fw_was_key_pressed(FW_KEY_P)) {
            fw_pack_unmount(PAQUETE);
            armar_paquete();
            fw_pack_mount(PAQUETE);
        }

        /* dibujo */
        fw_clear(fw_rgb(24, 26, 34));
        fw_draw_text(letra, fw_data_get_text(nivel, "titulo", "?"), 40, 30, FW_WHITE);
        fw_draw_texture_ex(caballero, 0, 0, 16, 28, 60, 90, 64, 112, 0, 0, 0, FW_FLIP_NONE,
                           FW_WHITE);
        int monedas = (int)fw_data_get_number(nivel, "monedas", 0);
        for (int i = 0; i < monedas; i++)
            fw_fill_circle(70 + i * 30, 240, 10, color_moneda);
        dibujar_origenes();
        char linea[64];
        snprintf(linea, sizeof linea, "Paquetes montados: %d", fw_pack_count());
        fw_draw_text(letra, linea, 300, 200, FW_WHITE);
        fw_draw_text(letra, aviso, 40, 290, fw_rgb(255, 230, 160));
        fw_draw_text(letra, "Espacio sonido   M montar   P armar   Esc salir", 40, 330,
                     fw_rgb(130, 130, 140));
    }

    fw_data_free(nivel);
    fw_pack_unmount_all();
    fw_shutdown();
    return 0;
}
