/* fw_rigid.c - Cuerpos rigidos con rotacion y uniones (fw_rigid.h).
 *
 * Un solver de impulsos secuenciales al estilo Box2D-Lite (Erin Catto):
 *  1. geometria: cada cuerpo gira sus puntos y calcula su caja (AABB);
 *  2. choques: pares que se tocan -> "arbitros" con hasta 2 contactos; los
 *     contactos se reconocen entre pasos por su id (que aristas/vertices
 *     los forman) y arrancan con el impulso del paso anterior (warm start:
 *     asi las pilas quedan quietas);
 *  3. velocidades: gravedad, fuerzas y amortiguacion;
 *  4. N iteraciones: cada contacto y cada union corrige las velocidades con
 *     un impulso (acumulado y acotado: un contacto solo empuja, el roce no
 *     pasa de friccion * normal);
 *  5. posiciones con las velocidades nuevas.
 * Poligonos contra poligonos: separacion por ejes (SAT), arista de
 * referencia, arista incidente recortada contra los costados. Todo en
 * pixeles, pasos fijos de 1/120 s y en orden de creacion: determinista. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define STEP          (1.0f / 120.0f)
#define MAX_STEPS     8           /* pasos por frame como maximo (si el frame tardo mucho) */
#define MAX_VERTS     8
#define SLOP          0.5f        /* penetracion permitida (px): evita temblar */
#define BIAS          0.2f        /* cuanto de la penetracion se corrige por paso */
#define BOUNCE_MIN    40.0f       /* debajo de esta velocidad (px/s) no rebota */
#define MASS_UNIT     1024.0f     /* masa = densidad * area / 32^2 */
#define MAX_HITS      64
#define PI_F          3.14159265358979f
#define DEG           (180.0f / PI_F)

typedef struct { float x, y; } V2;

static V2    v2(float x, float y)         { V2 r = { x, y }; return r; }
static V2    add(V2 a, V2 b)              { return v2(a.x + b.x, a.y + b.y); }
static V2    sub(V2 a, V2 b)              { return v2(a.x - b.x, a.y - b.y); }
static V2    scale(V2 a, float s)         { return v2(a.x * s, a.y * s); }
static float dot(V2 a, V2 b)              { return a.x * b.x + a.y * b.y; }
static float cross(V2 a, V2 b)            { return a.x * b.y - a.y * b.x; }
static V2    cross_sv(float s, V2 a)      { return v2(-s * a.y, s * a.x); }   /* w x r */
static float len(V2 a)                    { return sqrtf(a.x * a.x + a.y * a.y); }
static V2    rot(V2 a, float c, float s)  { return v2(c * a.x - s * a.y, s * a.x + c * a.y); }
static V2    norm(V2 a)                   { float l = len(a); return l > 1e-6f ? scale(a, 1.0f / l) : v2(0, 0); }

typedef struct Rigid {
    uint32_t handle, id;
    int      shape;
    float    radius;
    int      nv;
    V2       lv[MAX_VERTS], ln[MAX_VERTS];     /* puntos y normales, relativos al centro */
    V2       wv[MAX_VERTS], wn[MAX_VERTS];     /* en el mundo (cada paso) */
    float    minx, miny, maxx, maxy;
    V2       p, v, f;
    float    a, w, t;
    float    density, m, im, I, iI;
    float    friction, bounce, lin_damp, ang_damp, gscale;
    uint32_t cat, mask;
    bool     fixed_rot;
    int32_t  contacts;
} Rigid;

typedef struct Contact {
    V2       p, r1, r2;
    float    sep, Pn, Pt, mn, mt, bias;
    uint32_t id;
} Contact;

typedef struct Arbiter {
    Rigid   *a, *b;
    uint64_t key;
    int      n;
    V2       normal;
    Contact  c[2];
    float    friction, bounce;
    bool     fresh;                               /* empezo en este paso */
} Arbiter;

typedef struct Joint {
    uint32_t handle;
    int      type;
    Rigid   *a, *b;
    V2       la, lb, r1, r2, P, target;
    float    M[4];
    V2       bias_v;
    float    ref_angle;
    bool     motor, limits, rope, broken;
    float    motor_speed, max_torque, ang_mass, motor_P, lower, upper, lower_P, upper_P;
    float    length, hz, damping, gamma, dbias, dmass, dP;
    V2       u;
    float    max_force, beta, break_force, force;
} Joint;

typedef struct { FwRigid a, b; float speed, x, y; } Hit;

static FwPool   g_bodies, g_joints;
static Rigid  **g_list;   static int32_t g_n, g_cap;
static Joint  **g_jlist;  static int32_t g_jn, g_jcap;
static Arbiter *g_arb;    static int32_t g_narb, g_arb_cap;
static Arbiter *g_next;   static int32_t g_next_cap;
static int32_t *g_hash;   static int32_t g_hash_cap;
static Rigid    g_ground;                         /* el "mundo" de las uniones a 0 */
static V2       g_gravity;
static int      g_iterations = 8;
static bool     g_paused;
static double   g_acc;
static uint32_t g_next_id;
static Hit      g_hits[MAX_HITS];
static int32_t  g_hit_n;
static struct { V2 p, n; float fraction; } g_ray;

/* ==== Utilidades ============================================================ */
static Rigid *get(FwRigid h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Rigid *r = fw__pool_get(&g_bodies, h);
    if (!r) fw__set_error("%s: cuerpo invalido (%u)", fn, (unsigned)h);
    return r;
}

static Joint *jget(FwJoint h, const char *fn)
{
    if (!fw__ctx.initialized) { fw__set_error("%s: fw no esta iniciado", fn); return NULL; }
    Joint *j = fw__pool_get(&g_joints, h);
    if (!j) fw__set_error("%s: union invalida (%u)", fn, (unsigned)h);
    return j;
}

static bool grow(void **p, int32_t *cap, int32_t need, size_t item)
{
    if (need <= *cap) return true;
    int32_t c = *cap ? *cap : 64;
    while (c < need) c *= 2;
    void *np = realloc(*p, (size_t)c * item);
    if (!np) return false;
    *p = np;
    *cap = c;
    return true;
}

static void update_geometry(Rigid *b)
{
    float c = cosf(b->a), s = sinf(b->a);
    if (b->shape == FW_RIGID_SHAPE_CIRCLE) {
        b->minx = b->p.x - b->radius; b->maxx = b->p.x + b->radius;
        b->miny = b->p.y - b->radius; b->maxy = b->p.y + b->radius;
        return;
    }
    b->minx = b->miny = 1e30f;
    b->maxx = b->maxy = -1e30f;
    for (int i = 0; i < b->nv; i++) {
        b->wv[i] = add(b->p, rot(b->lv[i], c, s));
        b->wn[i] = rot(b->ln[i], c, s);
        if (b->wv[i].x < b->minx) b->minx = b->wv[i].x;
        if (b->wv[i].y < b->miny) b->miny = b->wv[i].y;
        if (b->wv[i].x > b->maxx) b->maxx = b->wv[i].x;
        if (b->wv[i].y > b->maxy) b->maxy = b->wv[i].y;
    }
}

