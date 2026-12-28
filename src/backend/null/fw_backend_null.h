/*
 * fw_backend_null.h - INTERNO. Backend sin ventana ni sonido.
 * Cumple los mismos contratos que SDL3 (Liskov): sirve para tests y CI.
 * Expone ganchos para que los tests inyecten eventos y cuenten llamadas.
 */
#ifndef FW_BACKEND_NULL_H
#define FW_BACKEND_NULL_H

#include "backend/fw_backend.h"
#include <stdbool.h>

typedef struct FwNullStats {
    int32_t frames_begun, frames_presented, clears, draw_calls;
    FwColor last_clear;
    int32_t width, height;
    int32_t tex_log[64], tex_log_n;     /* ancho de cada textura dibujada, en orden */
    /* audio de mentira (solo si se pidio con fw_backend_null_set_audio) */
    int32_t sound_plays;
    float   last_volume, last_pan, last_pitch, master;
    bool    voice_on[16];
    float   voice_volume[16], voice_pan[16];
    bool    music_on[2], music_paused[2];
    float   music_volume[2];
    int32_t layers;                    /* capas sonando (fw_score) */
    bool    layers_paused;
    float   layer_volume[6];
    /* voz de mentira (fw_speech) */
    int32_t speech_count, speech_rate, speech_volume, speech_voice;
    bool    speech_interrupted;
    char    speech_last[256];
    const void *music_track[2];
    int32_t target_switches, last_tex_blend;
    float   last_src[4], last_dst[4];   /* ultimo dibujo de textura: recorte y destino */
    int32_t last_flip;
    FwColor last_tint;                  /* tinte del ultimo dibujo de textura */
    int32_t pcm_sounds, last_pcm_frames; /* sonidos hechos en memoria */
    FwAudioFilter filter;               /* filtro de efectos puesto por el nucleo */
    void   *filter_data;
    FwAudioFilter master_filter;        /* filtro sobre todo (fw_audio_stun) */
    void   *master_data;
    FwAudioFilter voice_filter[16];     /* filtro de cada voz */
    void   *voice_data[16];
    float   speed;                      /* velocidad de todo el audio */
    void   *voice_sound[16];            /* que sonido suena en cada voz */
    /* shaders de mentira: aceptan cualquier codigo */
    int32_t shaders_live, shader_switches;
    const void *shader;                 /* el que esta puesto (NULL = el normal) */
    float   shader_params[16];
    int32_t last_shader_format;
    /* plataforma de mentira: logros y contadores avisados */
    char    last_achievement[48];
    int32_t achievements, stat_stores;
    double  last_stat;
    /* fw_texture_update (videos) y sonidos con canales */
    int32_t  texture_updates;
    uint32_t last_update_pixel;
    int32_t  last_pcm_channels;
    /* texto bidireccional: tramos dibujados en el cuadro ("R:texto|L:texto|") y respaldos */
    char     text_runs[512];
    int32_t  fallbacks;
    const void *last_target;            /* destino puesto por ultima vez (NULL = pantalla) */
} FwNullStats;

/* Que los proximos backends null tengan un audio de mentira que anota todo
 * (para probar la logica de audio del nucleo sin parlantes). */
void               fw_backend_null_set_audio(FwBool enabled);
void               fw_backend_null_set_pad_type(int32_t type);   /* familia de los mandos (fw_prompt) */
/* Termina la musica de un canal como si se hubiera acabado el archivo. */
void               fw_backend_null_end_music(FwBackend *backend, int32_t channel);

/* Encola un evento que saldra en el proximo poll_event. */
FwBool             fw_backend_null_push_event(FwBackend *backend, const FwEvent *ev);
const FwNullStats *fw_backend_null_stats(const FwBackend *backend);

#endif /* FW_BACKEND_NULL_H */
