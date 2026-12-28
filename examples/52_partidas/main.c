/*
 * Ejemplo 52 - Partidas guardadas en ranuras
 *
 * Junta las monedas y guarda cuando quieras en una de tres ranuras. A la
 * derecha esta cada ranura con su ficha: nombre, fecha y tiempo jugado. Al
 * abrir el ejemplo sigue solo desde la partida mas nueva. Las partidas
 * quedan en la carpeta del usuario (fw_save_path), no junto al programa.
 *
 *   WASD       caminar
 *   1 2 3      elegir ranura
 *   G          guardar en la ranura          C   cargar
 *   B          borrar la ranura              N   partida nueva
 *   P          pausa (el reloj de juego no cuenta)
 *   Esc        salir
 *
 * Novedades: fw_savegame_set_folder, fw_savegame_set_version,
 * fw_savegame_write, fw_savegame_read, fw_savegame_exists,
 * fw_savegame_delete, fw_savegame_latest, fw_savegame_label,
 * fw_savegame_date, fw_savegame_playtime, fw_savegame_version,
 * fw_savegame_clock, fw_savegame_set_clock, fw_savegame_pause,
 * fw_format_time.
 */
#include <fw/fw.h>
#include <stdio.h>

#define ANCHO_PANTALLA  640
#define ALTO_PANTALLA   360
#define SALA            340          /* lado de la sala donde se camina */
#define RANURAS         3
#define MONEDAS         8
#define VELOCIDAD       140.0f
#define VERSION_PARTIDA 1            /* si cambia lo que se guarda, se sube */

static FwFont letra;
static float  heroe_x, heroe_y;
static bool   tomada[MONEDAS];
static int    ranura = 1;
static bool   en_pausa;
static char   aviso[64];
static float  tiempo_aviso;

static const float MONEDA_X[MONEDAS] = { 60, 280, 170, 40, 300, 120, 230, 190 };
static const float MONEDA_Y[MONEDAS] = { 50, 60, 120, 230, 250, 300, 190, 40 };

static void avisar(const char *texto)
{
    snprintf(aviso, sizeof aviso, "%s", texto);
    tiempo_aviso = 2;
}

static int monedas_juntadas(void)
{
    int cuantas = 0;
    for (int i = 0; i < MONEDAS; i++)
        if (tomada[i])
            cuantas++;
    return cuantas;
}

static void partida_nueva(void)
{
    heroe_x = SALA / 2.0f;
    heroe_y = SALA / 2.0f;
    for (int i = 0; i < MONEDAS; i++)
        tomada[i] = false;
    fw_savegame_set_clock(0);
}

/* Todo lo que hace falta para seguir jugando va a un FwData */
static void guardar(void)
{
    FwData datos = fw_data_create();
    fw_data_set_number(datos, "heroe.x", heroe_x);
    fw_data_set_number(datos, "heroe.y", heroe_y);
    for (int i = 0; i < MONEDAS; i++) {
        char clave[32];
        snprintf(clave, sizeof clave, "monedas.m%d", i);
        fw_data_set_bool(datos, clave, tomada[i]);
    }
    char nombre[48];
    snprintf(nombre, sizeof nombre, "Monedas: %d de %d", monedas_juntadas(), MONEDAS);
    if (fw_savegame_write(ranura, datos, nombre))
        avisar("Guardado");
    else
        avisar(fw_last_error());
    fw_data_free(datos);
}

static void cargar(int cual)
{
    FwData datos = fw_savegame_read(cual);    /* el reloj de juego sigue desde ahi */
    if (!datos) {
        avisar("No hay nada en esa ranura");
        return;
    }
    heroe_x = (float)fw_data_get_number(datos, "heroe.x", SALA / 2.0);
    heroe_y = (float)fw_data_get_number(datos, "heroe.y", SALA / 2.0);
    for (int i = 0; i < MONEDAS; i++) {
        char clave[32];
        snprintf(clave, sizeof clave, "monedas.m%d", i);
        tomada[i] = fw_data_get_bool(datos, clave, false);
    }
    fw_data_free(datos);
    ranura = cual;
    avisar("Cargada");
}

static void mover_heroe(float dt)
{
    float dx = 0;
    float dy = 0;
    if (fw_is_key_down(FW_KEY_A)) dx -= 1;
    if (fw_is_key_down(FW_KEY_D)) dx += 1;
    if (fw_is_key_down(FW_KEY_W)) dy -= 1;
    if (fw_is_key_down(FW_KEY_S)) dy += 1;
    heroe_x = fw_clamp(heroe_x + dx * VELOCIDAD * dt, 10, SALA - 10);
    heroe_y = fw_clamp(heroe_y + dy * VELOCIDAD * dt, 10, SALA - 10);
    for (int i = 0; i < MONEDAS; i++)
        if (!tomada[i] && fw_distance(heroe_x, heroe_y, MONEDA_X[i], MONEDA_Y[i]) < 16)
            tomada[i] = true;
}

