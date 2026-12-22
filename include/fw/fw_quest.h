/* fw_quest.h - Misiones: titulo, objetivo con contador y estado.
 *
 * El estado vive en un FwData (el mismo de los dialogos y la partida), en
 *   quests.<id>.state     "active", "ready" (objetivo cumplido), "done", "failed"
 *   quests.<id>.progress  cuanto lleva
 * asi un dialogo la puede empezar o preguntar por ella:
 *   "do": "quests.hierbas.state = 'active'"
 *   "if": "quests.hierbas.state == 'ready'"
 * y al guardar la partida se guardan las misiones.
 *
 *   FwQuests misiones = fw_quests_create(estado);            // 0: datos propios
 *   fw_quest_define(misiones, "hierbas", "Hierbas", "Junta hierbas del bosque", 3);
 *   fw_quest_advance(misiones, "hierbas", 1);                // 3 de 3: queda "ready"
 *   const char *cambio = fw_quests_next_change(misiones);    // "hierbas" (para avisar)
 *
 * Los cambios (desde el juego o desde un dialogo) se notan al empezar el
 * frame siguiente: ahi el contador lleno pasa a "ready" y se avisa. */
#ifndef FW_QUEST_H
#define FW_QUEST_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_QUEST_NONE   0   /* no empezo */
#define FW_QUEST_ACTIVE 1
#define FW_QUEST_READY  2   /* objetivo cumplido: falta entregarla */
#define FW_QUEST_DONE   3
#define FW_QUEST_FAILED 4

FW_API FwQuests FW_CALL fw_quests_create(FwData state);
FW_API void     FW_CALL fw_quests_free(FwQuests quests);
FW_API FwData   FW_CALL fw_quests_data(FwQuests quests);

/* goal: cuantas cosas hacen falta (0: se cumple a mano con fw_quest_complete) */
FW_API void FW_CALL fw_quest_define(FwQuests quests, const char *id, const char *title,
                                    const char *description, int32_t goal);

FW_API FwBool FW_CALL fw_quest_start(FwQuests quests, const char *id);      /* de nuevo si fallo */
FW_API void   FW_CALL fw_quest_advance(FwQuests quests, const char *id, int32_t amount);  /* solo activa */
FW_API FwBool FW_CALL fw_quest_complete(FwQuests quests, const char *id);   /* activa o lista */
FW_API void   FW_CALL fw_quest_fail(FwQuests quests, const char *id);

FW_API int32_t     FW_CALL fw_quest_state(FwQuests quests, const char *id);
FW_API int32_t     FW_CALL fw_quest_progress(FwQuests quests, const char *id);
FW_API int32_t     FW_CALL fw_quest_goal(FwQuests quests, const char *id);
FW_API const char *FW_CALL fw_quest_title(FwQuests quests, const char *id);
FW_API const char *FW_CALL fw_quest_description(FwQuests quests, const char *id);

/* Diario: las definidas, en orden */
FW_API int32_t     FW_CALL fw_quest_count(FwQuests quests);
FW_API const char *FW_CALL fw_quest_id(FwQuests quests, int32_t index);
FW_API const char *FW_CALL fw_quests_next_change(FwQuests quests);          /* "" si no hay mas */

FW_EXTERN_C_END
#endif /* FW_QUEST_H */
