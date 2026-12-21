/*
 * fw_body.h - INTERNO. Cuerpo fisico y contrato de las fuentes de choque.
 *
 * SOLID: fw_physics integra el movimiento pero NO sabe contra que choca.
 * Cada fuente de choque (tiles de un mapa, otros cuerpos...) implementa
 * FwCollider en su propio archivo; sumar una fuente nueva (pendientes,
 * agua...) = un archivo y una fila en k_colliders (fw_physics.c).
 */
#ifndef FW_BODY_H
#define FW_BODY_H
#include "fw_internal.h"

#define FW_BODY_EPS      0.001f
#define FW_MAX_CONTACTS  16

typedef struct Body {
    FwBody    self;
    float     x, y, w, h, vx, vy, gravity, max_fall;
    /* mapa */
    FwTilemap map;
    int32_t   solid, oneway;
    float     drop;                      /* segundos atravesando plataformas */
    /* resultado del ultimo paso */
    bool      floor, ceiling, wall;
    FwBody    ground;                    /* cuerpo sobre el que esta parado  */
    float     lx, ly, mx, my;            /* posicion al final del paso y desplazamiento */
    float     px, py;                    /* al final del paso anterior (para suavizar el dibujo) */
    /* entre cuerpos */
    int32_t   solid_mode, tag;
    uint32_t  layer, mask;
    FwBody    contacts[FW_MAX_CONTACTS], prev[FW_MAX_CONTACTS];
    int32_t   ncontacts, nprev;
    /* ayudas de salto: regla de MOVIMIENTO, por eso viven aca y no en la entrada */
    float     coyote, buffer, air, want, want_speed;
    bool      jumped;
} Body;

/* Una fuente de choque. Todo es opcional.
 * clip_x/clip_y: el cuerpo quiere ir de b->x a *nx; si algo lo frena, acortan
 * *nx (nunca lo alargan) y devuelven true. clip_y marca b->ground si corresponde.
 * max_step: largo maximo de cada sub-paso para no atravesar nada (0 = sin limite).
 * depenetrate: saca al cuerpo si arranca el paso metido adentro de algo. */
typedef struct FwCollider {
    const char *name;
    bool  (*clip_x)(Body *b, float dx, float *nx);
    bool  (*clip_y)(Body *b, float dy, float *ny);
    float (*max_step)(const Body *b);
    void  (*depenetrate)(Body *b);
} FwCollider;

extern const FwCollider fw__tile_collider;
extern const FwCollider fw__body_collider;

/* Mundo del frame: todos los cuerpos vivos (armado por fw_physics al principio del paso). */
Body *const *fw__bodies(int32_t *count);
Body        *fw__body_get(FwBody h, const char *fn);   /* con mensaje de error   */
Body        *fw__body_peek(FwBody h);                  /* sin error (puede ser NULL) */
bool         fw__body_touch(const Body *a, const Body *b, float margin);
void         fw__body_update_contacts(void);

#endif /* FW_BODY_H */
