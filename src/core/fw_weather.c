/* fw_weather.c - Lluvia, nieve, nubes, niebla, viento y relampagos.
 *
 * Lluvia: gotas (segmentos) en coordenadas de pantalla que se corren con la
 * camara, y salpicaduras de un par de pixeles donde caen. Niebla: una textura
 * de ruido que se repite sin costura, tramada en pocos niveles (pixel art),
 * en dos capas que se mueven distinto. Relampago: una curva de luz con doble
 * destello. Nieve: copos de 1 o 2 pixeles que bajan lento y se mecen. Nubes:
 * sombras grandes y suaves (otra textura de ruido, sin trama) que el viento
 * arrastra por el suelo. Todo se dibuja con el contrato FwRenderApi. */
#include "fw_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DROPS   700
#define MAX_SPLASH  96
#define FOG         128
#define MAX_FLAKES  600

static const uint8_t BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

typedef struct { float x, y, len, speed; } Drop;
typedef struct { float x, y, t; } Splash;
typedef struct { float x, y, speed, phase; int32_t size; } Flake;

static struct {
    float   rain, rain_to, wind, wind_to, fog, fog_to, storm;
    float   snow, snow_to, clouds, clouds_to;
    Flake   flake[MAX_FLAKES];
    int32_t nflake;
    void   *cloudtex;
    float   force, force_to;       /* intensidad: que tan fuerte cae cada gota (0.5 normal) */
    float   fog_rgb[3], fog_rgb_to[3];
    float   transition;
    float   strike_t;              /* segundos desde el ultimo relampago (<0 = ninguno) */
    bool    started, drawn;
    Drop    drop[MAX_DROPS];
    int32_t ndrop;
    Splash  splash[MAX_SPLASH];
    float   splash_acc, time;
    float   cam_x, cam_y;
    bool    cam_known;
    void   *fogtex;
    uint32_t rng;
} W;

#define B (fw__ctx.backend)

static uint32_t next_rand(void) { W.rng ^= W.rng << 13; W.rng ^= W.rng >> 17; W.rng ^= W.rng << 5; return W.rng; }
static float rand01(void) { return (float)(next_rand() >> 8) / 16777216.0f; }
static float clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

static void defaults(void)
{
    W.rain = W.rain_to = W.wind = W.wind_to = W.fog = W.fog_to = W.storm = 0;
    W.snow = W.snow_to = W.clouds = W.clouds_to = 0;
    W.nflake = 0;
    W.force = W.force_to = 0.5f;
    W.fog_rgb[0] = W.fog_rgb_to[0] = 70; W.fog_rgb[1] = W.fog_rgb_to[1] = 74; W.fog_rgb[2] = W.fog_rgb_to[2] = 84;
    W.transition = 0;
    W.strike_t = -1;
    W.ndrop = 0;
    memset(W.splash, 0, sizeof W.splash);
}

static bool weather_init(void) { memset(&W, 0, sizeof W); defaults(); W.rng = 0x7F4A7C15u; return true; }
static void weather_shutdown(void)
{
    if (B && W.fogtex) B->render->texture_free(B->self, W.fogtex);
    if (B && W.cloudtex) B->render->texture_free(B->self, W.cloudtex);
    memset(&W, 0, sizeof W);
}

/* Un valor se acerca a su destino: de una, o a la velocidad de la transicion */
static float approach(float v, float to, float range, float dt)
{
    if (W.transition <= 0) return to;
    float step = range * dt / W.transition;
    return v < to ? fminf(v + step, to) : fmaxf(v - step, to);
}

static float strike_light(float t)          /* destello, apagon, destello, se va */
{
    if (t < 0) return 0;
    if (t < 0.06f) return 1.0f;
    if (t < 0.13f) return 0.15f;
    if (t < 0.21f) return 0.8f;
    float k = 1.0f - (t - 0.21f) / 0.7f;
    return k > 0 ? 0.8f * k * k : 0;
}

static void respawn(Drop *d, int32_t w, int32_t h, bool anywhere)
{
    d->x = rand01() * (float)(w + 80) - 40;
    d->y = anywhere ? rand01() * (float)h : -rand01() * 40 - 8;
    d->len = 4 + floorf(rand01() * 5);
    d->speed = 230 + rand01() * 120;
}

