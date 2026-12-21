/*
 * fw_backend_null.h - INTERNO. Backend sin ventana ni sonido.
 * Cumple los mismos contratos que SDL3 (Liskov): sirve para tests y CI.
 * Expone ganchos para que los tests inyecten eventos y cuenten llamadas.
 */
#ifndef FW_BACKEND_NULL_H
#define FW_BACKEND_NULL_H

#include "backend/fw_backend.h"

typedef struct FwNullStats {
    int32_t frames_begun, frames_presented, clears, draw_calls;
    FwColor last_clear;
    int32_t width, height;
    int32_t tex_log[64], tex_log_n;     /* ancho de cada textura dibujada, en orden */
} FwNullStats;

/* Encola un evento que saldra en el proximo poll_event. */
FwBool             fw_backend_null_push_event(FwBackend *backend, const FwEvent *ev);
const FwNullStats *fw_backend_null_stats(const FwBackend *backend);

#endif /* FW_BACKEND_NULL_H */
