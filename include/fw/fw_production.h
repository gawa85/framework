/* fw_production.h - Recursos, que se puede hacer y colas de produccion.
 *
 * Lo comun de un juego de estrategia (y de los de construir ciudades): un
 * catalogo de cosas con tiempo y costo, requisitos (tecnologias o edificios),
 * y una cola por edificio que va terminando de a una.
 *
 *   FwProduction prod = fw_production_create(partida);     // 0: datos propios
 *   fw_production_set_resource(prod, "oro", 500);
 *   fw_production_define(prod, "soldado", 4, "oro:50");      // segundos y costo
 *   fw_production_define(prod, "tanque", 9, "oro:200,acero:20");
 *   fw_production_require(prod, "tanque", "fabrica");        // hace falta una fabrica
 *   fw_production_unlock(prod, "fabrica");                   // al construirla (y lock si la destruyen)
 *
 *   fw_production_enqueue(prod, cuartel, "soldado");         // cobra; false si no alcanza
 *   while (fw_frame()) {
 *       fw_production_update(prod, fw_delta());
 *       const char *hecho;
 *       while ((hecho = fw_production_poll(prod))[0])        // lo que termino
 *           sacar_unidad(fw_production_poll_queue(prod), hecho);
 *   }
 *
 * Las colas se identifican con un numero que elige el juego (el handle del
 * edificio, por ejemplo). Se cobra al encolar y se devuelve todo al cancelar.
 * Los recursos viven en el FwData, en "resources.<nombre>", asi entran en la
 * partida y los dialogos pueden leerlos; fw_production_to_data guarda las
 * colas y lo desbloqueado.
 *
 * Lo desbloqueado se cuenta: dos fabricas = 2; destruir una (lock) deja 1 y
 * sigue habilitado. Una investigacion es un item mas: al terminar, el juego
 * llama fw_production_unlock con su nombre.
 */
#ifndef FW_PRODUCTION_H
#define FW_PRODUCTION_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwProduction FW_CALL fw_production_create(FwData store);
FW_API void         FW_CALL fw_production_free(FwProduction prod);

/* Recursos */
FW_API void   FW_CALL fw_production_set_resource(FwProduction prod, const char *name, float amount);
FW_API float  FW_CALL fw_production_resource(FwProduction prod, const char *name);
FW_API void   FW_CALL fw_production_add_resource(FwProduction prod, const char *name, float amount);
FW_API FwBool FW_CALL fw_production_can_afford(FwProduction prod, const char *cost);   /* "oro:50,comida:1" */
FW_API FwBool FW_CALL fw_production_pay(FwProduction prod, const char *cost);         /* false: no cobra nada */

/* Catalogo y requisitos */
FW_API void        FW_CALL fw_production_define(FwProduction prod, const char *item, float seconds, const char *cost);
FW_API void        FW_CALL fw_production_require(FwProduction prod, const char *item, const char *needs);  /* "a,b" */
FW_API void        FW_CALL fw_production_unlock(FwProduction prod, const char *name);
FW_API void        FW_CALL fw_production_lock(FwProduction prod, const char *name);
FW_API int32_t     FW_CALL fw_production_unlocked(FwProduction prod, const char *name);   /* cuantas veces */
FW_API FwBool      FW_CALL fw_production_can_build(FwProduction prod, const char *item);
FW_API const char *FW_CALL fw_production_missing(FwProduction prod, const char *item);  /* "" o por que no */
FW_API float       FW_CALL fw_production_time(FwProduction prod, const char *item);
FW_API const char *FW_CALL fw_production_cost(FwProduction prod, const char *item);

/* Colas */
FW_API FwBool      FW_CALL fw_production_enqueue(FwProduction prod, int32_t queue, const char *item);
FW_API void        FW_CALL fw_production_cancel(FwProduction prod, int32_t queue, int32_t index);  /* devuelve */
FW_API void        FW_CALL fw_production_clear_queue(FwProduction prod, int32_t queue, FwBool refund);
FW_API int32_t     FW_CALL fw_production_queue_count(FwProduction prod, int32_t queue);
FW_API const char *FW_CALL fw_production_queue_item(FwProduction prod, int32_t queue, int32_t index);
FW_API float       FW_CALL fw_production_progress(FwProduction prod, int32_t queue);      /* 0..1 del primero */
FW_API void        FW_CALL fw_production_set_speed(FwProduction prod, int32_t queue, float multiplier);
FW_API void        FW_CALL fw_production_set_queue_limit(FwProduction prod, int32_t limit);  /* 5 */

/* Tiempo y terminados */
FW_API void        FW_CALL fw_production_update(FwProduction prod, float dt);
FW_API const char *FW_CALL fw_production_poll(FwProduction prod);           /* "" si no hay mas */
FW_API int32_t     FW_CALL fw_production_poll_queue(FwProduction prod);     /* de que cola salio */

/* Partidas */
FW_API FwBool FW_CALL fw_production_to_data(FwProduction prod, FwData data, const char *path);
FW_API FwBool FW_CALL fw_production_from_data(FwProduction prod, FwData data, const char *path);

FW_EXTERN_C_END
#endif
