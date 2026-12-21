/*
 * fw_handles.h - INTERNO. Tabla de handles uint32 -> puntero.
 * Handle = (generacion << 24) | (indice + 1). Nunca vale 0.
 * Al liberar un slot su generacion avanza: el handle viejo deja de valer.
 */
#ifndef FW_HANDLES_H
#define FW_HANDLES_H

#include <stdint.h>

#define FW_POOL_MAX_ITEMS 0x00FFFFFEu

typedef struct FwPool {
    void    **items;
    uint8_t  *gens;
    uint32_t *free_list;
    uint32_t  capacity;
    uint32_t  used;         /* slots alguna vez usados (high water mark) */
    uint32_t  free_count;
    uint32_t  live;         /* handles vivos */
} FwPool;

void      fw__pool_init(FwPool *pool);
/* Libera la tabla; llama a destroy(item) por cada item vivo (si no es NULL). */
void      fw__pool_clear(FwPool *pool, void (*destroy)(void *item));
uint32_t  fw__pool_add(FwPool *pool, void *item);       /* 0 si falla        */
void     *fw__pool_get(const FwPool *pool, uint32_t h); /* NULL si invalido  */
void     *fw__pool_remove(FwPool *pool, uint32_t h);    /* devuelve el item  */
void      fw__pool_each(FwPool *pool, void (*fn)(void *item, void *ud), void *ud);  /* items vivos */
uint32_t  fw__pool_next(const FwPool *pool, uint32_t after);   /* siguiente handle vivo (0 = desde el principio; 0 = no hay mas) */

#endif /* FW_HANDLES_H */
