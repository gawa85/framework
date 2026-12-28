/* fw_error.c - Ultimo error y log. Todo error tambien se loguea: quien
 * empieza ve el problema en consola sin tener que consultar fw_last_error. */
#include "fw_internal.h"
#include <stdarg.h>
#include <stdio.h>

static char    g_error[512];
static int32_t g_min_level = FW_LOG_INFO;

static const char *level_name(int32_t level)
{
    switch (level) {
    case FW_LOG_DEBUG: return "DEBUG";
    case FW_LOG_INFO:  return "INFO";
    case FW_LOG_WARN:  return "WARN";
    default:           return "ERROR";
    }
}

/* Los ultimos mensajes, para la caja negra (fw_blackbox) */
#define TAIL 64
static char    g_tail[TAIL][200];
static int32_t g_tail_n, g_tail_at;

static void vlog(int32_t level, const char *fmt, va_list ap)
{
    char line[200];                                    /* la caja negra guarda todo, aunque no se muestre */
    int n = snprintf(line, sizeof line, "[%s] ", level_name(level));
    va_list copy;
    va_copy(copy, ap);
    if (n > 0 && n < (int)sizeof line) vsnprintf(line + n, sizeof line - (size_t)n, fmt, copy);
    va_end(copy);
    snprintf(g_tail[g_tail_at], sizeof g_tail[0], "%s", line);
    g_tail_at = (g_tail_at + 1) % TAIL;
    if (g_tail_n < TAIL) g_tail_n++;
    fw__console_log(level, line);                      /* avisos y errores, aunque no se muestren aca */
    if (level < g_min_level) return;
    fprintf(stderr, "[fw %s] ", level_name(level));
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    fflush(stderr);
}

int32_t fw__log_tail_count(void) { return g_tail_n; }
const char *fw__log_tail(int32_t i)                     /* 0 = el mas viejo */
{
    if (i < 0 || i >= g_tail_n) return "";
    return g_tail[(g_tail_at - g_tail_n + i + TAIL) % TAIL];
}

void fw__logf(int32_t level, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vlog(level, fmt, ap);
    va_end(ap);
}

void fw__set_error(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_error, sizeof g_error, fmt, ap);
    va_end(ap);
    fw__logf(FW_LOG_ERROR, "%s", g_error);
}

FW_API const char *FW_CALL fw_last_error(void) { return g_error; }
FW_API void        FW_CALL fw_clear_error(void) { g_error[0] = '\0'; }
FW_API void        FW_CALL fw_set_log_level(int32_t min_level) { g_min_level = min_level; }

FW_API void FW_CALL fw_log(int32_t level, const char *message)
{
    fw__logf(level, "%s", message ? message : "(null)");
}
