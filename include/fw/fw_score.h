/*
 * fw_score.h - Musica adaptativa: capas que suben y bajan con el juego, y
 * cambios que caen justo en el compas.
 *
 * Una pieza en capas (bajo, percusion, cuerdas, coro...) que suenan siempre
 * juntas; el juego decide cuales se oyen. Con la "intensidad" alcanza con
 * un numero de 0 a 1 (por ejemplo, cuantos enemigos te vieron):
 *
 *   fw_score_add_layer("bajo", "musica/bajo.ogg");          // o fw_score_add_sound
 *   fw_score_add_layer("tambores", "musica/tambores.ogg");
 *   fw_score_add_layer("coro", "musica/coro.ogg");
 *   fw_score_layer_range("bajo", -1, 0);                    // siempre
 *   fw_score_layer_range("tambores", 0.2f, 0.5f);           // entra de 0.2 a 0.5
 *   fw_score_layer_range("coro", 0.6f, 1);
 *   fw_score_set_tempo(100, 4);                             // 100 pulsos, compas de 4
 *   fw_score_play(2);                                       // todas juntas, en 2 s
 *   ...
 *   fw_score_set_intensity(peligro, 1.5f);                  // las capas se acomodan en 1.5 s
 *   if (jefe_aparece) fw_score_stinger(golpe_de_orquesta);  // suena en el proximo compas
 *   if (fw_score_on_beat()) latir_antorchas();              // el juego sigue el ritmo
 *
 * Las capas tienen que durar lo mismo (y mejor, compases enteros). Arrancan
 * en el mismo instante y no se desfasan. Con el tempo, fw_score_on_beat y
 * fw_score_on_bar dicen el frame en que empieza un pulso o un compas, y
 * fw_score_set_layer_on_bar deja un cambio para el proximo compas. Al
 * grabar o repetir una partida el pulso sale del reloj del juego (no del
 * audio), asi la repeticion da exactamente lo mismo. El volumen sigue el
 * grupo FW_AUDIO_MUSIC.
 */
#ifndef FW_SCORE_H
#define FW_SCORE_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API int32_t FW_CALL fw_score_add_layer(const char *name, const char *path);   /* indice; -1 error */
FW_API int32_t FW_CALL fw_score_add_sound(const char *name, FwSound sound);      /* sonido hecho */
FW_API void    FW_CALL fw_score_clear(void);
FW_API int32_t FW_CALL fw_score_layer_count(void);
FW_API void    FW_CALL fw_score_play(float fade_in_seconds);
FW_API void    FW_CALL fw_score_stop(float fade_out_seconds);
FW_API void    FW_CALL fw_score_pause(FwBool paused);
FW_API FwBool  FW_CALL fw_score_playing(void);

FW_API void    FW_CALL fw_score_set_layer(const char *name, float volume, float seconds);
FW_API void    FW_CALL fw_score_set_layer_on_bar(const char *name, float volume, float seconds);
FW_API float   FW_CALL fw_score_layer(const char *name);                  /* volumen de ahora */
FW_API void    FW_CALL fw_score_layer_range(const char *name, float from, float to);  /* to <= from: siempre */
FW_API void    FW_CALL fw_score_set_intensity(float intensity, float seconds);
FW_API float   FW_CALL fw_score_intensity(void);

FW_API void    FW_CALL fw_score_set_tempo(float bpm, int32_t beats_per_bar);
FW_API double  FW_CALL fw_score_position(void);       /* segundos */
FW_API FwBool  FW_CALL fw_score_on_beat(void);        /* en este frame empezo un pulso */
FW_API FwBool  FW_CALL fw_score_on_bar(void);         /* ...y un compas */
FW_API int32_t FW_CALL fw_score_beat_in_bar(void);    /* 0 .. pulsos-1 */
FW_API int64_t FW_CALL fw_score_beats(void);          /* pulsos desde que arranco */
FW_API void    FW_CALL fw_score_stinger(FwSound sound);   /* suena al empezar el proximo compas */

FW_EXTERN_C_END
#endif /* FW_SCORE_H */
