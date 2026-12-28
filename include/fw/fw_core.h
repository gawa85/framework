/*
 * fw_core.h - Ciclo de vida y bucle principal.
 * Responsabilidad unica: arrancar, correr frames y apagar. Nada de dibujo.
 *
 *   if (!fw_init("Mi juego", 800, 600, FW_INIT_DEFAULT)) return 1;
 *   while (fw_frame()) {            // presenta, procesa eventos, limpia
 *       ...logica y dibujo...
 *   }
 *   fw_shutdown();
 */
#ifndef FW_CORE_H
#define FW_CORE_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_VERSION_MAJOR 0
#define FW_VERSION_MINOR 1
#define FW_VERSION_PATCH 0

/* Flags de fw_init (combinables con OR) */
#define FW_INIT_DEFAULT      0x0000u
#define FW_INIT_RESIZABLE    0x0001u
#define FW_INIT_FULLSCREEN   0x0002u
#define FW_INIT_BORDERLESS   0x0004u
#define FW_INIT_NO_VSYNC     0x0008u
#define FW_INIT_NO_AUDIO     0x0010u
#define FW_INIT_HIGH_DPI     0x0020u
#define FW_INIT_HEADLESS     0x0040u   /* backend nulo: tests sin ventana    */
#define FW_INIT_SHADERS      0x0080u   /* renderer GPU: fw_shader.h          */
#define FW_INIT_BLACKBOX     0x0100u   /* caja negra de cuelgues: fw_blackbox.h */

/* Niveles de log */
#define FW_LOG_DEBUG 0
#define FW_LOG_INFO  1
#define FW_LOG_WARN  2
#define FW_LOG_ERROR 3

/* Ciclo de vida ---------------------------------------------------------- */
FW_API FwBool      FW_CALL fw_init(const char *title, int32_t width, int32_t height, uint32_t flags);
FW_API void        FW_CALL fw_shutdown(void);
FW_API FwBool      FW_CALL fw_is_initialized(void);

/* Bucle principal -------------------------------------------------------- *
 * fw_frame(): presenta el frame anterior, espera segun FPS objetivo,
 * procesa eventos, actualiza input/tiempo y limpia la pantalla.
 * Devuelve FW_FALSE cuando hay que salir (cerrar ventana o fw_quit()).   */
FW_API FwBool      FW_CALL fw_frame(void);
FW_API void        FW_CALL fw_quit(void);          /* pide salir al final del frame */

/* Errores y log ---------------------------------------------------------- */
FW_API const char *FW_CALL fw_last_error(void);    /* "" si no hubo error  */
FW_API void        FW_CALL fw_clear_error(void);
FW_API void        FW_CALL fw_log(int32_t level, const char *message);
FW_API void        FW_CALL fw_set_log_level(int32_t min_level);

/* Info ------------------------------------------------------------------- */
FW_API const char *FW_CALL fw_version(void);       /* "0.1.0"              */
FW_API const char *FW_CALL fw_backend_name(void);  /* "sdl3", "null", ...  */

FW_EXTERN_C_END
#endif /* FW_CORE_H */
