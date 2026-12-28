/* fw_video.h - Videos (cinematicas, intros, fondos animados).
 *
 * Lee MPEG-1 (.mpg, video y audio MP2), el formato clasico de las
 * cinematicas: se decodifica rapido y sin bibliotecas aparte. Cualquier
 * video se pasa con ffmpeg:
 *
 *   ffmpeg -i intro.mp4 -c:v mpeg1video -q:v 4 -c:a mp2 -format mpeg intro.mpg
 *
 *   FwVideo v = fw_video_load("intro.mpg");
 *   fw_video_play(v);
 *   ... cada cuadro:
 *   fw_video_update(v, fw_delta());
 *   fw_video_draw_fit(v, 0, 0, ancho, alto);     // entero, con bandas
 *   if (fw_video_finished(v) || fw_was_key_pressed(FW_KEY_ESCAPE)) ...
 *
 * El video avanza con el dt que se le da (en una repeticion queda igual).
 * El audio se decodifica entero al cargar y suena como un sonido del
 * grupo de musica; pausar o saltar lo vuelve a arrancar desde ahi.
 */
#ifndef FW_VIDEO_H
#define FW_VIDEO_H
#include "fw_types.h"

#ifdef __cplusplus
extern "C" {
#endif

FW_API FwVideo FW_CALL fw_video_load(const char *path);
FW_API void    FW_CALL fw_video_free(FwVideo video);

FW_API void    FW_CALL fw_video_play(FwVideo video);       /* si termino, desde el principio */
FW_API void    FW_CALL fw_video_pause(FwVideo video);
FW_API void    FW_CALL fw_video_stop(FwVideo video);       /* pausa y vuelve al principio */
FW_API void    FW_CALL fw_video_seek(FwVideo video, float seconds);
FW_API void    FW_CALL fw_video_set_loop(FwVideo video, FwBool loop);
FW_API void    FW_CALL fw_video_set_volume(FwVideo video, float volume);   /* 0..1 */
FW_API void    FW_CALL fw_video_update(FwVideo video, float dt);

/* Dibujar: estirado a (w, h) (w <= 0: tamano propio) o entero adentro del
 * rectangulo, centrado y con bandas negras donde sobre.               */
FW_API void      FW_CALL fw_video_draw(FwVideo video, float x, float y, float w, float h);
FW_API void      FW_CALL fw_video_draw_fit(FwVideo video, float x, float y, float w, float h);
FW_API FwTexture FW_CALL fw_video_texture(FwVideo video);  /* el cuadro actual */

FW_API FwBool  FW_CALL fw_video_playing(FwVideo video);
FW_API FwBool  FW_CALL fw_video_finished(FwVideo video);
FW_API float   FW_CALL fw_video_time(FwVideo video);
FW_API float   FW_CALL fw_video_duration(FwVideo video);
FW_API float   FW_CALL fw_video_fps(FwVideo video);
FW_API int32_t FW_CALL fw_video_width(FwVideo video);
FW_API int32_t FW_CALL fw_video_height(FwVideo video);
FW_API int32_t FW_CALL fw_video_frame(FwVideo video);      /* cuadros mostrados desde el principio */
FW_API FwBool  FW_CALL fw_video_has_audio(FwVideo video);

#ifdef __cplusplus
}
#endif
#endif
