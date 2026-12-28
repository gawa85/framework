/*
 * fw_blackbox.h - Caja negra: cuando el juego se cae o se cuelga, deja un
 * informe para encontrar el error.
 *
 * Con FW_INIT_BLACKBOX el motor graba la partida desde el principio (solo
 * la entrada: pesa poco, unos 4 MB por hora) y vigila. Si el programa se
 * cae (acceso invalido a memoria, division por cero, abort) o deja de
 * terminar frames por un rato, escribe en la carpeta de la caja negra:
 *   informe.txt  motivo, frame, la pila de llamadas (con el comando de
 *                addr2line para ver archivo y linea), el ultimo error, los
 *                ultimos mensajes del log y las notas del juego
 *   partida.rec  la partida entera: FW_REPLAY=partida.rec la repite igual,
 *                hasta el momento del problema
 *
 *   fw_init("Mi juego", 960, 540, FW_INIT_BLACKBOX);
 *   if (fw_blackbox_pending())               // la vez anterior termino mal
 *       mostrar(fw_blackbox_pending_text()), fw_blackbox_dismiss();
 *   fw_blackbox_note("nivel", "catacumbas 2");
 *   if (tecla_informar) fw_blackbox_report("el jugador aviso un problema");
 *
 * La carpeta es "cajanegra" en la carpeta de trabajo (fw_blackbox_set_folder
 * la cambia). Repitiendo una partida no se graba otra ni hay informe pendiente.
 * Las pilas y la vigilancia estan en Windows; en otros sistemas el informe
 * sale sin pila.
 *
 * Las caidas de C las atrapa el motor. En Python y Pascal los errores los
 * atrapa el lenguaje: envolver el juego en try y llamar a fw_blackbox_report
 * con el texto del error (los ejemplos muestran como).
 */
#ifndef FW_BLACKBOX_H
#define FW_BLACKBOX_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBool      FW_CALL fw_blackbox_start(void);       /* sin FW_INIT_BLACKBOX: graba desde aca */
FW_API void        FW_CALL fw_blackbox_stop(void);
FW_API FwBool      FW_CALL fw_blackbox_running(void);
FW_API void        FW_CALL fw_blackbox_set_folder(const char *folder);
FW_API const char *FW_CALL fw_blackbox_folder(void);
FW_API void        FW_CALL fw_blackbox_set_hang_seconds(float seconds);   /* 10; 0 = no vigilar */
FW_API void        FW_CALL fw_blackbox_note(const char *key, const char *value);   /* va al informe */
FW_API FwBool      FW_CALL fw_blackbox_report(const char *reason);          /* informe ya mismo */
FW_API FwBool      FW_CALL fw_blackbox_pending(void);          /* hay un informe de la vez anterior */
FW_API const char *FW_CALL fw_blackbox_pending_text(void);
FW_API void        FW_CALL fw_blackbox_dismiss(void);          /* visto: pasa a informe_visto.txt */

FW_EXTERN_C_END
#endif /* FW_BLACKBOX_H */
