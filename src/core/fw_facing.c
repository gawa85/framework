/* fw_facing.c - Direcciones de una hoja de sprites (ver fw_facing.h). */
#include "fw_facing.h"
#include "fw/fw.h"
#include <math.h>
#include <string.h>

static const char *k_names[8][2] = {
    { "E", "E" }, { "SE", "SE" }, { "S", "S" }, { "SW", "SO" },
    { "W", "O" }, { "NW", "NO" }, { "N", "N" }, { "NE", "NE" },
};
static const int k_mirror[8] = { 4, 3, 2, 1, 0, 7, 6, 5 };   /* espejo horizontal */

bool fw__facing_parse(const char *order, FwFacing *out)
{
    memset(out->row, -1, sizeof out->row);
    out->count = 4;
    int32_t row = 0;
    const char *p = order ? order : "";
    while (*p) {
        while (*p == ',' || *p == ' ') p++;
        if (!*p) break;
        char tok[4] = { 0 };
        int n = 0;
        while (*p && *p != ',' && *p != ' ') { if (n < 3) tok[n++] = (char)(*p >= 'a' && *p <= 'z' ? *p - 32 : *p); p++; }
        int d = -1;
        for (int i = 0; i < 8 && d < 0; i++) if (!strcmp(tok, k_names[i][0]) || !strcmp(tok, k_names[i][1])) d = i;
        if (d < 0) return false;
        out->row[d] = (int8_t)row++;
        if (d & 1) out->count = 8;
    }
    return row > 0;
}

static float wrap(float a) { while (a > 180) a -= 360; while (a < -180) a += 360; return a; }

int32_t fw__facing_quantize(const FwFacing *f, float angle, int32_t current)
{
    float step = 360.0f / (float)f->count;
    if (current >= 0 && current < 8 && (f->count == 8 || (current & 1) == 0)) {
        if (fabsf(wrap(angle - (float)current * 45)) <= step / 2 + 8) return current;   /* histeresis */
    }
    int32_t k = (int32_t)floorf(angle / step + 0.5f);
    k = ((k % f->count) + f->count) % f->count;
    return k * (8 / f->count);
}

void fw__facing_resolve(const FwFacing *f, int32_t dir, int32_t *row, int32_t *flip)
{
    *flip = FW_FLIP_NONE;
    dir = ((dir % 8) + 8) % 8;
    if (f->row[dir] >= 0) { *row = f->row[dir]; return; }
    int32_t m = k_mirror[dir];
    if (f->row[m] >= 0) { *row = f->row[m]; *flip = FW_FLIP_H; return; }
    /* la mas parecida que exista (una hoja de 4 pidiendo una diagonal) */
    for (int32_t off = 1; off <= 4; off++)
        for (int32_t s = -1; s <= 1; s += 2) {
            int32_t d = ((dir + s * off) % 8 + 8) % 8;
            if (f->row[d] >= 0) { *row = f->row[d]; return; }
            if (f->row[k_mirror[d]] >= 0) { *row = f->row[k_mirror[d]]; *flip = FW_FLIP_H; return; }
        }
    *row = 0;
}
