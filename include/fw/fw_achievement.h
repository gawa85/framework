/*
 * fw_achievement.h - Logros y contadores del jugador.
 *
 * Los contadores juntan lo que pasa en todas las partidas ("enemigos
 * muertos", "metros caminados", "mejor tiempo"); los logros se ganan a mano
 * o solos cuando un contador llega a la meta. Todo se guarda en logros.json
 * (carpeta de fw_savegame_set_folder), aparte de las partidas.
 *
 *   fw_achievement_add("primera_sangre", "Primera sangre", "Mata a un enemigo", 1, FW_FALSE);
 *   fw_achievement_add("carnicero", "@logros.carnicero", "@logros.carnicero_d", 100, FW_FALSE);
 *   fw_achievement_bind_counter("carnicero", "muertes");   // se gana con 100 muertes
 *   fw_achievement_load();
 *   ...
 *   fw_counter_add("muertes", 1);
 *   fw_achievement_unlock("primera_sangre");
 *   ...
 *   fw_achievement_draw_toasts(letra);     // el aviso en la esquina, cada frame
 *
 * Un nombre o descripcion con "@" adelante sale de fw_lang (fw_tr). Los
 * ocultos se ven como "???" hasta ganarlos. fw_achievement_menu muestra la
 * lista con fw_ui. Se guarda solo al ganar un logro y al llamar a
 * fw_achievement_save. En una repeticion no se lee ni escribe el archivo.
 * Una plataforma (Steam, consolas) puede enterarse a traves del backend.
 */
#ifndef FW_ACHIEVEMENT_H
#define FW_ACHIEVEMENT_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Contadores (se suman entre partidas) */
FW_API void    FW_CALL fw_counter_add(const char *name, double amount);
FW_API void    FW_CALL fw_counter_set(const char *name, double value);
FW_API void    FW_CALL fw_counter_max(const char *name, double value);   /* guarda si es mayor (record) */
FW_API void    FW_CALL fw_counter_min(const char *name, double value);   /* guarda si es menor (mejor tiempo) */
FW_API double  FW_CALL fw_counter_get(const char *name);
FW_API FwBool  FW_CALL fw_counter_has(const char *name);

/* Logros */
FW_API void    FW_CALL fw_achievement_add(const char *id, const char *name, const char *description,
                                          double goal, FwBool hidden);
FW_API void    FW_CALL fw_achievement_bind_counter(const char *id, const char *counter);
FW_API FwBool  FW_CALL fw_achievement_unlock(const char *id);          /* true si recien se gano */
FW_API FwBool  FW_CALL fw_achievement_unlocked(const char *id);
FW_API float   FW_CALL fw_achievement_progress(const char *id);        /* 0..1 */
FW_API int32_t FW_CALL fw_achievement_count(void);
FW_API int32_t FW_CALL fw_achievement_unlocked_count(void);
FW_API const char *FW_CALL fw_achievement_id(int32_t index);
FW_API const char *FW_CALL fw_achievement_name(const char *id);        /* "???" si es oculto y no se gano */
FW_API const char *FW_CALL fw_achievement_description(const char *id);
FW_API const char *FW_CALL fw_achievement_just_unlocked(void);         /* uno por llamada; "" si no hay */
FW_API void    FW_CALL fw_achievement_reset(void);                     /* borra logros y contadores */

FW_API FwBool  FW_CALL fw_achievement_load(void);
FW_API FwBool  FW_CALL fw_achievement_save(void);
FW_API void    FW_CALL fw_achievement_draw_toasts(FwFont font);        /* avisos de "logro ganado" */
FW_API FwBool  FW_CALL fw_achievement_menu(const char *title);         /* lista; true al cerrar */

FW_EXTERN_C_END
#endif /* FW_ACHIEVEMENT_H */