static void set_mass(Rigid *b)
{
    if (b->density <= 0) {
        b->m = b->im = b->I = b->iI = 0;
        return;
    }
    if (b->shape == FW_RIGID_SHAPE_CIRCLE) {
        b->m = b->density * PI_F * b->radius * b->radius / MASS_UNIT;
        b->I = b->m * b->radius * b->radius * 0.5f;
    } else {
        float area = 0, I = 0;
        for (int i = 0; i < b->nv; i++) {
            V2 e1 = b->lv[i], e2 = b->lv[(i + 1) % b->nv];
            float D = cross(e1, e2);
            area += 0.5f * D;
            float ix = e1.x * e1.x + e2.x * e1.x + e2.x * e2.x;
            float iy = e1.y * e1.y + e2.y * e1.y + e2.y * e2.y;
            I += (0.25f / 3.0f * D) * (ix + iy);
        }
        b->m = b->density * area / MASS_UNIT;
        b->I = b->density * I / MASS_UNIT;              /* los puntos ya estan centrados */
    }
    b->im = b->m > 0 ? 1.0f / b->m : 0;
    b->iI = (b->I > 0 && !b->fixed_rot) ? 1.0f / b->I : 0;
}

/* Centra el poligono en su centroide (la posicion del cuerpo pasa a ser ese punto) */
static V2 center_polygon(Rigid *b)
{
    float area = 0;
    V2 c = v2(0, 0);
    for (int i = 0; i < b->nv; i++) {
        V2 e1 = b->lv[i], e2 = b->lv[(i + 1) % b->nv];
        float tri = 0.5f * cross(e1, e2);
        area += tri;
        c = add(c, scale(add(e1, e2), tri / 3.0f));
    }
    if (fabsf(area) < 1e-6f) return v2(0, 0);
    c = scale(c, 1.0f / area);
    for (int i = 0; i < b->nv; i++) b->lv[i] = sub(b->lv[i], c);
    for (int i = 0; i < b->nv; i++) {
        V2 e = sub(b->lv[(i + 1) % b->nv], b->lv[i]);
        b->ln[i] = norm(v2(e.y, -e.x));
    }
    return c;
}

static FwRigid add_body(Rigid *b, float x, float y, float density)
{
    b->p = v2(x, y);
    b->density = density;
    b->friction = 0.5f;
    b->gscale = 1.0f;
    b->cat = 1;
    b->mask = 0xFFFFFFFFu;
    b->id = ++g_next_id;
    set_mass(b);
    update_geometry(b);
    if (!grow((void **)&g_list, &g_cap, g_n + 1, sizeof *g_list)) { free(b); return 0; }
    b->handle = fw__pool_add(&g_bodies, b);
    if (!b->handle) { free(b); fw__set_error("fw_rigid: sin memoria"); return 0; }
    g_list[g_n++] = b;
    return b->handle;
}

/* ==== Crear y borrar ========================================================= */
FW_API FwRigid FW_CALL fw_rigid_box(float x, float y, float w, float h, float density)
{
    FW_CHECK_INIT(0);
    if (w <= 0 || h <= 0) { fw__set_error("fw_rigid_box: tamano invalido"); return 0; }
    Rigid *b = calloc(1, sizeof *b);
    if (!b) return 0;
    b->shape = FW_RIGID_SHAPE_POLYGON;
    b->nv = 4;
    b->lv[0] = v2(-w / 2, -h / 2); b->lv[1] = v2(w / 2, -h / 2);
    b->lv[2] = v2(w / 2, h / 2);   b->lv[3] = v2(-w / 2, h / 2);
    center_polygon(b);
    return add_body(b, x, y, density);
}

FW_API FwRigid FW_CALL fw_rigid_circle(float x, float y, float radius, float density)
{
    FW_CHECK_INIT(0);
    if (radius <= 0) { fw__set_error("fw_rigid_circle: radio invalido"); return 0; }
    Rigid *b = calloc(1, sizeof *b);
    if (!b) return 0;
    b->shape = FW_RIGID_SHAPE_CIRCLE;
    b->radius = radius;
    return add_body(b, x, y, density);
}

/* Envoltura convexa (cadena monotona) en sentido antihorario (matematico) */
static int hull(V2 *pts, int n, V2 *out)
{
    for (int i = 1; i < n; i++)                        /* ordenar por x, despues y */
        for (int j = i; j > 0 && (pts[j].x < pts[j - 1].x || (pts[j].x == pts[j - 1].x && pts[j].y < pts[j - 1].y)); j--) {
            V2 t = pts[j]; pts[j] = pts[j - 1]; pts[j - 1] = t;
        }
    V2 h[64];
    int k = 0;
    for (int i = 0; i < n; i++) {
        while (k >= 2 && cross(sub(h[k - 1], h[k - 2]), sub(pts[i], h[k - 2])) <= 0) k--;
        h[k++] = pts[i];
    }
    for (int i = n - 2, t = k + 1; i >= 0; i--) {
        while (k >= t && cross(sub(h[k - 1], h[k - 2]), sub(pts[i], h[k - 2])) <= 0) k--;
        h[k++] = pts[i];
    }
    k--;                                               /* el ultimo repite el primero */
    if (k > MAX_VERTS) k = MAX_VERTS;
    for (int i = 0; i < k; i++) out[i] = h[i];
    return k;
}

FW_API FwRigid FW_CALL fw_rigid_polygon(float x, float y, const char *points, float density)
{
    FW_CHECK_INIT(0);
    V2 pts[32];
    int n = 0;
    const char *s = points ? points : "";
    while (*s && n < 32) {
        char *end;
        float px = strtof(s, &end);
        if (end == s) break;
        s = end;
        while (*s == ' ' || *s == ',') s++;
        float py = strtof(s, &end);
        if (end == s) break;
        s = end;
        while (*s == ' ' || *s == ',' || *s == ';') s++;
        pts[n++] = v2(px, py);
    }
    Rigid *b = calloc(1, sizeof *b);
    if (!b) return 0;
    b->shape = FW_RIGID_SHAPE_POLYGON;
    b->nv = n >= 3 ? hull(pts, n, b->lv) : 0;
    if (b->nv < 3) { free(b); fw__set_error("fw_rigid_polygon: hacen falta 3 puntos que no esten en linea"); return 0; }
    V2 c = center_polygon(b);
    return add_body(b, x + c.x, y + c.y, density);
}

static void remove_joint_at(int32_t i)
{
    Joint *j = g_jlist[i];
    fw__pool_remove(&g_joints, j->handle);
    memmove(g_jlist + i, g_jlist + i + 1, (size_t)(g_jn - i - 1) * sizeof *g_jlist);
    g_jn--;
    free(j);
}

FW_API void FW_CALL fw_rigid_free(FwRigid h)
{
    FW_CHECK_INIT_VOID();
    Rigid *b = fw__pool_get(&g_bodies, h);
    if (!b) return;
    for (int32_t i = g_jn - 1; i >= 0; i--)            /* sus uniones se van con el */
        if (g_jlist[i]->a == b || g_jlist[i]->b == b) remove_joint_at(i);
    int32_t k = 0;
    for (int32_t i = 0; i < g_narb; i++)
        if (g_arb[i].a != b && g_arb[i].b != b) g_arb[k++] = g_arb[i];
    g_narb = k;
    for (int32_t i = 0; i < g_hit_n; i++)
        if (g_hits[i].a == h || g_hits[i].b == h) g_hits[i].a = g_hits[i].b = 0;
    for (int32_t i = 0; i < g_n; i++)
        if (g_list[i] == b) {
            memmove(g_list + i, g_list + i + 1, (size_t)(g_n - i - 1) * sizeof *g_list);
            g_n--;
            break;
        }
    fw__pool_remove(&g_bodies, h);
    free(b);
}

FW_API FwBool FW_CALL fw_rigid_is_valid(FwRigid h) { FW_CHECK_INIT(FW_FALSE); return fw__pool_get(&g_bodies, h) != NULL; }
FW_API int32_t FW_CALL fw_rigid_count(void) { FW_CHECK_INIT(0); return g_n; }

