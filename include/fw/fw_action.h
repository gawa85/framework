/*
 * fw_action.h - Acciones: el juego pregunta por "saltar", no por teclas.
 *
 *   fw_action_bind_key("saltar", FW_KEY_SPACE);
 *   fw_action_bind_key("saltar", FW_KEY_UP);
 *   fw_action_bind_pad("saltar", FW_PAD_A);                 // cualquier joystick
 *   fw_action_bind_key("derecha", FW_KEY_RIGHT);
 *   fw_action_bind_axis("derecha", FW_AXIS_LEFT_X, +1);     // stick a la derecha
 *   ...
 *   if (fw_action_pressed("saltar")) ...
 *   float mover = fw_action_axis("izquierda", "derecha");   // -1..1
 *
 * Cambiar controles (menu de opciones): fw_action_clear("saltar") y volver a
 * asignar con la tecla que devuelva fw_last_key_pressed().
 * Los estados se calculan una vez por frame, despues de leer los eventos.
 */
#ifndef FW_ACTION_H
#define FW_ACTION_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void   FW_CALL fw_action_bind_key(const char *action, int32_t key);
FW_API void   FW_CALL fw_action_bind_mouse(const char *action, int32_t button);
FW_API void   FW_CALL fw_action_bind_pad(const char *action, int32_t button);        /* cualquier joystick */
FW_API void   FW_CALL fw_action_bind_axis(const char *action, int32_t axis, float direction);  /* +1 o -1 */
FW_API void   FW_CALL fw_action_clear(const char *action);                           /* sin asignaciones */
FW_API int32_t FW_CALL fw_action_binding_count(const char *action);

FW_API FwBool FW_CALL fw_action_down(const char *action);       /* apretada ahora          */
FW_API FwBool FW_CALL fw_action_pressed(const char *action);    /* recien apretada         */
FW_API FwBool FW_CALL fw_action_released(const char *action);   /* recien soltada          */
FW_API float  FW_CALL fw_action_value(const char *action);      /* 0..1 (analogica con stick) */
FW_API float  FW_CALL fw_action_axis(const char *negative, const char *positive);   /* -1..1 */

FW_EXTERN_C_END
#endif /* FW_ACTION_H */