static void leer_teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_1)) ranura = 1;
    if (fw_was_key_pressed(FW_KEY_2)) ranura = 2;
    if (fw_was_key_pressed(FW_KEY_3)) ranura = 3;
    if (fw_was_key_pressed(FW_KEY_G))
        guardar();
    if (fw_was_key_pressed(FW_KEY_C))
        cargar(ranura);
    if (fw_was_key_pressed(FW_KEY_B) && fw_savegame_delete(ranura))
        avisar("Ranura borrada");
    if (fw_was_key_pressed(FW_KEY_N)) {
        partida_nueva();
        avisar("Partida nueva");
    }
    if (fw_was_key_pressed(FW_KEY_P)) {
        en_pausa = !en_pausa;
        fw_savegame_pause(en_pausa);
    }
}

static void dibujar_sala(void)
{
    fw_fill_rect(10, 10, SALA, SALA, fw_rgb(40, 44, 56));
    for (int i = 0; i < MONEDAS; i++)
        if (!tomada[i])
            fw_fill_circle(10 + MONEDA_X[i], 10 + MONEDA_Y[i], 7, fw_rgb(240, 200, 60));
    fw_fill_circle(10 + heroe_x, 10 + heroe_y, 10, fw_rgb(120, 200, 255));
}

/* Una ficha por ranura: se leen sin cargar la partida entera */
static void dibujar_ranuras(void)
{
    float x = SALA + 30;
    int ultima = fw_savegame_latest(RANURAS);
    for (int i = 1; i <= RANURAS; i++) {
        float y = 20 + (i - 1) * 80;
        FwColor borde = i == ranura ? fw_rgb(120, 200, 255) : fw_rgb(70, 74, 90);
        fw_draw_rect(x, y, 250, 70, borde);
        char titulo[32];
        snprintf(titulo, sizeof titulo, "Ranura %d%s", i, i == ultima ? "  (la mas nueva)" : "");
        fw_draw_text(letra, titulo, x + 10, y + 6, borde);
        if (!fw_savegame_exists(i)) {
            fw_draw_text(letra, "vacia", x + 10, y + 28, fw_rgb(90, 90, 100));
            continue;
        }
        char linea[64];
        snprintf(linea, sizeof linea, "%s   jugado %s", fw_savegame_date(i),
                 fw_format_time(fw_savegame_playtime(i)));
        fw_draw_text(letra, fw_savegame_label(i), x + 10, y + 26, FW_WHITE);
        fw_draw_text(letra, linea, x + 10, y + 46, fw_rgb(160, 160, 170));
    }
}

static void dibujar_estado(void)
{
    char linea[64];
    snprintf(linea, sizeof linea, "Monedas %d/%d   reloj %s%s", monedas_juntadas(), MONEDAS,
             fw_format_time(fw_savegame_clock()), en_pausa ? "  (pausa)" : "");
    fw_draw_text(letra, linea, SALA + 30, 270, FW_WHITE);
    fw_draw_text(letra, "1-3 ranura  G guardar  C cargar", SALA + 30, 300, fw_rgb(130, 130, 140));
    fw_draw_text(letra, "B borrar  N nueva  P pausa", SALA + 30, 320, fw_rgb(130, 130, 140));
    if (tiempo_aviso > 0)
        fw_draw_text(letra, aviso, 20, 20, fw_rgb(255, 230, 160));
}

int main(void)
{
    if (!fw_init("52 - Partidas guardadas", ANCHO_PANTALLA, ALTO_PANTALLA, 0))
        return 1;
    letra = fw_font_load("assets/DejaVuSans.ttf", 15);
    fw_savegame_set_folder(fw_save_path("fw-ejemplos", "52_partidas"));
    fw_savegame_set_version(VERSION_PARTIDA);

    /* seguir desde la mas nueva, si hay */
    partida_nueva();
    int ultima = fw_savegame_latest(RANURAS);
    if (ultima > 0)
        cargar(ultima);

    while (fw_frame()) {
        float dt = fw_delta();
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        leer_teclas();
        if (!en_pausa)
            mover_heroe(dt);
        tiempo_aviso -= dt;

        fw_clear(fw_rgb(20, 22, 28));
        dibujar_sala();
        dibujar_ranuras();
        dibujar_estado();
    }

    fw_shutdown();
    return 0;
}
