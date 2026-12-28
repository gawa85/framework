/* fw_input.c - Subsistema de input: arma el estado por frame a partir de
 * los eventos normalizados del backend (teclado, mouse, gamepads, texto). */
#include "fw_internal.h"
#include <math.h>
#include <string.h>

#define MAX_MOUSE_BUTTONS 8
#define MAX_PADS          4
#define MAX_PAD_BUTTONS   16
#define MAX_PAD_AXES      6
#define DEADZONE          0.2f

typedef struct PadState {
    bool  connected;
    bool  down[MAX_PAD_BUTTONS], pressed[MAX_PAD_BUTTONS], released[MAX_PAD_BUTTONS];
    float axis[MAX_PAD_AXES];
} PadState;

static struct {
    bool     key_down[FW_KEY_COUNT], key_pressed[FW_KEY_COUNT], key_released[FW_KEY_COUNT];
    int32_t  last_key;
    float    mx, my, mdx, mdy, wheel;
    bool     m_down[MAX_MOUSE_BUTTONS], m_pressed[MAX_MOUSE_BUTTONS], m_released[MAX_MOUSE_BUTTONS];
    PadState pad[MAX_PADS];
    char     text[256];
    bool     captured;                  /* la consola tiene el teclado: el juego no lo ve */
    bool     game_text;                 /* el juego pidio entrada de texto */
} I;

void fw__input_capture(bool on) { I.captured = on; }
bool fw__input_game_text(void) { return I.game_text; }

static bool input_init(void) { memset(&I, 0, sizeof I); return true; }

static void input_begin_frame(void)
{
    memset(I.key_pressed, 0, sizeof I.key_pressed);
    memset(I.key_released, 0, sizeof I.key_released);
    memset(I.m_pressed, 0, sizeof I.m_pressed);
    memset(I.m_released, 0, sizeof I.m_released);
    for (int p = 0; p < MAX_PADS; p++) {
        memset(I.pad[p].pressed, 0, sizeof I.pad[p].pressed);
        memset(I.pad[p].released, 0, sizeof I.pad[p].released);
    }
    I.last_key = FW_KEY_UNKNOWN;
    I.mdx = I.mdy = I.wheel = 0.0f;
    I.text[0] = '\0';
}

static void set_button(bool *down, bool *pressed, bool *released, int idx, bool is_down)
{
    if (is_down && !down[idx]) pressed[idx] = true;
    if (!is_down && down[idx]) released[idx] = true;
    down[idx] = is_down;
}

static void input_on_event(const FwEvent *ev)
{
    switch (ev->type) {
    case FW_EV_KEY:
        if (ev->a > 0 && ev->a < FW_KEY_COUNT) {
            set_button(I.key_down, I.key_pressed, I.key_released, ev->a, ev->b != 0);
            if (ev->b) I.last_key = ev->a;
        }
        break;
    case FW_EV_MOUSE_MOVE:
        I.mdx += ev->fx - I.mx;
        I.mdy += ev->fy - I.my;
        I.mx = ev->fx;
        I.my = ev->fy;
        break;
    case FW_EV_MOUSE_BUTTON:
        if (ev->a > 0 && ev->a < MAX_MOUSE_BUTTONS)
            set_button(I.m_down, I.m_pressed, I.m_released, ev->a, ev->b != 0);
        break;
    case FW_EV_MOUSE_WHEEL:
        I.wheel += ev->fy;
        break;
    case FW_EV_TEXT: {
        size_t used = strlen(I.text), add = strlen(ev->text);
        if (used + add < sizeof I.text) memcpy(I.text + used, ev->text, add + 1);
        break;
    }
    case FW_EV_PAD_ADDED:
        if (ev->a >= 0 && ev->a < MAX_PADS) {
            memset(&I.pad[ev->a], 0, sizeof I.pad[ev->a]);
            I.pad[ev->a].connected = true;
        }
        break;
    case FW_EV_PAD_REMOVED:
        if (ev->a >= 0 && ev->a < MAX_PADS) memset(&I.pad[ev->a], 0, sizeof I.pad[ev->a]);
        break;
    case FW_EV_PAD_BUTTON:
        if (ev->a >= 0 && ev->a < MAX_PADS && ev->b >= 0 && ev->b < MAX_PAD_BUTTONS) {
            PadState *p = &I.pad[ev->a];
            set_button(p->down, p->pressed, p->released, ev->b, ev->c != 0);
        }
        break;
    case FW_EV_PAD_AXIS:
        if (ev->a >= 0 && ev->a < MAX_PADS && ev->b >= 0 && ev->b < MAX_PAD_AXES)
            I.pad[ev->a].axis[ev->b] = ev->fx;
        break;
    default:
        break;
    }
}

