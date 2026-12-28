/*
 * fw_chunks.h - Mundos por pedazos: mapas sin fin o enormes, de a partes.
 *
 * El mundo se corta en pedazos cuadrados (por ejemplo 32x32 casillas). Solo
 * estan en memoria los que rodean al jugador: al moverse se cargan los que
 * aparecen adelante (de a pocos por cuadro, primero los mas cercanos) y se
 * sueltan los que quedaron lejos. Cada pedazo es un FwGrid comun, ya puesto
 * en su lugar del mundo: sirve todo fw_grid (colores, caminos, vista).
 *
 *   FwChunks mundo = fw_chunks_create(32, 16, 16, '.');   // 32x32, casillas de 16 px
 *   fw_grid_set_color(fw_chunks_template(mundo), "~", fw_rgb(40, 80, 200));
 *   fw_chunks_set_radius(mundo, 2, 3);                    // carga a 2, suelta a mas de 3
 *   while (fw_frame()) {
 *       fw_chunks_update(mundo, jugador_x, jugador_y);
 *       int ev;
 *       while ((ev = fw_chunks_poll(mundo)) != FW_CHUNK_NONE) {
 *           FwGrid g = fw_chunks_event_grid(mundo);
 *           if (ev == FW_CHUNK_GENERATE) fw_grid_noise(g, semilla, 0.05f, "~~..TT^");
 *           if (ev == FW_CHUNK_UNLOADED) ... sacar los enemigos de ese pedazo
 *       }
 *       fw_chunks_draw(mundo);                             // o fw_chunks_draw_tiles
 *   }
 *
 * De donde sale un pedazo, en orden: lo que se cambio y se guardo
 * (fw_chunks_data), un archivo (fw_chunks_set_files, "mundo/%d_%d.txt"), o
 * el juego lo genera al recibir FW_CHUNK_GENERATE. Los generados que no se
 * tocan no se guardan: se vuelven a generar igual con la misma semilla.
 * Al cambiar casillas (fw_chunks_set o fw_grid_set sobre el pedazo) se
 * guarda al soltarlo. Para una partida: fw_chunks_store y guardar
 * fw_chunks_data; al cargar, fw_data_copy en ese FwData y fw_chunks_clear.
 *
 * Coordenadas: col/row son casillas del mundo (pueden ser negativas);
 * cx/cy son pedazos (casilla / tamano, hacia abajo). Solo grillas cuadradas.
 */
#ifndef FW_CHUNKS_H
#define FW_CHUNKS_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_CHUNK_NONE     0
#define FW_CHUNK_GENERATE 1   /* pedazo nuevo, vacio: el juego lo llena */
#define FW_CHUNK_LOADED   2   /* pedazo listo (generado o leido) */
#define FW_CHUNK_UNLOADED 3   /* se suelta: su grilla vale hasta el proximo poll */

FW_API FwChunks FW_CALL fw_chunks_create(int32_t chunk_size, float cell_w, float cell_h, int32_t fill);
FW_API void     FW_CALL fw_chunks_free(FwChunks chunks);
FW_API FwGrid   FW_CALL fw_chunks_template(FwChunks chunks);   /* colores y costos para todos */
FW_API void     FW_CALL fw_chunks_set_radius(FwChunks chunks, int32_t load, int32_t keep);
FW_API void     FW_CALL fw_chunks_set_budget(FwChunks chunks, int32_t per_update);  /* 0 = todos */
FW_API void     FW_CALL fw_chunks_set_files(FwChunks chunks, const char *pattern);  /* "" = sin archivos */
FW_API FwData   FW_CALL fw_chunks_data(FwChunks chunks);       /* pedazos cambiados (para guardar) */

/* Cada cuadro: donde esta el jugador (en el mundo) y despues los avisos */
FW_API void     FW_CALL fw_chunks_update(FwChunks chunks, float world_x, float world_y);
FW_API int32_t  FW_CALL fw_chunks_poll(FwChunks chunks);
FW_API int32_t  FW_CALL fw_chunks_event_x(FwChunks chunks);
FW_API int32_t  FW_CALL fw_chunks_event_y(FwChunks chunks);
FW_API FwGrid   FW_CALL fw_chunks_event_grid(FwChunks chunks);

/* Casillas del mundo (-1 si ese pedazo no esta cargado) */
FW_API int32_t  FW_CALL fw_chunks_get(FwChunks chunks, int32_t col, int32_t row);
FW_API void     FW_CALL fw_chunks_set(FwChunks chunks, int32_t col, int32_t row, int32_t value);
FW_API int32_t  FW_CALL fw_chunks_get_at(FwChunks chunks, float world_x, float world_y);
FW_API int32_t  FW_CALL fw_chunks_col_at(FwChunks chunks, float world_x);
FW_API int32_t  FW_CALL fw_chunks_row_at(FwChunks chunks, float world_y);
FW_API FwGrid   FW_CALL fw_chunks_grid(FwChunks chunks, int32_t cx, int32_t cy);   /* 0 si no esta */
FW_API int32_t  FW_CALL fw_chunks_count(FwChunks chunks);      /* cargados */
FW_API int32_t  FW_CALL fw_chunks_pending(FwChunks chunks);    /* esperando para cargarse */

/* Partidas: store guarda los cambiados que estan cargados; clear suelta todo
 * (avisa FW_CHUNK_UNLOADED de cada uno) para volver a cargar de cero. */
FW_API void     FW_CALL fw_chunks_store(FwChunks chunks);
FW_API void     FW_CALL fw_chunks_clear(FwChunks chunks);

/* Dibujo: los pedazos que se ven, con sus colores o con un tileset */
FW_API void     FW_CALL fw_chunks_draw(FwChunks chunks);
FW_API void     FW_CALL fw_chunks_draw_tiles(FwChunks chunks, FwTileset tileset);

FW_EXTERN_C_END
#endif /* FW_CHUNKS_H */
