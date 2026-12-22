/*
 * fw_input.h - Teclado, mouse, gamepads y texto.
 * Modelo de consulta (polling): el estado se actualiza en fw_frame().
 *   down     = mantenido en este frame
 *   pressed  = paso a apretado en este frame
 *   released = paso a suelto en este frame
 * Nota Pascal: las funciones usan prefijo fw_is_/fw_was_ para no chocar con
 * constantes como FW_KEY_DOWN (Pascal ignora mayusculas).
 */
#ifndef FW_INPUT_H
#define FW_INPUT_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Teclas: codigos fisicos (posicion en el teclado, valores USB HID). ----- */
#define FW_KEY_UNKNOWN   0
#define FW_KEY_A         4
#define FW_KEY_B         5
#define FW_KEY_C         6
#define FW_KEY_D         7
#define FW_KEY_E         8
#define FW_KEY_F         9
#define FW_KEY_G        10
#define FW_KEY_H        11
#define FW_KEY_I        12
#define FW_KEY_J        13
#define FW_KEY_K        14
#define FW_KEY_L        15
#define FW_KEY_M        16
#define FW_KEY_N        17
#define FW_KEY_O        18
#define FW_KEY_P        19
#define FW_KEY_Q        20
#define FW_KEY_R        21
#define FW_KEY_S        22
#define FW_KEY_T        23
#define FW_KEY_U        24
#define FW_KEY_V        25
#define FW_KEY_W        26
#define FW_KEY_X        27
#define FW_KEY_Y        28
#define FW_KEY_Z        29
#define FW_KEY_1        30
#define FW_KEY_2        31
#define FW_KEY_3        32
#define FW_KEY_4        33
#define FW_KEY_5        34
#define FW_KEY_6        35
#define FW_KEY_7        36
#define FW_KEY_8        37
#define FW_KEY_9        38
#define FW_KEY_0        39
#define FW_KEY_ENTER    40
#define FW_KEY_ESCAPE   41
#define FW_KEY_BACKSPACE 42
#define FW_KEY_TAB      43
#define FW_KEY_SPACE    44
#define FW_KEY_MINUS    45
#define FW_KEY_EQUALS   46
#define FW_KEY_LEFTBRACKET  47
#define FW_KEY_RIGHTBRACKET 48
#define FW_KEY_BACKSLASH 49
#define FW_KEY_SEMICOLON 51
#define FW_KEY_APOSTROPHE 52
#define FW_KEY_GRAVE    53
#define FW_KEY_COMMA    54
#define FW_KEY_PERIOD   55
#define FW_KEY_SLASH    56
#define FW_KEY_CAPSLOCK 57
#define FW_KEY_F1       58
#define FW_KEY_F2       59
#define FW_KEY_F3       60
#define FW_KEY_F4       61
#define FW_KEY_F5       62
#define FW_KEY_F6       63
#define FW_KEY_F7       64
#define FW_KEY_F8       65
#define FW_KEY_F9       66
#define FW_KEY_F10      67
#define FW_KEY_F11      68
#define FW_KEY_F12      69
#define FW_KEY_INSERT   73
#define FW_KEY_HOME     74
#define FW_KEY_PAGEUP   75
#define FW_KEY_DELETE   76
#define FW_KEY_END      77
#define FW_KEY_PAGEDOWN 78
#define FW_KEY_RIGHT    79
#define FW_KEY_LEFT     80
#define FW_KEY_DOWN     81
#define FW_KEY_UP       82
#define FW_KEY_KP_DIVIDE   84
#define FW_KEY_KP_MULTIPLY 85
#define FW_KEY_KP_MINUS    86
#define FW_KEY_KP_PLUS     87
#define FW_KEY_KP_ENTER    88
#define FW_KEY_KP_1     89
#define FW_KEY_KP_2     90
#define FW_KEY_KP_3     91
#define FW_KEY_KP_4     92
#define FW_KEY_KP_5     93
#define FW_KEY_KP_6     94
#define FW_KEY_KP_7     95
#define FW_KEY_KP_8     96
#define FW_KEY_KP_9     97
#define FW_KEY_KP_0     98
#define FW_KEY_LCTRL   224
#define FW_KEY_LSHIFT  225
#define FW_KEY_LALT    226
#define FW_KEY_RCTRL   228
#define FW_KEY_RSHIFT  229
#define FW_KEY_RALT    230
#define FW_KEY_COUNT   512

