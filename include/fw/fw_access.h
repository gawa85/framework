/*
 * fw_access.h - Accesibilidad: daltonismo, letra mas grande, menos temblor
 * y menos destellos. Opciones del jugador que el motor aplica solo.
 *
 *   fw_init("Juego", 640, 360, FW_INIT_SHADERS);           // el filtro usa un shader
 *   fw_access_set_colorblind(FW_COLORBLIND_DEUTAN, 1);      // corrige los colores
 *   fw_access_set_text_scale(1.5f);                         // toda fuente cargada, 50% mas grande
 *   fw_access_set_shake(0);                                 // sin temblores de camara
 *   fw_access_set_flashes(0.3f);                            // destellos y golpes de pantalla suaves
 *
 * Daltonismo: el filtro va sobre todo el frame (interfaz incluida). Corregir
 * corre los colores que esa persona confunde hacia los que si distingue;
 * simular (fw_access_simulate_colorblind) muestra como lo ve, para que quien
 * hace el juego revise que nada importante dependa solo del color. Sin
 * FW_INIT_SHADERS o sin una GPU que acepte el shader no hace nada.
 *
 * Letra: las fuentes de fw_font_load (y las que ya estaban cargadas) se
 * agrandan; fw_text_width y fw_text_height ya dan las medidas nuevas, asi
 * que la interfaz que mide antes de dibujar se acomoda sola. La letra de
 * depuracion no cambia.
 *
 * Temblor: multiplica fw_camera_shake. Destellos: multiplica fw_post_flash
 * (tambien los "flash" de las escenas) y los golpes de fw_effects_pulse.
 * fw_options guarda todo esto y lo pone en su pestana "Accesibilidad".
 */
#ifndef FW_ACCESS_H
#define FW_ACCESS_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_COLORBLIND_NONE   0
#define FW_COLORBLIND_PROTAN 1   /* no ve bien el rojo  */
#define FW_COLORBLIND_DEUTAN 2   /* no ve bien el verde (el mas comun) */
#define FW_COLORBLIND_TRITAN 3   /* no ve bien el azul  */

FW_API void    FW_CALL fw_access_set_colorblind(int32_t type, float strength);  /* corregir; 0..1 */
FW_API void    FW_CALL fw_access_simulate_colorblind(int32_t type);             /* ver como lo ve */
FW_API int32_t FW_CALL fw_access_colorblind(void);
FW_API FwBool  FW_CALL fw_access_simulating(void);
FW_API void    FW_CALL fw_access_set_text_scale(float scale);   /* 1 = normal (de 0.5 a 3) */
FW_API float   FW_CALL fw_access_text_scale(void);
FW_API void    FW_CALL fw_access_set_shake(float amount);       /* 0 = sin temblor, 1 = normal */
FW_API float   FW_CALL fw_access_shake(void);
FW_API void    FW_CALL fw_access_set_flashes(float amount);     /* 0 = sin destellos, 1 = normal */
FW_API float   FW_CALL fw_access_flashes(void);
FW_API void    FW_CALL fw_access_reset(void);                   /* todo normal */

FW_EXTERN_C_END
#endif /* FW_ACCESS_H */
