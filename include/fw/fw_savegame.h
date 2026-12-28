/*
 * fw_savegame.h - Partidas guardadas en ranuras.
 *
 * Cada ranura es un archivo (partida_<n>.json) con lo que el juego quiera
 * guardar (un FwData) mas una ficha que el motor completa solo: un nombre
 * para mostrar, la fecha, el tiempo jugado y la version del formato.
 *
 *   fw_savegame_set_folder(fw_save_path("yo", "mi_juego"));
 *   ...
 *   FwData d = fw_data_create();
 *   fw_data_set_number(d, "nivel", 3);
 *   fw_world_store(mundo);  fw_data_copy(d, "mundo", fw_world_data(mundo), "");
 *   fw_savegame_write(1, d, "Cripta - nivel 3");
 *
 *   // el menu de cargar
 *   for (int i = 1; i <= 3; i++)
 *       if (fw_savegame_exists(i)) dibujar(fw_savegame_label(i), fw_savegame_date(i), ...);
 *
 *   FwData d = fw_savegame_read(1);      // 0 si no hay o esta roto; se libera con fw_data_free
 *   if (fw_savegame_version(1) < 2) ...  // migrar partidas viejas
 *
 * Se escribe primero a un .tmp y despues se renombra: si se corta la luz a
 * la mitad queda la partida anterior entera. El tiempo jugado lo cuenta el
 * motor (tiempo real, sin pausas ni camara lenta: fw_savegame_pause) y
 * sigue desde donde estaba al leer una partida.
 *
 * Durante una repeticion (fw_replay) las ranuras viven en memoria y empiezan
 * vacias: la grabacion sale igual haya o no partidas en el disco, y no las toca.
 */
#ifndef FW_SAVEGAME_H
#define FW_SAVEGAME_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void        FW_CALL fw_savegame_set_folder(const char *folder);    /* "" = carpeta actual */
FW_API void        FW_CALL fw_savegame_set_version(int32_t version);      /* del formato (1 si no se dice) */

FW_API FwBool      FW_CALL fw_savegame_write(int32_t slot, FwData data, const char *label);
FW_API FwData      FW_CALL fw_savegame_read(int32_t slot);                /* copia: fw_data_free */
FW_API FwBool      FW_CALL fw_savegame_exists(int32_t slot);
FW_API FwBool      FW_CALL fw_savegame_delete(int32_t slot);
FW_API int32_t     FW_CALL fw_savegame_latest(int32_t max_slot);          /* la mas nueva de 0..max; -1 = ninguna */

/* La ficha de una ranura, sin cargar la partida entera ("" / 0 si no hay) */
FW_API const char *FW_CALL fw_savegame_label(int32_t slot);
FW_API const char *FW_CALL fw_savegame_date(int32_t slot);               /* "2026-12-28 21:05" */
FW_API float       FW_CALL fw_savegame_playtime(int32_t slot);           /* segundos jugados */
FW_API int32_t     FW_CALL fw_savegame_version(int32_t slot);

/* El reloj de juego (lo que se guarda como tiempo jugado) */
FW_API float       FW_CALL fw_savegame_clock(void);
FW_API void        FW_CALL fw_savegame_set_clock(float seconds);          /* partida nueva: 0 */
FW_API void        FW_CALL fw_savegame_pause(FwBool paused);              /* en menus no cuenta */
FW_API const char *FW_CALL fw_format_time(float seconds);                 /* "1:05:09" o "4:09" */

FW_EXTERN_C_END
#endif /* FW_SAVEGAME_H */
