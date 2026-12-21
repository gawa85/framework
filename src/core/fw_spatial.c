/* fw_spatial.c - Grilla hash espacial: celdas cuadradas -> listas de ids. */
#include "fw_spatial.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define BUCKETS 4096                     /* potencia de 2 */
#define MAX_CELLS_PER_ITEM 64            /* uno enorme no llena la grilla: va a la lista "grandes" */

typedef struct { int32_t cx, cy; uint32_t id; int32_t next; } Entry;

struct FwSpatial {
    float    cell;
    int32_t  head[BUCKETS];
    Entry   *e;
    int32_t  n, cap;
    uint32_t *big; int32_t nbig, capbig;
    float   *bigbox;                     /* x0,y0,x1,y1 por cada grande */
};

static uint32_t hash(int32_t cx, int32_t cy) { return ((uint32_t)cx * 73856093u ^ (uint32_t)cy * 19349663u) & (BUCKETS - 1); }

FwSpatial *fw__spatial_create(float cell)
{
    FwSpatial *s = calloc(1, sizeof *s);
    if (s) fw__spatial_clear(s, cell);
    return s;
}

void fw__spatial_destroy(FwSpatial *s) { if (s) { free(s->e); free(s->big); free(s->bigbox); free(s); } }

void fw__spatial_clear(FwSpatial *s, float cell)
{
    if (cell > 0) s->cell = cell;
    if (s->cell <= 0) s->cell = 64;
    for (int i = 0; i < BUCKETS; i++) s->head[i] = -1;
    s->n = 0; s->nbig = 0;
}

static int32_t cell_of(const FwSpatial *s, float v) { return (int32_t)floorf(v / s->cell); }

bool fw__spatial_insert(FwSpatial *s, uint32_t id, float x, float y, float w, float h)
{
    int32_t cx0 = cell_of(s, x), cy0 = cell_of(s, y), cx1 = cell_of(s, x + (w > 0 ? w : 0)), cy1 = cell_of(s, y + (h > 0 ? h : 0));
    if ((int64_t)(cx1 - cx0 + 1) * (cy1 - cy0 + 1) > MAX_CELLS_PER_ITEM) {
        if (s->nbig == s->capbig) {
            int32_t cap = s->capbig ? s->capbig * 2 : 16;
            uint32_t *b = realloc(s->big, (size_t)cap * sizeof *b);
            if (!b) return false;
            s->big = b;
            float *bb = realloc(s->bigbox, (size_t)cap * 4 * sizeof *bb);
            if (!bb) return false;
            s->bigbox = bb; s->capbig = cap;
        }
        s->big[s->nbig] = id;
        float *bb = &s->bigbox[s->nbig * 4];
        bb[0] = x; bb[1] = y; bb[2] = x + w; bb[3] = y + h;
        s->nbig++;
        return true;
    }
    for (int32_t cy = cy0; cy <= cy1; cy++)
        for (int32_t cx = cx0; cx <= cx1; cx++) {
            if (s->n == s->cap) {
                int32_t cap = s->cap ? s->cap * 2 : 256;
                Entry *e = realloc(s->e, (size_t)cap * sizeof *e);
                if (!e) return false;
                s->e = e; s->cap = cap;
            }
            uint32_t b = hash(cx, cy);
            s->e[s->n] = (Entry){ cx, cy, id, s->head[b] };
            s->head[b] = s->n++;
        }
    return true;
}

void fw__spatial_query(const FwSpatial *s, float x0, float y0, float x1, float y1,
                       void (*fn)(uint32_t id, void *ud), void *ud)
{
    int32_t cx0 = cell_of(s, x0), cy0 = cell_of(s, y0), cx1 = cell_of(s, x1), cy1 = cell_of(s, y1);
    if ((int64_t)(cx1 - cx0 + 1) * (cy1 - cy0 + 1) > (int64_t)s->n + 16) {   /* zona enorme: recorrer todo es mas barato */
        for (int32_t i = 0; i < s->n; i++) fn(s->e[i].id, ud);
    } else {
        for (int32_t cy = cy0; cy <= cy1; cy++)
            for (int32_t cx = cx0; cx <= cx1; cx++)
                for (int32_t i = s->head[hash(cx, cy)]; i >= 0; i = s->e[i].next)
                    if (s->e[i].cx == cx && s->e[i].cy == cy) fn(s->e[i].id, ud);
    }
    for (int32_t i = 0; i < s->nbig; i++) {
        const float *b = &s->bigbox[i * 4];
        if (b[0] <= x1 && x0 <= b[2] && b[1] <= y1 && y0 <= b[3]) fn(s->big[i], ud);
    }
}

int32_t fw__spatial_cells_used(const FwSpatial *s)
{
    int32_t c = 0;
    for (int i = 0; i < BUCKETS; i++) c += s->head[i] >= 0;
    return c;
}
