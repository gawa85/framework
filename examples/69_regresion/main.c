/*
 * Ejemplo 69 - Pruebas visuales
 *
 * Una escena quieta: F5 guarda como se ve (la referencia) y F6 compara lo
 * que se ve ahora contra ella. Si algo cambio (la caja se movio, un color
 * vario) dice cuantos pixeles, donde, y muestra la imagen de diferencias
 * (gris lo igual, magenta lo distinto). La tolerancia deja pasar cambios
 * chicos de color. Es lo que hace tools/pruebas_visuales.py con partidas
 * grabadas, para que un cambio en el motor no rompa algo sin que se note.
 *
 *   F5               guardar la referencia
 *   F6               comparar con la referencia
 *   Flechas          mover la caja
 *   C                cambiar apenas el color del cielo
 *   T                tolerancia: 0, 8, 32
 *   Esc              salir
 *
 * Novedades: fw_snapshot_save, fw_snapshot_compare, fw_snapshot_diff_x,
 * fw_snapshot_diff_y, fw_snapshot_diff_w, fw_snapshot_diff_h,
 * fw_snapshot_max_delta (y FW_COMPARE para las pruebas sin tocar el juego).
 */
#include <fw/fw.h>
#include <stdbool.h>
#include <stdio.h>

#define ANCHO 480
#define ALTO  270

static const int TOLERANCIAS[3] = { 0, 8, 32 };

static char      ruta_referencia[512];
static char      ruta_diferencias[512];
static FwTexture imagen_diferencias;
static int       caja_x = 300;
static int       caja_y = 150;
static int       tono_cielo;
static int       tolerancia_elegida;
static char      resultado[128] = "F5 guarda la referencia";
static char      zona[96] = "";

static void dibujar_escena(void)
{
    fw_clear(fw_rgb(40, 60 + tono_cielo, 110));
    fw_fill_rect(0, 200, ANCHO, 70, fw_rgb(50, 90, 50));
    fw_fill_circle(80, 60, 26, fw_rgb(250, 230, 150));
    fw_fill_rect(120, 140, 60, 60, fw_rgb(120, 70, 50));
    fw_fill_rect(140, 170, 16, 30, fw_rgb(60, 36, 24));
    fw_fill_rect((float)caja_x, (float)caja_y, 40, 40, fw_rgb(200, 160, 60));
    fw_draw_rect((float)caja_x, (float)caja_y, 40, 40, fw_rgb(90, 60, 20));
}

static void guardar_referencia(void)
{
    if (fw_snapshot_save(ruta_referencia))
        snprintf(resultado, sizeof resultado, "referencia guardada");
    else
        snprintf(resultado, sizeof resultado, "no se pudo guardar: %s", fw_last_error());
    zona[0] = '\0';
}

static void comparar(void)
{
    int tolerancia = TOLERANCIAS[tolerancia_elegida];
    int distintos = fw_snapshot_compare(ruta_referencia, tolerancia, ruta_diferencias);
    zona[0] = '\0';
    if (distintos < 0) {
        snprintf(resultado, sizeof resultado, "error: %s", fw_last_error());
        return;
    }
    if (distintos == 0) {
        snprintf(resultado, sizeof resultado, "IGUAL (cambio maximo %d)", fw_snapshot_max_delta());
    } else {
        snprintf(resultado, sizeof resultado, "DISTINTO: %d pixeles (cambio maximo %d)", distintos,
                 fw_snapshot_max_delta());
        int x = fw_snapshot_diff_x();
        int y = fw_snapshot_diff_y();
        snprintf(zona, sizeof zona, "en x %d y %d, %d x %d", x, y, fw_snapshot_diff_w(),
                 fw_snapshot_diff_h());
    }
    if (imagen_diferencias)
        fw_texture_free(imagen_diferencias);
    imagen_diferencias = fw_texture_load(ruta_diferencias);
}

static void manejar_teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    if (fw_was_key_pressed(FW_KEY_LEFT))
        caja_x -= 8;
    if (fw_was_key_pressed(FW_KEY_RIGHT))
        caja_x += 8;
    if (fw_was_key_pressed(FW_KEY_UP))
        caja_y -= 8;
    if (fw_was_key_pressed(FW_KEY_DOWN))
        caja_y += 8;
    if (fw_was_key_pressed(FW_KEY_C))
        tono_cielo = (tono_cielo + 6) % 30;
    if (fw_was_key_pressed(FW_KEY_T))
        tolerancia_elegida = (tolerancia_elegida + 1) % 3;
}

static void dibujar_panel(void)
{
    fw_fill_rect(0, 0, ANCHO, 40, fw_rgba(0, 0, 0, 190));
    fw_draw_debug_text(resultado, 8, 6, fw_rgb(240, 230, 200));
    fw_draw_debug_text(zona, 8, 17, fw_rgb(240, 140, 220));
    char linea[64];
    snprintf(linea, sizeof linea, "tolerancia %d", TOLERANCIAS[tolerancia_elegida]);
    fw_draw_debug_text(linea, 8, 28, fw_rgb(160, 160, 180));
    if (imagen_diferencias) {
        fw_fill_rect(ANCHO - 126, 44, 124, 72, fw_rgb(0, 0, 0));
        fw_draw_texture_ex(imagen_diferencias, 0, 0, 0, 0, ANCHO - 124, 46, 120, 68, 0, 0, 0,
                           FW_FLIP_NONE, FW_WHITE);
    }
    fw_draw_debug_text("F5 guardar  F6 comparar  flechas caja  C color  T tolerancia", 8, ALTO - 12,
                       fw_rgb(230, 230, 230));
}

int main(void)
{
    if (!fw_init("69 - Pruebas visuales", ANCHO * 2, ALTO * 2, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_LETTERBOX);
    const char *carpeta = fw_save_path("fw-ejemplos", "69_regresion");
    snprintf(ruta_referencia, sizeof ruta_referencia, "%sreferencia.png", carpeta);
    snprintf(ruta_diferencias, sizeof ruta_diferencias, "%sdiferencias.png", carpeta);

    while (fw_frame()) {
        manejar_teclas();
        dibujar_escena();
        /* se captura la escena sola: el panel de arriba cambia con cada resultado */
        if (fw_was_key_pressed(FW_KEY_F5))
            guardar_referencia();
        if (fw_was_key_pressed(FW_KEY_F6))
            comparar();
        dibujar_panel();
    }

    fw_shutdown();
    return 0;
}
