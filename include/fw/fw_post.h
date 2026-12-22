/*
 * fw_post.h - Retoque final de la imagen: el "look" del juego.
 *
 * Sobre todo para pixel art oscuro: una vineta que se cierra en escalones
 * tramados (como en una paleta corta), grano de pelicula, un tinte que tiñe
 * toda la escena y destellos de pantalla (un golpe, morir, curarse).
 *
 *   fw_post_set_vignette(0.8f, fw_rgb(8, 4, 10));   // bordes casi negros
 *   fw_post_set_grain(0.08f);
 *   fw_post_set_tint(fw_rgb(235, 220, 200));        // calido, gastado
 *   while (fw_frame()) {
 *       ...mundo, luces...
 *       fw_post_draw();                 // retoca lo dibujado hasta aca
 *       ...interfaz (queda limpia)...
 *       if (me_pegaron) fw_post_flash(fw_rgba(255, 0, 0, 120), 0.2f);
 *   }
 *
 * Si no se llama a fw_post_draw, el retoque se aplica solo al final del
 * frame (sobre todo, interfaz incluida). Trabaja a la resolucion logica:
 * con fw_set_logical_size chica, la vineta y el grano son de pixeles gordos.
 * El grano usa su propio azar: no cambia fw_random ni las repeticiones.
 */
#ifndef FW_POST_H
#define FW_POST_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API void FW_CALL fw_post_set_vignette(float strength, FwColor color);   /* 0 = sin, 1 = bordes llenos */
FW_API void FW_CALL fw_post_set_vignette_size(float inner);  /* 0..1: donde empieza a oscurecer (0.35) */
FW_API void FW_CALL fw_post_set_dither(int32_t steps);       /* escalones de la vineta; 0 = suave (4) */
FW_API void FW_CALL fw_post_set_grain(float amount);         /* 0 = sin, 1 = mucho */
FW_API void FW_CALL fw_post_set_tint(FwColor color);         /* multiplica la escena; FW_WHITE = sin */
FW_API void FW_CALL fw_post_flash(FwColor color, float seconds);   /* el alfa del color, apagandose */
FW_API FwBool FW_CALL fw_post_is_flashing(void);
FW_API void FW_CALL fw_post_draw(void);    /* aplica ya; despues de esto, el resto del frame queda limpio */
FW_API void FW_CALL fw_post_reset(void);   /* todo apagado */

FW_EXTERN_C_END
#endif /* FW_POST_H */
