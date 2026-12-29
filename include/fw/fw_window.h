/*
 * fw_window.h - Ventana y resolucion logica.
 * La "resolucion logica" es la gran simplificacion: el juego dibuja siempre
 * en, por ej., 320x180 y fw escala/letterboxea a la ventana real.
 */
#ifndef FW_WINDOW_H
#define FW_WINDOW_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Modos de escalado para la resolucion logica */
#define FW_SCALE_STRETCH    0   /* estira, ignora aspecto                    */
#define FW_SCALE_LETTERBOX  1   /* mantiene aspecto, bandas negras (default) */
#define FW_SCALE_INTEGER    2   /* solo multiplos enteros (pixel art)        */
#define FW_SCALE_OVERSCAN   3   /* mantiene aspecto, recorta bordes          */
#define FW_SCALE_PIXEL      4   /* pixel art de verdad: todo se dibuja en un lienzo
                                   del tamano logico y se agranda entero, sin
                                   suavizar (giros y medios pixeles quedan gruesos) */

FW_API void    FW_CALL fw_window_set_title(const char *title);
FW_API void    FW_CALL fw_window_set_size(int32_t width, int32_t height);
FW_API int32_t FW_CALL fw_window_width(void);
FW_API int32_t FW_CALL fw_window_height(void);
FW_API void    FW_CALL fw_window_set_fullscreen(FwBool on);
FW_API FwBool  FW_CALL fw_window_is_fullscreen(void);
FW_API FwBool  FW_CALL fw_window_has_focus(void);
FW_API FwBool  FW_CALL fw_window_was_resized(void);   /* en este frame     */
FW_API void    FW_CALL fw_window_set_icon(const char *image_path);
/* Lo que se puede usar del monitor de la ventana, sin la barra de tareas (0 si no se sabe) */
FW_API int32_t FW_CALL fw_window_display_width(void);
FW_API int32_t FW_CALL fw_window_display_height(void);

/* Resolucion logica: 0,0 la desactiva (se usa el tamano de la ventana) */
FW_API void    FW_CALL fw_set_logical_size(int32_t width, int32_t height, int32_t scale_mode);
FW_API int32_t FW_CALL fw_screen_width(void);    /* ancho logico de dibujo */
FW_API int32_t FW_CALL fw_screen_height(void);   /* alto logico de dibujo  */

/* Detalle de pixel (solo con FW_SCALE_PIXEL): el lienzo tiene 'pixels' veces mas pixeles
 * por lado (1..4) y todo se sigue midiendo en la resolucion logica. Una figura dibujada
 * desde una imagen al doble, a la mitad de escala, se ve con todo su detalle. */
FW_API void    FW_CALL fw_set_pixel_detail(int32_t pixels);
FW_API int32_t FW_CALL fw_pixel_detail(void);

FW_API void    FW_CALL fw_cursor_show(FwBool visible);

FW_EXTERN_C_END
#endif /* FW_WINDOW_H */
