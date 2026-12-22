/*
 * fw_util.h - Utilidades chicas que todo juego termina necesitando.
 */
#ifndef FW_UTIL_H
#define FW_UTIL_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

/* Azar (generador propio, reproducible con semilla) ---------------------- */
FW_API void    FW_CALL fw_random_seed(uint32_t seed);
/* Siembra con el reloj (distinto en cada ejecucion); devuelve la semilla usada,
 * para guardarla y repetir la partida con fw_random_seed. */
FW_API uint32_t FW_CALL fw_random_randomize(void);
/* Como esta el azar ahora: guardarlo en la partida y al cargar
 * fw_random_seed(estado) sigue exactamente igual. */
FW_API uint32_t FW_CALL fw_random_state(void);
FW_API int32_t FW_CALL fw_random_int(int32_t min, int32_t max);  /* inclusivo */
FW_API float   FW_CALL fw_random_float(float min, float max);
/* Elegir con pesos (botin, encuentros): devuelve el numero del elegido.
 *   switch (fw_random_pick("60,30,10")) { case 0: oro... case 1: pocion... }  */
FW_API int32_t FW_CALL fw_random_pick(const char *weights);

/* Ruido suave (Perlin): 0..1, cambia de a poco al mover x,y. Misma semilla =
 * mismo resultado. fractal: suma de detalles (octaves 1..10, 4 va bien).  */
FW_API void  FW_CALL fw_noise_seed(uint32_t seed);
FW_API float FW_CALL fw_noise(float x, float y);
FW_API float FW_CALL fw_noise_fractal(float x, float y, int32_t octaves);

/* Colisiones simples ----------------------------------------------------- */
FW_API FwBool FW_CALL fw_rects_overlap(float x1, float y1, float w1, float h1,
                                       float x2, float y2, float w2, float h2);
FW_API FwBool FW_CALL fw_circles_overlap(float x1, float y1, float r1,
                                         float x2, float y2, float r2);
FW_API FwBool FW_CALL fw_point_in_rect(float px, float py, float x, float y, float w, float h);

/* Archivos --------------------------------------------------------------- *
 * Rutas UTF-8. Las carpetas devueltas terminan en separador ("C:\\x\\"),
 * asi se arma una ruta con solo concatenar: fw_save_path(...) + "record.txt" */
FW_API const char *FW_CALL fw_base_path(void);   /* carpeta del ejecutable                 */
FW_API const char *FW_CALL fw_save_path(const char *org, const char *app);  /* para guardar: la crea */
FW_API FwBool      FW_CALL fw_file_exists(const char *path);

/* Texto completo de un archivo. "" si no existe (y queda el error).
 * La cadena es de fw y vale hasta la proxima llamada a fw_file_read_text. */
FW_API const char *FW_CALL fw_file_read_text(const char *path);
FW_API FwBool      FW_CALL fw_file_write_text(const char *path, const char *text);  /* reemplaza */

/* Texto -> numero sin depender del idioma del sistema ("1.5" y "1,5" valen
 * lo mismo). Si el texto no es un numero, devuelve fallback. Util para
 * propiedades de Tiled, archivos de texto, etc. */
FW_API float FW_CALL fw_parse_number(const char *text, float fallback);

FW_EXTERN_C_END
#endif /* FW_UTIL_H */