static void respawn_flake(Flake *f, int32_t w, int32_t h, bool anywhere)
{
    f->x = rand01() * (float)(w + 120) - 60;
    f->y = anywhere ? rand01() * (float)h : -rand01() * 30 - 4;
    f->speed = 16 + rand01() * 26;
    f->phase = rand01() * 6.2832f;
    f->size = rand01() < 0.25f ? 2 : 1;                  /* algunos, mas cerca */
}

static void weather_begin_frame(void)
{
    float dt = fw_delta();
    W.drawn = false;
    W.started = false;
    W.time += dt;
    W.rain = approach(W.rain, W.rain_to, 1, dt);
    W.force = approach(W.force, W.force_to, 1, dt);
    W.fog = approach(W.fog, W.fog_to, 1, dt);
    W.wind = approach(W.wind, W.wind_to, 2, dt);
    W.snow = approach(W.snow, W.snow_to, 1, dt);
    W.clouds = approach(W.clouds, W.clouds_to, 1, dt);
    for (int i = 0; i < 3; i++) W.fog_rgb[i] = approach(W.fog_rgb[i], W.fog_rgb_to[i], 255, dt);

    if (W.strike_t >= 0) { W.strike_t += dt; if (W.strike_t > 3) W.strike_t = -1; }
    if (W.storm > 0 && dt > 0 && rand01() < W.storm / 60.0f * dt) fw_weather_lightning();

    /* gotas: tantas como pida la lluvia, para el tamano de la pantalla */
    int32_t w = fw_screen_width(), h = fw_screen_height();
    if (w <= 0 || h <= 0) return;
    int32_t want = (int32_t)(W.rain * 260.0f * (float)w * (float)h / (384.0f * 216.0f));
    if (want > MAX_DROPS) want = MAX_DROPS;
    while (W.ndrop < want) respawn(&W.drop[W.ndrop++], w, h, true);
    if (W.ndrop > want) W.ndrop = want;

    /* la camara se movio: lo que cae queda en su lugar del mundo */
    float cx = fw_camera_x(), cy = fw_camera_y(), z = fw_camera_zoom();
    float mx = W.cam_known ? (cx - W.cam_x) * z : 0, my = W.cam_known ? (cy - W.cam_y) * z : 0;
    if (fabsf(mx) > (float)w || fabsf(my) > (float)h) mx = my = 0;          /* salto: no arrastrar */
    W.cam_x = cx; W.cam_y = cy; W.cam_known = true;

    float vx = W.wind * 0.55f, vy = 1, hard = 0.5f + W.force;      /* 1 con intensidad 0.5 */
    for (int32_t i = 0; i < W.ndrop; i++) {
        Drop *d = &W.drop[i];
        d->x += vx * d->speed * hard * dt - mx;
        d->y += vy * d->speed * hard * dt - my;
        if (d->y > (float)h || d->x < -60 || d->x > (float)w + 60) respawn(d, w, h, false);
    }
    int32_t flakes = (int32_t)(W.snow * 220.0f * (float)w * (float)h / (384.0f * 216.0f));
    if (flakes > MAX_FLAKES) flakes = MAX_FLAKES;
    while (W.nflake < flakes) respawn_flake(&W.flake[W.nflake++], w, h, true);
    if (W.nflake > flakes) W.nflake = flakes;
    for (int32_t i = 0; i < W.nflake; i++) {             /* la nieve: el viento la lleva mucho */
        Flake *f = &W.flake[i];
        float sway = sinf(W.time * 1.3f + f->phase) * 9;
        f->x += (W.wind * 46 + sway) * dt * (float)f->size - mx;
        f->y += f->speed * dt * (float)f->size * 0.8f - my;
        if (f->y > (float)h || f->x < -80 || f->x > (float)w + 80) respawn_flake(f, w, h, false);
    }
    for (int32_t i = 0; i < MAX_SPLASH; i++) if (W.splash[i].t > 0) {
        W.splash[i].t -= dt; W.splash[i].x -= mx; W.splash[i].y -= my;
    }
    W.splash_acc += W.rain * 90.0f * (2 * W.force) * dt;      /* mas fuerte, mas salpica */
    for (int32_t i = 0; i < MAX_SPLASH && W.splash_acc >= 1; i++)
        if (W.splash[i].t <= 0) {
            W.splash[i] = (Splash){ floorf(rand01() * (float)w), floorf(rand01() * (float)h), 0.22f };
            W.splash_acc -= 1;
        }
    if (W.splash_acc > 4) W.splash_acc = 0;
}

