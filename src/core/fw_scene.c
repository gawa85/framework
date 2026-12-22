/* fw_scene.c - Escenas numeradas, fundidos y pila (pausa). */
#include "fw_internal.h"
#include <stdio.h>

#define STACK_MAX 8
enum { F_NONE, F_OUT, F_IN };

static struct {
    int32_t cur, prev, next;
    int32_t stack[STACK_MAX], depth;
    bool    entered, pending;               /* pending: "entered" del proximo frame */
    float   time, fade, t;
    int32_t phase;
    FwColor color;
} S;

static bool scene_init(void)
{
    S.cur = 0; S.prev = -1; S.next = -1; S.depth = 0;
    S.entered = false; S.pending = true;    /* la escena inicial tambien "entra" */
    S.time = 0; S.fade = 0.4f; S.t = 0; S.phase = F_NONE;
    S.color = 0x000000FFu;
    return true;
}

/* El cambio vale enseguida; fw_scene_entered() es verdadero el proximo frame
 * (el primero que el juego ve con esta escena). */
static void enter(int32_t scene)
{
    S.prev = S.cur;
    S.cur = scene;
    S.pending = true;
    S.time = 0;
}

static void scene_begin_frame(void)
{
    float dt = fw_delta_unscaled();      /* el fundido no se congela con la pausa */
    S.time += dt;
    float half = S.fade * 0.5f;
    if (S.phase == F_OUT) {
        S.t += dt;
        if (S.t >= half) { enter(S.next); S.next = -1; S.phase = F_IN; S.t = 0; }
    } else if (S.phase == F_IN) {
        S.t += dt;
        if (S.t >= half) { S.phase = F_NONE; S.t = 0; }
    } else if (S.next >= 0) {           /* cambio en seco pedido el frame anterior */
        enter(S.next);
        S.next = -1;
    }
    S.entered = S.pending;
    S.pending = false;
    if (S.entered) S.time = 0;
}

/* Fundido encima de todo, sin camara, en coordenadas de pantalla (tambien
 * lo usan las zonas). alpha 0..1 multiplica el alfa del color. */
void fw__draw_fade(float alpha, FwColor color)
{
    if (alpha <= 0) return;
    if (alpha > 1) alpha = 1;
    FwColor c = (color & 0xFFFFFF00u) | (FwColor)(alpha * (float)(color & 0xFFu) + 0.5f);
    const FwBackend *B = fw__ctx.backend;
    B->render->set_blend(B->self, FW_BLEND_ALPHA);
    B->render->set_clip(B->self, 0, 0, 0, 0, FW_FALSE);
    B->render->fill_rect(B->self, -1, -1, (float)fw_screen_width() + 2, (float)fw_screen_height() + 2, c);
    B->render->set_blend(B->self, fw__blend_mode());
}

static void scene_end_frame(void)
{
    if (S.phase == F_NONE || S.fade <= 0) return;
    float half = S.fade * 0.5f, k = S.t / half;
    if (k > 1) k = 1;
    fw__draw_fade(S.phase == F_OUT ? k : 1.0f - k, S.color);
}

static void scene_debug_text(char *out, size_t size)
{
    snprintf(out, size, "escena: %d (%.1f s)%s%s", (int)S.cur, (double)S.time,
             S.depth ? "  apiladas" : "", S.phase != F_NONE ? "  fundido" : "");
}

const FwSubsystem fw__scene_subsystem = {
    .name = "scene",
    .init = scene_init,
    .begin_frame = scene_begin_frame,
    .end_frame = scene_end_frame,
    .debug_text = scene_debug_text,
};

FW_API void FW_CALL fw_scene_go(int32_t scene)
{
    FW_CHECK_INIT_VOID();
    if (scene < 0) { fw__set_error("fw_scene_go: escena invalida (%d)", (int)scene); return; }
    if (S.phase == F_OUT) return;                 /* ya se esta yendo: gana el primero */
    S.depth = 0;                                  /* cambiar de escena vacia la pila */
    S.next = scene;
    if (S.fade > 0 && fw_frame_count() > 1) { S.phase = F_OUT; S.t = 0; }
    else S.phase = F_NONE;                        /* en seco, al proximo frame */
}

FW_API int32_t FW_CALL fw_scene_current(void)  { return S.cur; }
FW_API int32_t FW_CALL fw_scene_previous(void) { return S.prev; }
FW_API FwBool  FW_CALL fw_scene_entered(void)  { return S.entered; }
FW_API float   FW_CALL fw_scene_time(void)     { return S.time; }
FW_API FwBool  FW_CALL fw_scene_changing(void) { return S.phase != F_NONE || S.next >= 0; }

FW_API void FW_CALL fw_scene_set_fade(float seconds, FwColor color)
{
    S.fade = seconds > 0 ? seconds : 0;
    S.color = color;
}

FW_API void FW_CALL fw_scene_push(int32_t scene)
{
    FW_CHECK_INIT_VOID();
    if (S.depth == STACK_MAX) { fw__set_error("fw_scene_push: demasiadas escenas apiladas"); return; }
    S.stack[S.depth++] = S.cur;
    enter(scene);
}

FW_API void FW_CALL fw_scene_pop(void)
{
    FW_CHECK_INIT_VOID();
    if (S.depth == 0) { fw__set_error("fw_scene_pop: no hay escenas apiladas"); return; }
    S.prev = S.cur;
    S.cur = S.stack[--S.depth];
    S.pending = false;                            /* vuelve: no se re-prepara */
}

FW_API int32_t FW_CALL fw_scene_below(void) { return S.depth ? S.stack[S.depth - 1] : -1; }
