/*
 * fw_senses.h - Lo que un enemigo ve y oye, y lo que recuerda.
 *
 * VER: un cono hacia donde mira (alcance y angulo) que las paredes del mapa
 * tapan. Muy cerca (fw_senses_set_near) te nota aunque estes de espaldas.
 * OIR: los ruidos del mundo (fw_senses_noise: un paso, un golpe, una
 * puerta) llegan hasta su radio por el oido de cada uno.
 * RECORDAR: donde te vio u oyo por ultima vez, y hace cuanto.
 * SOSPECHAR: la "alerta" sube de a poco mientras te ve (mas rapido cuanto
 * mas cerca) y baja cuando no; recien en 1 esta seguro. Asi hay tiempo de
 * esconderse, como en los juegos de sigilo.
 *
 *   FwSenses ojos = fw_senses_create(120, 90, 1);     // 120 px, 90 grados, oido normal
 *   fw_senses_set_walls(ojos, mapa, "#");
 *   cada frame:
 *   fw_senses_update(ojos, x, y, mira_grados, jugador_x, jugador_y, dt);
 *   if (fw_senses_alerted(ojos)) perseguir();
 *   else if (fw_senses_remembers(ojos)) ir_a(fw_senses_last_x(ojos), fw_senses_last_y(ojos));
 *
 *   y cuando el jugador hace ruido:
 *   fw_senses_noise(jugador_x, jugador_y, corriendo ? 120 : 40);
 *
 * Con un cerebro (fw_brain) se conectan asi:
 *   fw_brain_set_bool(cerebro, "ve", fw_senses_sees(ojos));
 *   fw_brain_set_number(cerebro, "alerta", fw_senses_awareness(ojos));
 */
#ifndef FW_SENSES_H
#define FW_SENSES_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwSenses FW_CALL fw_senses_create(float view_range, float view_angle_deg, float hearing);
FW_API void     FW_CALL fw_senses_free(FwSenses senses);
FW_API void     FW_CALL fw_senses_set_walls(FwSenses senses, FwGrid grid, const char *opaque);
FW_API void     FW_CALL fw_senses_set_near(FwSenses senses, float radius);       /* 0 = no */
FW_API void     FW_CALL fw_senses_set_memory(FwSenses senses, float seconds);    /* 8 */
FW_API void     FW_CALL fw_senses_set_alert_speed(FwSenses senses, float rise, float fall);  /* 1.5 y 0.25 por segundo */
FW_API void     FW_CALL fw_senses_set_view(FwSenses senses, float view_range, float view_angle_deg);

/* Cada frame, con donde esta, hacia donde mira y donde esta lo que busca */
FW_API void  FW_CALL fw_senses_update(FwSenses senses, float x, float y, float facing_deg,
                                      float target_x, float target_y, float dt);
FW_API FwBool FW_CALL fw_senses_sees(FwSenses senses);       /* lo ve ahora */
FW_API FwBool FW_CALL fw_senses_heard(FwSenses senses);      /* oyo algo en este update */
FW_API float  FW_CALL fw_senses_awareness(FwSenses senses);  /* 0 tranquilo .. 1 seguro */
FW_API FwBool FW_CALL fw_senses_alerted(FwSenses senses);    /* alerta en 1 */
FW_API FwBool FW_CALL fw_senses_remembers(FwSenses senses);  /* sabe donde buscar */
FW_API float  FW_CALL fw_senses_last_x(FwSenses senses);     /* ultimo lugar visto u oido */
FW_API float  FW_CALL fw_senses_last_y(FwSenses senses);
FW_API float  FW_CALL fw_senses_last_age(FwSenses senses);   /* segundos; -1 = nunca */
FW_API void   FW_CALL fw_senses_forget(FwSenses senses);

/* Ruidos: duran hasta el proximo frame, los oye quien este dentro del radio */
FW_API void  FW_CALL fw_senses_noise(float x, float y, float radius);
/* Para depurar: el cono (tapado por las paredes) con la alerta como color */
FW_API void  FW_CALL fw_senses_draw(FwSenses senses, float x, float y, float facing_deg, FwColor color);

FW_EXTERN_C_END
#endif /* FW_SENSES_H */
