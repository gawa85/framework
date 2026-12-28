/*
 * fw_loader.h - Pantalla de carga: los recursos se cargan de a poco.
 *
 * En vez de cargar todo de golpe (y que la ventana se congele), el juego
 * anota lo que necesita y el motor lo va cargando en cada frame, sin pasar
 * de unos milisegundos. Mientras tanto el juego dibuja su pantalla de carga.
 *
 *   fw_loader_add(FW_LOAD_TEXTURE, "assets/heroe.png");
 *   fw_loader_add(FW_LOAD_SOUND, "assets/espada.wav");
 *   fw_loader_add_font("assets/letra.ttf", 16);
 *   fw_loader_add_step("generar mazmorra");        // trabajo propio del juego
 *   fw_loader_start();
 *   while (fw_frame()) {
 *       if (fw_loader_loading()) {
 *           if (fw_loader_step_pending("generar mazmorra")) {
 *               generar_mazmorra();
 *               fw_loader_step_done();
 *           }
 *           fw_loader_draw(FW_NONE, "Cargando...");   // o una propia
 *           continue;
 *       }
 *       heroe = fw_loader_texture("assets/heroe.png");   // ya cargada
 *       ...
 *   }
 *
 * Lo cargado es del juego (se libera con fw_texture_free, etc.). Mientras
 * se graba o repite una partida (fw_replay.h) carga un recurso por frame,
 * asi la pantalla dura siempre lo mismo y la repeticion no cambia.
 * fw_loader_set_min_time evita que la pantalla aparezca y desaparezca.
 */
#ifndef FW_LOADER_H
#define FW_LOADER_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_LOAD_TEXTURE 0
#define FW_LOAD_SOUND   1
#define FW_LOAD_MUSIC   2
#define FW_LOAD_DATA    3
#define FW_LOAD_LANG    4     /* textos (fw_lang_load) */
#define FW_LOAD_FONT    5     /* con fw_loader_add_font */
#define FW_LOAD_STEP    6     /* con fw_loader_add_step */

FW_API void    FW_CALL fw_loader_add(int32_t kind, const char *path);
FW_API void    FW_CALL fw_loader_add_font(const char *path, float size_px);
FW_API void    FW_CALL fw_loader_add_step(const char *name);
FW_API void    FW_CALL fw_loader_start(void);
FW_API void    FW_CALL fw_loader_clear(void);                     /* olvida la lista (no libera) */
FW_API void    FW_CALL fw_loader_set_budget(float ms);            /* por frame (12); 0 = uno por frame */
FW_API void    FW_CALL fw_loader_set_min_time(float seconds);     /* la pantalla dura al menos esto */

FW_API FwBool  FW_CALL fw_loader_loading(void);                   /* empezo y no termino */
FW_API FwBool  FW_CALL fw_loader_done(void);
FW_API float   FW_CALL fw_loader_progress(void);                  /* 0..1 */
FW_API int32_t FW_CALL fw_loader_count(void);
FW_API int32_t FW_CALL fw_loader_loaded(void);
FW_API const char *FW_CALL fw_loader_current(void);               /* lo que se carga ahora ("" si nada) */
FW_API int32_t FW_CALL fw_loader_failed(void);
FW_API const char *FW_CALL fw_loader_failed_path(int32_t index);

/* Pasos propios: el cargador se detiene en ellos hasta que el juego avisa */
FW_API FwBool  FW_CALL fw_loader_step_pending(const char *name);
FW_API void    FW_CALL fw_loader_step_done(void);

/* Lo cargado (FW_NONE si no esta o fallo) */
FW_API FwTexture FW_CALL fw_loader_texture(const char *path);
FW_API FwSound   FW_CALL fw_loader_sound(const char *path);
FW_API FwMusic   FW_CALL fw_loader_music(const char *path);
FW_API FwData    FW_CALL fw_loader_data(const char *path);
FW_API FwFont    FW_CALL fw_loader_font(const char *path, float size_px);

/* Una pantalla de carga lista: titulo, barra, porcentaje y archivo actual.
 * font FW_NONE usa la letra de depuracion. */
FW_API void    FW_CALL fw_loader_draw(FwFont font, const char *title);

FW_EXTERN_C_END
#endif /* FW_LOADER_H */
