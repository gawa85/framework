/*
 * fw_lang.h - El juego en varios idiomas.
 *
 * Los textos van en un .json, un objeto por idioma (se pueden anidar: la
 * clave "menu.jugar" es "jugar" adentro de "menu"). UTF-8: tildes, eñes y
 * lo que haga falta, con una fuente TTF que las tenga (fw_font_load).
 *
 *   { "es": { "_name": "Español",
 *             "menu": { "jugar": "Jugar", "salir": "Salir" },
 *             "monedas": { "zero": "Sin monedas", "one": "Una moneda", "other": "{n} monedas" },
 *             "hola": "¡Hola, {nombre}!" },
 *     "en": { "_name": "English", "menu": { "jugar": "Play", ... }, ... } }
 *
 *   fw_lang_load("textos.json");
 *   fw_lang_set(fw_lang_system());          // el del sistema, si esta (si no, el primero)
 *   fw_draw_text(letra, fw_tr("menu.jugar"), x, y, color);
 *   fw_draw_text(letra, fw_tr_count("monedas", 3), x, y, color);   // "3 monedas"
 *   fw_tr_vars("hola", datos)               // {nombre} sale de un FwData
 *
 * Si falta una clave en el idioma elegido se usa el de respaldo
 * (fw_lang_set_fallback, el primero cargado si no se dijo), y si tampoco
 * esta, la clave misma: se ve en pantalla que falta (y fw_lang_missing la
 * cuenta). Los textos devueltos duran hasta 8 llamadas mas a fw_tr*.
 */
#ifndef FW_LANG_H
#define FW_LANG_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBool      FW_CALL fw_lang_load(const char *path);          /* se suma a lo cargado */
FW_API FwBool      FW_CALL fw_lang_load_data(FwData data);          /* idem, desde un FwData */
FW_API FwBool      FW_CALL fw_lang_set(const char *code);           /* false si no esta cargado */
FW_API const char *FW_CALL fw_lang_current(void);
FW_API void        FW_CALL fw_lang_set_fallback(const char *code);
FW_API int32_t     FW_CALL fw_lang_count(void);
FW_API const char *FW_CALL fw_lang_code(int32_t index);             /* "es", "en"... */
FW_API const char *FW_CALL fw_lang_name(int32_t index);             /* su "_name", o el codigo */
FW_API const char *FW_CALL fw_lang_system(void);                    /* del sistema: "es"; "" si no se sabe */
FW_API void        FW_CALL fw_lang_clear(void);

FW_API const char *FW_CALL fw_tr(const char *key);
FW_API const char *FW_CALL fw_tr_count(const char *key, int32_t n); /* key.zero / .one / .other, {n} */
FW_API const char *FW_CALL fw_tr_vars(const char *key, FwData vars); /* {x} = variable x de vars */
FW_API FwBool      FW_CALL fw_tr_has(const char *key);              /* esta en el idioma o en el de respaldo */
FW_API int32_t     FW_CALL fw_lang_missing(void);                   /* claves pedidas que no estaban */

/* Texto UTF-8: cuantas letras (no bytes) */
FW_API int32_t     FW_CALL fw_utf8_length(const char *text);

FW_EXTERN_C_END
#endif /* FW_LANG_H */
