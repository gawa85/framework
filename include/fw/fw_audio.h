/*
 * fw_audio.h - Efectos (sonidos cortos, en memoria) y musica (streaming).
 *
 * Grupos de volumen: cada sonido pertenece a un grupo (efectos por defecto) y
 * el menu de opciones regula grupos enteros, aunque ya esten sonando:
 *   fw_sound_set_group(click, FW_AUDIO_UI);
 *   fw_audio_set_group_volume(FW_AUDIO_SFX, 0.5f);
 *
 * Variacion: para que un sonido repetido no canse (pasos, disparos):
 *   fw_sound_set_variation(paso, 0.08f, 0.15f);   // +-8% tono, +-15% volumen
 *   fw_sound_set_max_voices(paso, 3);             // nunca mas de 3 a la vez
 *
 * Sonido en el espacio: suena mas fuerte cerca y del lado en que esta. El
 * oyente sigue a la camara (o fw_audio_set_listener) y se actualiza solo:
 *   FwVoice v = fw_sound_play_at(explosion, x, y);
 *   fw_voice_set_position(v, x, y);               // si la fuente se mueve
 *
 * Musica: una a la vez, con fundidos o cruzando una con otra:
 *   fw_music_crossfade(musica_jefe, FW_TRUE, 2.0f);
 */
#ifndef FW_AUDIO_H
#define FW_AUDIO_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_AUDIO_SFX    0   /* efectos (por defecto)  */
#define FW_AUDIO_MUSIC  1   /* musica                 */
#define FW_AUDIO_UI     2   /* sonidos de la interfaz */
#define FW_AUDIO_VOICE  3   /* dialogos               */
#define FW_AUDIO_GROUPS 8   /* 4..7 libres para el juego */

/* Volumen general y por grupo ---------------------------------------------- */
FW_API void  FW_CALL fw_audio_set_master_volume(float volume);  /* 0..1 */
FW_API float FW_CALL fw_audio_master_volume(void);
FW_API void  FW_CALL fw_audio_set_group_volume(int32_t group, float volume);
FW_API float FW_CALL fw_audio_group_volume(int32_t group);

/* Oyente (para fw_sound_play_at) -------------------------------------------- */
FW_API void FW_CALL fw_audio_set_listener(float x, float y);   /* deja de seguir a la camara */
FW_API void FW_CALL fw_audio_listener_auto(void);              /* vuelve a seguir a la camara */
FW_API void FW_CALL fw_audio_set_hearing_range(float pixels);  /* mas lejos no se oye (400) */

/* Efectos ------------------------------------------------------------------- */
FW_API FwSound FW_CALL fw_sound_load(const char *path);          /* wav, ogg, mp3 */
FW_API void    FW_CALL fw_sound_free(FwSound sound);
FW_API void    FW_CALL fw_sound_set_group(FwSound sound, int32_t group);
FW_API void    FW_CALL fw_sound_set_variation(FwSound sound, float pitch_range, float volume_range);
FW_API void    FW_CALL fw_sound_set_max_voices(FwSound sound, int32_t count);   /* 0 = sin limite */
FW_API FwVoice FW_CALL fw_sound_play(FwSound sound);             /* volumen 1, centro */
FW_API FwVoice FW_CALL fw_sound_play_ex(FwSound sound, float volume, float pan,
                                        float pitch, FwBool loop); /* pan -1..1 */
FW_API FwVoice FW_CALL fw_sound_play_at(FwSound sound, float x, float y);

/* Control de una instancia sonando ------------------------------------------ */
FW_API void   FW_CALL fw_voice_stop(FwVoice voice);
FW_API void   FW_CALL fw_voice_set_volume(FwVoice voice, float volume);
FW_API void   FW_CALL fw_voice_set_position(FwVoice voice, float x, float y);
FW_API FwBool FW_CALL fw_voice_is_playing(FwVoice voice);
FW_API void   FW_CALL fw_sound_stop_all(void);

/* Musica (una a la vez) ----------------------------------------------------- */
FW_API FwMusic FW_CALL fw_music_load(const char *path);
FW_API void    FW_CALL fw_music_free(FwMusic music);
FW_API void    FW_CALL fw_music_play(FwMusic music, FwBool loop, float fade_in_seconds);
FW_API void    FW_CALL fw_music_crossfade(FwMusic music, FwBool loop, float seconds);
FW_API void    FW_CALL fw_music_stop(float fade_out_seconds);
FW_API void    FW_CALL fw_music_pause(void);
FW_API void    FW_CALL fw_music_resume(void);
FW_API void    FW_CALL fw_music_set_volume(float volume);       /* = grupo FW_AUDIO_MUSIC */
FW_API FwBool  FW_CALL fw_music_is_playing(void);
FW_API FwMusic FW_CALL fw_music_current(void);                 /* 0 si no hay */

FW_EXTERN_C_END
#endif /* FW_AUDIO_H */
