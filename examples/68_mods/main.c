/*
 * Ejemplo 68 - Mods
 *
 * Un juego chico (heroe, cofre, titulo, niveles) y una carpeta mods/ con
 * tres mods: "rojo" y "cueva" son carpetas, "oro" es un paquete. Cada uno
 * tapa archivos del juego con la misma ruta o suma archivos nuevos (la
 * cueva agrega un nivel). La lista se puede ordenar: el de mas abajo gana
 * cuando dos tocan el mismo archivo. Enter aplica y recarga; a la derecha
 * se ve de donde sale cada cosa. assets/generar_mods.py arma todo.
 *
 *   Arriba / Abajo   elegir un mod
 *   Espacio          activarlo / desactivarlo
 *   Q / E            subirlo / bajarlo en la lista
 *   Enter            aplicar (montar los mods y recargar el juego)
 *   S                guardar la eleccion (se lee al arrancar)
 *   Esc              salir
 *
 * Novedades: fw_mods_scan, fw_mod_title, fw_mod_info, fw_mod_set_enabled,
 * fw_mod_move, fw_mods_apply, fw_mods_save_order, fw_mods_load_order,
 * fw_pack_source, fw_pack_list (y fw_pack_mount_priority,
 * fw_pack_mount_folder y fw_pack_build_mod por debajo).
 */
#include <fw/fw.h>
#include <stdio.h>
#include <string.h>

#define ANCHO       480
#define ALTO        270
#define MAX_NIVELES 4
#define CELDA       4

static FwTexture heroe;
static FwTexture cofre;
static char      titulo[64];
static FwColor   fondo;
static int       cantidad_niveles;
static char      nombres_niveles[MAX_NIVELES][64];
static char      mapas_niveles[MAX_NIVELES][256];
static int       elegido;
static char      aviso[64] = "";
static char      ruta_orden[512];

/* Lo que el juego carga: con los mods montados, sale de ellos */
static void cargar_juego(void)
{
    if (heroe)
        fw_texture_free(heroe);
    if (cofre)
        fw_texture_free(cofre);
    heroe = fw_texture_load("assets/heroe.png");
    cofre = fw_texture_load("assets/cofre.png");
    FwData datos = fw_data_load("assets/juego.json");
    snprintf(titulo, sizeof titulo, "%s", fw_data_get_text(datos, "titulo", "?"));
    int r = (int)fw_data_get_number(datos, "fondo[0]", 0);
    int g = (int)fw_data_get_number(datos, "fondo[1]", 0);
    int b = (int)fw_data_get_number(datos, "fondo[2]", 0);
    fondo = fw_rgb(r, g, b);
    fw_data_free(datos);
    /* los niveles: los del juego mas los que sumen los mods */
    cantidad_niveles = fw_pack_list("niveles/");
    if (cantidad_niveles > MAX_NIVELES)
        cantidad_niveles = MAX_NIVELES;
    for (int i = 0; i < cantidad_niveles; i++)
        snprintf(nombres_niveles[i], sizeof nombres_niveles[i], "%s", fw_pack_list_name(i));
    for (int i = 0; i < cantidad_niveles; i++) {
        const char *mapa = fw_file_read_text(nombres_niveles[i]);
        snprintf(mapas_niveles[i], sizeof mapas_niveles[i], "%s", mapa);
    }
}

static void aplicar(void)
{
    int montados = fw_mods_apply();
    cargar_juego();
    snprintf(aviso, sizeof aviso, "aplicado: %d mods montados", montados);
}

static void manejar_lista(void)
{
    int cantidad = fw_mod_count();
    if (fw_was_key_pressed(FW_KEY_UP) && elegido > 0)
        elegido--;
    if (fw_was_key_pressed(FW_KEY_DOWN) && elegido < cantidad - 1)
        elegido++;
    if (fw_was_key_pressed(FW_KEY_SPACE))
        fw_mod_set_enabled(elegido, !fw_mod_enabled(elegido));
    if (fw_was_key_pressed(FW_KEY_Q))
        elegido = fw_mod_move(elegido, -1);
    if (fw_was_key_pressed(FW_KEY_E))
        elegido = fw_mod_move(elegido, 1);
    if (fw_was_key_pressed(FW_KEY_ENTER))
        aplicar();
    if (fw_was_key_pressed(FW_KEY_S) && fw_mods_save_order(ruta_orden))
        snprintf(aviso, sizeof aviso, "eleccion guardada");
}

