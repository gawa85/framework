/*
 * fw_physics.h - Cuerpos con fisica simple de plataformas (cajas que no rotan).
 *
 *   FwBody yo = fw_body_create(x, y, 12, 14);       // caja de 12x14
 *   fw_body_set_gravity(yo, 900, 400);              // cae; maximo 400 px/s
 *   fw_body_set_tilemap(yo, mapa, suelo, plataformas);  // choca con esas capas
 *   while (fw_frame()) {
 *       fw_body_set_velocity_x(yo, fw_axis_x() * 100);
 *       if (fw_body_on_floor(yo) && fw_was_key_pressed(FW_KEY_SPACE))
 *           fw_body_set_velocity_y(yo, -300);        // saltar
 *       dibujar en fw_body_x(yo), fw_body_y(yo)
 *   }
 *
 * fw mueve los cuerpos solo, al principio de cada frame (respeta
 * fw_set_time_scale), sin atravesar paredes aunque vayan rapido.
 *  - capa solida: cualquier tile distinto de 0 frena por todos lados
 *  - capa de plataformas (one-way): se atraviesan desde abajo y de costado,
 *    y se puede parar encima; -1 = ninguna
 * Bajar de una plataforma: fw_body_drop_through(cuerpo).
 *
 * Ayudas de salto (para que se sienta bien, sin programarlo en cada juego):
 *   fw_body_set_jump_assist(yo, 0.1f, 0.12f);   // coyote 0.1 s, buffer 0.12 s
 *   if (fw_action_pressed("saltar"))  fw_body_jump(yo, 330);     // pedir salto
 *   if (fw_action_released("saltar")) fw_body_cut_jump(yo, 0.5f); // salto corto
 *  - coyote: se puede saltar un instante despues de dejar el borde
 *  - buffer: un salto pedido justo antes de tocar el piso no se pierde
 *  - cut: soltar el boton mientras sube = salto mas bajo (altura variable)
 */
#ifndef FW_PHYSICS_H
#define FW_PHYSICS_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBody FW_CALL fw_body_create(float x, float y, float w, float h);
FW_API void   FW_CALL fw_body_free(FwBody body);

FW_API void   FW_CALL fw_body_set_position(FwBody body, float x, float y);
FW_API float  FW_CALL fw_body_x(FwBody body);              /* esquina superior izquierda */
FW_API float  FW_CALL fw_body_y(FwBody body);
FW_API float  FW_CALL fw_body_render_x(FwBody body);       /* para dibujar: suavizada con tiempo fijo */
FW_API float  FW_CALL fw_body_render_y(FwBody body);
FW_API float  FW_CALL fw_body_w(FwBody body);
FW_API float  FW_CALL fw_body_h(FwBody body);

FW_API void   FW_CALL fw_body_set_velocity(FwBody body, float vx, float vy);   /* px/segundo */
FW_API void   FW_CALL fw_body_set_velocity_x(FwBody body, float vx);
FW_API void   FW_CALL fw_body_set_velocity_y(FwBody body, float vy);
FW_API float  FW_CALL fw_body_vx(FwBody body);
FW_API float  FW_CALL fw_body_vy(FwBody body);
FW_API void   FW_CALL fw_body_set_gravity(FwBody body, float gravity, float max_fall_speed);

FW_API void   FW_CALL fw_body_set_tilemap(FwBody body, FwTilemap map, int32_t solid_layer, int32_t oneway_layer);
FW_API void   FW_CALL fw_body_drop_through(FwBody body);   /* atravesar la plataforma de abajo */

FW_API void   FW_CALL fw_body_set_jump_assist(FwBody body, float coyote_seconds, float buffer_seconds);
FW_API void   FW_CALL fw_body_jump(FwBody body, float speed);       /* pide un salto (px/s hacia arriba) */
FW_API void   FW_CALL fw_body_cut_jump(FwBody body, float factor);  /* al soltar: vy *= factor si sube */
FW_API FwBool FW_CALL fw_body_jumped(FwBody body);                  /* salto este frame (sonido...)   */

FW_API FwBool FW_CALL fw_body_on_floor(FwBody body);       /* apoyado (para saltar) */
FW_API FwBool FW_CALL fw_body_on_ceiling(FwBody body);
FW_API FwBool FW_CALL fw_body_on_wall(FwBody body);        /* choco de costado este frame */
FW_API FwBool FW_CALL fw_body_overlaps(FwBody a, FwBody b);

FW_EXTERN_C_END
#endif /* FW_PHYSICS_H */
