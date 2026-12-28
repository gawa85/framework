/*
 * fw_hotreload.h - Cambiar el arte y los datos sin cerrar el juego.
 *
 * Con la recarga prendida, el motor mira cada medio segundo los archivos que
 * cargo: si guardas un PNG desde el editor de imagenes, la textura cambia en
 * pantalla (el mismo FwTexture: no hay que tocar el codigo). Espera a que el
 * archivo deje de cambiar para no leerlo a medio escribir.
 *
 *   fw_hotreload_enable(FW_TRUE);          // mientras se hace el juego
 *
 * Lo que carga el juego (mapas, json, niveles) se vigila a mano:
 *
 *   fw_watch_file("assets/nivel.json");
 *   ...
 *   if (fw_watch_changed("assets/nivel.json"))   // true una vez por cambio
 *       cargar_nivel();
 *
 * fw_hotreload_check() mira ya (sin esperar): para una tecla "recargar".
 */
#ifndef FW_HOTRELOAD_H
#define FW_HOTRELOAD_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void        FW_CALL fw_hotreload_enable(FwBool on);           /* apagada al empezar */
FW_API FwBool      FW_CALL fw_hotreload_enabled(void);
FW_API void        FW_CALL fw_hotreload_set_interval(float seconds); /* cada cuanto mira (0.5) */
FW_API int32_t     FW_CALL fw_hotreload_check(void);                 /* mira ya; cuantos cambiaron */
FW_API int32_t     FW_CALL fw_hotreload_count(void);                 /* recargas desde que empezo */
FW_API const char *FW_CALL fw_hotreload_last(void);                  /* el ultimo archivo que cambio */

FW_API FwBool      FW_CALL fw_watch_file(const char *path);
FW_API FwBool      FW_CALL fw_watch_changed(const char *path);       /* true una vez por cambio */
FW_API void        FW_CALL fw_watch_forget(const char *path);

FW_EXTERN_C_END
#endif /* FW_HOTRELOAD_H */