static void weather_end_frame(void)
{
    if (!W.drawn && (W.rain > 0 || W.fog > 0 || W.snow > 0 || W.clouds > 0 || W.strike_t >= 0))
        fw_weather_draw();
}

static void weather_debug_text(char *out, size_t size)
{
    snprintf(out, size, "clima: lluvia %.2f nieve %.2f nubes %.2f niebla %.2f gotas %d", (double)W.rain,
             (double)W.snow, (double)W.clouds, (double)W.fog, (int)W.ndrop);
}

const FwSubsystem fw__weather_subsystem = {
    .name = "weather",
    .init = weather_init,
    .shutdown = weather_shutdown,
    .begin_frame = weather_begin_frame,
    .end_frame = weather_end_frame,
    .debug_text = weather_debug_text,
};

/* ---- Niebla: ruido de valores que se repite sin costura, tramado ---------- */
static float lattice(uint32_t x, uint32_t y, uint32_t period)
{
    x %= period; y %= period;
    uint32_t n = x * 374761393u + y * 668265263u + period * 2246822519u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return (float)((n ^ (n >> 16)) & 0xFFFF) / 65535.0f;
}

static float smooth_noise(float x, float y, uint32_t period)
{
    uint32_t ix = (uint32_t)floorf(x), iy = (uint32_t)floorf(y);
    float fx = x - floorf(x), fy = y - floorf(y);
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = lattice(ix, iy, period), b = lattice(ix + 1, iy, period);
    float c = lattice(ix, iy + 1, period), d = lattice(ix + 1, iy + 1, period);
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
}

/* Niebla: tramada en pocos niveles (pixel art). Nubes: suaves, con huecos de cielo */
static void *build_noise(bool clouds)
{
    uint32_t *px = malloc((size_t)FOG * FOG * sizeof *px);
    if (!px) return NULL;
    const int steps = 4;
    for (int y = 0; y < FOG; y++)
        for (int x = 0; x < FOG; x++) {
            float v = 0, amp = 0.55f, sum = 0;
            for (uint32_t period = 4; period <= 16; period *= 2) {
                float scale = (float)period / FOG;
                v += smooth_noise((float)x * scale, (float)y * scale, period) * amp;
                sum += amp; amp *= 0.5f;
            }
            if (clouds) {
                float c = clamp((v / sum - 0.42f) / 0.3f, 0, 1);
                px[y * FOG + x] = 0xFFFFFF00u | (uint32_t)(c * c * (3 - 2 * c) * 255.0f);
                continue;
            }
            v = clamp((v / sum - 0.35f) / 0.5f, 0, 1);                  /* bancos y huecos */
            float level = v * steps, threshold = ((float)BAYER[y & 3][x & 3] + 0.5f) / 16.0f;
            float q = (floorf(level) + (level - floorf(level) > threshold ? 1.0f : 0.0f)) / steps;
            px[y * FOG + x] = 0xFFFFFF00u | (uint32_t)(q * 255.0f);
        }
    void *tex = B->render->texture_from_pixels(B->self, FOG, FOG, px);
    free(px);
    if (!tex) return NULL;
    B->render->texture_filter(B->self, tex, clouds ? FW_FILTER_LINEAR : FW_FILTER_NEAREST);
    B->render->texture_blend(B->self, tex, FW_BLEND_ALPHA);
    return tex;
}

static bool build_fog(void)
{
    if (!W.fogtex) W.fogtex = build_noise(false);
    return W.fogtex != NULL;
}

static bool build_clouds(void)
{
    if (!W.cloudtex) W.cloudtex = build_noise(true);
    return W.cloudtex != NULL;
}

