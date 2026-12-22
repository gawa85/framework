/*
 * Ejemplo 48 - Clima que cambia y agua que refleja
 *
 * Un patio de noche con charcos y barro. El caballero se refleja en el agua
 * (fw_water: la imagen espejada se ondula y se tine), deja ondas al pisarla
 * y huellas en el barro (fw_decal). El clima cambia de a poco: lluvia
 * inclinada por el viento, niebla en bancos que se mueven y tormenta con
 * relampagos que iluminan todo un instante (fw_weather).
 *
 *   WASD / flechas   mover al caballero
 *   1                despejado
 *   2                lluvia
 *   3                tormenta (lluvia, viento y relampagos)
 *   4                niebla
 *   L                un relampago ahora
 *   Esc              salir
 *
 * Arte: 0x72, "16x16 DungeonTileset II" (CC0).
 *
 * Novedades: fw_weather_set_rain, fw_weather_set_wind, fw_weather_set_fog,
 * fw_weather_set_storm, fw_weather_set_transition, fw_weather_lightning,
 * fw_weather_lightning_level, fw_weather_lightning_started, fw_weather_draw,
 * fw_water_setup, fw_water_set_color, fw_water_set_waves, fw_water_is_at,
 * fw_water_ripple, fw_water_begin, fw_water_reflect, fw_water_end.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define ANCHO_PANTALLA  320
#define ALTO_PANTALLA   192
#define ZOOM_VENTANA    4
#define BALDOSA         16
#define VELOCIDAD       60      /* pixeles por segundo */
#define EN_EL_AGUA      0.6f    /* el agua y el barro frenan */
#define CAMBIO_CLIMA    3       /* segundos que tarda en cambiar */
#define PASO            0.3f    /* segundos entre pisadas */
#define FAROL_X         100
#define FAROL_PIE       52

/* '~' agua, ',' barro, '.' piedra */
static const char *MAPA =
    "....................\n"
    "....................\n"
    "...~~~~.......,,,...\n"
    "..~~~~~~~....,,,,,..\n"
    "..~~~~~~~.....,,,...\n"
    "...~~~~~............\n"
    "....................\n"
    "..........~~~~~.....\n"
    ".........~~~~~~~....\n"
    "..........~~~~~.....\n"
    "....................\n"
    "....................\n";

static const char *CLIMAS[] = { "despejado", "lluvia", "tormenta", "niebla" };

static FwGrid     mapa;
static FwTexture  hoja_caballero;
static FwAnimator caballero;
static float      caballero_x = 120, caballero_y = 122;
static float      hasta_el_paso;
static int        clima;
static float      cartel;            /* segundos que queda el cartel del trueno */

static void cambiar_clima(int nuevo)
{
    clima = nuevo;
    fw_weather_set_rain(clima == 1 ? 0.5f : clima == 2 ? 1.0f : 0);
    fw_weather_set_wind(clima == 2 ? -0.6f : -0.15f);
    fw_weather_set_fog(clima == 3 ? 0.9f : clima == 2 ? 0.3f : 0, fw_rgb(70, 76, 92));
    fw_weather_set_storm(clima == 2 ? 10 : 0);
}

static int en_el_mapa(float x, float y, const char *tipos)
{
    return fw_grid_is(mapa, fw_grid_col_at(mapa, x, y), fw_grid_row_at(mapa, x, y), tipos);
}

/* Caminar: el agua deja ondas y el barro huellas */
static void mover_caballero(float dt)
{
    float frena = en_el_mapa(caballero_x, caballero_y, "~,") ? EN_EL_AGUA : 1;
    caballero_x += fw_axis_x() * VELOCIDAD * frena * dt;
    caballero_y += fw_axis_y() * VELOCIDAD * frena * dt;
    caballero_x = fw_clamp(caballero_x, 8, ANCHO_PANTALLA - 8);
    caballero_y = fw_clamp(caballero_y, 28, ALTO_PANTALLA - 2);
    int camina = fw_axis_x() != 0 || fw_axis_y() != 0;
    fw_anim_play(caballero, camina ? "correr" : "quieto");

    hasta_el_paso -= dt;
    if (camina && hasta_el_paso <= 0) {
        hasta_el_paso = PASO;
        if (fw_water_is_at(caballero_x, caballero_y))
            fw_water_ripple(caballero_x, caballero_y);
        else if (en_el_mapa(caballero_x, caballero_y, ","))
            fw_decal_splat(caballero_x, caballero_y, 1, fw_rgba(40, 28, 16, 200));
    }
}

