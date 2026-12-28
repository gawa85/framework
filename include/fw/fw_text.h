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

/* Alineacion para fw_draw_text_aligned y fw_draw_text_wrapped. START y END
 * dependen del idioma: START es la izquierda en espanol y la derecha en
 * arabe o hebreo (segun la direccion de la fuente o la primera letra). */
#define FW_ALIGN_LEFT   0
#define FW_ALIGN_CENTER 1
#define FW_ALIGN_RIGHT  2
#define FW_ALIGN_START  3
#define FW_ALIGN_END    4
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

/* Idiomas de derecha a izquierda y letras que faltan ------------------------ *
 * El texto con letras arabes o hebreas se dibuja solo como corresponde: se
 * parte en tramos (las palabras en latin y los numeros siguen de izquierda a
 * derecha dentro de una frase en arabe), los tramos se ordenan como se leen
 * y las letras arabes se unen entre si. La direccion del parrafo sale de la
 * primera letra con direccion (AUTO) o se fuerza por fuente.
 * Un respaldo es otra fuente de donde salen las letras que a esta le faltan
 * (por ejemplo una japonesa para los kanji); se pueden poner varios, en orden. */
#define FW_TEXT_AUTO 0
#define FW_TEXT_LTR  1
#define FW_TEXT_RTL  2
FW_API void    FW_CALL fw_font_set_direction(FwFont font, int32_t direction);
FW_API int32_t FW_CALL fw_font_direction(FwFont font);
FW_API FwBool  FW_CALL fw_font_add_fallback(FwFont font, FwFont fallback);
FW_API void    FW_CALL fw_font_remove_fallback(FwFont font, FwFont fallback);
/* FW_TEXT_LTR o FW_TEXT_RTL segun la primera letra con direccion (LTR si no hay) */
FW_API int32_t FW_CALL fw_text_direction(const char *text);
/* El texto en el orden en que se ve (los tramos RTL al reves, con los
 * parentesis espejados), sin unir letras: para depurar o para dibujarlo con
 * algo que no sepa de direcciones. direction: FW_TEXT_AUTO / LTR / RTL. */
FW_API const char *FW_CALL fw_text_visual(const char *text, int32_t direction);

FW_EXTERN_C_END
#endif /* FW_TEXT_H */
