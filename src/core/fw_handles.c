#include "fw_handles.h"
#include <stdlib.h>
#include <string.h>

#define IDX(h) (((h) & 0x00FFFFFFu) - 1u)
#define GEN(h) ((uint8_t)((h) >> 24))

void fw__pool_init(FwPool *pool) { memset(pool, 0, sizeof *pool); }

void fw__pool_clear(FwPool *pool, void (*destroy)(void *item))
{
    if (destroy)
        for (uint32_t i = 0; i < pool->used; i++)
            if (pool->items[i]) destroy(pool->items[i]);
    free(pool->items);
    free(pool->gens);
    free(pool->free_list);
    fw__pool_init(pool);
}

static int grow(FwPool *pool)
{
    uint32_t cap = pool->capacity ? pool->capacity * 2 : 64;
    if (cap > FW_POOL_MAX_ITEMS) cap = FW_POOL_MAX_ITEMS;
    if (cap <= pool->capacity) return 0;
    void    **items = realloc(pool->items, cap * sizeof *items);
    if (!items) return 0;
    pool->items = items;
    uint8_t  *gens = realloc(pool->gens, cap * sizeof *gens);
    if (!gens) return 0;
    pool->gens = gens;
    uint32_t *fl = realloc(pool->free_list, cap * sizeof *fl);
    if (!fl) return 0;
    pool->free_list = fl;
    memset(pool->items + pool->capacity, 0, (cap - pool->capacity) * sizeof *items);
    memset(pool->gens + pool->capacity, 1, (cap - pool->capacity) * sizeof *gens);
    pool->capacity = cap;
    return 1;
}

uint32_t fw__pool_add(FwPool *pool, void *item)
{
    if (!item) return 0;
    uint32_t idx;
    if (pool->free_count) {
        idx = pool->free_list[--pool->free_count];
    } else {
        if (pool->used == pool->capacity && !grow(pool)) return 0;
        idx = pool->used++;
    }
    pool->items[idx] = item;
    pool->live++;
    return ((uint32_t)pool->gens[idx] << 24) | (idx + 1u);
}

void *fw__pool_get(const FwPool *pool, uint32_t h)
{
    if (h == 0) return NULL;
    uint32_t idx = IDX(h);
    if (idx >= pool->used || pool->gens[idx] != GEN(h)) return NULL;
    return pool->items[idx];
}

void *fw__pool_remove(FwPool *pool, uint32_t h)
{
    void *item = fw__pool_get(pool, h);
    if (!item) return NULL;
    uint32_t idx = IDX(h);
    pool->items[idx] = NULL;
    pool->gens[idx]++;                 /* invalida handles viejos */
    pool->free_list[pool->free_count++] = idx;
    pool->live--;
    return item;
}

void fw__pool_each(FwPool *pool, void (*fn)(void *item, void *ud), void *ud)
{
    for (uint32_t i = 0; i < pool->used; i++)
        if (pool->items[i]) fn(pool->items[i], ud);
}

uint32_t fw__pool_next(const FwPool *pool, uint32_t after)
{
    for (uint32_t i = after ? IDX(after) + 1u : 0u; i < pool->used; i++)
        if (pool->items[i]) return ((uint32_t)pool->gens[i] << 24) | (i + 1u);
    return 0;
}

uint32_t fw__pool_live_count(const void *pool) { return ((const FwPool *)pool)->live; }
