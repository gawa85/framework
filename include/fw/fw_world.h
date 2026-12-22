/* fw_world.h - Varias zonas (niveles, interiores, cuevas) que recuerdan lo que paso.
 *
 * Cada zona es un mapa de texto con puntos de llegada y pasajes a otras
 * zonas. Al salir de una zona su mapa (con lo que se cambio), sus entidades
 * con la etiqueta de zona y sus marcas quedan guardadas en un FwData; al
 * volver aparecen como se dejaron. Ese FwData es la partida.
 *
 *   { "pueblo": { "map": "assets/pueblo.txt",
 *                 "spawns": { "inicio": [3, 10], "desde_cueva": [27, 4] },
 *                 "links": [ { "at": [28, 4], "to": "cueva", "spawn": "entrada" } ] },
 *     "cueva":  { ... } }
 *
 *   FwWorld mundo = fw_world_create(estado);        // 0: datos propios
 *   fw_world_load(mundo, fw_data_load("zonas.json"), "");
 *   fw_world_set_entity_tag(mundo, "zona");         // monedas, enemigos, cofres...
 *   fw_world_enter(mundo, "pueblo", "inicio");      // al empezar o al cargar
 *   while (fw_frame()) {
 *       if (fw_world_entered(mundo)) {              // primer frame en la zona
 *           mapa = fw_world_grid(mundo);            // colores, jugador en el spawn
 *           if (fw_world_first_visit(mundo)) ...    // crear sus monedas y enemigos
 *       }
 *       fw_world_take_link(mundo, col, fila);       // pisar un pasaje: fundido y cambio
 *   }
 *
 * Para guardar: fw_world_store y fw_data_save. Para cargar: fw_data_copy de
 * lo leido al mismo FwData y fw_world_restore.
 */
#ifndef FW_WORLD_H
#define FW_WORLD_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwWorld FW_CALL fw_world_create(FwData state);
FW_API void    FW_CALL fw_world_free(FwWorld world);
FW_API FwData  FW_CALL fw_world_data(FwWorld world);

/* Zonas ---------------------------------------------------------------------------- */
FW_API FwBool  FW_CALL fw_world_load(FwWorld world, FwData data, const char *path);   /* una clave por zona */
FW_API void    FW_CALL fw_world_add_zone(FwWorld world, const char *zone, const char *map_path);
FW_API void    FW_CALL fw_world_add_spawn(FwWorld world, const char *zone, const char *spawn,
                                          int32_t col, int32_t row);
FW_API void    FW_CALL fw_world_add_link(FwWorld world, const char *zone, int32_t col, int32_t row,
                                         const char *to_zone, const char *to_spawn);
FW_API int32_t     FW_CALL fw_world_zone_count(FwWorld world);
FW_API const char *FW_CALL fw_world_zone_name(FwWorld world, int32_t index);
FW_API FwBool      FW_CALL fw_world_visited(FwWorld world, const char *zone);
/* Entidades que pertenecen a la zona: se guardan al salir y vuelven al entrar
 * (posicion, tamano, etiquetas y valores; el cuerpo o la animacion los pone
 * el juego cuando fw_world_entered). "" = ninguna. */
FW_API void    FW_CALL fw_world_set_entity_tag(FwWorld world, const char *tag);

/* Cambiar de zona -------------------------------------------------------------------- *
 * fw_world_enter cambia ya (al empezar, o despues de cargar); fw_world_go lo
 * hace con un fundido a negro y cambia a la mitad.                                    */
FW_API FwBool  FW_CALL fw_world_enter(FwWorld world, const char *zone, const char *spawn);
FW_API FwBool  FW_CALL fw_world_go(FwWorld world, const char *zone, const char *spawn);
FW_API void    FW_CALL fw_world_set_fade(FwWorld world, float seconds, FwColor color);
FW_API FwBool  FW_CALL fw_world_changing(FwWorld world);         /* fundido en curso: ignorar teclas */
FW_API FwBool  FW_CALL fw_world_entered(FwWorld world);          /* primer frame en la zona nueva */
FW_API FwBool  FW_CALL fw_world_first_visit(FwWorld world);      /* nunca se habia entrado */
FW_API const char *FW_CALL fw_world_zone(FwWorld world);        /* "" si no hay */
FW_API FwGrid  FW_CALL fw_world_grid(FwWorld world);             /* el mapa de la zona (es del mundo) */
FW_API int32_t FW_CALL fw_world_spawn_col(FwWorld world);        /* donde llego; -1 si no hay */
FW_API int32_t FW_CALL fw_world_spawn_row(FwWorld world);

/* Pasajes: la zona a la que lleva la casilla ("" si no hay) y usarlo */
FW_API const char *FW_CALL fw_world_link_to(FwWorld world, int32_t col, int32_t row);
FW_API FwBool      FW_CALL fw_world_take_link(FwWorld world, int32_t col, int32_t row);

/* Marcas de la zona actual (cofre abierto, jefe vencido, palanca movida) */
FW_API void   FW_CALL fw_world_mark(FwWorld world, const char *key);
FW_API void   FW_CALL fw_world_unmark(FwWorld world, const char *key);
FW_API FwBool FW_CALL fw_world_is_marked(FwWorld world, const char *key);

/* Partidas: store pasa la zona actual al FwData (antes de guardar); restore
 * vuelve a armar la zona que diga el FwData (despues de cargar en el).        */
FW_API void   FW_CALL fw_world_store(FwWorld world);
FW_API FwBool FW_CALL fw_world_restore(FwWorld world);

FW_EXTERN_C_END
#endif /* FW_WORLD_H */
