/*
 * Ejemplo 58 - Pantalla de carga
 *
 * El juego anota todo lo que necesita (imagenes, sonidos, musica, una
 * letra) y un paso propio: generar el mapa. El motor lo carga de a poco,
 * unos milisegundos por frame, y mientras tanto se ve la pantalla de carga
 * con su barra. El mapa se genera de a unas filas por frame, asi la barra
 * sigue moviendose. Al terminar se muestra lo cargado.
 *
 *   Espacio   campana            M   musica
 *   R         cargar todo otra vez
 *   Esc       salir
 *
 * Novedades: fw_loader_add, fw_loader_add_font, fw_loader_add_step,
 * fw_loader_start, fw_loader_clear, fw_loader_set_budget,
 * fw_loader_set_min_time, fw_loader_loading, fw_loader_done,
 * fw_loader_progress, fw_loader_count, fw_loader_loaded,
 * fw_loader_current, fw_loader_failed, fw_loader_failed_path,
 * fw_loader_step_pending, fw_loader_step_done, fw_loader_texture,
 * fw_loader_sound, fw_loader_music, fw_loader_font, fw_loader_draw.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO 640
#define ALTO  360
#define COLUMNAS 80
#define FILAS    36
#define FILAS_POR_FRAME 2
#define PASO_MAPA "generar el mapa"

static const char *IMAGENES[] = {
    "assets/caballero.png", "assets/esqueleto.png", "assets/moneda.png",
    "assets/slime.png", "assets/mazmorra.png", "assets/no_existe.png",
};
#define CANTIDAD_IMAGENES 6

static FwFont  letra_carga;
static FwFont  letra;
static FwSound campana;
static FwMusic musica;
static float   alturas[FILAS][COLUMNAS];
static int     filas_hechas;
static bool    listo;

static void pedir_todo(void)
{
    fw_loader_clear();
    for (int i = 0; i < CANTIDAD_IMAGENES; i++)
        fw_loader_add(FW_LOAD_TEXTURE, IMAGENES[i]);
    fw_loader_add(FW_LOAD_SOUND, "assets/campana.wav");
    fw_loader_add(FW_LOAD_SOUND, "assets/paso.wav");
    fw_loader_add(FW_LOAD_MUSIC, "assets/musica_calma.wav");
    fw_loader_add_font("assets/DejaVuSans.ttf", 14);
    fw_loader_add_step(PASO_MAPA);
    fw_loader_set_min_time(1.5f);       /* que se llegue a ver */
    fw_loader_start();
    filas_hechas = 0;
    listo = false;
}

/* El paso propio: unas filas por frame, y avisa al terminar */
static void generar_mapa(void)
{
    for (int n = 0; n < FILAS_POR_FRAME && filas_hechas < FILAS; n++) {
        for (int col = 0; col < COLUMNAS; col++)
            alturas[filas_hechas][col] = fw_noise_fractal(col * 0.08f, filas_hechas * 0.08f, 4);
        filas_hechas++;
    }
    if (filas_hechas == FILAS)
        fw_loader_step_done();
}

/* Ya cargado: se busca cada cosa por su ruta */
static void tomar_lo_cargado(void)
{
    letra = fw_loader_font("assets/DejaVuSans.ttf", 14);
    campana = fw_loader_sound("assets/campana.wav");
    musica = fw_loader_music("assets/musica_calma.wav");
    listo = true;
}

static void dibujar_mapa(void)
{
    float lado = (float)ANCHO / COLUMNAS;
    for (int fila = 0; fila < FILAS; fila++) {
        for (int col = 0; col < COLUMNAS; col++) {
            float altura = alturas[fila][col];
            FwColor color = fw_rgb(30, 60, 120);
            if (altura > 0.45f)
                color = fw_rgb(70, 110, 50);
            if (altura > 0.6f)
                color = fw_rgb(110, 100, 80);
            fw_fill_rect(col * lado, fila * 10.0f, lado, 10, color);
        }
    }
}

/* La imagen entera dentro de un cuadro de 64x64, sin deformarla */
static void dibujar_entera(FwTexture imagen, float x, float y)
{
    float ancho = (float)fw_texture_width(imagen);
    float alto = (float)fw_texture_height(imagen);
    float escala = 64.0f / (ancho > alto ? ancho : alto);
    float w = ancho * escala;
    float h = alto * escala;
    fw_draw_texture_ex(imagen, 0, 0, ancho, alto, x + (64 - w) / 2, y + (64 - h) / 2, w, h,
                       0, 0, 0, FW_FLIP_NONE, FW_WHITE);
}

static void dibujar_lo_cargado(void)
{
    fw_clear(FW_BLACK);
    dibujar_mapa();
    for (int i = 0; i < CANTIDAD_IMAGENES; i++) {
        FwTexture imagen = fw_loader_texture(IMAGENES[i]);
        float x = 30.0f + i * 100.0f;
        fw_fill_rect(x - 4, 96, 72, 72, fw_rgba(0, 0, 0, 150));
        if (imagen != FW_NONE)
            dibujar_entera(imagen, x, 100);
        else
            fw_draw_text(letra, "falta", x + 12, 124, fw_rgb(230, 90, 80));
    }
    char linea[96];
    snprintf(linea, sizeof linea, "cargados: %d   fallaron: %d (%s)", fw_loader_loaded(),
             fw_loader_failed(), fw_loader_failed_path(0));
    fw_draw_text(letra, linea, 20, 20, FW_WHITE);
    fw_draw_text(letra, "Espacio campana   M musica   R cargar otra vez", 20, 330, FW_WHITE);
}

int main(void)
{
    if (!fw_init("58 - Pantalla de carga", ANCHO, ALTO, 0))
        return 1;
    letra_carga = fw_font_load("assets/DejaVuSans.ttf", 18);   /* la de la pantalla, enseguida */
    fw_loader_set_budget(4);
    pedir_todo();

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();

        if (fw_loader_loading()) {
            if (fw_loader_step_pending(PASO_MAPA))
                generar_mapa();
            fw_loader_draw(letra_carga, "Cargando la cripta...");
            continue;
        }
        if (!listo)
            tomar_lo_cargado();

        if (fw_was_key_pressed(FW_KEY_SPACE))
            fw_sound_play(campana);
        if (fw_was_key_pressed(FW_KEY_M))
            fw_music_play(musica, FW_TRUE, 0.5f);
        if (fw_was_key_pressed(FW_KEY_R))
            pedir_todo();
        dibujar_lo_cargado();
    }

    fw_shutdown();
    return 0;
}
