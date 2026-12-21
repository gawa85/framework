/*
 * fw_debug.h - Panel de depuracion (F1 por defecto).
 *
 * Muestra FPS y una linea de estado de cada parte del motor (cuerpos,
 * particulas, texturas, escena...) y dibuja sobre el mundo lo que cada una
 * aporta (por ejemplo las cajas de colision de los cuerpos).
 *
 *   fw_debug_set_key(FW_KEY_F3);   // otra tecla; 0 = sin tecla
 *   fw_debug_set_enabled(FW_TRUE); // prenderlo desde el codigo
 */
#ifndef FW_DEBUG_H
#define FW_DEBUG_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void   FW_CALL fw_debug_set_enabled(FwBool enabled);
FW_API FwBool FW_CALL fw_debug_is_enabled(void);
FW_API void   FW_CALL fw_debug_set_key(int32_t key);

FW_EXTERN_C_END
#endif /* FW_DEBUG_H */
