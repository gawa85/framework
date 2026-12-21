/*
 * fw_scene.h - Escenas (pantallas): menu -> juego -> game over, con fundido.
 *
 * Sin callbacks: cada escena es un numero y el bucle pregunta cual toca.
 *
 *   enum { MENU, JUEGO, FIN };                  // MENU = 0 es la inicial
 *   while (fw_frame()) {
 *       switch (fw_scene_current()) {
 *       case MENU:
 *           if (fw_scene_entered()) { ...preparar el menu... }   // 1er frame
 *           if (fw_was_key_pressed(FW_KEY_RETURN)) fw_scene_go(JUEGO);
 *           break;
 *       case JUEGO: ...
 *       }
 *   }
 *
 * fw_scene_go cambia con un fundido (por defecto 0.4 s a negro): la escena
 * vieja se oscurece, se cambia a la mitad y la nueva aparece. El fundido lo
 * dibuja fw encima de todo. Mientras dura, fw_scene_changing() es verdadero
 * (para ignorar teclas).
 *
 * Pausa y ventanas encima: fw_scene_push(PAUSA) apila una escena sin perder
 * la de abajo; fw_scene_pop() vuelve (sin fundido y sin "entered").
 * fw_scene_below() dice cual quedo abajo, para dibujarla congelada.
 */
#ifndef FW_SCENE_H
#define FW_SCENE_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void    FW_CALL fw_scene_go(int32_t scene);       /* cambiar (con fundido)             */
FW_API int32_t FW_CALL fw_scene_current(void);
FW_API int32_t FW_CALL fw_scene_previous(void);          /* -1 si no hubo                      */
FW_API FwBool  FW_CALL fw_scene_entered(void);           /* verdadero solo el 1er frame        */
FW_API float   FW_CALL fw_scene_time(void);              /* segundos desde que se entro        */
FW_API FwBool  FW_CALL fw_scene_changing(void);          /* hay un fundido en curso            */
FW_API void    FW_CALL fw_scene_set_fade(float seconds, FwColor color);  /* 0 = cambio en seco */

FW_API void    FW_CALL fw_scene_push(int32_t scene);     /* encima, recordando la de abajo     */
FW_API void    FW_CALL fw_scene_pop(void);
FW_API int32_t FW_CALL fw_scene_below(void);             /* -1 si no hay nada apilado          */

FW_EXTERN_C_END
#endif /* FW_SCENE_H */
