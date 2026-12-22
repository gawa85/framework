/*
 * fw_decal.h - Marcas que quedan en el piso: sangre, quemaduras, restos.
 *
 * Todo lo que se marca se pinta UNA vez en una capa del tamano de la zona del
 * mundo (una textura) y despues se dibuja entera como un piso mas: mil
 * manchas cuestan lo mismo que una. Las marcas no se borran solas.
 *
 *   fw_decal_setup(0, 0, ancho_mapa, alto_mapa);     // zona en pixeles del mundo
 *   ...al pegar:
 *   fw_decal_splat(x, y, 5, fw_rgba(90, 0, 0, 220));  // mancha irregular de pixeles
 *   fw_decal_stamp(hoja, 0, 0, 16, 16, x, y, 90, fw_rgb(60, 50, 50));   // un cuerpo tirado
 *   ...cada frame, despues del piso y antes de los personajes:
 *   fw_decal_draw();
 *
 * Para sangre en una pared, una columna o un objeto (que no son piso),
 * fw_decal_make da una mancha suelta como textura: se dibuja encima de la
 * pieza, a su misma profundidad con fw_sort.
 *
 * Las manchas son de pixeles enteros (sirven para pixel art) y su forma sale
 * de un azar propio: no cambia fw_random ni las partidas grabadas. Dentro de
 * fw_sort_begin/end quedan debajo de todo, como el piso.
 */
#ifndef FW_DECAL_H
#define FW_DECAL_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBool  FW_CALL fw_decal_setup(float x, float y, float width, float height);
FW_API void    FW_CALL fw_decal_splat(float x, float y, float radius, FwColor color);
FW_API void    FW_CALL fw_decal_stamp(FwTexture tex, float src_x, float src_y, float src_w, float src_h,
                                      float x, float y, float angle_deg, FwColor tint);   /* centrada en x, y */
FW_API void    FW_CALL fw_decal_draw(void);
FW_API FwTexture FW_CALL fw_decal_make(float radius, FwColor color);   /* mancha suelta (centrada); la libera el juego */
FW_API void    FW_CALL fw_decal_clear(void);
FW_API int32_t FW_CALL fw_decal_count(void);    /* marcas desde el ultimo setup o clear */

FW_EXTERN_C_END
#endif /* FW_DECAL_H */
