/*
 * Ejemplo 87 - Sonido en vivo: aturdido, radio, paredes y camara lenta
 *
 * Suena musica y un fuego. Una explosion te deja aturdido: todo se oye
 * apagado, con un pitido, y se recupera solo. Por radio llega un mensaje
 * y la musica baja mientras habla. Una pared entre vos y el fuego lo
 * apaga. En camara lenta todo el audio va mas lento y grave.
 *
 *   1  explosion     2  mensaje por radio     3  poner / sacar la pared
 *   T  camara lenta  Esc  salir
 *
 * Novedades: fw_audio_stun, fw_audio_stun_level, fw_audio_set_ducking,
 * fw_audio_duck_level, fw_audio_follow_time_scale, fw_audio_speed,
 * fw_voice_set_muffle, fw_voice_set_radio.
 */
#include <fw/fw.h>

#define ANCHO 320
#define ALTO  180

static FwSound explosion;
static FwSound mensaje;
static FwVoice fuego;
static int pared = 0;
static int lento = 0;
static int destello = 0;

static void preparar_sonidos(void)
{
    FwSound musica = fw_sound_sequence("wave=triangle release=0.2 volume=0.25",
                                       "A2 - E3 - | C3 - E3 - | G2 - D3 - | E2 - B2 -", 90, 2);
    FwSound brasas = fw_sound_synth("wave=noise lowpass=1800 crackle=30 duration=2 "
                                    "volume=0.5 loop");
    explosion = fw_sound_synth("wave=brown lowpass=400 duration=1.5 release=1.2 volume=0.9");
    mensaje = fw_sound_sequence("wave=saw release=0.04 volume=0.35",
                                "A3 C4 G3 . E3 A3 C4 . G3 F3 . . A3 E3 . .", 420, 1);
    fw_sound_set_group(musica, FW_AUDIO_MUSIC);
    fw_sound_set_group(mensaje, FW_AUDIO_VOICE);
    fw_sound_play_ex(musica, 1, 0, 1, FW_TRUE);
    fuego = fw_sound_play_ex(brasas, 1, 0.6f, 1, FW_TRUE);
    fw_audio_set_ducking(FW_AUDIO_VOICE, FW_AUDIO_MUSIC, 0.7f);
    fw_audio_follow_time_scale(FW_TRUE);
}

static void teclas(void)
{
    if (fw_was_key_pressed(FW_KEY_ESCAPE))
        fw_quit();
    if (fw_was_key_pressed(FW_KEY_1)) {
        fw_sound_play(explosion);
        fw_audio_stun(4, 1);
        destello = 20;
    }
    if (fw_was_key_pressed(FW_KEY_2)) {
        FwVoice radio = fw_sound_play(mensaje);
        fw_voice_set_radio(radio, 1);
    }
    if (fw_was_key_pressed(FW_KEY_3)) {
        pared = !pared;
        fw_voice_set_muffle(fuego, pared ? 0.85f : 0);
    }
    if (fw_was_key_pressed(FW_KEY_T)) {
        lento = !lento;
        fw_set_time_scale(lento ? 0.4f : 1);
    }
}

static void barra(const char *nombre, float valor, float y, FwColor color)
{
    fw_draw_debug_text(nombre, 8, y, FW_WHITE);
    fw_fill_rect(110, y, 120, 7, fw_rgb(45, 50, 62));
    fw_fill_rect(110, y, 120 * valor, 7, color);
}

static void dibujar(void)
{
    fw_clear(fw_rgb(20, 22, 30));
    if (destello > 0) {
        fw_fill_rect(0, 0, ANCHO, ALTO, fw_rgba(255, 220, 160, destello * 8));
        destello = destello - 1;
    }
    fw_fill_rect(70, 92, 16, 16, fw_rgb(120, 170, 255));          /* vos */
    fw_fill_circle(250, 100, 10, fw_rgb(240, 120, 40));            /* el fuego */
    fw_fill_circle(250, 96, 5, fw_rgb(255, 210, 90));
    if (pared)
        fw_fill_rect(156, 60, 10, 80, fw_rgb(110, 100, 95));
    barra("aturdido", fw_audio_stun_level(), 8, fw_rgb(255, 170, 90));
    barra("musica baja", fw_audio_duck_level(), 20, fw_rgb(140, 200, 255));
    barra("velocidad", fw_audio_speed(), 32, fw_rgb(150, 230, 150));
    fw_draw_debug_text("1 explosion  2 radio  3 pared  T lento", 8, ALTO - 12,
                       fw_rgb(150, 160, 180));
}

int main(void)
{
    if (!fw_init("87 - Sonido en vivo", ANCHO * 3, ALTO * 3, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(ANCHO, ALTO, FW_SCALE_PIXEL);
    fw_audio_set_listener(78, 100);
    preparar_sonidos();

    while (fw_frame()) {
        teclas();
        dibujar();
    }

    fw_shutdown();
    return 0;
}