FW_API void FW_CALL fw_rigid_clear(void)
{
    FW_CHECK_INIT_VOID();
    while (g_jn) remove_joint_at(g_jn - 1);
    while (g_n) fw_rigid_free(g_list[g_n - 1]->handle);
    g_narb = 0;
    g_hit_n = 0;
}

FW_API int32_t FW_CALL fw_rigid_add_tilemap(FwTilemap map, int32_t layer)
{
    FW_CHECK_INIT(0);
    if (fw_tilemap_is_isometric(map)) { fw__set_error("fw_rigid_add_tilemap: solo mapas ortogonales"); return 0; }
    int32_t cols = fw_tilemap_cols(map), rows = fw_tilemap_rows(map);
    float tw = (float)fw_tilemap_tile_width(map), th = (float)fw_tilemap_tile_height(map);
    int32_t made = 0;
    for (int32_t r = 0; r < rows; r++)
        for (int32_t c = 0; c < cols;) {
            if (!fw_tilemap_get(map, layer, c, r)) { c++; continue; }
            int32_t start = c;
            while (c < cols && fw_tilemap_get(map, layer, c, r)) c++;
            float w = (float)(c - start) * tw;
            if (fw_rigid_box((float)start * tw + w / 2, (float)r * th + th / 2, w, th, 0)) made++;
        }
    return made;
}

/* ==== Propiedades ============================================================ */
#define GETTER(name, expr) \
    FW_API float FW_CALL fw_rigid_##name(FwRigid h) { Rigid *b = get(h, "fw_rigid_" #name); return b ? (expr) : 0; }
GETTER(x, b->p.x)
GETTER(y, b->p.y)
GETTER(angle, b->a * DEG)
GETTER(vx, b->v.x)
GETTER(vy, b->v.y)
GETTER(spin, b->w * DEG)
GETTER(mass, b->m)
GETTER(radius, b->radius)

FW_API void FW_CALL fw_rigid_set_position(FwRigid h, float x, float y)
{
    Rigid *b = get(h, __func__);
    if (!b) return;
    b->p = v2(x, y);
    update_geometry(b);
}

FW_API void FW_CALL fw_rigid_set_angle(FwRigid h, float degrees)
{
    Rigid *b = get(h, __func__);
    if (!b) return;
    b->a = degrees / DEG;
    update_geometry(b);
}

FW_API void FW_CALL fw_rigid_set_velocity(FwRigid h, float vx, float vy) { Rigid *b = get(h, __func__); if (b) b->v = v2(vx, vy); }
FW_API void FW_CALL fw_rigid_set_spin(FwRigid h, float dps)             { Rigid *b = get(h, __func__); if (b) b->w = dps / DEG; }
FW_API void FW_CALL fw_rigid_set_friction(FwRigid h, float f)           { Rigid *b = get(h, __func__); if (b) b->friction = f < 0 ? 0 : f; }
FW_API void FW_CALL fw_rigid_set_bounce(FwRigid h, float r)             { Rigid *b = get(h, __func__); if (b) b->bounce = r < 0 ? 0 : r > 1 ? 1 : r; }
FW_API void FW_CALL fw_rigid_set_gravity_scale(FwRigid h, float s)      { Rigid *b = get(h, __func__); if (b) b->gscale = s; }
FW_API void FW_CALL fw_rigid_set_layers(FwRigid h, uint32_t cat, uint32_t mask) { Rigid *b = get(h, __func__); if (b) { b->cat = cat; b->mask = mask; } }

FW_API void FW_CALL fw_rigid_set_damping(FwRigid h, float linear, float angular)
{
    Rigid *b = get(h, __func__);
    if (!b) return;
    b->lin_damp = linear < 0 ? 0 : linear;
    b->ang_damp = angular < 0 ? 0 : angular;
}

FW_API void FW_CALL fw_rigid_set_fixed_rotation(FwRigid h, FwBool fixed)
{
    Rigid *b = get(h, __func__);
    if (!b) return;
    b->fixed_rot = fixed != 0;
    if (fixed) b->w = 0;
    set_mass(b);
}

FW_API void FW_CALL fw_rigid_apply_impulse(FwRigid h, float ix, float iy, float at_x, float at_y)
{
    Rigid *b = get(h, __func__);
    if (!b || b->im == 0) return;
    V2 P = v2(ix, iy);
    b->v = add(b->v, scale(P, b->im));
    b->w += b->iI * cross(sub(v2(at_x, at_y), b->p), P);
}

FW_API void FW_CALL fw_rigid_apply_force(FwRigid h, float fx, float fy, float at_x, float at_y)
{
    Rigid *b = get(h, __func__);
    if (!b) return;
    b->f = add(b->f, v2(fx, fy));
    b->t += cross(sub(v2(at_x, at_y), b->p), v2(fx, fy));
}

FW_API void FW_CALL fw_rigid_apply_torque(FwRigid h, float torque) { Rigid *b = get(h, __func__); if (b) b->t += torque; }

FW_API int32_t FW_CALL fw_rigid_shape(FwRigid h)       { Rigid *b = get(h, __func__); return b ? b->shape : 0; }
FW_API int32_t FW_CALL fw_rigid_point_count(FwRigid h) { Rigid *b = get(h, __func__); return b && b->shape == FW_RIGID_SHAPE_POLYGON ? b->nv : 0; }

FW_API float FW_CALL fw_rigid_point_x(FwRigid h, int32_t i)
{
    Rigid *b = get(h, __func__);
    return b && b->shape == FW_RIGID_SHAPE_POLYGON && i >= 0 && i < b->nv ? b->wv[i].x : 0;
}

FW_API float FW_CALL fw_rigid_point_y(FwRigid h, int32_t i)
{
    Rigid *b = get(h, __func__);
    return b && b->shape == FW_RIGID_SHAPE_POLYGON && i >= 0 && i < b->nv ? b->wv[i].y : 0;
}

FW_API void FW_CALL fw_rigid_set_gravity(float gx, float gy) { FW_CHECK_INIT_VOID(); g_gravity = v2(gx, gy); }
FW_API void FW_CALL fw_rigid_set_paused(FwBool paused)       { FW_CHECK_INIT_VOID(); g_paused = paused != 0; }

FW_API void FW_CALL fw_rigid_set_iterations(int32_t n)
{
    FW_CHECK_INIT_VOID();
    g_iterations = n < 1 ? 1 : n > 50 ? 50 : n;
}

/* ==== Choques ================================================================= */
typedef struct { int n; V2 normal; V2 p[2]; float sep[2]; uint32_t id[2]; } Manifold;

static int collide_circles(const Rigid *A, const Rigid *B, Manifold *m)
{
    V2 d = sub(B->p, A->p);
    float dist = len(d), r = A->radius + B->radius;
    if (dist > r) return 0;
    m->normal = dist > 1e-6f ? scale(d, 1.0f / dist) : v2(0, 1);
    m->sep[0] = dist - r;
    m->p[0] = add(A->p, scale(m->normal, A->radius + m->sep[0] * 0.5f));
    m->id[0] = 0;
    return m->n = 1;
}

