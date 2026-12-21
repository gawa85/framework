/*
 * fw_text.h - Texto: fuente de depuracion incorporada + fuentes TTF.
 */
#ifndef FW_TEXT_H
#define FW_TEXT_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Fuente incorporada 8x8, sin archivos: ideal para prototipos y debug.
 * Se dibuja en coordenadas de pantalla (la camara no la afecta). */
FW_API void FW_CALL fw_draw_debug_text(const char *text, float x, float y, FwColor color);

/* Fuentes TTF/OTF --------------------------------------------------------- *
 * Coordenadas de pantalla (sin camara): pensado para menus y HUD.
 * Atajo: font = FW_NONE usa la fuente incorporada 8x8.                    */
FW_API FwFont  FW_CALL fw_font_load(const char *path, float size_px);
FW_API void    FW_CALL fw_font_free(FwFont font);
FW_API void    FW_CALL fw_draw_text(FwFont font, const char *text, float x, float y, FwColor color);
FW_API int32_t FW_CALL fw_text_width(FwFont font, const char *text);
FW_API int32_t FW_CALL fw_text_height(FwFont font);

/* Alineacion para fw_draw_text_aligned */
#define FW_ALIGN_LEFT   0
#define FW_ALIGN_CENTER 1
#define FW_ALIGN_RIGHT  2
FW_API void FW_CALL fw_draw_text_aligned(FwFont font, const char *text, float x, float y,
                                         int32_t align, FwColor color);

/* Texto en varios renglones ----------------------------------------------- *
 * Corta por palabras para no pasarse de max_width (y en cada '\n'); una
 * palabra mas larga que el renglon se corta por letras. align alinea cada
 * renglon dentro de [x, x + max_width]. Devuelve el alto que ocupo.
 * max_width <= 0: solo corta en los '\n'.                                  */
FW_API int32_t FW_CALL fw_draw_text_wrapped(FwFont font, const char *text, float x, float y,
                                            float max_width, int32_t align, FwColor color);
FW_API int32_t FW_CALL fw_text_wrap_height(FwFont font, const char *text, float max_width);
FW_API int32_t FW_CALL fw_text_line_height(FwFont font);     /* alto de renglon (con interlineado) */

FW_EXTERN_C_END
#endif /* FW_TEXT_H */