static void draw_fog_layer(void *tex, int32_t w, int32_t h, float scale, float ox, float oy, float alpha,
                           FwColor rgb)
{
    float tile = FOG * scale;
    ox = fmodf(ox, tile); if (ox > 0) ox -= tile;
    oy = fmodf(oy, tile); if (oy > 0) oy -= tile;
    ox = floorf(ox); oy = floorf(oy);
    float src[4] = { 0, 0, FOG, FOG };
    FwColor tint = rgb | (uint32_t)clamp(alpha * 255.0f, 0, 255);
    for (float y = oy; y < (float)h; y += tile)
        for (float x = ox; x < (float)w; x += tile) {
            float dst[4] = { x, y, tile, tile };
            B->render->texture_draw(B->self, tex, src, dst, 0, 0, 0, FW_FLIP_NONE, tint);
        }
}

FW_API void FW_CALL fw_weather_draw(void)
{
    FW_CHECK_INIT_VOID();
    if (fw_sort_is_active()) fw_sort_end();
    FW_BEFORE_DRAW();
    W.drawn = true;
    const FwRenderApi *R = B->render;
    void *self = B->self;
    int32_t w = fw_screen_width(), h = fw_screen_height();
    if (w <= 0 || h <= 0) return;
    float light = strike_light(W.strike_t);

    if (W.clouds > 0.001f && build_clouds()) {          /* sombras de nubes, a favor del viento */
        float z = fw_camera_zoom(), cx = fw_camera_x() * z, cy = fw_camera_y() * z;
        draw_fog_layer(W.cloudtex, w, h, 6, -cx - W.time * (5 + 30 * W.wind), -cy - W.time * 3,
                       W.clouds * 0.5f, 0x0A0C1400u);
    }
    if (W.fog > 0.001f && build_fog()) {
        float z = fw_camera_zoom(), cx = fw_camera_x() * z, cy = fw_camera_y() * z;
        FwColor rgb = ((uint32_t)W.fog_rgb[0] << 24) | ((uint32_t)W.fog_rgb[1] << 16) | ((uint32_t)W.fog_rgb[2] << 8);
        draw_fog_layer(W.fogtex, w, h, 3, -cx - W.time * (6 + 14 * W.wind), -cy - W.time * 2, W.fog * 0.55f, rgb);
        draw_fog_layer(W.fogtex, w, h, 2, -cx * 1.15f - W.time * (10 + 22 * W.wind), -cy * 1.15f + W.time * 3,
                       W.fog * 0.45f, rgb);
    }
    if (W.ndrop > 0) {
        float hard = 0.5f + W.force;
        uint32_t a = (uint32_t)clamp((90 + 120 * light) * (0.5f + 0.5f * W.rain) * hard, 0, 255);
        FwColor c = 0xA8B8D000u | a;
        R->set_blend(self, FW_BLEND_ALPHA);
        float vx = W.wind * 0.55f;
        float norm = 1.0f / sqrtf(1 + vx * vx);
        for (int32_t i = 0; i < W.ndrop; i++) {
            const Drop *d = &W.drop[i];
            float x = floorf(d->x), y = floorf(d->y);
            float len = d->len * hard;                     /* fuerte: rayas largas */
            float p[4] = { x, y, floorf(x - vx * len * norm), floorf(y - len * norm) };
            R->lines(self, p, 2, c);
        }
        for (int32_t i = 0; i < MAX_SPLASH; i++) {
            const Splash *s = &W.splash[i];
            if (s->t <= 0) continue;
            if (s->t > 0.12f) R->fill_rect(self, s->x, s->y, 1, 1, c);
            else {
                R->fill_rect(self, s->x - 2, s->y, 1, 1, c);
                R->fill_rect(self, s->x + 2, s->y, 1, 1, c);
                R->fill_rect(self, s->x - 1, s->y - 1, 1, 1, c);
                R->fill_rect(self, s->x + 1, s->y - 1, 1, 1, c);
            }
        }
    }
    if (W.nflake > 0) {
        R->set_blend(self, FW_BLEND_ALPHA);
        uint32_t a = (uint32_t)clamp((150 + 90 * light) * (0.6f + 0.4f * W.snow), 0, 255);
        for (int32_t i = 0; i < W.nflake; i++) {
            const Flake *f = &W.flake[i];
            float s = (float)f->size;
            R->fill_rect(self, floorf(f->x), floorf(f->y), s, s, 0xE6ECF400u | (f->size > 1 ? a : a * 2 / 3));
        }
    }
    if (light > 0) {
        R->set_blend(self, FW_BLEND_ALPHA);
        R->fill_rect(self, 0, 0, (float)w, (float)h, 0xDCE4FF00u | (uint32_t)(light * 110.0f));
    }
    R->set_blend(self, fw__blend_mode());
}