static void dibujar_piso(void)
{
    for (int fila = 0; fila < fw_grid_rows(mapa); fila++) {
        for (int col = 0; col < fw_grid_cols(mapa); col++) {
            int tipo = fw_grid_get(mapa, col, fila);
            FwColor color = (col + fila) % 2 ? fw_rgb(64, 62, 66) : fw_rgb(56, 54, 60);
            if (tipo == '~') color = fw_rgb(30, 42, 62);
            if (tipo == ',') color = fw_rgb(58, 44, 30);
            fw_fill_rect(col * BALDOSA, fila * BALDOSA, BALDOSA, BALDOSA, color);
            if (tipo == '.')
                fw_fill_rect(col * BALDOSA, fila * BALDOSA + BALDOSA - 1, BALDOSA, 1, fw_rgb(40, 38, 44));
        }
    }
}

/* Un farol: un poste y una llama */
static void dibujar_farol(float x, float pie)
{
    fw_fill_rect(x - 1, pie - 30, 3, 30, fw_rgb(30, 28, 32));
    fw_fill_rect(x - 3, pie - 36, 7, 6, fw_rgb(250, 190, 90));
}

/* Lo que se ve en el agua: el caballero y el farol, espejados */
static void dibujar_reflejos(void)
{
    fw_water_begin();
    fw_water_reflect(hoja_caballero, fw_anim_frame(caballero) * 16.0f, 0, 16, 28,
                     roundf(caballero_x) - 8, roundf(caballero_y) - 28, 16, 28, FW_FLIP_NONE, FW_WHITE);
    fw_fill_rect(FAROL_X - 1, FAROL_PIE, 3, 30, fw_rgb(30, 28, 32));          /* el farol, al reves */
    fw_fill_rect(FAROL_X - 3, FAROL_PIE + 30, 7, 6, fw_rgb(250, 190, 90));
    fw_water_end();
}

static void dibujar_luces(void)
{
    /* el relampago aclara la noche */
    float relampago = fw_weather_lightning_level();
    int luz = (int)(44 + 170 * relampago);
    fw_light_set_ambient(fw_rgb(luz, luz, (int)fminf(255, luz * 1.3f)));
    fw_light_add(FAROL_X, FAROL_PIE - 33, 80, fw_rgba(255, 180, 100, 255));
    fw_light_add(caballero_x, caballero_y - 10, 50, fw_rgba(150, 150, 190, 160));
    fw_light_draw();
}

static void dibujar_interfaz(void)
{
    char texto[64];
    snprintf(texto, sizeof texto, "clima: %s (1-4, L)", CLIMAS[clima]);
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    if (cartel > 0)
        fw_draw_debug_text("TRUENO", ANCHO_PANTALLA - 52, 4, fw_rgb(220, 220, 255));
}

int main(void)
{
    if (!fw_init("48 - Clima y agua", ANCHO_PANTALLA * ZOOM_VENTANA, ALTO_PANTALLA * ZOOM_VENTANA, 0))
        return 1;
    fw_set_logical_size(ANCHO_PANTALLA, ALTO_PANTALLA, FW_SCALE_PIXEL);
    mapa = fw_grid_from_text(MAPA);
    fw_grid_set_cell_size(mapa, BALDOSA, BALDOSA);
    hoja_caballero = fw_texture_load("assets/caballero.png");
    caballero = fw_anim_create(hoja_caballero, 16, 28);
    fw_anim_add(caballero, "quieto", 0, 4, 6, FW_TRUE);
    fw_anim_add(caballero, "correr", 4, 4, 12, FW_TRUE);
    fw_anim_set_origin(caballero, 8, 28);

    fw_water_setup(mapa, "~");
    fw_water_set_color(fw_rgba(150, 175, 215, 190));
    fw_water_set_waves(1, 6, 4);
    fw_decal_setup(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA);
    fw_weather_set_transition(CAMBIO_CLIMA);
    cambiar_clima(1);
    fw_post_set_vignette(0.8f, fw_rgb(4, 4, 10));

    while (fw_frame()) {
        float dt = fw_delta();

        /* entrada */
        if (fw_was_key_pressed(FW_KEY_ESCAPE))
            fw_quit();
        if (fw_was_key_pressed(FW_KEY_1)) cambiar_clima(0);
        if (fw_was_key_pressed(FW_KEY_2)) cambiar_clima(1);
        if (fw_was_key_pressed(FW_KEY_3)) cambiar_clima(2);
        if (fw_was_key_pressed(FW_KEY_4)) cambiar_clima(3);
        if (fw_was_key_pressed(FW_KEY_L)) fw_weather_lightning();

        /* logica */
        mover_caballero(dt);
        if (fw_weather_lightning_started()) cartel = 1;
        cartel -= dt;

        /* dibujo */
        fw_clear(FW_BLACK);
        dibujar_piso();
        fw_decal_draw();
        dibujar_reflejos();
        dibujar_farol(FAROL_X, FAROL_PIE);
        fw_anim_draw(caballero, roundf(caballero_x), roundf(caballero_y), FW_FLIP_NONE);
        dibujar_luces();
        fw_weather_draw();
        fw_post_draw();

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
