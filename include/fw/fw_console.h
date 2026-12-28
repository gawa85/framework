/*
 * fw_console.h - Consola de comandos y variables ajustables en vivo.
 *
 * Con la tecla de arriba a la izquierda (la de º o `, FW_KEY_GRAVE) se abre
 * una consola arriba de la pantalla. Mientras esta abierta el juego no ve el
 * teclado. Se escribe un comando y Enter:
 *
 *   velocidad 2        cambia una variable (fw_cvar_add)
 *   velocidad          muestra cuanto vale y para que sirve
 *   dar espada 3       un comando del juego (fw_console_add_command)
 *   ayuda  vars  limpiar  tiempo 0.5  depurar  eco hola  salir   (del motor)
 *
 * Flechas arriba/abajo: comandos anteriores. Tab: completa. Re Pag / Av Pag
 * o la ruedita: mirar lo de antes. Esc: cerrar. Los avisos y errores del
 * motor tambien aparecen aca.
 *
 * Los comandos del juego se leen despues de fw_frame, sin funciones de
 * vuelta (igual desde C, Python y Pascal):
 *
 *   fw_console_add_command("dar", "dar <cosa> [cantidad]");
 *   while (fw_console_next()) {
 *       if (!strcmp(fw_console_command(), "dar"))
 *           dar(fw_console_arg(1), (int)fw_console_arg_number(2, 1));
 *   }
 *
 * Las variables: numeros con minimo y maximo, o texto. Con fw_cvar_set_file
 * se guardan solas cuando cambian y se cargan al agregarlas. Repitiendo una
 * partida no se carga ni se guarda el archivo (la repeticion da siempre lo
 * mismo); lo escrito en la consola si se graba y se repite.
 */
#ifndef FW_CONSOLE_H
#define FW_CONSOLE_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Consola */
FW_API void        FW_CALL fw_console_set_key(int32_t key);       /* FW_KEY_GRAVE; 0 = sin tecla */
FW_API void        FW_CALL fw_console_set_open(FwBool open);
FW_API FwBool      FW_CALL fw_console_is_open(void);
FW_API void        FW_CALL fw_console_print(const char *text);
FW_API void        FW_CALL fw_console_clear(void);
FW_API int32_t     FW_CALL fw_console_line_count(void);
FW_API const char *FW_CALL fw_console_line(int32_t index);         /* 0 = la mas vieja */
FW_API void        FW_CALL fw_console_run(const char *line);        /* como si se escribiera */

/* Comandos del juego */
FW_API FwBool      FW_CALL fw_console_add_command(const char *name, const char *help);
FW_API FwBool      FW_CALL fw_console_next(void);                   /* hay otro comando para leer */
FW_API const char *FW_CALL fw_console_command(void);                /* su nombre (= arg 0) */
FW_API int32_t     FW_CALL fw_console_arg_count(void);              /* contando el nombre */
FW_API const char *FW_CALL fw_console_arg(int32_t index);           /* "" si no hay */
FW_API float       FW_CALL fw_console_arg_number(int32_t index, float fallback);

/* Variables */
FW_API FwBool      FW_CALL fw_cvar_add(const char *name, float value, float min, float max,
                                       const char *help);
FW_API FwBool      FW_CALL fw_cvar_add_text(const char *name, const char *value, const char *help);
FW_API float       FW_CALL fw_cvar_get(const char *name);
FW_API const char *FW_CALL fw_cvar_get_text(const char *name);
FW_API void        FW_CALL fw_cvar_set(const char *name, float value);        /* recorta a min..max */
FW_API void        FW_CALL fw_cvar_set_text(const char *name, const char *value);
FW_API FwBool      FW_CALL fw_cvar_changed(const char *name);   /* cambio en este frame */
FW_API void        FW_CALL fw_cvar_reset(const char *name);     /* al valor con que se agrego */
FW_API FwBool      FW_CALL fw_cvar_set_file(const char *path);  /* carga lo que haya; guarda al cambiar */

FW_EXTERN_C_END
#endif /* FW_CONSOLE_H */
