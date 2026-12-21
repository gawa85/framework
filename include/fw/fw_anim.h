/*
 * fw_anim.h - Animaciones con nombre sobre una hoja de sprites (cuadros iguales).
 *
 *   FwAnimator heroe = fw_anim_create(hoja, 16, 24);         // cuadros de 16x24
 *   fw_anim_add(heroe, "quieto",   0, 1, 1, FW_TRUE);
 *   fw_anim_add(heroe, "caminar",  0, 4, 10, FW_TRUE);         // cuadros 0..3 a 10 fps
 *   fw_anim_add_frames(heroe, "saludo", "4,5,4,5,0", 8, FW_FALSE);  // secuencia libre
 *   ...
 *   fw_anim_play(heroe, moviendose ? "caminar" : "quieto");  // no reinicia si ya esta
 *   fw_anim_draw(heroe, x, y, flip);
 *
 * El animador solo sabe QUE cuadro toca (fw_anim_frame); dibujarlo es aparte:
 *   fw_iso_draw_frame(hoja, 16, 24, fw_anim_frame(heroe), col, fila, 0, flip);
 * fw lo avanza solo cada frame (respeta fw_set_time_scale).
 */
#ifndef FW_ANIM_H
#define FW_ANIM_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwAnimator FW_CALL fw_anim_create(FwTexture sheet, int32_t frame_w, int32_t frame_h);
FW_API void       FW_CALL fw_anim_free(FwAnimator anim);

FW_API void FW_CALL fw_anim_add(FwAnimator anim, const char *name, int32_t first_frame, int32_t frame_count,
                                float fps, FwBool loop);
FW_API void FW_CALL fw_anim_add_frames(FwAnimator anim, const char *name, const char *frames, float fps, FwBool loop);

FW_API void        FW_CALL fw_anim_play(FwAnimator anim, const char *name);   /* si ya esta, sigue */
FW_API void        FW_CALL fw_anim_restart(FwAnimator anim);
FW_API void        FW_CALL fw_anim_set_speed(FwAnimator anim, float multiplier);
FW_API const char *FW_CALL fw_anim_current(FwAnimator anim);
FW_API FwBool      FW_CALL fw_anim_finished(FwAnimator anim);   /* animacion sin loop que termino */
FW_API int32_t     FW_CALL fw_anim_frame(FwAnimator anim);      /* cuadro de la hoja que toca */

FW_API void FW_CALL fw_anim_draw(FwAnimator anim, float x, float y, int32_t flip);

FW_EXTERN_C_END
#endif /* FW_ANIM_H */
