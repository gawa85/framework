/*
 * fw_atlas.h - Atlas de texturas: muchas imagenes chicas en una grande.
 *
 * Dibujar desde la misma textura es mucho mas barato que saltar entre
 * cientos de imagenes sueltas: la placa de video recibe los dibujos en
 * tandas. Con el atlas el juego sigue usando sus handles de siempre; solo
 * que ahora cada uno es un pedazo de una textura grande (una "pagina").
 *
 *   fw_atlas_begin(1024);                    // paginas de 1024x1024
 *   FwTexture heroe = fw_atlas_add("assets/heroe.png");
 *   FwTexture slime = fw_atlas_add("assets/slime.png");
 *   fw_atlas_add_texture(arbol);              // una que ya estaba cargada
 *   fw_atlas_end();                           // acomoda todo; los handles siguen
 *   ...
 *   fw_draw_texture(heroe, x, y);             // igual que antes
 *
 * Los handles se pueden usar recien despues de fw_atlas_end. Una imagen mas
 * grande que la pagina queda suelta. Un pedazo no sirve de destino
 * (fw_target_set), no se recarga sola al cambiar el archivo, y su filtro
 * (fw_texture_set_filter) es el de toda la pagina. Liberar una pagina deja
 * sin imagen a sus pedazos.
 */
#ifndef FW_ATLAS_H
#define FW_ATLAS_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void      FW_CALL fw_atlas_begin(int32_t page_size);         /* 0 = 1024 */
FW_API FwTexture FW_CALL fw_atlas_add(const char *path);
FW_API FwTexture FW_CALL fw_atlas_add_texture(FwTexture tex);       /* devuelve el mismo handle */
FW_API int32_t   FW_CALL fw_atlas_end(void);                        /* paginas nuevas */
FW_API int32_t   FW_CALL fw_atlas_page_count(void);
FW_API FwTexture FW_CALL fw_atlas_page(int32_t index);
FW_API FwTexture FW_CALL fw_texture_page(FwTexture tex);            /* su pagina (o ella misma) */

FW_EXTERN_C_END
#endif /* FW_ATLAS_H */
