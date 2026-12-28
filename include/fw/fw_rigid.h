/* fw_rigid.h - Fisica de cuerpos rigidos: giran, se apilan, rebotan y se unen.
 *
 * Para cajas que caen y se apilan, pelotas, autos con ruedas, puentes de
 * soga, pendulos, ragdolls o catapultas. (fw_body sigue siendo lo mejor para
 * el personaje de un plataformas: cajas que no giran, saltos con coyote...).
 *
 *   fw_rigid_set_gravity(0, 900);
 *   FwRigid piso = fw_rigid_box(240, 260, 480, 20, 0);   // densidad 0 = fijo
 *   FwRigid caja = fw_rigid_box(240, 40, 24, 24, 1);
 *   FwRigid bola = fw_rigid_circle(200, 0, 10, 1);
 *   while (fw_frame()) {
 *       fw_rigid_draw(caja, relleno, borde);   // o fw_draw_texture_ex con
 *       ...                                    // fw_rigid_angle(caja)
 *   }
 *
 * Las posiciones son del CENTRO del cuerpo, en pixeles; los angulos en
 * grados (como fw_draw_texture_ex). La masa es densidad * area / (32 * 32):
 * una caja de 32x32 con densidad 1 pesa 1. fw mueve todo solo al principio
 * de cada frame (o en cada paso fijo con fw_set_fixed_step), con pasos
 * internos de 1/120 s; con la misma entrada da siempre lo mismo.
 *
 * Uniones (FwJoint): unen dos cuerpos (0 = el mundo, un punto fijo).
 *  - pin: los dos cuerpos giran alrededor de un punto en comun (bisagras,
 *    ruedas, pendulos). Con motor gira solo (las ruedas de un auto).
 *  - distance: mantiene la distancia entre dos puntos (una barra); con
 *    resorte rebota; como soga solo impide alejarse.
 *  - mouse: arrastra un cuerpo hacia un punto, con fuerza limitada.
 * Una union con fw_joint_set_break_force se rompe si tiran demasiado.
 */
#ifndef FW_RIGID_H
#define FW_RIGID_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* ---- El mundo ---------------------------------------------------------- */
FW_API void    FW_CALL fw_rigid_set_gravity(float gx, float gy);
FW_API void    FW_CALL fw_rigid_set_iterations(int32_t iterations);   /* 8 por defecto: mas = pilas mas firmes */
FW_API void    FW_CALL fw_rigid_set_paused(FwBool paused);
FW_API void    FW_CALL fw_rigid_clear(void);                           /* borra todos los cuerpos y uniones */
FW_API int32_t FW_CALL fw_rigid_count(void);
/* Cajas fijas para los tiles distintos de 0 de una capa (une los tiles
 * seguidos de cada fila). Devuelve cuantos cuerpos hizo. */
FW_API int32_t FW_CALL fw_rigid_add_tilemap(FwTilemap map, int32_t layer);

/* ---- Cuerpos (densidad 0 = fijo, no se mueve nunca) --------------------- */
#define FW_RIGID_SHAPE_CIRCLE  0
#define FW_RIGID_SHAPE_POLYGON 1
FW_API FwRigid FW_CALL fw_rigid_box(float x, float y, float w, float h, float density);
FW_API FwRigid FW_CALL fw_rigid_circle(float x, float y, float radius, float density);
/* Poligono convexo (hasta 8 puntos) relativo al centro, como texto:
 * "0,-12 12,10 -12,10" (un triangulo). Si no es convexo se usa su envoltura. */
FW_API FwRigid FW_CALL fw_rigid_polygon(float x, float y, const char *points, float density);
FW_API void    FW_CALL fw_rigid_free(FwRigid body);
FW_API FwBool  FW_CALL fw_rigid_is_valid(FwRigid body);

