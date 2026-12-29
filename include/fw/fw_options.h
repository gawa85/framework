/*
 * fw_options.h - Opciones del juego: sonido, pantalla, idioma y controles.
 *
 * Lo que todo juego necesita, ya armado: los valores se guardan en
 * "opciones.json" (en la carpeta de fw_savegame_set_folder) y se aplican
 * solos al cargarlos o cambiarlos. Hay un menu listo hecho con fw_ui.
 *
 *   fw_savegame_set_folder(carpeta);
 *   fw_options_add_action("saltar", "Saltar");     // aparece en Controles
 *   fw_options_add_action("atacar", "Atacar");
 *   fw_options_load();                             // aplica lo guardado
 *   ...
 *   if (en_opciones && fw_options_menu("Opciones"))  // true al cerrar
 *       en_opciones = false;                         // (ya se guardo)
 *
 * Valores de siempre (0..1): "volumen", "musica", "efectos", "voces",
 * "pantalla_completa" (0 o 1). Con resolucion logica (fw_set_logical_size): "ventana"
 * (la ventana mide k veces la logica; 0 = como arranco) y, con FW_SCALE_PIXEL,
 * "resolucion" (k pixeles de verdad por pixel logico, ver fw_set_pixel_detail; 0 = la
 * del juego). Texto: "idioma". El juego puede guardar los
 * suyos con fw_options_set / fw_options_set_text (no salen en el menu).
 * Los textos del menu salen de fw_lang si existen las claves
 * "opciones.sonido", "opciones.volver", etc.; si no, en castellano.
 * Mientras se repite una partida grabada no se lee ni se escribe el archivo.
 */
#ifndef FW_OPTIONS_H
#define FW_OPTIONS_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBool      FW_CALL fw_options_load(void);              /* false si no habia archivo */
FW_API FwBool      FW_CALL fw_options_save(void);
FW_API void        FW_CALL fw_options_apply(void);
FW_API void        FW_CALL fw_options_reset(void);             /* todo como al principio */
FW_API void        FW_CALL fw_options_set(const char *name, float value);
FW_API float       FW_CALL fw_options_get(const char *name);
FW_API void        FW_CALL fw_options_set_text(const char *name, const char *value);
FW_API const char *FW_CALL fw_options_get_text(const char *name);
FW_API void        FW_CALL fw_options_add_action(const char *action, const char *label);
FW_API FwBool      FW_CALL fw_options_menu(const char *title);  /* dibuja; true el frame que se cierra */
FW_API void        FW_CALL fw_options_menu_reset(void);        /* vuelve a la primera pestana */

FW_EXTERN_C_END
#endif /* FW_OPTIONS_H */
