/* fw_mods.h - Mods: contenido de los jugadores que tapa o suma archivos.
 *
 * Un mod es una carpeta (o un .pak hecho con fw_pack_build_mod) adentro de
 * la carpeta de mods, con los archivos que cambia usando las mismas rutas
 * del juego:
 *
 *   mods/rojo/mod.json             {"nombre": "Heroe rojo", "version": "1.0",
 *                                   "autor": "...", "descripcion": "...",
 *                                   "prioridad": 0}
 *   mods/rojo/assets/heroe.png     tapa assets/heroe.png
 *   mods/cueva.pak                 otro mod, empaquetado
 *
 *   fw_mods_scan("mods");                  // los encuentra (todos activos)
 *   fw_mods_load_order(ruta);              // lo que eligio el jugador
 *   fw_mods_apply();                       // los monta: el ultimo de la lista gana
 *   fw_texture_load("assets/heroe.png");   // sale del mod si lo tapa
 *
 * El orden de la lista es la prioridad: el de mas abajo tapa a los de
 * arriba. Al principio se ordenan por "prioridad" del mod.json y despues
 * por nombre. Lo que ya estaba cargado no cambia solo: despues de apply,
 * cargar de nuevo (volver al menu, reiniciar la escena).
 */
#ifndef FW_MODS_H
#define FW_MODS_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API int32_t     FW_CALL fw_mods_scan(const char *folder);   /* cuantos encontro */
FW_API int32_t     FW_CALL fw_mod_count(void);
FW_API const char *FW_CALL fw_mod_id(int32_t index);            /* la carpeta o el .pak sin extension */
FW_API const char *FW_CALL fw_mod_title(int32_t index);         /* "nombre" del mod.json (o el id) */
FW_API const char *FW_CALL fw_mod_info(int32_t index, const char *key);  /* otro campo, como texto */
FW_API FwBool      FW_CALL fw_mod_is_pack(int32_t index);
FW_API FwBool      FW_CALL fw_mod_enabled(int32_t index);
FW_API void        FW_CALL fw_mod_set_enabled(int32_t index, FwBool enabled);
FW_API int32_t     FW_CALL fw_mod_move(int32_t index, int32_t delta);   /* -1 sube, +1 baja; da donde quedo */
FW_API int32_t     FW_CALL fw_mod_find(const char *id);         /* -1 si no esta */

/* Monta los activos (y desmonta los de antes); devuelve cuantos */
FW_API int32_t     FW_CALL fw_mods_apply(void);
/* La eleccion del jugador (orden y activos) en un archivo de texto */
FW_API FwBool      FW_CALL fw_mods_save_order(const char *path);
FW_API FwBool      FW_CALL fw_mods_load_order(const char *path);

FW_EXTERN_C_END
#endif /* FW_MODS_H */