FW_API float   FW_CALL fw_rigid_x(FwRigid body);
FW_API float   FW_CALL fw_rigid_y(FwRigid body);
FW_API float   FW_CALL fw_rigid_angle(FwRigid body);                 /* grados */
FW_API void    FW_CALL fw_rigid_set_position(FwRigid body, float x, float y);
FW_API void    FW_CALL fw_rigid_set_angle(FwRigid body, float degrees);
FW_API float   FW_CALL fw_rigid_vx(FwRigid body);
FW_API float   FW_CALL fw_rigid_vy(FwRigid body);
FW_API float   FW_CALL fw_rigid_spin(FwRigid body);                  /* grados por segundo */
FW_API void    FW_CALL fw_rigid_set_velocity(FwRigid body, float vx, float vy);
FW_API void    FW_CALL fw_rigid_set_spin(FwRigid body, float degrees_per_second);
/* Empujones: impulso (cambia la velocidad segun la masa) en un punto del
 * mundo (si no es el centro, tambien lo hace girar); fuerza = durante el
 * proximo paso (para motores, viento...). */
FW_API void    FW_CALL fw_rigid_apply_impulse(FwRigid body, float ix, float iy, float at_x, float at_y);
FW_API void    FW_CALL fw_rigid_apply_force(FwRigid body, float fx, float fy, float at_x, float at_y);
FW_API void    FW_CALL fw_rigid_apply_torque(FwRigid body, float torque);

FW_API void    FW_CALL fw_rigid_set_friction(FwRigid body, float friction);        /* 0.5 por defecto */
FW_API void    FW_CALL fw_rigid_set_bounce(FwRigid body, float restitution);       /* 0..1, 0 por defecto */
FW_API void    FW_CALL fw_rigid_set_damping(FwRigid body, float linear, float angular);
FW_API void    FW_CALL fw_rigid_set_gravity_scale(FwRigid body, float scale);
FW_API void    FW_CALL fw_rigid_set_fixed_rotation(FwRigid body, FwBool fixed);
/* Capas de choque: el cuerpo es de 'category' (bits) y choca con 'mask'.
 * Dos cuerpos chocan si cada uno esta en la mascara del otro. */
FW_API void    FW_CALL fw_rigid_set_layers(FwRigid body, uint32_t category, uint32_t mask);
FW_API float   FW_CALL fw_rigid_mass(FwRigid body);

FW_API int32_t FW_CALL fw_rigid_shape(FwRigid body);                 /* FW_RIGID_SHAPE_CIRCLE / POLYGON */
FW_API float   FW_CALL fw_rigid_radius(FwRigid body);
FW_API int32_t FW_CALL fw_rigid_point_count(FwRigid body);           /* puntos del poligono */
FW_API float   FW_CALL fw_rigid_point_x(FwRigid body, int32_t index); /* en el mundo, ya girados */
FW_API float   FW_CALL fw_rigid_point_y(FwRigid body, int32_t index);

/* ---- Choques y consultas -------------------------------------------------- */
FW_API FwBool  FW_CALL fw_rigid_touching(FwRigid a, FwRigid b);
FW_API int32_t FW_CALL fw_rigid_contact_count(FwRigid body);         /* con cuantos se toca */
/* Golpes que empezaron este frame (para sonidos o danio): los dos cuerpos,
 * la velocidad con la que chocaron y el punto. */
FW_API int32_t FW_CALL fw_rigid_hit_count(void);
FW_API FwRigid FW_CALL fw_rigid_hit_a(int32_t index);
FW_API FwRigid FW_CALL fw_rigid_hit_b(int32_t index);
FW_API float   FW_CALL fw_rigid_hit_speed(int32_t index);
FW_API float   FW_CALL fw_rigid_hit_x(int32_t index);
FW_API float   FW_CALL fw_rigid_hit_y(int32_t index);
FW_API FwRigid FW_CALL fw_rigid_at(float x, float y);                /* el cuerpo en ese punto (0 = ninguno) */
/* Rayo de (x1,y1) a (x2,y2): el primer cuerpo que toca (0 = ninguno) y, con
 * fw_rigid_ray_*, el punto, la normal de la superficie y la fraccion 0..1. */
