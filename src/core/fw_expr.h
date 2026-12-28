/* fw_expr.h - INTERNO. Condiciones y acciones en texto sobre un FwData.
 *
 * Condiciones: comparaciones (== != < <= > >=) entre variables, numeros,
 * 'textos', true y false, unidas con && y ||, con ! y parentesis. Una
 * variable sola vale si no es 0, false ni vacia. Vacia = se cumple.
 * Acciones, separadas con ;   x = 5   x = 'listo'   x += 1   emit nombre  */
#ifndef FW_EXPR_H
#define FW_EXPR_H
#include "fw/fw_types.h"
#include <stdbool.h>
#include <stddef.h>

typedef void (*FwExprEmit)(void *userdata, const char *name);

/* false si no se cumple o esta mal escrita (error dice por que) */
bool fw__expr_test(FwData vars, const char *cond, char *error, size_t size);
/* apply false: solo revisa que este bien escrita */
bool fw__expr_run(FwData vars, const char *actions, bool apply, FwExprEmit emit, void *userdata,
                  char *error, size_t size);
/* el valor de una variable como texto ({x} en los dialogos) */
void fw__expr_format(FwData vars, const char *name, char *out, size_t size);

#endif /* FW_EXPR_H */
