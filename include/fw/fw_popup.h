/*
 * fw_popup.h - Textos que saltan: numeros de dano, "+10 oro", "Critico!".
 *
 *   fw_popup_add(enemigo_x, enemigo_y - 20, "-37", FW_RED);   // en el mundo
 *   ...
 *   // cada frame, despues de dibujar el mundo y con la camara puesta:
 *   fw_popup_draw();
 *
 * Saltan para un costado al azar, caen con gravedad y se desvanecen. Van
 * con borde oscuro para leerse sobre cualquier fondo. fw los mueve solo.
 */
#ifndef FW_POPUP_H
#define FW_POPUP_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void    FW_CALL fw_popup_add(float x, float y, const char *text, FwColor color);
/* scale > 1: mas grande y con un "golpe" al aparecer (criticos). */
FW_API void    FW_CALL fw_popup_add_ex(float x, float y, const char *text, FwColor color, float scale);
FW_API void    FW_CALL fw_popup_draw(void);
FW_API void    FW_CALL fw_popup_clear(void);
FW_API int32_t FW_CALL fw_popup_count(void);
FW_API void    FW_CALL fw_popup_set_font(FwFont font);           /* FW_NONE = letra de depuracion */
/* duracion (s), velocidad de subida (px/s), desparramo a los lados (px/s) y gravedad (px/s2). */
FW_API void    FW_CALL fw_popup_set_motion(float duration, float rise, float spread, float gravity);

FW_EXTERN_C_END
#endif /* FW_POPUP_H */