/* A poligono, B circulo; la normal va de A a B */
static int collide_polygon_circle(const Rigid *A, const Rigid *B, Manifold *m)
{
    V2 c = B->p;
    float r = B->radius, best = -1e30f;
    int edge = 0;
    for (int i = 0; i < A->nv; i++) {
        float s = dot(A->wn[i], sub(c, A->wv[i]));
        if (s > r) return 0;
        if (s > best) { best = s; edge = i; }
    }
    V2 v1 = A->wv[edge], v2_ = A->wv[(edge + 1) % A->nv];
    m->id[0] = (uint32_t)edge;
    if (best < 1e-6f) {                                 /* el centro esta adentro */
        m->normal = A->wn[edge];
        m->sep[0] = best - r;
    } else {
        float u1 = dot(sub(c, v1), sub(v2_, v1));
        float u2 = dot(sub(c, v2_), sub(v1, v2_));
        V2 corner;
        if (u1 <= 0) corner = v1;
        else if (u2 <= 0) corner = v2_;
        else { corner = v2(0, 0); }
        if (u1 <= 0 || u2 <= 0) {
            float d = len(sub(c, corner));
            if (d > r) return 0;
            m->normal = d > 1e-6f ? scale(sub(c, corner), 1.0f / d) : A->wn[edge];
            m->sep[0] = d - r;
            m->id[0] |= (u1 <= 0 ? 1u : 2u) << 8;
        } else {
            m->normal = A->wn[edge];
            m->sep[0] = best - r;
        }
    }
    m->p[0] = sub(c, scale(m->normal, r + m->sep[0] * 0.5f));
    return m->n = 1;
}

static float max_separation(const Rigid *p1, const Rigid *p2, int *edge)
{
    float best = -1e30f;
    *edge = 0;
    for (int i = 0; i < p1->nv; i++) {
        float si = 1e30f;
        for (int j = 0; j < p2->nv; j++) {
            float s = dot(p1->wn[i], sub(p2->wv[j], p1->wv[i]));
            if (s < si) si = s;
        }
        if (si > best) { best = si; *edge = i; }
    }
    return best;
}

typedef struct { V2 v; uint32_t id; } ClipV;

static int clip_segment(ClipV out[2], const ClipV in[2], V2 n, float offset, uint32_t clip_id)
{
    int k = 0;
    float d0 = dot(n, in[0].v) - offset, d1 = dot(n, in[1].v) - offset;
    if (d0 <= 0) out[k++] = in[0];
    if (d1 <= 0) out[k++] = in[1];
    if (d0 * d1 < 0 && k < 2) {
        float t = d0 / (d0 - d1);
        out[k].v = add(in[0].v, scale(sub(in[1].v, in[0].v), t));
        out[k].id = clip_id;
        k++;
    }
    return k;
}

static int collide_polygons(const Rigid *A, const Rigid *B, Manifold *m)
{
    int ea, eb;
    float sa = max_separation(A, B, &ea);
    if (sa > 0) return 0;
    float sb = max_separation(B, A, &eb);
    if (sb > 0) return 0;
    const Rigid *p1 = A, *p2 = B;
    int edge = ea, flip = 0;
    if (sb > sa + 0.05f) { p1 = B; p2 = A; edge = eb; flip = 1; }

    V2 n1 = p1->wn[edge];
    int inc = 0;
    float least = 1e30f;
    for (int i = 0; i < p2->nv; i++) {
        float d = dot(n1, p2->wn[i]);
        if (d < least) { least = d; inc = i; }
    }
    ClipV incident[2] = {
        { p2->wv[inc], (uint32_t)inc << 8 },
        { p2->wv[(inc + 1) % p2->nv], (uint32_t)((inc + 1) % p2->nv) << 8 },
    };
    V2 v11 = p1->wv[edge], v12 = p1->wv[(edge + 1) % p1->nv];
    V2 tangent = norm(sub(v12, v11));
    ClipV c1[2], c2[2];
    if (clip_segment(c1, incident, scale(tangent, -1), -dot(tangent, v11), (uint32_t)edge | 0x10000u) < 2) return 0;
    if (clip_segment(c2, c1, tangent, dot(tangent, v12), (uint32_t)((edge + 1) % p1->nv) | 0x20000u) < 2) return 0;
    float front = dot(n1, v11);
    m->n = 0;
    m->normal = flip ? scale(n1, -1) : n1;
    for (int i = 0; i < 2; i++) {
        float sep = dot(n1, c2[i].v) - front;
        if (sep > 0) continue;
        m->p[m->n] = sub(c2[i].v, scale(n1, sep * 0.5f));
        m->sep[m->n] = sep;
        m->id[m->n] = c2[i].id ^ ((uint32_t)edge << 24) ^ ((uint32_t)flip << 31);
        m->n++;
    }
    return m->n;
}

static int collide(const Rigid *A, const Rigid *B, Manifold *m)
{
    m->n = 0;
    if (A->shape == FW_RIGID_SHAPE_CIRCLE && B->shape == FW_RIGID_SHAPE_CIRCLE) return collide_circles(A, B, m);
    if (A->shape == FW_RIGID_SHAPE_POLYGON && B->shape == FW_RIGID_SHAPE_POLYGON) return collide_polygons(A, B, m);
    if (A->shape == FW_RIGID_SHAPE_POLYGON) return collide_polygon_circle(A, B, m);
    int n = collide_polygon_circle(B, A, m);           /* al reves: dar vuelta la normal */
    m->normal = scale(m->normal, -1);
    return n;
}

static uint64_t pair_key(const Rigid *a, const Rigid *b) { return ((uint64_t)a->id << 32) | b->id; }

static int32_t hash_slot(uint64_t key) { return (int32_t)((key * 0x9E3779B97F4A7C15ull) >> 40) & (g_hash_cap - 1); }

static const Arbiter *find_old(uint64_t key)
{
    if (!g_hash_cap) return NULL;
    for (int32_t s = hash_slot(key);; s = (s + 1) & (g_hash_cap - 1)) {
        int32_t i = g_hash[s];
        if (i < 0) return NULL;
        if (g_arb[i].key == key) return &g_arb[i];
    }
}

static void build_hash(void)
{
    int32_t need = 64;
    while (need < g_narb * 2) need *= 2;
    if (need > g_hash_cap) {
        int32_t *h = realloc(g_hash, (size_t)need * sizeof *h);
        if (!h) { g_hash_cap = 0; return; }
        g_hash = h;
        g_hash_cap = need;
    }
    for (int32_t i = 0; i < g_hash_cap; i++) g_hash[i] = -1;
    for (int32_t i = 0; i < g_narb; i++) {
        int32_t s = hash_slot(g_arb[i].key);
        while (g_hash[s] >= 0) s = (s + 1) & (g_hash_cap - 1);
        g_hash[s] = i;
    }
}

static bool can_collide(const Rigid *a, const Rigid *b)
{
    if (a->im == 0 && b->im == 0) return false;
    if (!(a->cat & b->mask) || !(b->cat & a->mask)) return false;
    if (!(a->minx <= b->maxx && b->minx <= a->maxx && a->miny <= b->maxy && b->miny <= a->maxy)) return false;
    for (int32_t i = 0; i < g_jn; i++) {                 /* los unidos por un pin no chocan entre si */
        const Joint *j = g_jlist[i];
        if (j->type == FW_JOINT_TYPE_PIN && !j->broken && ((j->a == a && j->b == b) || (j->a == b && j->b == a)))
            return false;
    }
    return true;
}

