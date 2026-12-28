/*
 * fw_subtitles.h - Subtitulos y carteles de sonidos.
 *
 * Lo que se dice y lo que suena, escrito abajo de la pantalla, con fondo
 * para que se lea sobre cualquier cosa:
 *
 *   fw_subtitle_show("Rey", "Nadie sale de la cripta.", 0);   // 0 = dura segun lo largo
 *   fw_sound_set_caption(pasos, "[pasos]");                   // cada vez que suena...
 *   fw_subtitles_set_captions(true);                          // ...se escribe (si el jugador quiere)
 *
 * Los carteles de sonidos dicen de que lado vienen: "< [pasos]" si suena a
 * la izquierda (fw_sound_play_at o con paneo), "[pasos] >" a la derecha. Si
 * el mismo cartel ya esta, se renueva en vez de repetirse.
 *
 * Se dibujan solos al final del frame, encima de todo (despues de fw_post),
 * o donde el juego llame a fw_subtitles_draw. Con una fuente propia
 * (fw_subtitles_set_font) siguen el tamano de letra de fw_access; los
 * renglones largos se cortan entre palabras. fw_options guarda si se ven.
 */
#ifndef FW_SUBTITLES_H
#define FW_SUBTITLES_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void    FW_CALL fw_subtitle_show(const char *speaker, const char *text, float seconds);
FW_API void    FW_CALL fw_subtitle_clear(void);
FW_API void    FW_CALL fw_subtitles_set_enabled(FwBool on);       /* los dialogos (si, al empezar) */
FW_API FwBool  FW_CALL fw_subtitles_enabled(void);
FW_API void    FW_CALL fw_sound_set_caption(FwSound sound, const char *text);   /* "" = ninguno */
FW_API void    FW_CALL fw_subtitles_set_captions(FwBool on);      /* los sonidos (no, al empezar) */
FW_API FwBool  FW_CALL fw_subtitles_captions(void);
FW_API void    FW_CALL fw_subtitles_set_font(FwFont font);        /* 0 = letra de depuracion */
FW_API void    FW_CALL fw_subtitles_set_colors(FwColor text, FwColor speaker, FwColor background);
FW_API void    FW_CALL fw_subtitles_set_margin(float bottom);     /* pixeles desde abajo (12) */
FW_API void    FW_CALL fw_subtitles_draw(void);
FW_API int32_t FW_CALL fw_subtitles_count(void);                  /* renglones a la vista */
FW_API const char *FW_CALL fw_subtitles_line(int32_t index);      /* como se ve ("Rey: ...") */

FW_EXTERN_C_END
#endif /* FW_SUBTITLES_H */
