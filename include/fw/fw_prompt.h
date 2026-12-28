/*
 * fw_prompt.h - Iconos de botones: "Apreta [A] para saltar" con el boton que
 * corresponde al mando que se esta usando.
 *
 * El motor se fija con que se jugo por ultima vez (teclado y mouse, o un
 * mando) y de que familia es el mando (Xbox, PlayStation, Nintendo). Los
 * carteles muestran la tecla o el boton asignado a cada accion (fw_action)
 * y cambian solos al agarrar el mando o volver al teclado:
 *
 *   fw_action_bind_key("saltar", FW_KEY_SPACE);
 *   fw_action_bind_pad("saltar", FW_PAD_A);
 *   ...
 *   fw_prompt_text("{saltar} Saltar   {atacar} Atacar", 8, 160, FW_WHITE);
 *   fw_prompt_draw("saltar", x, y, 12);      // solo el icono; devuelve el ancho
 *   if (fw_input_device_changed()) ...      // por si el juego quiere avisar
 *
 * Los iconos se dibujan con figuras (no hacen falta imagenes): teclas con
 * su nombre, el mouse con el boton marcado, y en los mandos los colores y
 * simbolos de cada familia (A verde en Xbox, cruz celeste en PlayStation,
 * B abajo en Nintendo). Los botones del mando van por posicion: FW_PAD_A es
 * el de abajo en todos. fw_prompt_set_pad_style fuerza una familia y
 * fw_prompt_set_device fuerza teclado o mando (opciones del juego).
 */
#ifndef FW_PROMPT_H
#define FW_PROMPT_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_DEVICE_AUTO        -1
#define FW_DEVICE_KEYBOARD    0
#define FW_DEVICE_PAD         1

#define FW_PAD_STYLE_AUTO        -1
#define FW_PAD_STYLE_GENERIC     0
#define FW_PAD_STYLE_XBOX        1
#define FW_PAD_STYLE_PLAYSTATION 2
#define FW_PAD_STYLE_NINTENDO    3

FW_API int32_t FW_CALL fw_input_device(void);           /* FW_DEVICE_KEYBOARD o FW_DEVICE_PAD */
FW_API FwBool  FW_CALL fw_input_device_changed(void);   /* cambio en este frame */
FW_API int32_t FW_CALL fw_input_last_pad(void);         /* el ultimo mando que se toco */
FW_API int32_t FW_CALL fw_pad_style(int32_t pad);       /* FW_PAD_STYLE_* segun el mando */

FW_API void    FW_CALL fw_prompt_set_device(int32_t device);   /* FW_DEVICE_AUTO */
FW_API void    FW_CALL fw_prompt_set_pad_style(int32_t style); /* FW_PAD_STYLE_AUTO */
FW_API int32_t FW_CALL fw_prompt_device(void);                 /* el que se muestra */
FW_API int32_t FW_CALL fw_prompt_pad_style(void);
FW_API void    FW_CALL fw_prompt_set_font(FwFont font);        /* letras de los iconos y textos */

FW_API const char *FW_CALL fw_prompt_label(const char *action);   /* "Espacio", "A", "Cruz" */
FW_API float FW_CALL fw_prompt_draw(const char *action, float x, float y, float size);
FW_API float FW_CALL fw_prompt_draw_key(int32_t key, float x, float y, float size);
FW_API float FW_CALL fw_prompt_draw_pad_button(int32_t button, float x, float y, float size);
FW_API float FW_CALL fw_prompt_text(const char *text, float x, float y, FwColor color);  /* "{accion}" */
FW_API float FW_CALL fw_prompt_text_width(const char *text);

FW_EXTERN_C_END
#endif /* FW_PROMPT_H */