static void find_contacts(void)
{
    build_hash();
    int32_t n = 0;
    for (int32_t i = 0; i < g_n; i++)
        for (int32_t j = i + 1; j < g_n; j++) {
            Rigid *a = g_list[i], *b = g_list[j];
            if (!can_collide(a, b)) continue;
            Manifold m;
            if (!collide(a, b, &m)) continue;
            if (!grow((void **)&g_next, &g_next_cap, n + 1, sizeof *g_next)) continue;
            Arbiter *ar = &g_next[n++];
            memset(ar, 0, sizeof *ar);
            ar->a = a;
            ar->b = b;
            ar->key = pair_key(a, b);
            ar->n = m.n;
            ar->normal = m.normal;
            ar->friction = sqrtf(a->friction * b->friction);
            ar->bounce = a->bounce > b->bounce ? a->bounce : b->bounce;
            const Arbiter *old = find_old(ar->key);
            ar->fresh = old == NULL;
            for (int k = 0; k < m.n; k++) {
                Contact *c = &ar->c[k];
                c->p = m.p[k];
                c->sep = m.sep[k];
                c->id = m.id[k];
                for (int o = 0; old && o < old->n; o++)
                    if (old->c[o].id == c->id) { c->Pn = old->c[o].Pn; c->Pt = old->c[o].Pt; }
            }
        }
    Arbiter *t = g_arb;                                    /* los nuevos pasan a ser los actuales */
    int32_t tc = g_arb_cap;
    g_arb = g_next;
    g_arb_cap = g_next_cap;
    g_next = t;
    g_next_cap = tc;
    g_narb = n;
}

/* ==== Solver =================================================================== */
static V2 point_velocity(const Rigid *b, V2 r) { return add(b->v, cross_sv(b->w, r)); }

static void apply(Rigid *a, Rigid *b, V2 r1, V2 r2, V2 P)
{
    a->v = sub(a->v, scale(P, a->im));
    a->w -= a->iI * cross(r1, P);
    b->v = add(b->v, scale(P, b->im));
    b->w += b->iI * cross(r2, P);
}

static void prestep_arbiter(Arbiter *ar, float inv_dt)
{
    Rigid *a = ar->a, *b = ar->b;
    V2 n = ar->normal, t = v2(n.y, -n.x);
    float hit = 0;
    V2 hit_p = v2(0, 0);
    for (int i = 0; i < ar->n; i++) {
        Contact *c = &ar->c[i];
        c->r1 = sub(c->p, a->p);
        c->r2 = sub(c->p, b->p);
        float rn1 = cross(c->r1, n), rn2 = cross(c->r2, n);
        float kn = a->im + b->im + a->iI * rn1 * rn1 + b->iI * rn2 * rn2;
        c->mn = kn > 0 ? 1.0f / kn : 0;
        float rt1 = cross(c->r1, t), rt2 = cross(c->r2, t);
        float kt = a->im + b->im + a->iI * rt1 * rt1 + b->iI * rt2 * rt2;
        c->mt = kt > 0 ? 1.0f / kt : 0;
        float pen = c->sep + SLOP;
        c->bias = -BIAS * inv_dt * (pen < 0 ? pen : 0);
        float vn = dot(sub(point_velocity(b, c->r2), point_velocity(a, c->r1)), n);
        if (vn < -BOUNCE_MIN && ar->bounce > 0 && -ar->bounce * vn > c->bias) c->bias = -ar->bounce * vn;
        if (-vn > hit) { hit = -vn; hit_p = c->p; }
        apply(a, b, c->r1, c->r2, add(scale(n, c->Pn), scale(t, c->Pt)));   /* warm start */
    }
    if (ar->fresh && g_hit_n < MAX_HITS) {
        Hit *h = &g_hits[g_hit_n++];
        h->a = a->handle;
        h->b = b->handle;
        h->speed = hit;
        h->x = ar->n ? (hit > 0 ? hit_p.x : ar->c[0].p.x) : 0;
        h->y = ar->n ? (hit > 0 ? hit_p.y : ar->c[0].p.y) : 0;
    }
}

static void solve_arbiter(Arbiter *ar)
{
    Rigid *a = ar->a, *b = ar->b;
    V2 n = ar->normal, t = v2(n.y, -n.x);
    for (int i = 0; i < ar->n; i++) {
        Contact *c = &ar->c[i];
        V2 dv = sub(point_velocity(b, c->r2), point_velocity(a, c->r1));
        float dPn = c->mn * (-dot(dv, n) + c->bias);
        float old = c->Pn;
        c->Pn = old + dPn > 0 ? old + dPn : 0;
        apply(a, b, c->r1, c->r2, scale(n, c->Pn - old));

        dv = sub(point_velocity(b, c->r2), point_velocity(a, c->r1));
        float dPt = c->mt * -dot(dv, t);
        float max = ar->friction * c->Pn;
        old = c->Pt;
        float nt = old + dPt;
        c->Pt = nt < -max ? -max : nt > max ? max : nt;
        apply(a, b, c->r1, c->r2, scale(t, c->Pt - old));
    }
}

static void prestep_joint(Joint *j, float dt, float inv_dt)
{
    Rigid *a = j->a, *b = j->b;
    j->r1 = rot(j->la, cosf(a->a), sinf(a->a));
    j->r2 = rot(j->lb, cosf(b->a), sinf(b->a));
    V2 r1 = j->r1, r2 = j->r2;
    if (j->type == FW_JOINT_TYPE_PIN) {
        float k11 = a->im + b->im + a->iI * r1.y * r1.y + b->iI * r2.y * r2.y;
        float k12 = -a->iI * r1.x * r1.y - b->iI * r2.x * r2.y;
        float k22 = a->im + b->im + a->iI * r1.x * r1.x + b->iI * r2.x * r2.x;
        float det = k11 * k22 - k12 * k12;
        det = det != 0 ? 1.0f / det : 0;
        j->M[0] = det * k22; j->M[1] = -det * k12; j->M[2] = -det * k12; j->M[3] = det * k11;
        V2 dp = sub(add(b->p, r2), add(a->p, r1));
        j->bias_v = scale(dp, -BIAS * inv_dt);
        float ii = a->iI + b->iI;
        j->ang_mass = ii > 0 ? 1.0f / ii : 0;
        if (!j->motor) j->motor_P = 0;
        if (!j->limits) j->lower_P = j->upper_P = 0;
        apply(a, b, r1, r2, j->P);
        float ang = j->motor_P + j->lower_P - j->upper_P;
        a->w -= a->iI * ang;
        b->w += b->iI * ang;
    } else if (j->type == FW_JOINT_TYPE_DISTANCE) {
        V2 d = sub(add(b->p, r2), add(a->p, r1));
        float l = len(d);
        j->u = l > 1e-4f ? scale(d, 1.0f / l) : v2(0, 0);
        float c1 = cross(r1, j->u), c2 = cross(r2, j->u);
        float k = a->im + a->iI * c1 * c1 + b->im + b->iI * c2 * c2;
        float C = l - j->length;
        j->gamma = 0;
        if (j->hz > 0 && !j->rope && k > 0) {
            float m = 1.0f / k, omega = 2.0f * PI_F * j->hz;
            float damp = 2.0f * m * j->damping * omega, stiff = m * omega * omega;
            float g = dt * (damp + dt * stiff);
            j->gamma = g > 0 ? 1.0f / g : 0;
            j->dbias = C * dt * stiff * j->gamma;
            k += j->gamma;
        } else {
            j->dbias = C > 0 || !j->rope ? BIAS * C * inv_dt : C * inv_dt;   /* soga floja: deja acercarse */
        }
        j->dmass = k > 0 ? 1.0f / k : 0;
        apply(a, b, r1, r2, scale(j->u, j->dP));
    } else {                                                        /* mouse */
        float m = a->m > 0 ? a->m : 1.0f, omega = 2.0f * PI_F * 5.0f;
        float damp = 2.0f * m * 0.7f * omega, stiff = m * omega * omega;
        float g = dt * (damp + dt * stiff);
        j->gamma = g > 0 ? 1.0f / g : 0;
        j->beta = dt * stiff * j->gamma;
        float k11 = a->im + a->iI * r1.y * r1.y + j->gamma;
        float k12 = -a->iI * r1.x * r1.y;
        float k22 = a->im + a->iI * r1.x * r1.x + j->gamma;
        float det = k11 * k22 - k12 * k12;
        det = det != 0 ? 1.0f / det : 0;
        j->M[0] = det * k22; j->M[1] = -det * k12; j->M[2] = -det * k12; j->M[3] = det * k11;
        j->bias_v = scale(sub(add(a->p, r1), j->target), j->beta);
        a->w *= 0.98f;
        a->v = add(a->v, scale(j->P, a->im));
        a->w += a->iI * cross(r1, j->P);
    }
}

