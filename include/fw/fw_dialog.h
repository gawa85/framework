/* fw_dialog.h - Conversaciones con opciones, condiciones y variables.
 *
 * Una conversacion es un grafo de NODOS. Cada nodo tiene quien habla, un
 * texto y, o bien opciones para elegir, o bien a donde sigue. Se escriben
 * en un .json que se edita sin recompilar:
 *
 *   "curandera": { "speaker": "Curandera", "text": "Me faltan {faltan} hierbas.",
 *                  "choices": [
 *                     { "text": "Te ayudo", "to": "acepta", "do": "hierbas = 0" },
 *                     { "text": "Tengo oro", "if": "oro >= 10", "to": "compra" },
 *                     { "text": "Chau" } ] },          // sin "to": termina
 *   "saludo":    { "next": [ { "if": "ayudo", "to": "gracias" },
 *                            { "to": "curandera" } ] }  // sin texto: solo elige camino
 *
 * Condiciones ("if"): comparaciones (== != < <= > >=) entre variables,
 * numeros, 'textos', true y false, unidas con && y ||, con ! y parentesis.
 * Una variable sola vale si no es 0, false ni vacia.
 * Acciones ("do", al entrar a un nodo o elegir una opcion), separadas con ;
 *   x = 5      x = 'listo'      x += 1      x -= 10      emit abrir_tienda
 * 'emit' deja un evento que el juego lee con fw_dialog_next_event (para lo
 * que el dialogo no sabe hacer: abrir una tienda, dar un objeto).
 * En los textos, {x} se reemplaza por el valor de la variable x.
 *
 * Las variables son un FwData: se pueden compartir entre conversaciones y
 * con las misiones (fw_quest.h), y se guardan con la partida.
 *
 *   FwDialog charla = fw_dialog_create();
 *   fw_dialog_load(charla, fw_data_load("dialogos.json"), "curandera");
 *   fw_dialog_start(charla, "saludo");
 *   while (fw_dialog_is_active(charla)) ... fw_dialog_update(charla); fw_dialog_draw(charla, ...);
 */
#ifndef FW_DIALOG_H
#define FW_DIALOG_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwDialog FW_CALL fw_dialog_create(void);
FW_API void     FW_CALL fw_dialog_free(FwDialog dialog);

/* Contenido --------------------------------------------------------------------- */
/* Agrega (o reemplaza) los nodos del objeto en 'path' (una clave por nodo) */
FW_API FwBool  FW_CALL fw_dialog_load(FwDialog dialog, FwData data, const char *path);
FW_API void    FW_CALL fw_dialog_add_node(FwDialog dialog, const char *node, const char *speaker,
                                          const char *text);
FW_API void    FW_CALL fw_dialog_add_choice(FwDialog dialog, const char *node, const char *text,
                                            const char *to, const char *condition, const char *actions);
FW_API void    FW_CALL fw_dialog_add_next(FwDialog dialog, const char *node, const char *to,
                                          const char *condition);      /* el primero que se cumple */
FW_API void    FW_CALL fw_dialog_set_actions(FwDialog dialog, const char *node, const char *actions);
FW_API FwBool  FW_CALL fw_dialog_has_node(FwDialog dialog, const char *node);
/* Revisa destinos que no existen y condiciones mal escritas.
 * Devuelve cuantos problemas hay (fw_last_error dice el primero). */
FW_API int32_t FW_CALL fw_dialog_check_all(FwDialog dialog);

/* Variables --------------------------------------------------------------------- */
FW_API FwData FW_CALL fw_dialog_variables(FwDialog dialog);
FW_API void   FW_CALL fw_dialog_set_variables(FwDialog dialog, FwData variables);  /* compartidas: no las libera */
FW_API FwBool FW_CALL fw_dialog_test(FwDialog dialog, const char *condition);     /* para usar desde el juego */
FW_API void   FW_CALL fw_dialog_run(FwDialog dialog, const char *actions);

/* Conversacion en curso ---------------------------------------------------------- */
FW_API FwBool      FW_CALL fw_dialog_start(FwDialog dialog, const char *node);
FW_API void        FW_CALL fw_dialog_end(FwDialog dialog);
FW_API FwBool      FW_CALL fw_dialog_is_active(FwDialog dialog);
FW_API const char *FW_CALL fw_dialog_node(FwDialog dialog);             /* "" si no hay */
FW_API const char *FW_CALL fw_dialog_speaker(FwDialog dialog);
FW_API const char *FW_CALL fw_dialog_text(FwDialog dialog);             /* completo, con {x} reemplazadas */
/* Opciones que se cumplen ahora (las otras no se muestran) */
FW_API int32_t     FW_CALL fw_dialog_choice_count(FwDialog dialog);
FW_API const char *FW_CALL fw_dialog_choice_text(FwDialog dialog, int32_t index);
FW_API FwBool      FW_CALL fw_dialog_choose(FwDialog dialog, int32_t index);
/* Sin opciones: pasa al siguiente nodo (o termina). Si el texto se esta
 * escribiendo, primero lo muestra entero. Devuelve si sigue activa. */
FW_API FwBool      FW_CALL fw_dialog_advance(FwDialog dialog);
FW_API const char *FW_CALL fw_dialog_next_event(FwDialog dialog);       /* "" si no hay mas */

/* Texto que se va escribiendo ---------------------------------------------------- */
FW_API void        FW_CALL fw_dialog_set_speed(FwDialog dialog, float letters_per_second);  /* 0 = de una */
FW_API FwBool      FW_CALL fw_dialog_is_typing(FwDialog dialog);
FW_API const char *FW_CALL fw_dialog_visible_text(FwDialog dialog);     /* lo que ya se escribio */

/* Caja por defecto (fw_dialog_ui.c) ---------------------------------------------- *
 * fw_dialog_update: flechas o W/S eligen, Enter/Espacio/E avanzan o confirman,
 * 1..9 eligen directo, el mouse marca y el click confirma. Devuelve true si
 * uso la entrada este frame (el juego no deberia usarla).
 * fw_dialog_draw: caja con quien habla, el texto y las opciones, en
 * coordenadas de pantalla (llamar despues de fw_camera_reset).               */
FW_API FwBool  FW_CALL fw_dialog_update(FwDialog dialog);
FW_API void    FW_CALL fw_dialog_draw(FwDialog dialog, FwFont font, float x, float y, float width, float height);
FW_API int32_t FW_CALL fw_dialog_selected(FwDialog dialog);            /* opcion marcada */
FW_API void    FW_CALL fw_dialog_set_colors(FwColor box, FwColor text, FwColor speaker, FwColor selected);

FW_EXTERN_C_END
#endif /* FW_DIALOG_H */