FW_API FwRigid FW_CALL fw_rigid_raycast(float x1, float y1, float x2, float y2);
FW_API float   FW_CALL fw_rigid_ray_x(void);
FW_API float   FW_CALL fw_rigid_ray_y(void);
FW_API float   FW_CALL fw_rigid_ray_normal_x(void);
FW_API float   FW_CALL fw_rigid_ray_normal_y(void);
FW_API float   FW_CALL fw_rigid_ray_fraction(void);

/* ---- Uniones ------------------------------------------------------------- */
#define FW_JOINT_TYPE_PIN      0
#define FW_JOINT_TYPE_DISTANCE 1
#define FW_JOINT_TYPE_MOUSE    2
/* a o b = 0: el mundo. El punto (x, y) esta en el mundo. */
FW_API FwJoint FW_CALL fw_joint_pin(FwRigid a, FwRigid b, float x, float y);
/* Barra entre (ax, ay) de a y (bx, by) de b (puntos del mundo, ahora). */
FW_API FwJoint FW_CALL fw_joint_distance(FwRigid a, float ax, float ay, FwRigid b, float bx, float by);
FW_API FwJoint FW_CALL fw_joint_mouse(FwRigid body, float x, float y, float max_force);
FW_API void    FW_CALL fw_joint_free(FwJoint joint);
FW_API FwBool  FW_CALL fw_joint_is_valid(FwJoint joint);
FW_API int32_t FW_CALL fw_joint_type(FwJoint joint);

FW_API void    FW_CALL fw_joint_set_target(FwJoint joint, float x, float y);          /* mouse */
/* pin: girar solo a 'degrees_per_second' con un torque maximo (0 = apagado) */
FW_API void    FW_CALL fw_joint_set_motor(FwJoint joint, float degrees_per_second, float max_torque);
/* pin: el angulo entre los dos cuerpos queda entre min y max (grados) */
FW_API void    FW_CALL fw_joint_set_limits(FwJoint joint, float min_degrees, float max_degrees);
/* distance: largo (por defecto el de cuando se creo); resorte (hz 0 = barra
 * rigida; damping 0..1); soga = solo impide alejarse */
FW_API void    FW_CALL fw_joint_set_length(FwJoint joint, float length);
FW_API void    FW_CALL fw_joint_set_spring(FwJoint joint, float hz, float damping);
FW_API void    FW_CALL fw_joint_set_rope(FwJoint joint, FwBool rope);
/* Se rompe (y deja de actuar) si la fuerza pasa de max_force; 0 = nunca */
FW_API void    FW_CALL fw_joint_set_break_force(FwJoint joint, float max_force);
FW_API FwBool  FW_CALL fw_joint_broken(FwJoint joint);
FW_API float   FW_CALL fw_joint_force(FwJoint joint);                /* cuanto tira ahora */
FW_API float   FW_CALL fw_joint_angle(FwJoint joint);                /* pin: angulo de b respecto de a */
FW_API float   FW_CALL fw_joint_ax(FwJoint joint);                   /* donde esta cada punta ahora */
FW_API float   FW_CALL fw_joint_ay(FwJoint joint);
FW_API float   FW_CALL fw_joint_bx(FwJoint joint);
FW_API float   FW_CALL fw_joint_by(FwJoint joint);

/* ---- Dibujo (para prototipos y depurar) ---------------------------------- */
FW_API void    FW_CALL fw_rigid_draw(FwRigid body, FwColor fill, FwColor line);
FW_API void    FW_CALL fw_joint_draw(FwJoint joint, FwColor color);
FW_API void    FW_CALL fw_rigid_draw_world(FwColor line);            /* todos los cuerpos y uniones */

FW_EXTERN_C_END
#endif /* FW_RIGID_H */