/* Teclado ---------------------------------------------------------------- */
FW_API FwBool  FW_CALL fw_is_key_down(int32_t key);
FW_API FwBool  FW_CALL fw_was_key_pressed(int32_t key);
FW_API FwBool  FW_CALL fw_was_key_released(int32_t key);
FW_API int32_t FW_CALL fw_last_key_pressed(void);      /* FW_KEY_UNKNOWN si ninguna */

/* Ejes virtuales -1..1: flechas/WASD (prioridad), si no d-pad o stick
 * izquierdo de cualquier gamepad. Simplifica el 90% del movimiento:
 *     x += fw_axis_x() * velocidad * fw_delta();
 * Ojo: en diagonal ambos ejes valen 1 (normalizar si importa).          */
FW_API float   FW_CALL fw_axis_x(void);
FW_API float   FW_CALL fw_axis_y(void);

/* Texto (UTF-8 tipeado en este frame, para cajas de texto) -------------- */
FW_API void        FW_CALL fw_text_input_start(void);
FW_API void        FW_CALL fw_text_input_stop(void);
FW_API const char *FW_CALL fw_text_input_get(void);    /* "" si nada */

/* Mouse ------------------------------------------------------------------ */
#define FW_MOUSE_LEFT   1
#define FW_MOUSE_MIDDLE 2
#define FW_MOUSE_RIGHT  3
#define FW_MOUSE_X1     4   /* botones del costado: atras */
#define FW_MOUSE_X2     5   /* adelante */

FW_API float  FW_CALL fw_mouse_x(void);          /* en coordenadas logicas */
FW_API float  FW_CALL fw_mouse_y(void);
FW_API float  FW_CALL fw_mouse_dx(void);         /* movimiento del frame   */
FW_API float  FW_CALL fw_mouse_dy(void);
FW_API float  FW_CALL fw_mouse_wheel(void);      /* + arriba, - abajo      */
FW_API FwBool FW_CALL fw_is_mouse_down(int32_t button);
FW_API FwBool FW_CALL fw_was_mouse_pressed(int32_t button);
FW_API FwBool FW_CALL fw_was_mouse_released(int32_t button);

/* Gamepads (indice 0..3, layout estandar tipo Xbox) ---------------------- */
#define FW_PAD_A          0
#define FW_PAD_B          1
#define FW_PAD_X          2
#define FW_PAD_Y          3
#define FW_PAD_BACK       4
#define FW_PAD_GUIDE      5
#define FW_PAD_START      6
#define FW_PAD_LSTICK     7
#define FW_PAD_RSTICK     8
#define FW_PAD_LSHOULDER  9
#define FW_PAD_RSHOULDER 10
#define FW_PAD_DPAD_UP   11
#define FW_PAD_DPAD_DOWN 12
#define FW_PAD_DPAD_LEFT 13
#define FW_PAD_DPAD_RIGHT 14

#define FW_AXIS_LEFT_X    0
#define FW_AXIS_LEFT_Y    1
#define FW_AXIS_RIGHT_X   2
#define FW_AXIS_RIGHT_Y   3
#define FW_AXIS_TRIGGER_L 4
#define FW_AXIS_TRIGGER_R 5

FW_API FwBool FW_CALL fw_pad_is_connected(int32_t pad);
FW_API FwBool FW_CALL fw_is_pad_down(int32_t pad, int32_t button);
FW_API FwBool FW_CALL fw_was_pad_pressed(int32_t pad, int32_t button);
FW_API FwBool FW_CALL fw_was_pad_released(int32_t pad, int32_t button);
FW_API float  FW_CALL fw_pad_axis(int32_t pad, int32_t axis);   /* -1..1, con zona muerta */
FW_API void   FW_CALL fw_pad_rumble(int32_t pad, float strength, int32_t duration_ms);

FW_EXTERN_C_END
#endif /* FW_INPUT_H */
