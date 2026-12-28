/*
 * fw_brain.h - Cerebros para la IA: estados con nombre y cuando cambiar.
 *
 * Un cerebro esta siempre en UN estado ("patrulla", "perseguir"...) y pasa
 * a otro cuando se cumple una condicion escrita en texto, con las mismas
 * reglas que los dialogos (== != < <= > >=, &&, ||, !, parentesis):
 *
 *   FwBrain cerebro = fw_brain_create("patrulla");
 *   fw_brain_add_transition(cerebro, "patrulla",  "perseguir", "ve");
 *   fw_brain_add_transition(cerebro, "perseguir", "buscar",    "!ve");
 *   fw_brain_add_transition(cerebro, "buscar",    "perseguir", "ve");
 *   fw_brain_add_transition(cerebro, "buscar",    "patrulla",  "time > 6");
 *   fw_brain_add_transition(cerebro, "*",         "huir",      "vida < 0.25");  // desde cualquiera
 *
 *   cada frame: se le cuenta lo que pasa y decide
 *   fw_brain_set_bool(cerebro, "ve", fw_senses_sees(ojos));
 *   fw_brain_set_number(cerebro, "vida", vida / vida_maxima);
 *   fw_brain_update(cerebro, dt);
 *   if (fw_brain_entered(cerebro) && fw_brain_is(cerebro, "perseguir")) gritar();
 *   if (fw_brain_is(cerebro, "perseguir")) ir_hacia(jugador);
 *
 * Las transiciones se revisan en el orden en que se agregaron y cambia una
 * sola vez por update. Variables que pone el cerebro solo: "time" (segundos
 * en el estado) y "random" (0..1, nuevo en cada update, de fw_random: para
 * decisiones al azar que se repiten igual en una partida grabada).
 * Las variables son un FwData (fw_brain_data): se pueden guardar o compartir.
 */
#ifndef FW_BRAIN_H
#define FW_BRAIN_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBrain FW_CALL fw_brain_create(const char *initial_state);
FW_API void    FW_CALL fw_brain_free(FwBrain brain);
FW_API FwBool  FW_CALL fw_brain_add_transition(FwBrain brain, const char *from, const char *to,
                                               const char *condition);   /* false: mal escrita */

/* Lo que sabe ------------------------------------------------------------------ */
FW_API void   FW_CALL fw_brain_set_number(FwBrain brain, const char *name, double value);
FW_API void   FW_CALL fw_brain_set_bool(FwBrain brain, const char *name, FwBool value);
FW_API double FW_CALL fw_brain_number(FwBrain brain, const char *name);
FW_API FwData FW_CALL fw_brain_data(FwBrain brain);                     /* sus variables */

/* Decidir ---------------------------------------------------------------------- */
FW_API void        FW_CALL fw_brain_update(FwBrain brain, float dt);
FW_API void        FW_CALL fw_brain_go(FwBrain brain, const char *state);   /* a mano, ya */
FW_API const char *FW_CALL fw_brain_state(FwBrain brain);
FW_API const char *FW_CALL fw_brain_previous(FwBrain brain);               /* "" si no hubo */
FW_API FwBool      FW_CALL fw_brain_is(FwBrain brain, const char *state);
FW_API FwBool      FW_CALL fw_brain_entered(FwBrain brain);   /* cambio en el ultimo update */
FW_API float       FW_CALL fw_brain_time(FwBrain brain);      /* segundos en el estado */

FW_EXTERN_C_END
#endif /* FW_BRAIN_H */