const FwSubsystem fw__input_subsystem = {
    .name = "input",
    .init = input_init,
    .begin_frame = input_begin_frame,
    .on_event = input_on_event,
};

/* ==== Teclado ============================================================= */
static bool valid_key(int32_t k) { return k > 0 && k < FW_KEY_COUNT; }

FW_API FwBool FW_CALL fw_is_key_down(int32_t key)      { FW_CHECK_INIT(FW_FALSE); return !I.captured && valid_key(key) && I.key_down[key]; }
FW_API FwBool FW_CALL fw_was_key_pressed(int32_t key)  { FW_CHECK_INIT(FW_FALSE); return !I.captured && valid_key(key) && I.key_pressed[key]; }
FW_API FwBool FW_CALL fw_was_key_released(int32_t key) { FW_CHECK_INIT(FW_FALSE); return !I.captured && valid_key(key) && I.key_released[key]; }
FW_API int32_t FW_CALL fw_last_key_pressed(void)       { FW_CHECK_INIT(FW_KEY_UNKNOWN); return I.captured ? FW_KEY_UNKNOWN : I.last_key; }

/* Zona muerta con re-escalado: 0.2 -> 0, 1 -> 1, sin salto en el borde. */
static float deadzone(float v)
{
    float a = fabsf(v);
    if (a < DEADZONE) return 0.0f;
    float s = (a - DEADZONE) / (1.0f - DEADZONE);
    if (s > 1.0f) s = 1.0f;
    return v < 0 ? -s : s;
}

static float axis_from(int32_t neg1, int32_t neg2, int32_t pos1, int32_t pos2,
                       int pad_axis, int dpad_neg, int dpad_pos)
{
    float v = 0.0f;
    if (!I.captured && (I.key_down[neg1] || I.key_down[neg2])) v -= 1.0f;
    if (!I.captured && (I.key_down[pos1] || I.key_down[pos2])) v += 1.0f;
    if (v != 0.0f) return v;
    for (int p = 0; p < MAX_PADS; p++) {          /* el primer pad que se mueva */
        if (!I.pad[p].connected) continue;
        if (I.pad[p].down[dpad_neg]) return -1.0f;
        if (I.pad[p].down[dpad_pos]) return 1.0f;
        float s = deadzone(I.pad[p].axis[pad_axis]);
        if (s != 0.0f) return s;
    }
    return 0.0f;
}

FW_API float FW_CALL fw_axis_x(void)
{
    FW_CHECK_INIT(0.0f);
    return axis_from(FW_KEY_LEFT, FW_KEY_A, FW_KEY_RIGHT, FW_KEY_D,
                     FW_AXIS_LEFT_X, FW_PAD_DPAD_LEFT, FW_PAD_DPAD_RIGHT);
}

FW_API float FW_CALL fw_axis_y(void)
{
    FW_CHECK_INIT(0.0f);
    return axis_from(FW_KEY_UP, FW_KEY_W, FW_KEY_DOWN, FW_KEY_S,
                     FW_AXIS_LEFT_Y, FW_PAD_DPAD_UP, FW_PAD_DPAD_DOWN);
}

