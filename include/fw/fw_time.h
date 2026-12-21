/*
 * fw_time.h - Tiempo del bucle de juego.
 */
#ifndef FW_TIME_H
#define FW_TIME_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API float   FW_CALL fw_delta(void);            /* segundos desde el frame anterior (acotado) */
FW_API float   FW_CALL fw_delta_unscaled(void);   /* igual pero sin fw_set_time_scale (menus de pausa) */
FW_API double  FW_CALL fw_time(void);             /* segundos desde fw_init                     */
FW_API int32_t FW_CALL fw_fps(void);              /* FPS medidos                                */
FW_API int64_t FW_CALL fw_frame_count(void);
FW_API void    FW_CALL fw_set_target_fps(int32_t fps);  /* 0 = sin limite (o vsync)        */
FW_API void    FW_CALL fw_set_time_scale(float scale);  /* camara lenta / pausa (0)        */
FW_API void    FW_CALL fw_sleep_ms(int32_t ms);

FW_EXTERN_C_END
#endif /* FW_TIME_H */
