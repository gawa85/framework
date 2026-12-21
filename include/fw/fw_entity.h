/*
 * fw_entity.h - Entidades: las "cosas" del juego (unidades, edificios, items).
 *
 * Una entidad tiene posicion y tamano, etiquetas ("enemigo", "seleccionada"),
 * valores con nombre ("vida" = 100) y puede llevar pegados un cuerpo, un
 * animador o un emisor de particulas: al destruirla se libera todo junto.
 *
 *   FwEntity u = fw_entity_create(x, y, 12, 12);
 *   fw_entity_add_tag(u, "unidad");
 *   fw_entity_set(u, "vida", 100);
 *
 *   // recorrer todas las de una etiqueta
 *   for (FwEntity e = fw_entity_next(0, "unidad"); e; e = fw_entity_next(e, "unidad")) ...
 *
 *   // preguntar por zona (rapido aunque haya miles: grilla espacial)
 *   int n = fw_entity_query_rect(x, y, w, h, "unidad");      // seleccion con recuadro
 *   int n = fw_entity_query_radius(x, y, 80, "enemigo");     // ordenadas de cerca a lejos
 *   for (int i = 0; i < n; i++) fw_entity_query_result(i) ...
 *   FwEntity cerca = fw_entity_nearest(x, y, "enemigo", 200);
 *
 * Etiqueta "" (o NULL) = todas. Destruir dentro de un recorrido es seguro:
 * la entidad deja de aparecer ya y se libera al empezar el proximo frame.
 */
#ifndef FW_ENTITY_H
#define FW_ENTITY_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwEntity FW_CALL fw_entity_create(float x, float y, float w, float h);
FW_API void     FW_CALL fw_entity_destroy(FwEntity entity);
FW_API FwBool   FW_CALL fw_entity_exists(FwEntity entity);
FW_API int32_t  FW_CALL fw_entity_count(const char *tag);

/* Nombre (opcional, para encontrar una en particular) */
FW_API void        FW_CALL fw_entity_set_name(FwEntity entity, const char *name);
FW_API const char *FW_CALL fw_entity_name(FwEntity entity);
FW_API FwEntity    FW_CALL fw_entity_find(const char *name);

/* Posicion y tamano (si tiene cuerpo, son las del cuerpo) */
FW_API void  FW_CALL fw_entity_set_position(FwEntity entity, float x, float y);
FW_API void  FW_CALL fw_entity_set_size(FwEntity entity, float w, float h);
FW_API float FW_CALL fw_entity_x(FwEntity entity);
FW_API float FW_CALL fw_entity_y(FwEntity entity);
FW_API float FW_CALL fw_entity_w(FwEntity entity);
FW_API float FW_CALL fw_entity_h(FwEntity entity);
FW_API float FW_CALL fw_entity_render_x(FwEntity entity);   /* para dibujar: suavizada con tiempo fijo */
FW_API float FW_CALL fw_entity_render_y(FwEntity entity);

/* Etiquetas (hasta 64 distintas en todo el juego) */
FW_API void   FW_CALL fw_entity_add_tag(FwEntity entity, const char *tag);
FW_API void   FW_CALL fw_entity_remove_tag(FwEntity entity, const char *tag);
FW_API FwBool FW_CALL fw_entity_has_tag(FwEntity entity, const char *tag);

/* Valores con nombre (0 si no tiene) */
FW_API void   FW_CALL fw_entity_set(FwEntity entity, const char *key, float value);
FW_API float  FW_CALL fw_entity_get(FwEntity entity, const char *key);
FW_API float  FW_CALL fw_entity_add(FwEntity entity, const char *key, float amount);  /* devuelve el nuevo valor */
FW_API FwBool FW_CALL fw_entity_has(FwEntity entity, const char *key);

/* Partes pegadas: se liberan con la entidad */
FW_API void       FW_CALL fw_entity_attach_body(FwEntity entity, FwBody body);
FW_API void       FW_CALL fw_entity_attach_anim(FwEntity entity, FwAnimator anim);
FW_API void       FW_CALL fw_entity_attach_emitter(FwEntity entity, FwEmitter emitter);   /* sigue a la entidad */
FW_API FwBody     FW_CALL fw_entity_body(FwEntity entity);
FW_API FwAnimator FW_CALL fw_entity_anim(FwEntity entity);
FW_API FwEmitter  FW_CALL fw_entity_emitter(FwEntity entity);

/* Recorrer y consultar por zona */
FW_API FwEntity FW_CALL fw_entity_next(FwEntity after, const char *tag);     /* after 0 = la primera */
FW_API int32_t  FW_CALL fw_entity_query_rect(float x, float y, float w, float h, const char *tag);
FW_API int32_t  FW_CALL fw_entity_query_radius(float x, float y, float radius, const char *tag);
FW_API FwEntity FW_CALL fw_entity_query_result(int32_t index);
FW_API FwEntity FW_CALL fw_entity_nearest(float x, float y, const char *tag, float max_distance);
FW_API void     FW_CALL fw_entity_set_cell_size(float pixels);

/* Partidas (ver fw_data.h): nombre, lugar, tamano, etiquetas y valores de
 * todas las entidades (o solo las de 'tag'; "" = todas) en una lista de data.
 * Cuerpo/animacion/emisor no se guardan: al cargar, ponerlos de nuevo segun
 * las etiquetas. fw_entity_from_data crea las entidades y dice cuantas. */
FW_API int32_t FW_CALL fw_entity_to_data(FwData data, const char *path, const char *tag);
FW_API int32_t FW_CALL fw_entity_from_data(FwData data, const char *path);   /* grilla espacial (64); ~ 2x el tamano tipico */

FW_EXTERN_C_END
#endif /* FW_ENTITY_H */