/* ---- API ------------------------------------------------------------------------ */
FW_API void FW_CALL fw_weather_set_rain(float amount) { FW_CHECK_INIT_VOID(); W.rain_to = clamp(amount, 0, 1); if (W.transition <= 0) W.rain = W.rain_to; }
FW_API void FW_CALL fw_weather_set_rain_intensity(float intensity)
{
    FW_CHECK_INIT_VOID();
    W.force_to = clamp(intensity, 0, 1);
    if (W.transition <= 0) W.force = W.force_to;
}
FW_API void FW_CALL fw_weather_set_snow(float amount)
{
    FW_CHECK_INIT_VOID();
    W.snow_to = clamp(amount, 0, 1);
    if (W.transition <= 0) W.snow = W.snow_to;
}
FW_API void FW_CALL fw_weather_set_clouds(float amount)
{
    FW_CHECK_INIT_VOID();
    W.clouds_to = clamp(amount, 0, 1);
    if (W.transition <= 0) W.clouds = W.clouds_to;
}
FW_API float FW_CALL fw_weather_snow_level(void)   { FW_CHECK_INIT(0.0f); return W.snow; }
FW_API float FW_CALL fw_weather_cloud_level(void)  { FW_CHECK_INIT(0.0f); return W.clouds; }
FW_API float FW_CALL fw_weather_wind_level(void)   { FW_CHECK_INIT(0.0f); return W.wind; }
FW_API void FW_CALL fw_weather_set_wind(float wind)   { FW_CHECK_INIT_VOID(); W.wind_to = clamp(wind, -1, 1); if (W.transition <= 0) W.wind = W.wind_to; }
FW_API void FW_CALL fw_weather_set_fog(float amount, FwColor color)
{
    FW_CHECK_INIT_VOID();
    W.fog_to = clamp(amount, 0, 1);
    W.fog_rgb_to[0] = (float)(color >> 24); W.fog_rgb_to[1] = (float)((color >> 16) & 0xFF); W.fog_rgb_to[2] = (float)((color >> 8) & 0xFF);
    if (W.transition <= 0) { W.fog = W.fog_to; memcpy(W.fog_rgb, W.fog_rgb_to, sizeof W.fog_rgb); }
}
FW_API void FW_CALL fw_weather_set_storm(float per_minute)
{
    FW_CHECK_INIT_VOID();
    if (per_minute < 0) { fw__set_error("fw_weather_set_storm: no puede ser negativo"); return; }
    W.storm = per_minute;
}
FW_API void FW_CALL fw_weather_set_transition(float seconds)
{
    FW_CHECK_INIT_VOID();
    if (seconds < 0) { fw__set_error("fw_weather_set_transition: no puede ser negativo"); return; }
    W.transition = seconds;
}
FW_API void   FW_CALL fw_weather_lightning(void)         { FW_CHECK_INIT_VOID(); W.strike_t = 0; W.started = true; }
FW_API float  FW_CALL fw_weather_lightning_level(void)   { FW_CHECK_INIT(0.0f); return strike_light(W.strike_t); }
FW_API FwBool FW_CALL fw_weather_lightning_started(void) { FW_CHECK_INIT(FW_FALSE); return W.started ? FW_TRUE : FW_FALSE; }
FW_API float  FW_CALL fw_weather_rain_level(void)        { FW_CHECK_INIT(0.0f); return W.rain; }
FW_API float  FW_CALL fw_weather_rain_intensity_level(void) { FW_CHECK_INIT(0.0f); return W.force; }
FW_API float  FW_CALL fw_weather_fog_level(void)         { FW_CHECK_INIT(0.0f); return W.fog; }
FW_API void   FW_CALL fw_weather_reset(void)             { FW_CHECK_INIT_VOID(); defaults(); }
