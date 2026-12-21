/*
 * fw_script.h - Scripting con Lua 5.4 (incluido en fw.dll, sin instalar nada).
 *
 * Desde Lua se puede llamar a TODAS las funciones fw_* y usar las constantes
 * FW_*, con los mismos nombres que en C, Python y Pascal (menos fw_init,
 * fw_frame, fw_shutdown y fw_script_*, que son del programa anfitrion).
 *
 *   fw_script_load("logica.lua");          // corre el archivo
 *   fw_script_watch(FW_TRUE);              // si se guarda de nuevo, se recarga solo
 *   fw_script_set_number("velocidad", 200);
 *   // cada frame:
 *   fw_script_push_number(fw_delta());
 *   fw_script_call("actualizar");          // function actualizar(dt) ... end
 *   fw_script_call("dibujar");
 *
 * El script le avisa cosas al programa con fw_emit("texto"):
 *   while (fw_script_poll()) usar(fw_script_message());
 *
 * Un error en el script no corta el juego: se informa en el log y en
 * fw_last_error, y la funcion devuelve falso. Lua no tiene io/os/debug
 * (solo os.clock, os.time, os.date); require busca al lado del script.
 */
#ifndef FW_SCRIPT_H
#define FW_SCRIPT_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBool      FW_CALL fw_script_load(const char *path);     /* corre un archivo .lua */
FW_API FwBool      FW_CALL fw_script_run(const char *code);      /* corre codigo suelto */
FW_API void        FW_CALL fw_script_watch(FwBool enabled);      /* recargar al cambiar el archivo */
FW_API FwBool      FW_CALL fw_script_reloaded(void);             /* se recargo en este frame */
FW_API void        FW_CALL fw_script_reset(void);                /* borra todo (Lua nuevo) */

/* Llamar funciones de Lua: primero los argumentos, despues la llamada. */
FW_API void        FW_CALL fw_script_push_number(double value);
FW_API void        FW_CALL fw_script_push_text(const char *text);
FW_API void        FW_CALL fw_script_push_bool(FwBool value);
FW_API FwBool      FW_CALL fw_script_call(const char *function); /* falso si no existe o fallo */
FW_API double      FW_CALL fw_script_result_number(void);        /* primer valor devuelto */
FW_API const char *FW_CALL fw_script_result_text(void);

/* Variables globales; el nombre puede tener puntos: "jugador.vida" */
FW_API FwBool      FW_CALL fw_script_has(const char *name);
FW_API void        FW_CALL fw_script_set_number(const char *name, double value);
FW_API void        FW_CALL fw_script_set_text(const char *name, const char *text);
FW_API double      FW_CALL fw_script_get_number(const char *name, double fallback);
FW_API const char *FW_CALL fw_script_get_text(const char *name);  /* "" si no hay */

/* Mensajes del script (fw_emit en Lua) */
FW_API FwBool      FW_CALL fw_script_poll(void);
FW_API const char *FW_CALL fw_script_message(void);

FW_EXTERN_C_END
#endif /* FW_SCRIPT_H */
