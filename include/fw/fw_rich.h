/*
 * fw_rich.h - Texto con formato: colores, negrita, iconos y letras que se mueven.
 *
 *   fw_rich_set_icon("oro", objetos, 96, 0, 16, 16);      // una vez
 *   fw_rich_draw(fuente, "Danio [b]+12[/b] [c=rojo]fuego[/c] [i=oro] 30",
 *                x, y, 200, FW_ALIGN_LEFT, FW_WHITE);       // corta renglones a 200 px
 *
 * Etiquetas:
 *   [c=#ff8040] [c=#ff804080] [c=oro]  ... [/c]   color (con nombre: fw_rich_set_color)
 *   [b] ... [/b]                                  negrita
 *   [i=nombre]                                    icono del alto del renglon
 *   [wave] ... [/wave]   [shake] ... [/shake]      letras que ondulan / tiemblan
 *   [[                                            un "[" de verdad
 * Lo que no es una etiqueta conocida se escribe tal cual. Colores con nombre
 * de fabrica: blanco, gris, rojo, verde, azul, amarillo, oro, violeta.
 *
 * Maquina de escribir: fw_rich_draw_partial muestra solo las primeras
 * 'visible' letras (un icono cuenta como una); fw_rich_length dice cuantas hay.
 * Los carteles de fw_tooltip / fw_ui_tooltip tambien entienden las etiquetas.
 * Va de izquierda a derecha (para arabe o hebreo usar fw_draw_text).
 */
#ifndef FW_RICH_H
#define FW_RICH_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void        FW_CALL fw_rich_set_icon(const char *name, FwTexture tex, float src_x, float src_y,
                                            float src_w, float src_h);
FW_API void        FW_CALL fw_rich_set_color(const char *name, FwColor color);

/* Devuelven el alto que ocupo. max_width 0 = sin cortar renglones. */
FW_API int32_t     FW_CALL fw_rich_draw(FwFont font, const char *text, float x, float y,
                                        float max_width, int32_t align, FwColor color);
FW_API int32_t     FW_CALL fw_rich_draw_partial(FwFont font, const char *text, float x, float y,
                                                float max_width, int32_t align, FwColor color,
                                                int32_t visible);
FW_API int32_t     FW_CALL fw_rich_width(FwFont font, const char *text, float max_width);
FW_API int32_t     FW_CALL fw_rich_height(FwFont font, const char *text, float max_width);
FW_API int32_t     FW_CALL fw_rich_length(const char *text);
FW_API const char *FW_CALL fw_rich_plain(const char *text);    /* sin etiquetas */

FW_EXTERN_C_END
#endif /* FW_RICH_H */
