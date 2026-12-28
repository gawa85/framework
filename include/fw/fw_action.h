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
 * Con el mouse: botones (FW_MOUSE_LEFT... FW_MOUSE_X1/X2), la rueda y click
 * con una tecla apretada (fw_action_bind_mouse_mod("fuerte", FW_MOUSE_LEFT,
 * FW_KEY_LSHIFT)). Tocar o mantener: fw_action_tapped("atacar", 0.25f) es un
 * toque corto (al soltar) y fw_action_held("atacar", 0.4f) avisa una vez
 * cuando se mantuvo lo suficiente (golpe cargado); fw_action_double para el
 * doble click o doble toque.
 *
 * Cambiar controles (menu de opciones): fw_action_listen("saltar") espera la
 * proxima tecla, boton del mouse o del joystick y la pone en lugar de las de
 * esa familia (teclado y mouse por un lado, joystick por otro); Esc cancela.
 * fw_action_binding_name da el nombre para mostrar ("Espacio", "Pad A") y
 * fw_action_get_bindings / fw_action_set_bindings lo pasan a texto para
 * guardarlo ("k44 p0"). fw_options.h ya hace todo eso con un menu listo.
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
FW_API void   FW_CALL fw_action_bind_wheel(const char *action, float direction);     /* +1 arriba, -1 abajo */
FW_API void   FW_CALL fw_action_bind_mouse_mod(const char *action, int32_t button, int32_t modifier_key);
FW_API void   FW_CALL fw_action_clear(const char *action);                           /* sin asignaciones */
FW_API int32_t FW_CALL fw_action_binding_count(const char *action);

FW_API FwBool FW_CALL fw_action_down(const char *action);       /* apretada ahora          */
FW_API FwBool FW_CALL fw_action_pressed(const char *action);    /* recien apretada         */
FW_API FwBool FW_CALL fw_action_released(const char *action);   /* recien soltada          */
FW_API float  FW_CALL fw_action_value(const char *action);      /* 0..1 (analogica con stick) */
FW_API float  FW_CALL fw_action_axis(const char *negative, const char *positive);   /* -1..1 */

/* Tiempos (sirven con cualquier asignacion: tecla, mouse o joystick) */
FW_API float  FW_CALL fw_action_held_time(const char *action);              /* segundos apretada, 0 si no */
FW_API FwBool FW_CALL fw_action_held(const char *action, float seconds);    /* el frame en que llega a seconds */
FW_API FwBool FW_CALL fw_action_tapped(const char *action, float max_seconds);   /* se solto antes de max */
FW_API FwBool FW_CALL fw_action_double(const char *action, float window_seconds); /* 2da vez en la ventana */

/* Cambiar controles */
FW_API int32_t     FW_CALL fw_action_count(void);
FW_API const char *FW_CALL fw_action_name(int32_t index);
FW_API const char *FW_CALL fw_action_binding_name(const char *action, int32_t index);  /* "Espacio" */
FW_API const char *FW_CALL fw_action_get_bindings(const char *action);   /* texto: "k44 p0" */
FW_API FwBool      FW_CALL fw_action_set_bindings(const char *action, const char *text);
FW_API void        FW_CALL fw_action_listen(const char *action);
FW_API const char *FW_CALL fw_action_listening(void);                     /* "" si nada */
FW_API void        FW_CALL fw_action_listen_cancel(void);
FW_API const char *FW_CALL fw_key_name(int32_t key);
FW_API const char *FW_CALL fw_mouse_button_name(int32_t button);
FW_API const char *FW_CALL fw_pad_button_name(int32_t button);

FW_EXTERN_C_END
#endif /* FW_ACTION_H */
