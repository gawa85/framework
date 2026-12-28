/*
 * Ejemplo 60 - Logros y contadores
 *
 * Hay que cazar slimes con el mouse. El motor lleva la cuenta de todo
 * entre partidas (slimes, monedas, el mejor combo, la ronda mas rapida) y
 * da logros: algunos se ganan a mano, otros solos cuando un contador llega
 * a la meta, y uno esta oculto. Al ganar uno aparece un aviso en la
 * esquina. Todo se guarda en logros.json.
 *
 *   click   cazar un slime o juntar una moneda
 *   L       ver la lista de logros
 *   B       borrar logros y contadores
 *   Esc     salir
 *
 * Novedades: fw_counter_add, fw_counter_set, fw_counter_max,
 * fw_counter_min, fw_counter_get, fw_counter_has, fw_achievement_add,
 * fw_achievement_bind_counter, fw_achievement_unlock,
 * fw_achievement_unlocked, fw_achievement_progress, fw_achievement_count,
 * fw_achievement_unlocked_count, fw_achievement_id, fw_achievement_name,
 * fw_achievement_description, fw_achievement_just_unlocked,
 * fw_achievement_reset, fw_achievement_load, fw_achievement_save,
 * fw_achievement_draw_toasts, fw_achievement_menu.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO 640
#define ALTO  360
#define SLIMES 6
#define POR_RONDA 10
#define TIEMPO_COMBO 1.5f
#define LADO 48.0f

typedef struct {
    float x, y;
} Cosa;

static FwFont    letra;
static FwTexture hoja_slime;
static FwTexture moneda;
static FwSound   campana;
static Cosa      slimes[SLIMES];
static Cosa      la_moneda;
static bool      hay_moneda;
static int       combo;
static double    ultimo_cazado = -10;
static int       cazados_en_ronda;
static double    inicio_ronda;
static bool      viendo_lista;

static void preparar_logros(void)
{
    fw_achievement_add("primera", "Primera presa", "Caza un slime", 1, FW_FALSE);
    fw_achievement_add("cazador", "Cazador", "Caza 30 slimes", 30, FW_FALSE);
    fw_achievement_bind_counter("cazador", "slimes");
    fw_achievement_add("rico", "Bolsillo lleno", "Junta 5 monedas", 5, FW_FALSE);
    fw_achievement_bind_counter("rico", "monedas");
    fw_achievement_add("combo", "Sin respiro", "Caza 5 seguidos sin pausa", 1, FW_FALSE);
    fw_achievement_add("veloz", "Manos rapidas", "Una ronda de 10 en menos de 8 segundos",
                       1, FW_FALSE);
    fw_achievement_add("luna", "Lunatico", "Hiciste click en la luna", 1, FW_TRUE);
}

static void ubicar(Cosa *cosa)
{
    cosa->x = fw_random_float(40, ANCHO - 40 - LADO);
    cosa->y = fw_random_float(90, ALTO - 40 - LADO);
}

static bool tocado(const Cosa *cosa, float mx, float my)
{
    return mx >= cosa->x && mx < cosa->x + LADO && my >= cosa->y && my < cosa->y + LADO;
}

static void cazar(Cosa *slime)
{
    fw_counter_add("slimes", 1);
    fw_achievement_unlock("primera");
    combo = fw_time() - ultimo_cazado < TIEMPO_COMBO ? combo + 1 : 1;
    ultimo_cazado = fw_time();
    fw_counter_max("mejor_combo", combo);
    if (combo >= 5)
        fw_achievement_unlock("combo");
    cazados_en_ronda++;
    if (cazados_en_ronda == POR_RONDA) {
        double segundos = fw_time() - inicio_ronda;
        fw_counter_min("ronda_mas_rapida", segundos);
        if (segundos < 8)
            fw_achievement_unlock("veloz");
        cazados_en_ronda = 0;
        inicio_ronda = fw_time();
    }
    ubicar(slime);
    if (!hay_moneda && fw_random_int(0, 3) == 0) {
        ubicar(&la_moneda);
        hay_moneda = true;
    }
}

static void hacer_click(float mx, float my)
{
    if (fw_distance(mx, my, 560, 50) < 22)
        fw_achievement_unlock("luna");
    if (hay_moneda && tocado(&la_moneda, mx, my)) {
        fw_counter_add("monedas", 1);
        hay_moneda = false;
        return;
    }
    for (int i = 0; i < SLIMES; i++) {
        if (tocado(&slimes[i], mx, my)) {
            cazar(&slimes[i]);
            return;
        }
    }
}

static void dibujar(void)
{
    fw_clear(fw_rgb(24, 30, 40));
    fw_fill_circle(560, 50, 20, fw_rgb(230, 230, 190));            /* la luna */
    fw_fill_rect(0, ALTO - 40, ANCHO, 40, fw_rgb(30, 50, 30));
    int cuadro = (int)(fw_time() * 6) % 4;
    for (int i = 0; i < SLIMES; i++)
        fw_draw_texture_ex(hoja_slime, cuadro * 16.0f, 0, 16, 16, slimes[i].x, slimes[i].y,
                           LADO, LADO, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
    if (hay_moneda)
        fw_draw_texture_ex(moneda, 0, 0, 16, 16, la_moneda.x, la_moneda.y, LADO, LADO,
                           0, 0, 0, FW_FLIP_NONE, FW_WHITE);
    char linea[128];
    snprintf(linea, sizeof linea, "slimes: %.0f   monedas: %.0f   mejor combo: %.0f",
             fw_counter_get("slimes"), fw_counter_get("monedas"), fw_counter_get("mejor_combo"));
    fw_draw_text(letra, linea, 12, 10, FW_WHITE);
    if (fw_counter_has("ronda_mas_rapida")) {
        double segundos = fw_counter_get("ronda_mas_rapida");
        snprintf(linea, sizeof linea, "ronda mas rapida: %.1f s", segundos);
        fw_draw_text(letra, linea, 12, 50, fw_rgb(200, 200, 160));
    }
    snprintf(linea, sizeof linea, "logros: %d de %d", fw_achievement_unlocked_count(),
             fw_achievement_count());
    fw_draw_text(letra, linea, 12, 30, fw_rgb(200, 200, 160));
    fw_draw_text(letra, "click: cazar   L: logros   B: borrar todo", 12, ALTO - 28,
                 fw_rgb(200, 220, 180));
}

