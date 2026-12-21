/* fw_rle.c - Listas de numeros como texto corto: "46*120,126*3,46".
 * Lo usan las partidas guardadas (mapas, niebla): un mapa de 1024x1024 con
 * manchas grandes queda en decenas de KB en vez de megas. */
#include "fw_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *fw__rle_encode(const int32_t *v, int32_t n)
{
    size_t cap = 64, len = 0;
    char *out = malloc(cap);
    if (!out) return NULL;
    out[0] = '\0';
    for (int32_t i = 0; i < n;) {
        int32_t j = i;
        while (j < n && v[j] == v[i]) j++;
        char part[40];
        int k = j - i > 1 ? snprintf(part, sizeof part, "%s%ld*%ld", i ? "," : "", (long)v[i], (long)(j - i))
                          : snprintf(part, sizeof part, "%s%ld", i ? "," : "", (long)v[i]);
        if (len + (size_t)k + 1 > cap) {
            while (len + (size_t)k + 1 > cap) cap *= 2;
            char *o = realloc(out, cap);
            if (!o) { free(out); return NULL; }
            out = o;
        }
        memcpy(out + len, part, (size_t)k + 1);
        len += (size_t)k;
        i = j;
    }
    return out;
}

/* Devuelve cuantos valores leyo (o -1 si el texto esta mal o no entra en n) */
int32_t fw__rle_decode(const char *text, int32_t *out, int32_t n)
{
    int32_t k = 0;
    const char *p = text;
    while (p && *p) {
        char *end;
        long v = strtol(p, &end, 10);
        if (end == p) return -1;
        long count = 1;
        p = end;
        if (*p == '*') {
            count = strtol(p + 1, &end, 10);
            if (end == p + 1 || count < 1) return -1;
            p = end;
        }
        if (count > n - k) return -1;
        for (long i = 0; i < count; i++) out[k++] = (int32_t)v;
        if (*p == ',') p++;
        else if (*p) return -1;
    }
    return k;
}

/* ---- Variante para mapas de caracteres: ".~4T2^" ---------------------------- *
 * Cada tramo es el caracter y, si se repite 3 o mas veces, cuantas. Los
 * digitos y '\\' como casilla van con '\\' adelante. Mas o menos 2-3 bytes
 * por tramo (contra 5-7 de la version con numeros). Solo para valores 32..126. */
bool fw__rle_chars_ok(const int32_t *v, int32_t n)
{
    for (int32_t i = 0; i < n; i++) if (v[i] < 32 || v[i] > 126) return false;
    return true;
}

char *fw__rle_encode_chars(const int32_t *v, int32_t n)
{
    size_t cap = 64, len = 0;
    char *out = malloc(cap);
    if (!out) return NULL;
    for (int32_t i = 0; i < n;) {
        int32_t j = i;
        while (j < n && v[j] == v[i]) j++;
        char part[32];
        int k = 0, reps = j - i >= 3 ? 1 : j - i;
        for (int r = 0; r < reps; r++) {
            if ((v[i] >= '0' && v[i] <= '9') || v[i] == '\\') part[k++] = '\\';
            part[k++] = (char)v[i];
        }
        if (j - i >= 3) k += snprintf(part + k, sizeof part - (size_t)k, "%ld", (long)(j - i));
        if (len + (size_t)k + 1 > cap) {
            while (len + (size_t)k + 1 > cap) cap *= 2;
            char *o = realloc(out, cap);
            if (!o) { free(out); return NULL; }
            out = o;
        }
        memcpy(out + len, part, (size_t)k);
        len += (size_t)k;
        i = j;
    }
    out[len] = '\0';
    return out;
}

int32_t fw__rle_decode_chars(const char *text, int32_t *out, int32_t n)
{
    int32_t k = 0;
    for (const char *p = text; p && *p;) {
        if (*p == '\\') p++;
        if (!*p) return -1;
        int32_t c = (unsigned char)*p++;
        long count = 1;
        if (*p >= '0' && *p <= '9') {
            char *end;
            count = strtol(p, &end, 10);
            p = end;
            if (count < 1) return -1;
        }
        if (count > n - k) return -1;
        for (long i = 0; i < count; i++) out[k++] = c;
    }
    return k;
}
