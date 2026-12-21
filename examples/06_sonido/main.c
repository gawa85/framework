/*
 * Ejemplo 06 - Sonido: efectos y musica
 *
 * El juego de las monedas (ejemplo 05) ahora suena: cada moneda hace "bling"
 * con un tono al azar y se escucha del lado donde esta; de fondo hay musica
 * en loop, que entra de a poco.
 *
 *   Flechas / WASD / stick   mover al slime
 *   M                        pausar o seguir la musica
 *   + / -                    subir o bajar el volumen general
 *
 * Sin placa de sonido el juego funciona igual, en silencio.
 *
 * Novedades: fw_sound_load, fw_sound_play_ex (volumen, paneo, tono),
 * fw_music_load/play/pause/resume, fw_audio_set_master_volume, fw_random_float.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define MONEDAS        6
#define TAM            16     /* lado de cada imagen, en pixeles */
#define MEDIO          8      /* mitad de TAM: del borde al centro */
#define VELOCIDAD      90     /* del slime, en pixeles por segundo */
#define RADIO_SLIME    7      /* para ver si toca una moneda */
#define RADIO_MONEDA   6
#define CUADROS_POR_SEGUNDO 8 /* de la animacion del slime */
#define PASO_VOLUMEN   0.1f   /* lo que cambia el volumen con + o - */

/* donde esta cada moneda (su esquina de arriba a la izquierda) */
static const float MONEDA_X[MONEDAS] = { 40, 120, 200, 280, 80, 240 };
static const float MONEDA_Y[MONEDAS] = { 40, 30, 50, 40, 140, 130 };

static FwTexture imagen_slime;          /* tira de 4 cuadros de 16x16 */
static FwTexture imagen_moneda;
static FwTexture imagen_piso;
static FwSound   sonido_moneda;         /* el "bling" */
static FwMusic   musica;
static float     x = 152, y = 90;       /* posicion del slime */
static int       volteo = FW_FLIP_NONE; /* FW_FLIP_H cuando mira a la izquierda */
static bool      visible[MONEDAS] = { true, true, true, true, true, true };
static int       juntadas;              /* monedas juntadas en total */
static bool      musica_pausada;

static bool cargar_archivos(void)
{
    imagen_slime  = fw_texture_load("assets/slime.png");
    imagen_moneda = fw_texture_load("assets/moneda.png");
    imagen_piso   = fw_texture_load("assets/piso.png");
    sonido_moneda = fw_sound_load("assets/moneda.wav");
    musica        = fw_music_load("assets/musica.wav");
    return imagen_slime && imagen_moneda && imagen_piso && sonido_moneda && musica;
}

static void atender_teclas_de_audio(void)
{
    if (fw_was_key_pressed(FW_KEY_M)) {
        musica_pausada = !musica_pausada;
        if (musica_pausada)
            fw_music_pause();
        else
            fw_music_resume();
    }

    /* el "+" del teclado principal comparte la tecla con el "=" */
    bool subir = fw_was_key_pressed(FW_KEY_KP_PLUS) || fw_was_key_pressed(FW_KEY_EQUALS);
    bool bajar = fw_was_key_pressed(FW_KEY_KP_MINUS) || fw_was_key_pressed(FW_KEY_MINUS);
    float volumen = fw_audio_master_volume();
    if (subir)
        fw_audio_set_master_volume(volumen + PASO_VOLUMEN);
    if (bajar)
        fw_audio_set_master_volume(volumen - PASO_VOLUMEN);
}

/* Igual que en el ejemplo 05. */
static void mover_slime(void)
{
    float direccion_x = fw_axis_x();
    x += direccion_x * VELOCIDAD * fw_delta();
    y += fw_axis_y() * VELOCIDAD * fw_delta();
    if (direccion_x < 0)
        volteo = FW_FLIP_H;
    if (direccion_x > 0)
        volteo = FW_FLIP_NONE;
}

/* Cada moneda juntada suena con un tono distinto y del lado donde esta. */
static void juntar_monedas(void)
{
    for (int i = 0; i < MONEDAS; i++) {
        if (!visible[i])
            continue;
        float centro_x = MONEDA_X[i] + MEDIO;
        float centro_y = MONEDA_Y[i] + MEDIO;
        if (fw_circles_overlap(x + MEDIO, y + MEDIO, RADIO_SLIME,
                               centro_x, centro_y, RADIO_MONEDA)) {
            visible[i] = false;
            juntadas++;
            /* paneo: de -1 (izquierda) a +1 (derecha) */
            float paneo = centro_x / fw_screen_width() * 2 - 1;
            float tono = fw_random_float(0.9f, 1.2f);
            fw_sound_play_ex(sonido_moneda, 0.8f, paneo, tono, FW_FALSE);
        }
    }
}

/* Ronda completa: un bling mas agudo de festejo y vuelven todas. */
static void reponer_monedas(void)
{
    int quedan = 0;
    for (int i = 0; i < MONEDAS; i++) {
        if (visible[i])
            quedan++;
    }
    if (quedan > 0)
        return;
    fw_sound_play_ex(sonido_moneda, 1.0f, 0, 1.5f, FW_FALSE);
    for (int i = 0; i < MONEDAS; i++)
        visible[i] = true;
}

static void dibujar_piso(void)
{
    for (int baldosa_y = 0; baldosa_y < fw_screen_height(); baldosa_y += TAM) {
        for (int baldosa_x = 0; baldosa_x < fw_screen_width(); baldosa_x += TAM)
            fw_draw_texture(imagen_piso, (float)baldosa_x, (float)baldosa_y);
    }
}

/* Aca solo giran, sobre su centro. */
static void dibujar_monedas(float tiempo)
{
    for (int i = 0; i < MONEDAS; i++) {
        if (!visible[i])
            continue;
        float angulo = tiempo * 90 + i * 30;      /* grados */
        fw_draw_texture_ex(imagen_moneda, 0, 0, 0, 0,
                           MONEDA_X[i], MONEDA_Y[i], TAM, TAM,
                           MEDIO, MEDIO, angulo,
                           FW_FLIP_NONE, FW_WHITE);
    }
}

static void dibujar_interfaz(void)
{
    int volumen = (int)lroundf(fw_audio_master_volume() * 100);    /* en porcentaje */
    const char *estado_musica = musica_pausada ? "pausa" : "on";
    char texto[64];
    snprintf(texto, sizeof texto, "Monedas: %d   Volumen: %d%%   Musica: %s",
             juntadas, volumen, estado_musica);
    fw_draw_debug_text(texto, 4, 4, FW_WHITE);
    fw_draw_debug_text("M: musica   +/-: volumen", 4, 170, FW_GRAY);
}

int main(void)
{
    if (!fw_init("06 - Sonido", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    if (!cargar_archivos()) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    fw_music_set_volume(0.5f);
    fw_music_play(musica, FW_TRUE, 2.0f);      /* en loop, entra en 2 segundos */

    while (fw_frame()) {
        /* entrada */
        atender_teclas_de_audio();

        /* logica */
        mover_slime();
        juntar_monedas();

        /* dibujo */
        dibujar_piso();
        float tiempo = (float)fw_time();
        dibujar_monedas(tiempo);
        reponer_monedas();      /* las repuestas se ven desde el frame que viene */
        int cuadro = (int)(tiempo * CUADROS_POR_SEGUNDO);
        fw_draw_frame(imagen_slime, TAM, TAM, cuadro, x, y, volteo);

        /* interfaz */
        dibujar_interfaz();
    }

    fw_shutdown();
    return 0;
}
