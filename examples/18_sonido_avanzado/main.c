/*
 * Ejemplo 18 - Sonido avanzado
 *
 * Un caminante recorre un mundo con dos zonas, una calma y una de accion,
 * mientras una abeja da vueltas zumbando del lado derecho.
 *
 *   Flechas / A D   caminar (cada paso suena un poco distinto)
 *   Click           una campana suena en ese lugar del mundo
 *   Panel           volumen de cada grupo y oyente movil o fijo
 *
 * El sonido tiene lugar en el mundo: la abeja se oye mas fuerte cerca y del
 * lado en que esta. Al pasar la mitad, la musica cruza a la de accion (y
 * vuelve). El panel regula grupos enteros (efectos, musica, interfaz),
 * aunque ya esten sonando.
 *
 * Novedades: fw_audio_set_group_volume, fw_sound_set_group,
 * fw_sound_set_variation, fw_sound_set_max_voices, fw_sound_play_at,
 * fw_voice_set_position, fw_audio_set_listener, fw_music_crossfade.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define ANCHO_MUNDO    960       /* pixeles; en pantalla entran 320 */
#define ALTO_MUNDO     180
#define VELOCIDAD      90        /* pixeles por segundo */
#define ENTRE_PASOS    0.28f     /* segundos entre un paso y el siguiente */
#define ALCANCE_OIDO   260       /* pixeles: mas lejos no se oye */
#define MAX_CAMPANAS   8
#define DURACION_ONDA  1.2f      /* segundos que se ve la onda de una campana */

typedef struct {
    float x, y;
    float inicio;                /* fw_time() del momento en que sono */
} Campana;

static FwSound paso;
static FwSound zumbido;
static FwSound campana;
static FwSound click;
static FwMusic calma;
static FwMusic accion;
static FwVoice abeja;                     /* el zumbido que esta sonando */
static float   ahora;                     /* fw_time() de este frame */
static float   caminante_x = 120;
static float   reloj_pasos = 0;           /* cuanto falta para el proximo paso */
static float   abeja_x, abeja_y;
static Campana campanas[MAX_CAMPANAS];    /* las ultimas que sonaron, para dibujarlas */
static int     cantidad_campanas = 0;
static float   volumen_general = 1;
static float   volumen_efectos = 1;
static float   volumen_musica = 0.7f;
static float   volumen_interfaz = 1;
static FwBool  oyente_movil = FW_TRUE;    /* sigue a la camara o queda fijo */

static FwBool cargar_sonidos(void)
{
    paso = fw_sound_load("assets/paso.wav");
    zumbido = fw_sound_load("assets/zumbido.wav");
    campana = fw_sound_load("assets/campana.wav");
    click = fw_sound_load("assets/click.wav");
    calma = fw_music_load("assets/musica_calma.wav");
    accion = fw_music_load("assets/musica_accion.wav");
    return paso && zumbido && campana && click && calma && accion;
}

static void preparar_sonidos(void)
{
    fw_sound_set_variation(paso, 0.08f, 0.2f);      /* cada paso suena un poco distinto */
    fw_sound_set_max_voices(paso, 3);
    fw_sound_set_group(click, FW_AUDIO_UI);
    fw_audio_set_hearing_range(ALCANCE_OIDO);
}

static void preparar_teclas(void)
{
    fw_action_bind_key("izquierda", FW_KEY_LEFT);
    fw_action_bind_key("izquierda", FW_KEY_A);
    fw_action_bind_key("derecha", FW_KEY_RIGHT);
    fw_action_bind_key("derecha", FW_KEY_D);
}

/* Los pasos suenan donde esta el caminante, no en el centro de la pantalla. */
static void caminar(float dt)
{
    float direccion = fw_action_axis("izquierda", "derecha");
    caminante_x = fw_clamp(caminante_x + direccion * VELOCIDAD * dt, 8, ANCHO_MUNDO - 8);

    reloj_pasos -= dt;
    if (direccion != 0 && reloj_pasos <= 0) {
        fw_sound_play_at(paso, caminante_x, 150);
        reloj_pasos = ENTRE_PASOS;
    }
}

/* La abeja da vueltas en la zona de la derecha y el zumbido la sigue. */
static void mover_abeja(void)
{
    abeja_x = 700 + cosf(ahora * 0.7f) * 160;
    abeja_y = 80 + sinf(ahora * 1.4f) * 30;
    fw_voice_set_position(abeja, abeja_x, abeja_y);
}

/* Si la musica pedida ya suena, fw_music_crossfade no hace nada. */
static void elegir_musica(void)
{
    if (caminante_x < ANCHO_MUNDO / 2)
        fw_music_crossfade(calma, FW_TRUE, 1.5f);
    else
        fw_music_crossfade(accion, FW_TRUE, 1.5f);
}

