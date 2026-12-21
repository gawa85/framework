/* fw_collide_bodies.c - Fuente de choque: otros cuerpos solidos, y contactos.
 *
 * Los cuerpos solidos (paredes, cajas, plataformas moviles) frenan a los
 * demas. La deteccion es "barrida" (antes estaba de un lado, ahora pasaria
 * al otro), asi que no se atraviesan aunque sean finos o vayan rapido.
 * Capas: un cuerpo choca/detecta a otro si (mi mascara & su capa) != 0.
 */
#include "fw_body.h"
#include <math.h>

#define EPS FW_BODY_EPS

static bool blocks(const Body *b, const Body *s, int32_t mode)
{
    return s != b && s->solid_mode == mode && (b->mask & s->layer) != 0;
}
static bool overlap_y(const Body *a, const Body *b) { return a->y < b->y + b->h - EPS && b->y < a->y + a->h - EPS; }
static bool overlap_x(const Body *a, const Body *b) { return a->x < b->x + b->w - EPS && b->x < a->x + a->w - EPS; }

static bool clip_x(Body *b, float dx, float *nx)
{
    int32_t n;
    Body *const *all = fw__bodies(&n);
    bool hit = false;
    for (int32_t i = 0; i < n; i++) {
        const Body *s = all[i];
        if (!blocks(b, s, FW_SOLID_FULL) || !overlap_y(b, s)) continue;
        if (dx > 0 && b->x + b->w <= s->x + EPS && *nx + b->w > s->x) { *nx = s->x - b->w; hit = true; }
        if (dx < 0 && b->x >= s->x + s->w - EPS && *nx < s->x + s->w) { *nx = s->x + s->w; hit = true; }
    }
    return hit;
}

static bool clip_y(Body *b, float dy, float *ny)
{
    int32_t n;
    Body *const *all = fw__bodies(&n);
    bool hit = false;
    for (int32_t i = 0; i < n; i++) {
        const Body *s = all[i];
        bool full = blocks(b, s, FW_SOLID_FULL), top = blocks(b, s, FW_SOLID_TOP) && b->drop <= 0;
        if ((!full && !top) || !overlap_x(b, s)) continue;
        if (dy > 0 && b->y + b->h <= s->y + EPS && *ny + b->h > s->y) {
            *ny = s->y - b->h; b->ground = s->self; hit = true;
        }
        if (dy < 0 && full && b->y >= s->y + s->h - EPS && *ny < s->y + s->h) { *ny = s->y + s->h; hit = true; }
    }
    return hit;
}

/* Si algo solido se metio encima (una plataforma que se movio), salir por el lado mas corto. */
static void depenetrate(Body *b)
{
    int32_t n;
    Body *const *all = fw__bodies(&n);
    for (int32_t i = 0; i < n; i++) {
        const Body *s = all[i];
        if (!blocks(b, s, FW_SOLID_FULL) || !overlap_x(b, s) || !overlap_y(b, s)) continue;
        float left = b->x + b->w - s->x, right = s->x + s->w - b->x;
        float up = b->y + b->h - s->y, down = s->y + s->h - b->y;
        float ox = fminf(left, right), oy = fminf(up, down);
        if (ox < oy) b->x += left < right ? -left : right;
        else         b->y += up < down ? -up : down;
    }
}

const FwCollider fw__body_collider = {
    .name = "cuerpos",
    .clip_x = clip_x,
    .clip_y = clip_y,
    .depenetrate = depenetrate,
};

/* ---- Contactos (se calculan una vez por frame, despues de mover todo) ----- */
bool fw__body_touch(const Body *a, const Body *b, float m)
{
    return a->x < b->x + b->w + m && b->x < a->x + a->w + m && a->y < b->y + b->h + m && b->y < a->y + a->h + m;
}

void fw__body_update_contacts(void)
{
    int32_t n;
    Body *const *all = fw__bodies(&n);
    for (int32_t i = 0; i < n; i++) {
        Body *b = all[i];
        b->nprev = b->ncontacts;
        for (int32_t k = 0; k < b->ncontacts; k++) b->prev[k] = b->contacts[k];
        b->ncontacts = 0;
        for (int32_t j = 0; j < n && b->ncontacts < FW_MAX_CONTACTS; j++) {
            const Body *o = all[j];
            if (o != b && (b->mask & o->layer) && fw__body_touch(b, o, 0.01f)) b->contacts[b->ncontacts++] = o->self;
        }
    }
}

/* ---- API publica (fw_collision.h) ------------------------------------------ */
FW_API void FW_CALL fw_body_set_solid(FwBody h, int32_t mode)
{
    Body *b = fw__body_get(h, "fw_body_set_solid");
    if (!b) return;
    if (mode < FW_SOLID_NONE || mode > FW_SOLID_TOP) { fw__set_error("fw_body_set_solid: modo invalido %d", (int)mode); return; }
    b->solid_mode = mode;
}

FW_API void FW_CALL fw_body_set_layers(FwBody h, uint32_t layer, uint32_t mask)
{
    Body *b = fw__body_get(h, "fw_body_set_layers");
    if (b) { b->layer = layer; b->mask = mask; }
}

FW_API void    FW_CALL fw_body_set_tag(FwBody h, int32_t tag) { Body *b = fw__body_get(h, "fw_body_set_tag"); if (b) b->tag = tag; }
FW_API int32_t FW_CALL fw_body_tag(FwBody h) { Body *b = fw__body_get(h, "fw_body_tag"); return b ? b->tag : 0; }
FW_API FwBody  FW_CALL fw_body_ground(FwBody h) { Body *b = fw__body_get(h, "fw_body_ground"); return b && fw__body_peek(b->ground) ? b->ground : FW_NONE; }

FW_API int32_t FW_CALL fw_body_contact_count(FwBody h) { Body *b = fw__body_get(h, "fw_body_contact_count"); return b ? b->ncontacts : 0; }

FW_API FwBody FW_CALL fw_body_contact(FwBody h, int32_t i)
{
    Body *b = fw__body_get(h, "fw_body_contact");
    return b && i >= 0 && i < b->ncontacts ? b->contacts[i] : FW_NONE;
}

FW_API FwBool FW_CALL fw_body_contact_began(FwBody h, int32_t i)
{
    Body *b = fw__body_get(h, "fw_body_contact_began");
    if (!b || i < 0 || i >= b->ncontacts) return FW_FALSE;
    for (int32_t k = 0; k < b->nprev; k++) if (b->prev[k] == b->contacts[i]) return FW_FALSE;
    return FW_TRUE;
}

FW_API FwBody FW_CALL fw_body_find_contact(FwBody h, int32_t tag)
{
    Body *b = fw__body_get(h, "fw_body_find_contact");
    if (!b) return FW_NONE;
    for (int32_t k = 0; k < b->ncontacts; k++) {
        const Body *o = fw__body_peek(b->contacts[k]);
        if (o && o->tag == tag) return o->self;
    }
    return FW_NONE;
}

FW_API FwBool FW_CALL fw_body_touching(FwBody ha, FwBody hb)
{
    Body *a = fw__body_get(ha, "fw_body_touching"), *b = fw__body_get(hb, "fw_body_touching");
    return a && b && a != b && fw__body_touch(a, b, 0.01f);
}
