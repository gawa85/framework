/* fw_replay.h - Entrada simulada y partidas grabadas.
 *
 * SIMULAR: el juego (o una prueba) aprieta teclas y mueve el mouse por
 * codigo. Lo simulado entra en el proximo fw_frame por el mismo camino que
 * lo real: fw_is_key_down, fw_was_mouse_pressed, fw_action... no notan la
 * diferencia.
 *
 *   fw_input_simulate_key_tap(FW_KEY_SPACE);         // apretar y soltar
 *   fw_input_simulate_click(300, 200, FW_MOUSE_LEFT); // mover, apretar y soltar
 *
 * GRABAR Y REPETIR: una partida grabada guarda, frame por frame, la entrada,
 * el tiempo de cada frame (fw_delta, fw_time) y las semillas de
 * fw_random_randomize. Repetirla da exactamente la misma partida, aunque la
 * PC sea mas rapida o mas lenta: sirve para reproducir un error, para
 * demostraciones y para probar un juego sin manos.
 *
 *   fw_record_start("partida.rec");  ...jugar...  fw_record_stop();
 *   fw_replay_start("partida.rec");  // la entrada real se ignora hasta el final
 *
 * Sin tocar el juego, con variables de entorno:
 *   FW_RECORD=partida.rec   graba desde fw_init y guarda al cerrar
 *   FW_REPLAY=partida.rec   repite desde fw_init; al terminar sale solo (y
 *                           guarda FW_SCREENSHOT si se pidio)
 *
 * Una repeticion empezada a mitad del juego tiene que arrancar en el mismo
 * estado en que se empezo a grabar (por ejemplo, las dos al entrar al nivel).
 * Mientras se graba o se repite, fw_time cuenta el tiempo del juego (la suma
 * de los fw_delta sin escala), no el del reloj.                              */
#ifndef FW_REPLAY_H
#define FW_REPLAY_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Entrada simulada (posiciones del mouse en coordenadas logicas, como fw_mouse_x) */
FW_API void    FW_CALL fw_input_simulate_key(int32_t key, FwBool down);
FW_API void    FW_CALL fw_input_simulate_key_tap(int32_t key);   /* apretada este frame, suelta el proximo */
FW_API void    FW_CALL fw_input_simulate_mouse_move(float x, float y);
FW_API void    FW_CALL fw_input_simulate_mouse_button(int32_t button, FwBool down);
FW_API void    FW_CALL fw_input_simulate_click(float x, float y, int32_t button);
FW_API void    FW_CALL fw_input_simulate_wheel(float amount);
FW_API void    FW_CALL fw_input_simulate_text(const char *text);  /* UTF-8, hasta 31 bytes */
FW_API void    FW_CALL fw_input_simulate_pad_button(int32_t pad, int32_t button, FwBool down);
FW_API void    FW_CALL fw_input_simulate_pad_axis(int32_t pad, int32_t axis, float value);
FW_API int32_t FW_CALL fw_input_simulate_pending(void);          /* eventos que faltan entregar */

/* Grabar */
FW_API FwBool  FW_CALL fw_record_start(const char *path);
FW_API FwBool  FW_CALL fw_record_stop(void);                     /* guarda el archivo */
FW_API FwBool  FW_CALL fw_record_is_active(void);
FW_API int64_t FW_CALL fw_record_frames(void);                   /* frames grabados hasta ahora */

/* Repetir */
FW_API FwBool  FW_CALL fw_replay_start(const char *path);
FW_API void    FW_CALL fw_replay_stop(void);                     /* vuelve la entrada real */
FW_API FwBool  FW_CALL fw_replay_is_active(void);
FW_API FwBool  FW_CALL fw_replay_finished(void);                 /* llego al final (y no se paro antes) */
FW_API int64_t FW_CALL fw_replay_frame(void);                    /* frame actual, desde 0 */
FW_API int64_t FW_CALL fw_replay_length(void);                   /* frames de la grabacion */
/* La entrada real no le llega al juego mientras se repite. Esta es la tecla
 * real apretada en este frame (FW_KEY_UNKNOWN si ninguna), para cortar:
 *   if (fw_replay_live_key() == FW_KEY_ESCAPE) fw_replay_stop();          */
FW_API int32_t FW_CALL fw_replay_live_key(void);

FW_EXTERN_C_END
#endif /* FW_REPLAY_H */
