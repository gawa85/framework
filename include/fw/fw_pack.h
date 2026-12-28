/*
 * fw_pack.h - Todos los recursos en un solo archivo.
 *
 * Para repartir el juego: en vez de una carpeta assets/ con cientos de
 * archivos sueltos, un datos.pak. Se arma una vez:
 *
 *   fw_pack_build("assets", "datos.pak");    // la carpeta entera, con subcarpetas
 *
 * y el juego lo monta al arrancar. Despues se carga todo igual que siempre,
 * con las mismas rutas: el motor busca primero en los paquetes y si no esta,
 * en el disco.
 *
 *   fw_pack_mount("datos.pak");
 *   fw_texture_load("assets/heroe.png");     // sale del paquete
 *
 * Sirve para texturas, sonidos, musica, fuentes, mapas, json, textos y
 * scripts. Si se montan varios, el ultimo gana (un parche: "parche.pak" con
 * solo lo que cambio). Las partidas guardadas siguen yendo al disco.
 */
#ifndef FW_PACK_H
#define FW_PACK_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBool  FW_CALL fw_pack_mount(const char *pack_path);
FW_API void    FW_CALL fw_pack_unmount(const char *pack_path);
FW_API void    FW_CALL fw_pack_unmount_all(void);
FW_API int32_t FW_CALL fw_pack_count(void);                         /* paquetes montados */
FW_API int32_t FW_CALL fw_pack_files(void);                         /* archivos en todos */
FW_API FwBool  FW_CALL fw_pack_has(const char *path);               /* esta en algun paquete */

/* Arma un paquete con una carpeta (y sus subcarpetas). Las rutas adentro
 * empiezan con el nombre de la carpeta: "assets/heroe.png". Devuelve cuantos
 * archivos guardo, o -1 si algo fallo (fw_last_error dice que). */
FW_API int32_t FW_CALL fw_pack_build(const char *folder, const char *pack_path);

FW_EXTERN_C_END
#endif /* FW_PACK_H */
