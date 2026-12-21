/*
 * fw_profile.h - Cuanto tarda cada cosa (para optimizar mapas grandes, IA...).
 *
 * El motor se mide solo: cada subsistema (fisica, ui, caminos...), el
 * dibujado final (present) y el tiempo de tu juego entre frame y frame.
 * Tus partes se miden encerrandolas:
 *
 *   fw_profile_begin("ia");
 *   pensar_unidades();
 *   fw_profile_end();
 *
 * F1 muestra el resumen. Desde el codigo: fw_profile_ms("ia") es el
 * promedio por frame (ultimos ~10 frames) y fw_profile_max_ms("ia") el peor
 * del ultimo segundo. Nombres del motor: "frame", "juego", "present",
 * "espera" (el limite de FPS) y el de cada subsistema ("physics", "ui"...).
 * Se pueden anidar (hasta 16) y usar hasta 32 nombres propios.
 */
#ifndef FW_PROFILE_H
#define FW_PROFILE_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void  FW_CALL fw_profile_begin(const char *name);
FW_API void  FW_CALL fw_profile_end(void);
FW_API float FW_CALL fw_profile_ms(const char *name);       /* promedio por frame; 0 si no existe */
FW_API float FW_CALL fw_profile_max_ms(const char *name);   /* peor frame del ultimo segundo */

FW_EXTERN_C_END
#endif /* FW_PROFILE_H */
