/*
 * Ejemplo 06 - Sonido: efectos y musica
 * El juego de las monedas (ejemplo 05) ahora suena:
 *   - cada moneda hace "bling" con tono al azar y paneo segun su posicion
 *   - musica de fondo en loop, con fundido de entrada
 *   M = pausar/reanudar musica, +/- = volumen general.
 * Novedades: fw_sound_load, fw_sound_play_ex (volumen, paneo, tono),
 * fw_music_load/play/pause/resume, fw_audio_set_master_volume, fw_random_float.
 * Sin placa de sonido el juego funciona igual, en silencio.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define MONEDAS 6

int main(void)
{
    if (!fw_init("06 - Sonido", 960, 540, FW_INIT_RESIZABLE))
        return 1;

    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);

    FwTexture slime  = fw_texture_load("assets/slime.png");
    FwTexture moneda = fw_texture_load("assets/moneda.png");
    FwTexture piso   = fw_texture_load("assets/piso.png");
    FwSound   bling  = fw_sound_load("assets/moneda.wav");
    FwMusic   musica = fw_music_load("assets/musica.wav");
    if (!slime || !moneda || !piso || !bling || !musica) {
        printf("Faltan archivos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }

    fw_music_set_volume(0.5f);
    fw_music_play(musica, FW_TRUE, 2.0f);       /* loop, 2 s de fundido */

    float mx[MONEDAS] = { 40, 120, 200, 280, 80, 240 };
    float my[MONEDAS] = { 40, 30, 50, 40, 140, 130 };
    int   visible[MONEDAS] = { 1, 1, 1, 1, 1, 1 };
    float x = 152, y = 90;
    int   flip = FW_FLIP_NONE, juntadas = 0;
    int   pausada = 0;
    char  hud[64];

    while (fw_frame()) {
        /* --- Controles de audio --- */
        if (fw_was_key_pressed(FW_KEY_M)) {
            pausada = !pausada;
            if (pausada) fw_music_pause(); else fw_music_resume();
        }
        float vol = fw_audio_master_volume();
        if (fw_was_key_pressed(FW_KEY_KP_PLUS) || fw_was_key_pressed(FW_KEY_EQUALS))
            fw_audio_set_master_volume(vol + 0.1f);
        if (fw_was_key_pressed(FW_KEY_KP_MINUS) || fw_was_key_pressed(FW_KEY_MINUS))
            fw_audio_set_master_volume(vol - 0.1f);

        /* --- Movimiento (igual que el ejemplo 05) --- */
        float ax = fw_axis_x();
        x += ax * 90 * fw_delta();
        y += fw_axis_y() * 90 * fw_delta();
        if (ax < 0) flip = FW_FLIP_H;
        if (ax > 0) flip = FW_FLIP_NONE;

        for (int ty = 0; ty < fw_screen_height(); ty += 16)
            for (int tx = 0; tx < fw_screen_width(); tx += 16)
                fw_draw_texture(piso, (float)tx, (float)ty);

        float t = (float)fw_time();
        int quedan = 0;
        for (int i = 0; i < MONEDAS; i++) {
            if (!visible[i]) continue;
            if (fw_circles_overlap(x + 8, y + 8, 7, mx[i] + 8, my[i] + 8, 6)) {
                visible[i] = 0;
                juntadas++;
                /* paneo: -1 (izquierda) .. +1 (derecha) segun donde esta la moneda */
                float pan = (mx[i] + 8) / fw_screen_width() * 2 - 1;
                fw_sound_play_ex(bling, 0.8f, pan, fw_random_float(0.9f, 1.2f), FW_FALSE);
                continue;
            }
            quedan++;
            fw_draw_texture_ex(moneda, 0, 0, 0, 0, mx[i], my[i], 16, 16, 8, 8,
                               t * 90 + i * 30, FW_FLIP_NONE, FW_WHITE);
        }
        if (!quedan) {                              /* ronda completa: festejo mas agudo */
            fw_sound_play_ex(bling, 1.0f, 0, 1.5f, FW_FALSE);
            for (int i = 0; i < MONEDAS; i++) visible[i] = 1;
        }

        fw_draw_frame(slime, 16, 16, (int)(t * 8), x, y, flip);

        snprintf(hud, sizeof hud, "Monedas: %d   Volumen: %d%%   Musica: %s",
                 juntadas, (int)lroundf(fw_audio_master_volume() * 100), pausada ? "pausa" : "on");
        fw_draw_debug_text(hud, 4, 4, FW_WHITE);
        fw_draw_debug_text("M: musica   +/-: volumen", 4, 170, FW_GRAY);
    }

    fw_shutdown();
    return 0;
}