static void solve_joint(Joint *j, float dt, float inv_dt)
{
    Rigid *a = j->a, *b = j->b;
    V2 r1 = j->r1, r2 = j->r2;
    if (j->type == FW_JOINT_TYPE_PIN) {
        if (j->motor && j->ang_mass > 0) {
            float imp = -j->ang_mass * (b->w - a->w - j->motor_speed);
            float old = j->motor_P, max = j->max_torque * dt;
            j->motor_P = old + imp < -max ? -max : old + imp > max ? max : old + imp;
            imp = j->motor_P - old;
            a->w -= a->iI * imp;
            b->w += b->iI * imp;
        }
        if (j->limits && j->ang_mass > 0) {
            float angle = b->a - a->a - j->ref_angle;
            float C = angle - j->lower;                                  /* abajo del minimo si < 0 */
            float bias = C > 0 ? C * inv_dt : BIAS * C * inv_dt;
            float imp = -j->ang_mass * (b->w - a->w + bias);
            float old = j->lower_P;
            j->lower_P = old + imp > 0 ? old + imp : 0;
            imp = j->lower_P - old;
            a->w -= a->iI * imp;
            b->w += b->iI * imp;
            C = j->upper - angle;
            bias = C > 0 ? C * inv_dt : BIAS * C * inv_dt;
            imp = -j->ang_mass * (a->w - b->w + bias);
            old = j->upper_P;
            j->upper_P = old + imp > 0 ? old + imp : 0;
            imp = j->upper_P - old;
            a->w += a->iI * imp;
            b->w -= b->iI * imp;
        }
        V2 dv = sub(point_velocity(b, r2), point_velocity(a, r1));
        V2 e = sub(j->bias_v, dv);
        V2 imp = v2(j->M[0] * e.x + j->M[1] * e.y, j->M[2] * e.x + j->M[3] * e.y);
        j->P = add(j->P, imp);
        apply(a, b, r1, r2, imp);
        j->force = len(j->P) * inv_dt;
    } else if (j->type == FW_JOINT_TYPE_DISTANCE) {
        float cdot = dot(j->u, sub(point_velocity(b, r2), point_velocity(a, r1)));
        float imp = -j->dmass * (cdot + j->dbias + j->gamma * j->dP);
        float old = j->dP;
        j->dP = old + imp;
        if (j->rope && j->dP > 0) j->dP = 0;                              /* la soga solo tira */
        imp = j->dP - old;
        apply(a, b, r1, r2, scale(j->u, imp));
        j->force = fabsf(j->dP) * inv_dt;
    } else {
        V2 cdot = point_velocity(a, r1);
        V2 e = scale(add(add(cdot, j->bias_v), scale(j->P, j->gamma)), -1);
        V2 imp = v2(j->M[0] * e.x + j->M[1] * e.y, j->M[2] * e.x + j->M[3] * e.y);
        V2 old = j->P;
        j->P = add(j->P, imp);
        float max = j->max_force * dt, l = len(j->P);
        if (l > max && l > 0) j->P = scale(j->P, max / l);
        imp = sub(j->P, old);
        a->v = add(a->v, scale(imp, a->im));
        a->w += a->iI * cross(r1, imp);
        j->force = len(j->P) * inv_dt;
    }
}

static void step(float dt)
{
    float inv_dt = 1.0f / dt;
    for (int32_t i = 0; i < g_n; i++) update_geometry(g_list[i]);
    find_contacts();
    for (int32_t i = 0; i < g_n; i++) {                  /* velocidades */
        Rigid *b = g_list[i];
        if (b->im == 0) continue;
        b->v = add(b->v, scale(add(scale(g_gravity, b->gscale), scale(b->f, b->im)), dt));
        b->w += dt * b->iI * b->t;
        b->v = scale(b->v, 1.0f / (1.0f + dt * b->lin_damp));
        b->w *= 1.0f / (1.0f + dt * b->ang_damp);
    }
    for (int32_t i = 0; i < g_narb; i++) prestep_arbiter(&g_arb[i], inv_dt);
    for (int32_t i = 0; i < g_jn; i++) if (!g_jlist[i]->broken) prestep_joint(g_jlist[i], dt, inv_dt);
    for (int it = 0; it < g_iterations; it++) {
        for (int32_t i = 0; i < g_narb; i++) solve_arbiter(&g_arb[i]);
        for (int32_t i = 0; i < g_jn; i++) if (!g_jlist[i]->broken) solve_joint(g_jlist[i], dt, inv_dt);
    }
    for (int32_t i = 0; i < g_n; i++) {                  /* posiciones */
        Rigid *b = g_list[i];
        if (b->im == 0 && b->v.x == 0 && b->v.y == 0 && b->w == 0) continue;
        b->p = add(b->p, scale(b->v, dt));
        b->a += dt * b->w;
    }
    for (int32_t i = 0; i < g_jn; i++) {                 /* uniones que se rompen */
        Joint *j = g_jlist[i];
        if (!j->broken && j->break_force > 0 && j->force > j->break_force) {
            j->broken = true;
            j->P = v2(0, 0);
            j->dP = j->motor_P = j->lower_P = j->upper_P = 0;
        }
    }
}

static void simulate(float dt)
{
    g_hit_n = 0;
    if (g_paused || g_n == 0) {
        for (int32_t i = 0; i < g_n; i++) update_geometry(g_list[i]);
        return;
    }
    g_acc += dt;
    int steps = 0;
    while (g_acc + 1e-7 >= STEP && steps < MAX_STEPS) {
        step(STEP);
        g_acc -= STEP;
        steps++;
    }
    if (steps == MAX_STEPS) g_acc = 0;
    for (int32_t i = 0; i < g_n; i++) {
        Rigid *b = g_list[i];
        update_geometry(b);
        b->f = v2(0, 0);
        b->t = 0;
        b->contacts = 0;
    }
    for (int32_t i = 0; i < g_narb; i++) { g_arb[i].a->contacts++; g_arb[i].b->contacts++; }
}

/* ==== Consultas ================================================================ */
FW_API FwBool FW_CALL fw_rigid_touching(FwRigid ha, FwRigid hb)
{
    Rigid *a = get(ha, __func__), *b = get(hb, __func__);
    if (!a || !b) return FW_FALSE;
    uint64_t k1 = pair_key(a, b), k2 = pair_key(b, a);
    for (int32_t i = 0; i < g_narb; i++)
        if (g_arb[i].key == k1 || g_arb[i].key == k2) return FW_TRUE;
    return FW_FALSE;
}

