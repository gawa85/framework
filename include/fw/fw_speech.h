/*
 * fw_speech.h - Lectura en voz alta con la voz del sistema (en Windows, las
 * voces de SAPI que trae Windows; no hacen falta archivos).
 *
 * Para quien no ve bien la pantalla: con fw_speech_set_enabled el motor lee
 * solo lo importante, sin que el juego haga nada mas:
 *   - el control elegido con teclado o mando en fw_ui ("Jugar, boton",
 *     "Musica, 80", "Subtitulos, marcado"),
 *   - los subtitulos (fw_subtitle_show) y los dialogos (fw_dialog), con
 *     sus opciones.
 * fw_speech_set_auto elige cuales. Ademas el juego puede decir lo que
 * quiera con fw_speech_say (en cola) o fw_speech_say_now (corta lo anterior).
 *
 *   fw_speech_set_language("es");           // una voz en castellano, si hay
 *   fw_speech_set_enabled(1);               // o desde fw_options (Accesibilidad)
 *   fw_speech_say_now("Nivel 2: las catacumbas");
 *
 * Habla de fondo: el juego no se frena. Al repetir una partida grabada no
 * habla (pruebas), pero fw_speech_last dice que hubiera dicho. Sin voz del
 * sistema todo sigue andando en silencio (fw_speech_available).
 */
#ifndef FW_SPEECH_H
#define FW_SPEECH_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_SPEECH_UI        1
#define FW_SPEECH_SUBTITLES 2
#define FW_SPEECH_DIALOG    4
#define FW_SPEECH_ALL       7

FW_API FwBool      FW_CALL fw_speech_available(void);
FW_API void        FW_CALL fw_speech_set_enabled(FwBool enabled);   /* lectura automatica (no) */
FW_API FwBool      FW_CALL fw_speech_enabled(void);
FW_API void        FW_CALL fw_speech_set_auto(int32_t what);         /* FW_SPEECH_* (todo) */
FW_API int32_t     FW_CALL fw_speech_auto(void);

FW_API void        FW_CALL fw_speech_say(const char *text);          /* despues de lo que esta diciendo */
FW_API void        FW_CALL fw_speech_say_now(const char *text);      /* corta lo anterior */
FW_API void        FW_CALL fw_speech_stop(void);
FW_API FwBool      FW_CALL fw_speech_speaking(void);
FW_API const char *FW_CALL fw_speech_last(void);                     /* lo ultimo que dijo */

FW_API void        FW_CALL fw_speech_set_rate(int32_t rate);         /* -10 lento .. 10 rapido (0) */
FW_API void        FW_CALL fw_speech_set_volume(float volume);       /* 0..1 (1) */
FW_API int32_t     FW_CALL fw_speech_voice_count(void);
FW_API const char *FW_CALL fw_speech_voice_name(int32_t index);
FW_API const char *FW_CALL fw_speech_voice_language(int32_t index);  /* "es", "en"... */
FW_API FwBool      FW_CALL fw_speech_set_voice(int32_t index);
FW_API FwBool      FW_CALL fw_speech_set_language(const char *code); /* la primera voz de ese idioma */
FW_API int32_t     FW_CALL fw_speech_voice(void);                    /* -1 = la del sistema */

FW_EXTERN_C_END
#endif /* FW_SPEECH_H */
