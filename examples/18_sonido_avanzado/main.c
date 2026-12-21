/*
 * Ejemplo 18 - Sonido avanzado: grupos, variacion, sonido en el espacio y
 * musica que cruza de una a otra.
 *  - Caminando (flechas / A D): pasos con variacion de tono y volumen.
 *  - La abeja zumba DONDE ESTA: se oye mas fuerte cerca y del lado en que esta.
 *  - Clic en el mundo: una campana suena en ese lugar.
 *  - A la derecha de la mitad la musica cruza a la de accion (y vuelve).
 *  - El panel regula grupos enteros (efectos, musica, interfaz), aunque ya suenen.
 * Novedades: fw_audio_set_group_volume, fw_sound_set_group,
 * fw_sound_set_variation, fw_sound_set_max_voices, fw_sound_play_at,
 * fw_voice_set_position, fw_audio_set_listener, fw_music_crossfade.
 */
#include <fw/fw.h>
#include <math.h>
#include <stdio.h>

#define ANCHO 960
#define MAX_CAMPANAS 8

int main(void)
{
    if (!fw_init("18 - Sonido avanzado", 960, 540, FW_INIT_RESIZABLE))
        return 1;
    fw_set_logical_size(320, 180, FW_SCALE_LETTERBOX);
    fw_set_clear_color(fw_rgb(16, 18, 28));

    FwSound paso = fw_sound_load("assets/paso.wav");
    FwSound zumbido = fw_sound_load("assets/zumbido.wav");
    FwSound campana = fw_sound_load("assets/campana.wav");
    FwSound click = fw_sound_load("assets/click.wav");
    FwMusic calma = fw_music_load("assets/musica_calma.wav");
    FwMusic accion = fw_music_load("assets/musica_accion.wav");
    if (!paso || !zumbido || !campana || !click || !calma || !accion) {
        printf("Faltan sonidos: %s\n", fw_last_error());
        fw_shutdown();
        return 1;
    }
    fw_sound_set_variation(paso, 0.08f, 0.2f);      /* cada paso suena un poco distinto */
    fw_sound_set_max_voices(paso, 3);
    fw_sound_set_group(click, FW_AUDIO_UI);
    fw_audio_set_hearing_range(260);

    fw_action_bind_key("izquierda", FW_KEY_LEFT);
    fw_action_bind_key("izquierda", FW_KEY_A);
    fw_action_bind_key("derecha", FW_KEY_RIGHT);
    fw_action_bind_key("derecha", FW_KEY_D);
    fw_camera_set_bounds(0, 0, ANCHO, 180);

    float x = 120, reloj_pasos = 0;
    FwVoice abeja = fw_sound_play_ex(zumbido, 0.8f, 0, 1, FW_TRUE);   /* en loop */
    float cx[MAX_CAMPANAS], cy[MAX_CAMPANAS], ct[MAX_CAMPANAS];
    int nc = 0;
    float general = 1, efectos = 1, musica = 0.7f, interfaz = 1;
    FwBool oyente_movil = FW_TRUE;

    while (fw_frame()) {
        float dt = fw_delta();
        float mover = fw_action_axis("izquierda", "derecha");
        x = fw_clamp(x + mover * 90 * dt, 8, ANCHO - 8);
        reloj_pasos -= dt;
        if (mover != 0 && reloj_pasos <= 0) {
            fw_sound_play_at(paso, x, 150);
            reloj_pasos = 0.28f;
        }

        /* La abeja da vueltas en la zona de la derecha y el zumbido la sigue */
        float t = (float)fw_time();
        float bx = 700 + cosf(t * 0.7f) * 160, by = 80 + sinf(t * 1.4f) * 30;
        fw_voice_set_position(abeja, bx, by);

        /* Musica segun la zona: cruzar a la otra (si ya suena, no hace nada) */
        fw_music_crossfade(x < ANCHO / 2 ? calma : accion, FW_TRUE, 1.5f);

        fw_camera_follow(x, 90, 6);
        float mx = fw_screen_to_world_x(fw_mouse_x(), fw_mouse_y());
        float my = fw_screen_to_world_y(fw_mouse_x(), fw_mouse_y());
        if (fw_was_mouse_pressed(FW_MOUSE_LEFT) && !fw_ui_is_hovered()) {
            fw_sound_play_at(campana, mx, my);
            int i = nc < MAX_CAMPANAS ? nc++ : 0;
            cx[i] = mx; cy[i] = my; ct[i] = t;
        }

        /* Mundo */
        fw_fill_rect(0, 0, ANCHO / 2, 180, fw_rgb(22, 34, 52));
        fw_fill_rect(ANCHO / 2, 0, ANCHO / 2, 180, fw_rgb(52, 24, 30));
        fw_fill_rect(0, 160, ANCHO, 20, fw_rgb(60, 64, 80));
        fw_draw_debug_text("zona calma", 200, 20, fw_rgb(120, 160, 220));
        fw_draw_debug_text("zona de accion", 640, 20, fw_rgb(230, 120, 120));
        float lx = oyente_movil ? fw_camera_x() : ANCHO / 2, ly = oyente_movil ? fw_camera_y() : 90;
        fw_draw_circle(lx, ly, 260, fw_rgba(255, 255, 255, 30));   /* hasta donde se oye */
        fw_fill_circle(lx, ly, 2, FW_WHITE);
        for (int i = 0; i < nc; i++) {
            float edad = t - ct[i];
            if (edad < 1.2f) fw_draw_circle(cx[i], cy[i], 4 + edad * 40, fw_rgba(255, 220, 120, (int)(255 * (1 - edad / 1.2f))));
        }
        fw_fill_circle(bx, by, 5, fw_rgb(250, 210, 60));
        fw_fill_rect(bx - 2, by - 1, 4, 2, fw_rgb(30, 30, 30));
        fw_fill_rect(x - 5, 146, 10, 14, fw_rgb(120, 230, 150));

        /* Panel: grupos enteros */
        fw_ui_begin("Volumen", 4, 4, 130);
        general = fw_ui_slider("General", general, 0, 1);
        efectos = fw_ui_slider("Efectos", efectos, 0, 1);
        musica = fw_ui_slider("Musica", musica, 0, 1);
        interfaz = fw_ui_slider("Interfaz", interfaz, 0, 1);
        FwBool movil = fw_ui_checkbox("Oyente movil", oyente_movil);
        if (fw_ui_button("Probar click")) fw_sound_play(click);
        fw_ui_end();
        fw_audio_set_master_volume(general);
        fw_audio_set_group_volume(FW_AUDIO_SFX, efectos);
        fw_audio_set_group_volume(FW_AUDIO_MUSIC, musica);
        fw_audio_set_group_volume(FW_AUDIO_UI, interfaz);
        if (movil != oyente_movil) {
            oyente_movil = movil;
            fw_sound_play(click);
            if (movil) fw_audio_listener_auto();          /* sigue a la camara */
            else fw_audio_set_listener(ANCHO / 2, 90);    /* fijo en el centro del mundo */
        }
        if (fw_was_key_pressed(FW_KEY_ESCAPE)) fw_quit();
    }

    fw_shutdown();
    return 0;
}