FW_API int32_t FW_CALL fw_rigid_contact_count(FwRigid h) { Rigid *b = get(h, __func__); return b ? b->contacts : 0; }
FW_API int32_t FW_CALL fw_rigid_hit_count(void) { FW_CHECK_INIT(0); return g_hit_n; }

#define HIT_GETTER(type, name, field, none) \
    FW_API type FW_CALL fw_rigid_hit_##name(int32_t i) { FW_CHECK_INIT(none); return i >= 0 && i < g_hit_n ? g_hits[i].field : none; }
HIT_GETTER(FwRigid, a, a, 0)
HIT_GETTER(FwRigid, b, b, 0)
HIT_GETTER(float, speed, speed, 0)
HIT_GETTER(float, x, x, 0)
HIT_GETTER(float, y, y, 0)

static bool contains(const Rigid *b, V2 p)
{
    if (b->shape == FW_RIGID_SHAPE_CIRCLE) return len(sub(p, b->p)) <= b->radius;
    for (int i = 0; i < b->nv; i++)
        if (dot(b->wn[i], sub(p, b->wv[i])) > 0) return false;
    return true;
}

FW_API FwRigid FW_CALL fw_rigid_at(float x, float y)
{
    FW_CHECK_INIT(0);
    FwRigid fixed = 0;
    for (int32_t i = g_n - 1; i >= 0; i--) {            /* los ultimos creados estan "arriba" */
        if (!contains(g_list[i], v2(x, y))) continue;
        if (g_list[i]->im > 0) return g_list[i]->handle;
        if (!fixed) fixed = g_list[i]->handle;
    }
    return fixed;
}

static bool ray_body(const Rigid *b, V2 p1, V2 d, float max_t, float *t_out, V2 *n_out)
{
    if (b->shape == FW_RIGID_SHAPE_CIRCLE) {
        V2 s = sub(p1, b->p);
        float bq = dot(s, d), c = dot(s, s) - b->radius * b->radius, rr = dot(d, d);
        float disc = bq * bq - rr * c;
        if (rr <= 0 || disc < 0) return false;
        float t = (-bq - sqrtf(disc)) / rr;
        if (t < 0 || t > max_t) return false;
        *t_out = t;
        *n_out = norm(add(s, scale(d, t)));
        return true;
    }
    float lower = 0, upper = max_t;
    int index = -1;
    for (int i = 0; i < b->nv; i++) {
        float num = dot(b->wn[i], sub(b->wv[i], p1)), den = dot(b->wn[i], d);
        if (den == 0) { if (num < 0) return false; continue; }
        if (den < 0 && num < lower * den) { lower = num / den; index = i; }
        else if (den > 0 && num < upper * den) upper = num / den;
        if (upper < lower) return false;
    }
    if (index < 0) return false;
    *t_out = lower;
    *n_out = b->wn[index];
    return true;
}

FW_API FwRigid FW_CALL fw_rigid_raycast(float x1, float y1, float x2, float y2)
{
    FW_CHECK_INIT(0);
    V2 p1 = v2(x1, y1), d = v2(x2 - x1, y2 - y1);
    float best = 1.0f;
    FwRigid hit = 0;
    V2 normal = v2(0, 0);
    for (int32_t i = 0; i < g_n; i++) {
        float t;
        V2 n;
        if (ray_body(g_list[i], p1, d, best, &t, &n) && (t < best || !hit)) { best = t; hit = g_list[i]->handle; normal = n; }
    }
    g_ray.fraction = hit ? best : 1.0f;
    g_ray.p = add(p1, scale(d, g_ray.fraction));
    g_ray.n = normal;
    return hit;
}

FW_API float FW_CALL fw_rigid_ray_x(void)        { FW_CHECK_INIT(0); return g_ray.p.x; }
FW_API float FW_CALL fw_rigid_ray_y(void)        { FW_CHECK_INIT(0); return g_ray.p.y; }
FW_API float FW_CALL fw_rigid_ray_normal_x(void) { FW_CHECK_INIT(0); return g_ray.n.x; }
FW_API float FW_CALL fw_rigid_ray_normal_y(void) { FW_CHECK_INIT(0); return g_ray.n.y; }
FW_API float FW_CALL fw_rigid_ray_fraction(void) { FW_CHECK_INIT(0); return g_ray.fraction; }

/* ==== Uniones ==================================================================== */
static Rigid *body_or_ground(FwRigid h, const char *fn, bool *ok)
{
    *ok = true;
    if (!h) return &g_ground;
    Rigid *b = get(h, fn);
    if (!b) *ok = false;
    return b;
}

static V2 to_local(const Rigid *b, V2 world) { return rot(sub(world, b->p), cosf(-b->a), sinf(-b->a)); }

static FwJoint add_joint(Joint *j)
{
    if (!grow((void **)&g_jlist, &g_jcap, g_jn + 1, sizeof *g_jlist)) { free(j); return 0; }
    j->handle = fw__pool_add(&g_joints, j);
    if (!j->handle) { free(j); return 0; }
    g_jlist[g_jn++] = j;
    return j->handle;
}

FW_API FwJoint FW_CALL fw_joint_pin(FwRigid ha, FwRigid hb, float x, float y)
{
    FW_CHECK_INIT(0);
    bool oka, okb;
    Rigid *a = body_or_ground(ha, __func__, &oka), *b = body_or_ground(hb, __func__, &okb);
    if (!oka || !okb) return 0;
    if (a == b) { fw__set_error("fw_joint_pin: hacen falta dos cuerpos distintos"); return 0; }
    Joint *j = calloc(1, sizeof *j);
    if (!j) return 0;
    j->type = FW_JOINT_TYPE_PIN;
    j->a = a;
    j->b = b;
    j->la = to_local(a, v2(x, y));
    j->lb = to_local(b, v2(x, y));
    j->ref_angle = b->a - a->a;
    return add_joint(j);
}

FW_API FwJoint FW_CALL fw_joint_distance(FwRigid ha, float ax, float ay, FwRigid hb, float bx, float by)
{
    FW_CHECK_INIT(0);
    bool oka, okb;
    Rigid *a = body_or_ground(ha, __func__, &oka), *b = body_or_ground(hb, __func__, &okb);
    if (!oka || !okb) return 0;
    if (a == b) { fw__set_error("fw_joint_distance: hacen falta dos cuerpos distintos"); return 0; }
    Joint *j = calloc(1, sizeof *j);
    if (!j) return 0;
    j->type = FW_JOINT_TYPE_DISTANCE;
    j->a = a;
    j->b = b;
    j->la = to_local(a, v2(ax, ay));
    j->lb = to_local(b, v2(bx, by));
    j->length = len(v2(bx - ax, by - ay));
    return add_joint(j);
}

FW_API FwJoint FW_CALL fw_joint_mouse(FwRigid h, float x, float y, float max_force)
{
    FW_CHECK_INIT(0);
    Rigid *b = get(h, __func__);
    if (!b) return 0;
    if (b->im == 0) { fw__set_error("fw_joint_mouse: el cuerpo es fijo"); return 0; }
    Joint *j = calloc(1, sizeof *j);
    if (!j) return 0;
    j->type = FW_JOINT_TYPE_MOUSE;
    j->a = b;
    j->b = &g_ground;
    j->la = to_local(b, v2(x, y));
    j->target = v2(x, y);
    j->max_force = max_force > 0 ? max_force : 1000.0f * b->m;
    return add_joint(j);
}

FW_API void FW_CALL fw_joint_free(FwJoint h)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; i < g_jn; i++)
        if (g_jlist[i]->handle == h) { remove_joint_at(i); return; }
}

