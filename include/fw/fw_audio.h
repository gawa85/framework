/*
 * fw_audio.h - Efectos (sonidos cortos, en memoria) y musica (streaming).
 */
#ifndef FW_AUDIO_H
#define FW_AUDIO_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Volumen general ------------------------------------------------------- */
FW_API void  FW_CALL fw_audio_set_master_volume(float volume);  /* 0..1 */
FW_API float FW_CALL fw_audio_master_volume(void);

/* Efectos ---------------------------------------------------------------- */
FW_API FwSound FW_CALL fw_sound_load(const char *path);          /* wav, ogg, mp3 */
FW_API void    FW_CALL fw_sound_free(FwSound sound);
FW_API FwVoice FW_CALL fw_sound_play(FwSound sound);             /* volumen 1, centro */
FW_API FwVoice FW_CALL fw_sound_play_ex(FwSound sound, float volume, float pan,
                                        float pitch, FwBool loop); /* pan -1..1 */

/* Control de una instancia sonando --------------------------------------- */
FW_API void   FW_CALL fw_voice_stop(FwVoice voice);
FW_API void   FW_CALL fw_voice_set_volume(FwVoice voice, float volume);
FW_API FwBool FW_CALL fw_voice_is_playing(FwVoice voice);
FW_API void   FW_CALL fw_sound_stop_all(void);

/* Musica (una a la vez) -------------------------------------------------- */
FW_API FwMusic FW_CALL fw_music_load(const char *path);
FW_API void    FW_CALL fw_music_free(FwMusic music);
FW_API void    FW_CALL fw_music_play(FwMusic music, FwBool loop, float fade_in_seconds);
FW_API void    FW_CALL fw_music_stop(float fade_out_seconds);
FW_API void    FW_CALL fw_music_pause(void);
FW_API void    FW_CALL fw_music_resume(void);
FW_API void    FW_CALL fw_music_set_volume(float volume);
FW_API FwBool  FW_CALL fw_music_is_playing(void);

FW_EXTERN_C_END
#endif /* FW_AUDIO_H */