/* Con la lista llena, la nueva ocupa el primer lugar. */
static void tocar_campana(float x, float y)
{
    fw_sound_play_at(campana, x, y);

    int lugar = 0;
    if (cantidad_campanas < MAX_CAMPANAS) {
        lugar = cantidad_campanas;
        cantidad_campanas++;
    }
    campanas[lugar].x = x;
    campanas[lugar].y = y;
    campanas[lugar].inicio = ahora;
}

static void dibujar_oyente(void)
{
    float oyente_x = ANCHO_MUNDO / 2;               /* fijo: el centro del mundo */
    float oyente_y = 90;
    if (oyente_movil) {
        oyente_x = fw_camera_x();
        oyente_y = fw_camera_y();
    }
    fw_draw_circle(oyente_x, oyente_y, ALCANCE_OIDO, fw_rgba(255, 255, 255, 30));
    fw_fill_circle(oyente_x, oyente_y, 2, FW_WHITE);
}

/* Cada campana deja una onda que crece y se apaga. */
static void dibujar_campanas(void)
{
    for (int i = 0; i < cantidad_campanas; i++) {
        float edad = ahora - campanas[i].inicio;
        if (edad >= DURACION_ONDA)
            continue;
        float radio = 4 + edad * 40;
        int opacidad = (int)(255 * (1 - edad / DURACION_ONDA));
        fw_draw_circle(campanas[i].x, campanas[i].y, radio, fw_rgba(255, 220, 120, opacidad));
    }
}

static void dibujar_mundo(void)
{
    fw_fill_rect(0, 0, ANCHO_MUNDO / 2, ALTO_MUNDO, fw_rgb(22, 34, 52));
    fw_fill_rect(ANCHO_MUNDO / 2, 0, ANCHO_MUNDO / 2, ALTO_MUNDO, fw_rgb(52, 24, 30));
    fw_fill_rect(0, 160, ANCHO_MUNDO, 20, fw_rgb(60, 64, 80));
    fw_draw_debug_text("zona calma", 200, 20, fw_rgb(120, 160, 220));
    fw_draw_debug_text("zona de accion", 640, 20, fw_rgb(230, 120, 120));

    dibujar_oyente();
    dibujar_campanas();

    /* la abeja y el caminante */
    fw_fill_circle(abeja_x, abeja_y, 5, fw_rgb(250, 210, 60));
    fw_fill_rect(abeja_x - 2, abeja_y - 1, 4, 2, fw_rgb(30, 30, 30));
    fw_fill_rect(caminante_x - 5, 146, 10, 14, fw_rgb(120, 230, 150));
}

static void cambiar_oyente(FwBool movil)
{
    oyente_movil = movil;
    fw_sound_play(click);
    if (movil)
        fw_audio_listener_auto();                   /* sigue a la camara */
    else
        fw_audio_set_listener(ANCHO_MUNDO / 2, 90); /* fijo en el centro del mundo */
}

/* El panel regula grupos enteros, aunque ya esten sonando. */
static void dibujar_panel(void)
{
    fw_ui_begin("Volumen", 4, 4, 130);
    volumen_general = fw_ui_slider("General", volumen_general, 0, 1);
    volumen_efectos = fw_ui_slider("Efectos", volumen_efectos, 0, 1);
    volumen_musica = fw_ui_slider("Musica", volumen_musica, 0, 1);
    volumen_interfaz = fw_ui_slider("Interfaz", volumen_interfaz, 0, 1);
    FwBool movil = fw_ui_checkbox("Oyente movil", oyente_movil);
    if (fw_ui_button("Probar click"))
        fw_sound_play(click);
    fw_ui_end();

    fw_audio_set_master_volume(volumen_general);
    fw_audio_set_group_volume(FW_AUDIO_SFX, volumen_efectos);
    fw_audio_set_group_volume(FW_AUDIO_MUSIC, volumen_musica);
    fw_audio_set_group_volume(FW_AUDIO_UI, volumen_interfaz);
    if (movil != oyente_movil)
        cambiar_oyente(movil);
}

int main(void)
{
    if (!fw_init("18 - Sonido avanzado", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(16, 18, 28));

    if (!cargar_sonidos()) {
        printf("Faltan sonidos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    preparar_sonidos();
    preparar_teclas();
    fw_camera_set_bounds(0, 0, ANCHO_MUNDO, ALTO_MUNDO);
    abeja = fw_sound_play_ex(zumbido, 0.8f, 0, 1, FW_TRUE);     /* en loop */

    while (fw_frame()) {
        float dt = fw_delta();
        ahora = (float)fw_time();

        /* logica */
        caminar(dt);
        mover_abeja();
        elegir_musica();
        fw_camera_follow(caminante_x, 90, 6);

        /* entrada: un click sobre el panel no hace sonar campanas */
        float mouse_x = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
        float mouse_y = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT) && !fw_ui_is_hovered())
            tocar_campana(mouse_x, mouse_y);

        /* dibujo */
        dibujar_mundo();

        /* interfaz */
        dibujar_panel();
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