FW_API FwBool  FW_CALL fw_joint_is_valid(FwJoint h) { FW_CHECK_INIT(FW_FALSE); return fw__pool_get(&g_joints, h) != NULL; }
FW_API int32_t FW_CALL fw_joint_type(FwJoint h)     { Joint *j = jget(h, __func__); return j ? j->type : -1; }
FW_API FwBool  FW_CALL fw_joint_broken(FwJoint h)   { Joint *j = jget(h, __func__); return j ? j->broken : FW_FALSE; }
FW_API float   FW_CALL fw_joint_force(FwJoint h)    { Joint *j = jget(h, __func__); return j && !j->broken ? j->force : 0; }

FW_API void FW_CALL fw_joint_set_target(FwJoint h, float x, float y) { Joint *j = jget(h, __func__); if (j) j->target = v2(x, y); }
FW_API void FW_CALL fw_joint_set_length(FwJoint h, float l)          { Joint *j = jget(h, __func__); if (j) j->length = l < 0 ? 0 : l; }
FW_API void FW_CALL fw_joint_set_rope(FwJoint h, FwBool rope)        { Joint *j = jget(h, __func__); if (j) j->rope = rope != 0; }
FW_API void FW_CALL fw_joint_set_break_force(FwJoint h, float f)     { Joint *j = jget(h, __func__); if (j) j->break_force = f < 0 ? 0 : f; }

FW_API void FW_CALL fw_joint_set_spring(FwJoint h, float hz, float damping)
{
    Joint *j = jget(h, __func__);
    if (!j) return;
    j->hz = hz < 0 ? 0 : hz;
    j->damping = damping < 0 ? 0 : damping;
}

FW_API void FW_CALL fw_joint_set_motor(FwJoint h, float dps, float max_torque)
{
    Joint *j = jget(h, __func__);
    if (!j) return;
    j->motor = max_torque > 0;
    j->motor_speed = dps / DEG;
    j->max_torque = max_torque;
}

FW_API void FW_CALL fw_joint_set_limits(FwJoint h, float min_deg, float max_deg)
{
    Joint *j = jget(h, __func__);
    if (!j) return;
    j->limits = min_deg <= max_deg;
    j->lower = min_deg / DEG;
    j->upper = max_deg / DEG;
}

FW_API float FW_CALL fw_joint_angle(FwJoint h)
{
    Joint *j = jget(h, __func__);
    return j ? (j->b->a - j->a->a - j->ref_angle) * DEG : 0;
}

static V2 anchor(const Rigid *b, V2 local) { return add(b->p, rot(local, cosf(b->a), sinf(b->a))); }

FW_API float FW_CALL fw_joint_ax(FwJoint h) { Joint *j = jget(h, __func__); return j ? anchor(j->a, j->la).x : 0; }
FW_API float FW_CALL fw_joint_ay(FwJoint h) { Joint *j = jget(h, __func__); return j ? anchor(j->a, j->la).y : 0; }

FW_API float FW_CALL fw_joint_bx(FwJoint h)
{
    Joint *j = jget(h, __func__);
    if (!j) return 0;
    return j->type == FW_JOINT_TYPE_MOUSE ? j->target.x : anchor(j->b, j->lb).x;
}

FW_API float FW_CALL fw_joint_by(FwJoint h)
{
    Joint *j = jget(h, __func__);
    if (!j) return 0;
    return j->type == FW_JOINT_TYPE_MOUSE ? j->target.y : anchor(j->b, j->lb).y;
}

/* ==== Dibujo ====================================================================== */
static void draw_body(const Rigid *b, FwColor fill, FwColor line)
{
    if (b->shape == FW_RIGID_SHAPE_CIRCLE) {
        if (fill & 0xFF) fw_fill_circle(b->p.x, b->p.y, b->radius, fill);
        if (line & 0xFF) {
            fw_draw_circle(b->p.x, b->p.y, b->radius, line);
            fw_draw_line(b->p.x, b->p.y, b->p.x + cosf(b->a) * b->radius, b->p.y + sinf(b->a) * b->radius, line);
        }
        return;
    }
    if (fill & 0xFF)
        for (int i = 1; i + 1 < b->nv; i++)
            fw_fill_triangle(b->wv[0].x, b->wv[0].y, b->wv[i].x, b->wv[i].y, b->wv[i + 1].x, b->wv[i + 1].y, fill);
    if (line & 0xFF)
        for (int i = 0; i < b->nv; i++) {
            V2 p = b->wv[i], q = b->wv[(i + 1) % b->nv];
            fw_draw_line(p.x, p.y, q.x, q.y, line);
        }
}

FW_API void FW_CALL fw_rigid_draw(FwRigid h, FwColor fill, FwColor line)
{
    Rigid *b = get(h, __func__);
    if (b) draw_body(b, fill, line);
}

static void draw_joint(const Joint *j, FwColor color)
{
    if (j->broken) return;
    V2 a = anchor(j->a, j->la);
    V2 b = j->type == FW_JOINT_TYPE_MOUSE ? j->target : anchor(j->b, j->lb);
    if (j->type == FW_JOINT_TYPE_PIN) {
        fw_draw_circle(a.x, a.y, 2.5f, color);
        if (j->a != &g_ground) fw_draw_line(j->a->p.x, j->a->p.y, a.x, a.y, color);
        if (j->b != &g_ground) fw_draw_line(j->b->p.x, j->b->p.y, a.x, a.y, color);
    } else {
        fw_draw_line(a.x, a.y, b.x, b.y, color);
    }
}

FW_API void FW_CALL fw_joint_draw(FwJoint h, FwColor color)
{
    Joint *j = jget(h, __func__);
    if (j) draw_joint(j, color);
}

FW_API void FW_CALL fw_rigid_draw_world(FwColor line)
{
    FW_CHECK_INIT_VOID();
    for (int32_t i = 0; i < g_n; i++) draw_body(g_list[i], 0, line);
    for (int32_t i = 0; i < g_jn; i++) draw_joint(g_jlist[i], line);
}

/* ==== Subsistema =================================================================== */
static bool rigid_init(void)
{
    fw__pool_init(&g_bodies);
    fw__pool_init(&g_joints);
    memset(&g_ground, 0, sizeof g_ground);
    g_gravity = v2(0, 0);
    g_iterations = 8;
    g_paused = false;
    g_acc = 0;
    g_next_id = 0;
    g_n = g_jn = g_narb = g_hit_n = 0;
    return true;
}

static void free_item(void *p) { free(p); }

static void rigid_shutdown(void)
{
    fw__pool_clear(&g_joints, free_item);
    fw__pool_clear(&g_bodies, free_item);
    free(g_list); g_list = NULL; g_n = g_cap = 0;
    free(g_jlist); g_jlist = NULL; g_jn = g_jcap = 0;
    free(g_arb); g_arb = NULL; g_narb = g_arb_cap = 0;
    free(g_next); g_next = NULL; g_next_cap = 0;
    free(g_hash); g_hash = NULL; g_hash_cap = 0;
}

void fw__rigid_simulate(float dt) { simulate(dt); }      /* para las pruebas: tiempo exacto */

static void rigid_begin_frame(void) { if (!fw__fixed_on()) simulate(fw_delta()); }
static void rigid_fixed_step(float dt) { simulate(dt); }

const FwSubsystem fw__rigid_subsystem = {
    .name = "rigid",
    .init = rigid_init,
    .shutdown = rigid_shutdown,
    .begin_frame = rigid_begin_frame,
    .fixed_step = rigid_fixed_step,
};
