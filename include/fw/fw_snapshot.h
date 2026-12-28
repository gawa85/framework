/* fw_snapshot.h - Pruebas visuales: comparar la pantalla con una referencia.
 *
 * Con una partida grabada (fw_replay) cada cuadro sale igual siempre; si
 * un cambio en el motor o en el juego cambia como se ve algo, la captura
 * de ese cuadro ya no coincide con la guardada. Asi se detecta:
 *
 *   fw_snapshot_save("ref/nivel1.png");             // una vez, cuando esta bien
 *   int distintos = fw_snapshot_compare("ref/nivel1.png", 0, "diferencias.png");
 *   // 0 = igual; > 0 pixeles distintos (pintados en diferencias.png); -1 = error
 *
 * Se llaman despues de dibujar el cuadro (antes del proximo fw_frame). Sin
 * tocar el juego, con variables de entorno (para tools/pruebas_visuales.py):
 *
 *   FW_REPLAY=partida.rec FW_MAX_FRAMES=200 FW_COMPARE=ref.png juego
 *     -> en el cuadro 200 compara e imprime "FW_COMPARE ref.png: IGUAL" o
 *        "FW_COMPARE ref.png: DISTINTO 1234 pixeles" (y deja ref.png.diff.png)
 *   FW_COMPARE_TOLERANCE=8   cuanto puede variar cada canal (0 por defecto)
 *   FW_COMPARE_DIFF=d.png    donde dejar la imagen de diferencias
 *   FW_SCREENSHOT=x.png      con .png la captura sale en PNG (si no, BMP)
 */
#ifndef FW_SNAPSHOT_H
#define FW_SNAPSHOT_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

FW_API FwBool  FW_CALL fw_snapshot_save(const char *png_path);
/* tolerance: diferencia maxima por canal (0..255) que todavia cuenta como
 * igual. diff_path: "" = no guardar la imagen de diferencias (gris lo
 * igual, magenta lo distinto). */
FW_API int32_t FW_CALL fw_snapshot_compare(const char *reference_path, int32_t tolerance,
                                           const char *diff_path);
/* Donde estan las diferencias de la ultima comparacion (pixeles reales) */
FW_API int32_t FW_CALL fw_snapshot_diff_x(void);
FW_API int32_t FW_CALL fw_snapshot_diff_y(void);
FW_API int32_t FW_CALL fw_snapshot_diff_w(void);
FW_API int32_t FW_CALL fw_snapshot_diff_h(void);
FW_API int32_t FW_CALL fw_snapshot_max_delta(void);   /* el canal que mas cambio */

FW_EXTERN_C_END
#endif /* FW_SNAPSHOT_H */
