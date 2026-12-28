/*
 * fw_texture.h - Imagenes: carga, dibujo y render-targets.
 */
#ifndef FW_TEXTURE_H
#define FW_TEXTURE_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Flags de volteo para fw_draw_texture_ex */
#define FW_FLIP_NONE 0
#define FW_FLIP_H    1
#define FW_FLIP_V    2

/* Filtro de escalado */
#define FW_FILTER_NEAREST 0   /* pixel art */
#define FW_FILTER_LINEAR  1

/* Ciclo de vida --------------------------------------------------------- */
FW_API FwTexture FW_CALL fw_texture_load(const char *path);               /* png, jpg, bmp... */
FW_API FwTexture FW_CALL fw_texture_load_memory(const void *data, int32_t size);
FW_API FwTexture FW_CALL fw_texture_create(int32_t width, int32_t height); /* sirve de target */
/* Imagen hecha en codigo: width*height colores 0xRRGGBBAA, fila por fila. */
FW_API FwTexture FW_CALL fw_texture_from_pixels(int32_t width, int32_t height, const void *pixels);
/* Pixeles nuevos para una textura (mismo ancho y alto; 0xRRGGBBAA por
 * pixel, fila por fila): video, efectos hechos a mano. */
FW_API void      FW_CALL fw_texture_update(FwTexture tex, const void *pixels);
FW_API void      FW_CALL fw_texture_free(FwTexture tex);
FW_API FwBool    FW_CALL fw_texture_is_valid(FwTexture tex);

/* Propiedades ----------------------------------------------------------- */
FW_API int32_t   FW_CALL fw_texture_width(FwTexture tex);
FW_API int32_t   FW_CALL fw_texture_height(FwTexture tex);
FW_API void      FW_CALL fw_texture_set_filter(FwTexture tex, int32_t filter);

/* Dibujo ---------------------------------------------------------------- */
/* Caso simple: textura entera en (x,y), tamano original. */
FW_API void FW_CALL fw_draw_texture(FwTexture tex, float x, float y);

/* Caso completo:
 *   src_*  : region de la textura (src_w <= 0 => textura entera)
 *   dst_*  : destino (dst_w <= 0 => mismo tamano que src)
 *   origin : pivote de rotacion relativo al destino
 *   tint   : color multiplicado (FW_WHITE = sin cambio)                  */
FW_API void FW_CALL fw_draw_texture_ex(FwTexture tex,
                                       float src_x, float src_y, float src_w, float src_h,
                                       float dst_x, float dst_y, float dst_w, float dst_h,
                                       float origin_x, float origin_y, float rotation_deg,
                                       int32_t flip, FwColor tint);

/* Atajo para sprite sheets en grilla: frame = indice de celda. */
FW_API void FW_CALL fw_draw_frame(FwTexture sheet, int32_t frame_w, int32_t frame_h,
                                  int32_t frame, float x, float y, int32_t flip);

/* Nine-slice: una region con marco que se estira sin deformar las esquinas.
 * border = ancho del marco en la imagen (pixeles). Las esquinas quedan
 * iguales, los bordes se estiran en un sentido y el centro en los dos.
 * src_w <= 0 = textura entera. Ideal para paneles y botones de cualquier tamano. */
FW_API void FW_CALL fw_draw_nine_slice(FwTexture tex, float src_x, float src_y, float src_w, float src_h,
                                       float border, float x, float y, float w, float h, FwColor tint);

/* Render targets: dibujar dentro de una textura -------------------------- */
FW_API void FW_CALL fw_target_set(FwTexture tex);   /* FW_NONE = pantalla */

FW_EXTERN_C_END
#endif /* FW_TEXTURE_H */
