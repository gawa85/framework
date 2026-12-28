/*
 * fw_fixed.h - Numeros de punto fijo: la misma cuenta da lo mismo en todas las maquinas.
 *
 * Con float, dos procesadores, dos compiladores o dos lenguajes pueden
 * redondear distinto en la ultima cifra; en una partida en lockstep esa
 * diferencia crece hasta que las maquinas ven partidas distintas. Un numero
 * de punto fijo es un entero que cuenta 1/65536 partes (16.16): sumar,
 * restar y comparar son las de los enteros, y multiplicar, dividir, la raiz,
 * el seno y la arcotangente las hace el motor solo con enteros y tablas
 * fijas. El resultado es identico bit a bit en C, Python y Pascal y en
 * cualquier computadora.
 *
 *   int32_t x = fw_fx_int(10);                 // 10.0
 *   int32_t v = fw_fx_ratio(3, 2);             // 1.5, sin pasar por float
 *   x += fw_fx_mul(v, fw_fx_cos(angulo));      // angulo en grados (tambien fijo)
 *   dibujar(fw_fx_to_float(x), ...);           // a float solo para dibujar
 *   fw_lockstep_checksum(fw_lockstep_mix(h, x));
 *
 * Los rangos: de -32768 a 32767,99998. Ojo con fw_fx_from_float: el float de
 * entrada ya puede ser distinto entre maquinas; para constantes usar
 * fw_fx_int, fw_fx_ratio o fw_fx_parse("1.25").
 */
#ifndef FW_FIXED_H
#define FW_FIXED_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_FX_ONE   65536
#define FW_FX_HALF  32768

FW_API int32_t     FW_CALL fw_fx_int(int32_t whole);
FW_API int32_t     FW_CALL fw_fx_ratio(int32_t numerator, int32_t denominator);
FW_API int32_t     FW_CALL fw_fx_parse(const char *text);          /* "-12.375" exacto */
FW_API int32_t     FW_CALL fw_fx_from_float(float value);
FW_API float       FW_CALL fw_fx_to_float(int32_t value);
FW_API int32_t     FW_CALL fw_fx_to_int(int32_t value);            /* hacia abajo */
FW_API int32_t     FW_CALL fw_fx_round(int32_t value);             /* al entero mas cercano */
FW_API const char *FW_CALL fw_fx_text(int32_t value, int32_t decimals);

FW_API int32_t     FW_CALL fw_fx_mul(int32_t a, int32_t b);
FW_API int32_t     FW_CALL fw_fx_div(int32_t a, int32_t b);
FW_API int32_t     FW_CALL fw_fx_sqrt(int32_t value);
FW_API int32_t     FW_CALL fw_fx_lerp(int32_t a, int32_t b, int32_t t);

FW_API int32_t     FW_CALL fw_fx_sin(int32_t degrees);
FW_API int32_t     FW_CALL fw_fx_cos(int32_t degrees);
FW_API int32_t     FW_CALL fw_fx_atan2(int32_t y, int32_t x);      /* grados, 0..360 */
FW_API int32_t     FW_CALL fw_fx_angle_diff(int32_t from, int32_t to);   /* -180..180 */
FW_API int32_t     FW_CALL fw_fx_length(int32_t x, int32_t y);
FW_API int32_t     FW_CALL fw_fx_distance(int32_t x1, int32_t y1, int32_t x2, int32_t y2);

/* Resumen de una bateria de cuentas: dos maquinas con el mismo valor hacen
 * las cuentas igual (sirve para comparar versiones antes de jugar en red). */
FW_API uint32_t    FW_CALL fw_fx_signature(void);

FW_EXTERN_C_END
#endif /* FW_FIXED_H */