/* ==== Texto =============================================================== */
FW_API void FW_CALL fw_text_input_start(void)
{
    FW_CHECK_INIT_VOID();
    I.game_text = true;
    fw__ctx.backend->platform->text_input(fw__ctx.backend->self, FW_TRUE);
}

FW_API void FW_CALL fw_text_input_stop(void)
{
    FW_CHECK_INIT_VOID();
    I.game_text = false;
    fw__ctx.backend->platform->text_input(fw__ctx.backend->self, FW_FALSE);
}

FW_API const char *FW_CALL fw_text_input_get(void) { FW_CHECK_INIT(""); return I.captured ? "" : I.text; }

/* ==== Mouse =============================================================== */
static bool valid_mb(int32_t b) { return b > 0 && b < MAX_MOUSE_BUTTONS; }

FW_API float  FW_CALL fw_mouse_x(void)     { FW_CHECK_INIT(0.0f); return I.mx; }
FW_API float  FW_CALL fw_mouse_y(void)     { FW_CHECK_INIT(0.0f); return I.my; }
FW_API float  FW_CALL fw_mouse_dx(void)    { FW_CHECK_INIT(0.0f); return I.mdx; }
FW_API float  FW_CALL fw_mouse_dy(void)    { FW_CHECK_INIT(0.0f); return I.mdy; }
FW_API float  FW_CALL fw_mouse_wheel(void) { FW_CHECK_INIT(0.0f); return I.wheel; }
FW_API FwBool FW_CALL fw_is_mouse_down(int32_t b)      { FW_CHECK_INIT(FW_FALSE); return valid_mb(b) && I.m_down[b]; }
FW_API FwBool FW_CALL fw_was_mouse_pressed(int32_t b)  { FW_CHECK_INIT(FW_FALSE); return valid_mb(b) && I.m_pressed[b]; }
FW_API FwBool FW_CALL fw_was_mouse_released(int32_t b) { FW_CHECK_INIT(FW_FALSE); return valid_mb(b) && I.m_released[b]; }

/* ==== Gamepads ============================================================ */
static PadState *pad_at(int32_t pad)
{
    return (pad >= 0 && pad < MAX_PADS && I.pad[pad].connected) ? &I.pad[pad] : NULL;
}
static bool valid_pb(int32_t b) { return b >= 0 && b < MAX_PAD_BUTTONS; }

FW_API FwBool FW_CALL fw_pad_is_connected(int32_t pad) { FW_CHECK_INIT(FW_FALSE); return pad_at(pad) != NULL; }

FW_API FwBool FW_CALL fw_is_pad_down(int32_t pad, int32_t b)
{
    FW_CHECK_INIT(FW_FALSE);
    PadState *p = pad_at(pad);
    return p && valid_pb(b) && p->down[b];
}

FW_API FwBool FW_CALL fw_was_pad_pressed(int32_t pad, int32_t b)
{
    FW_CHECK_INIT(FW_FALSE);
    PadState *p = pad_at(pad);
    return p && valid_pb(b) && p->pressed[b];
}

FW_API FwBool FW_CALL fw_was_pad_released(int32_t pad, int32_t b)
{
    FW_CHECK_INIT(FW_FALSE);
    PadState *p = pad_at(pad);
    return p && valid_pb(b) && p->released[b];
}

FW_API float FW_CALL fw_pad_axis(int32_t pad, int32_t axis)
{
    FW_CHECK_INIT(0.0f);
    PadState *p = pad_at(pad);
    if (!p || axis < 0 || axis >= MAX_PAD_AXES) return 0.0f;
    return axis >= FW_AXIS_TRIGGER_L ? p->axis[axis] : deadzone(p->axis[axis]);
}

FW_API void FW_CALL fw_pad_rumble(int32_t pad, float strength, int32_t duration_ms)
{
    FW_CHECK_INIT_VOID();
    if (!pad_at(pad)) return;
    if (strength < 0) strength = 0;
    if (strength > 1) strength = 1;
    fw__ctx.backend->platform->pad_rumble(fw__ctx.backend->self, pad, strength, duration_ms);
}
