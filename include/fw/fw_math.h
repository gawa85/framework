/*
 * fw_math.h - Ayudas de movimiento para no pelear con trigonometria.
 * Angulos en grados: 0 = derecha, 90 = abajo (como la pantalla).
 * Las funciones que darian dos valores vienen en pares _x / _y.
 */
#ifndef FW_MATH_H
#define FW_MATH_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API float FW_CALL fw_lerp(float a, float b, float t);              /* a + (b-a)*t */
FW_API float FW_CALL fw_clamp(float value, float min, float max);
FW_API float FW_CALL fw_distance(float x1, float y1, float x2, float y2);
FW_API float FW_CALL fw_angle_to(float x1, float y1, float x2, float y2);   /* grados */
FW_API float FW_CALL fw_dir_x(float angle_deg);                       /* cos: paso en x para ese angulo */
FW_API float FW_CALL fw_dir_y(float angle_deg);                       /* sin */
/* Cuanto hay que girar de 'from' a 'to' por el lado corto: de -180 a 180. */
FW_API float FW_CALL fw_angle_difference(float from, float to);
/* Girar hacia un angulo sin pasar de max_step grados (por el lado corto):
 *   mira = fw_rotate_towards(mira, fw_angle_to(x, y, hx, hy), 120 * fw_delta()); */
FW_API float FW_CALL fw_rotate_towards(float angle, float target, float max_step);

/* Avanzar hacia un objetivo sin pasarse (max_step = velocidad * fw_delta()).
 *   x2 = fw_move_towards_x(x, y, tx, ty, vel * fw_delta());
 *   y  = fw_move_towards_y(x, y, tx, ty, vel * fw_delta());  x = x2;      */
FW_API float FW_CALL fw_move_towards(float current, float target, float max_step);
FW_API float FW_CALL fw_move_towards_x(float x, float y, float target_x, float target_y, float max_step);
FW_API float FW_CALL fw_move_towards_y(float x, float y, float target_x, float target_y, float max_step);

/* Camara que sigue un punto con suavidad (speed 0 = instantaneo, 5 = suave).
 * Mantiene el zoom y la rotacion actuales. Patron tipico por frame:
 *   fw_camera_follow(jugador_x, jugador_y, 5);   // mundo con camara
 *   ...dibujar el mundo...
 *   fw_camera_reset();                           // HUD en coords de pantalla
 *   ...dibujar el HUD...
 * fw_camera_x/y/zoom dan la ultima camara usada (para cambiar el zoom:
 *   fw_camera_set(fw_camera_x(), fw_camera_y(), nuevo_zoom, 0)).          */
FW_API void  FW_CALL fw_camera_follow(float x, float y, float speed);
/* Limites del mundo: la camara nunca muestra afuera de este rectangulo
 * (mapa mas grande que la pantalla). Si el mundo es mas chico que la vista,
 * se centra. w <= 0 quita los limites. */
FW_API void  FW_CALL fw_camera_set_bounds(float x, float y, float w, float h);
FW_API float FW_CALL fw_camera_x(void);
FW_API float FW_CALL fw_camera_y(void);
FW_API float FW_CALL fw_camera_zoom(void);
/* Mover la camara con el mouse (estrategia): llamar cada frame, despues de
 * fw_camera_set/follow. edge: si el mouse esta a menos de margin pixeles del
 * borde de la pantalla, corre speed pixeles por segundo hacia ese lado.
 * drag: mientras button esta apretado, arrastrar mueve el mapa.
 * Las dos vuelven a prender la ultima camara (si se apago con
 * fw_camera_reset para dibujar la interfaz): no hace falta fw_camera_set
 * en cada frame. Respetan fw_camera_set_bounds.                        */
FW_API void  FW_CALL fw_camera_edge_scroll(float speed, float margin);
/* Zona muerta para fw_camera_follow: el objetivo se mueve dentro de un
 * rectangulo de w x h (centrado) sin que la camara lo siga. 0 = sin zona. */
FW_API void   FW_CALL fw_camera_set_deadzone(float w, float h);
/* Temblor (golpes, explosiones): 'strength' pixeles que se apagan en 'seconds'.
 * No cambia fw_camera_x/y: solo lo que se ve. */
FW_API void   FW_CALL fw_camera_shake(float strength, float seconds);
FW_API FwBool FW_CALL fw_camera_is_shaking(void);
FW_API void  FW_CALL fw_camera_drag(int32_t button);

FW_EXTERN_C_END
#endif /* FW_MATH_H */
