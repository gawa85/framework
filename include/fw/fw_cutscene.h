/*
 * fw_cutscene.h - Escenas de cine escritas en texto.
 *
 * Una cinematica es una lista de pasos, uno por linea. Cada paso espera a
 * que termine el anterior; con & adelante arranca junto con el anterior (y
 * el siguiente espera a que terminen los dos).
 *
 *   bars on 0.5                    # franjas negras de cine
 *   camera 400 120 1.5 2           # la camara va a (400, 120) con zoom 1.5 en 2 s
 *   text "El rey despierta..."     # subtitulo (dura segun lo largo)
 *   & shake 4 1.2                  # a la vez: tiembla
 *   event rugido                   # el juego lo recibe con fw_cutscene_event
 *   wait_signal puerta             # espera a fw_cutscene_signal(c, "puerta")
 *   text "@historia.p0" 4          # con @: un texto traducido (fw_tr)
 *   flash 255 255 255 180 0.3
 *   fade_out 1                     # a negro (fade_out 1 80 0 0: a rojo oscuro)
 *   wait 0.5
 *   fade_in 1
 *   bars off 0.5
 *
 * Pasos: camera X Y [ZOOM] [SEGUNDOS]   wait SEGUNDOS   text "..." [SEGUNDOS]
 *        shake FUERZA SEGUNDOS   flash R G B A SEGUNDOS   fade_out/fade_in SEGUNDOS [R G B]
 *        bars on|off [SEGUNDOS]   event NOMBRE [lo que sea]   wait_signal NOMBRE
 *        wait_input (Espacio, Enter o click)
 *
 * El motor la avanza solo (en tiempo real: sigue aunque el juego este en
 * pausa con fw_set_time_scale(0)). El juego, cada frame:
 *
 *   if (!fw_cutscene_camera(intro))         // mientras la escena maneja la camara
 *       fw_camera_follow(heroe_x, heroe_y, 6);
 *   ...dibujar el mundo...
 *   fw_camera_reset();
 *   fw_cutscene_draw(intro);                 // franjas, subtitulo y fundido
 *   const char *e;
 *   while (*(e = fw_cutscene_event(intro))) ...   // "rugido"
 *
 * fw_cutscene_skip la termina ya: los eventos que faltaban igual llegan
 * (el juego queda como si se hubiera visto entera) y la camara queda donde
 * terminaba.
 */
#ifndef FW_CUTSCENE_H
#define FW_CUTSCENE_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwCutscene  FW_CALL fw_cutscene_create(const char *script);   /* 0 si esta mal (fw_last_error: la linea) */
FW_API FwCutscene  FW_CALL fw_cutscene_load(const char *path);
FW_API void        FW_CALL fw_cutscene_free(FwCutscene cutscene);

FW_API void        FW_CALL fw_cutscene_play(FwCutscene cutscene);    /* desde el principio */
FW_API void        FW_CALL fw_cutscene_stop(FwCutscene cutscene);    /* se corta (sin eventos) */
FW_API void        FW_CALL fw_cutscene_skip(FwCutscene cutscene);    /* al final (con eventos) */
FW_API FwBool      FW_CALL fw_cutscene_playing(FwCutscene cutscene);
FW_API FwBool      FW_CALL fw_cutscene_finished(FwCutscene cutscene);  /* termino (o se salteo) */
FW_API int32_t     FW_CALL fw_cutscene_step(FwCutscene cutscene);    /* paso actual, desde 0 */
FW_API int32_t     FW_CALL fw_cutscene_step_count(FwCutscene cutscene);
FW_API float       FW_CALL fw_cutscene_time(FwCutscene cutscene);    /* segundos desde play */

FW_API void        FW_CALL fw_cutscene_signal(FwCutscene cutscene, const char *name);
FW_API const char *FW_CALL fw_cutscene_event(FwCutscene cutscene);   /* el proximo; "" si no hay */

FW_API FwBool      FW_CALL fw_cutscene_camera(FwCutscene cutscene);  /* true: puso la camara */
FW_API void        FW_CALL fw_cutscene_set_font(FwCutscene cutscene, FwFont font);
FW_API void        FW_CALL fw_cutscene_draw(FwCutscene cutscene);    /* en coordenadas de pantalla */
FW_API const char *FW_CALL fw_cutscene_text(FwCutscene cutscene);    /* el subtitulo de ahora ("") */

FW_EXTERN_C_END
#endif /* FW_CUTSCENE_H */