static void dibujar_lista(void)
{
    fw_draw_debug_text("MODS (el de abajo gana)", 10, 10, fw_rgb(240, 220, 160));
    for (int i = 0; i < fw_mod_count(); i++) {
        float y = 30 + i * 40;
        if (i == elegido)
            fw_fill_rect(6, y - 4, 200, 36, fw_rgb(60, 54, 70));
        char linea[96];
        const char *marca = fw_mod_enabled(i) ? "x" : " ";
        const char *version = fw_mod_info(i, "version");
        snprintf(linea, sizeof linea, "[%s] %s  v%s", marca, fw_mod_title(i), version);
        fw_draw_debug_text(linea, 10, y, FW_WHITE);
        const char *tipo = fw_mod_is_pack(i) ? "paquete" : "carpeta";
        snprintf(linea, sizeof linea, "%s (%s)", fw_mod_id(i), tipo);
        fw_draw_debug_text(linea, 22, y + 11, fw_rgb(150, 150, 170));
        snprintf(linea, sizeof linea, "%.22s", fw_mod_info(i, "descripcion"));
        fw_draw_debug_text(linea, 22, y + 21, fw_rgb(120, 120, 140));
    }
}

static const char *origen(const char *ruta)
{
    const char *fuente = fw_pack_source(ruta);
    return fuente[0] ? fuente : "el juego";
}

static void dibujar_juego(void)
{
    fw_fill_rect(220, 6, 254, 222, fondo);
    fw_draw_debug_text(titulo, 230, 14, fw_rgb(250, 240, 210));
    fw_draw_texture_ex(heroe, 0, 0, 0, 0, 236, 34, 48, 48, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
    fw_draw_texture_ex(cofre, 0, 0, 0, 0, 300, 54, 40, 28, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
    char linea[128];
    snprintf(linea, sizeof linea, "heroe: %s", origen("assets/heroe.png"));
    fw_draw_debug_text(linea, 230, 92, fw_rgb(200, 200, 210));
    snprintf(linea, sizeof linea, "cofre: %s", origen("assets/cofre.png"));
    fw_draw_debug_text(linea, 230, 103, fw_rgb(200, 200, 210));
    snprintf(linea, sizeof linea, "titulo: %s", origen("assets/juego.json"));
    fw_draw_debug_text(linea, 230, 114, fw_rgb(200, 200, 210));

    for (int i = 0; i < cantidad_niveles; i++) {
        float x = 230 + (i % 2) * 124;
        float y = 134 + (i / 2) * 46;
        const char *nombre = strrchr(nombres_niveles[i], '/') + 1;
        fw_draw_debug_text(nombre, x, y, fw_rgb(220, 210, 180));
        int columna = 0;
        int fila = 0;
        for (const char *c = mapas_niveles[i]; *c; c++) {
            if (*c == '\n') {
                fila++;
                columna = 0;
                continue;
            }
            float celda_x = x + columna * CELDA;
            float celda_y = y + 12 + fila * CELDA;
            if (*c == '#')
                fw_fill_rect(celda_x, celda_y, CELDA, CELDA, fw_rgb(140, 130, 120));
            columna++;
        }
    }
}

int main(void)
{
    if (!fw_init("68 - Mods", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
    const char *carpeta = fw_save_path("fw-ejemplos", "68_mods");
    snprintf(ruta_orden, sizeof ruta_orden, "%smods.txt", carpeta);
    fw_mods_scan("mods");
    fw_mods_load_order(ruta_orden);
    aplicar();

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        manejar_lista();

        fw_clear(fw_rgb(22, 20, 26));
        dibujar_lista();
        dibujar_juego();
        fw_draw_debug_text(aviso, 230, 234, fw_rgb(150, 220, 150));
        fw_draw_debug_text("Espacio activar  Q/E mover  Enter aplicar  S guardar", 10, 254,
                           fw_rgb(150, 140, 130));
    }

    fw_shutdown();
    return 0;
}