int main(void)
{
    if (!fw_init("60 - Logros", ANCHO, ALTO, 0))
        return 1;
    letra = fw_font_load("assets/DejaVuSans.ttf", 14);
    fw_ui_set_font(letra);
    hoja_slime = fw_texture_load("assets/slime.png");
    moneda = fw_texture_load("assets/moneda.png");
    fw_texture_set_filter(hoja_slime, FW_FILTER_NEAREST);
    fw_texture_set_filter(moneda, FW_FILTER_NEAREST);
    campana = fw_sound_load("assets/campana.wav");
    fw_savegame_set_folder(fw_save_path("fw-ejemplos", "60_logros"));
    preparar_logros();
    fw_achievement_load();
    for (int i = 0; i < SLIMES; i++)
        ubicar(&slimes[i]);

    while (fw_frame()) {
        if (fw_was_key_pressed(FW_KEY_ESCAPE) && !viendo_lista)
            fw_quit();
        dibujar();
        if (viendo_lista) {
            if (fw_achievement_menu("Logros"))
                viendo_lista = false;
        } else {
            if (fw_was_mouse_pressed(FW_MOUSE_LEFT))
                hacer_click(fw_mouse_x(), fw_mouse_y());
            if (fw_was_key_pressed(FW_KEY_L))
                viendo_lista = true;
            if (fw_was_key_pressed(FW_KEY_B))
                fw_achievement_reset();
        }
        /* un sonido por cada logro nuevo */
        while (*fw_achievement_just_unlocked())
            fw_sound_play(campana);
        fw_achievement_draw_toasts(letra);
    }

    fw_shutdown();
    return 0;
}
