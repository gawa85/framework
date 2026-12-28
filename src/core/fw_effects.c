/* fw_effects.c - Efectos de pantalla listos (fw_effects.h).
 * Un solo shader (shaders/fw_efectos.hlsl, compilado e incluido como
 * arreglo) hace todos los efectos; su parametro i es el efecto i. Se crea
 * la primera vez que hace falta. Encima de fw_shader: la captura de la
 * pantalla la hace fw_shader_screen_begin/end. */
#include "fw_internal.h"
#include "shaders/fw_efectos_dxil.h"
#include <string.h>

static struct {
    float    base[FW_EFFECT_COUNT];
    float    pulse[FW_EFFECT_COUNT], left[FW_EFFECT_COUNT], total[FW_EFFECT_COUNT];
    FwShader shader;
    bool     failed;          /* no se pudo crear: no se vuelve a intentar */
    bool     capturing;
} FX;

static bool fx_init(void) { memset(&FX, 0, sizeof FX); return true; }
static void fx_shutdown(void) { memset(&FX, 0, sizeof FX); }   /* el shader lo libera fw_shader */

static void fx_begin_frame(void)
{
    float dt = fw_delta();
    for (int i = 0; i < FW_EFFECT_COUNT; i++) {
        if (FX.left[i] <= 0) continue;
        FX.left[i] -= dt;
        if (FX.left[i] < 0) FX.left[i] = 0;
    }
}

static void fx_end_frame(void)
{
    if (FX.capturing) fw_effects_end();                  /* se olvido de cerrarlo */
}

const FwSubsystem fw__effects_subsystem = {
    .name = "effects",
    .init = fx_init,
    .shutdown = fx_shutdown,
    .begin_frame = fx_begin_frame,
    .end_frame = fx_end_frame,
};

static bool valid(int32_t effect, const char *fn)
{
    if (effect >= 0 && effect < FW_EFFECT_COUNT) return true;
    fw__set_error("%s: efecto %d (van de 0 a %d)", fn, (int)effect, FW_EFFECT_COUNT - 1);
    return false;
}

static float value(int i)
{
    float p = FX.total[i] > 0 ? FX.pulse[i] * FX.left[i] / FX.total[i] : 0;
    return p > FX.base[i] ? p : FX.base[i];
}

FW_API FwBool FW_CALL fw_effects_supported(void)
{
    FW_CHECK_INIT(FW_FALSE);
    return (fw_shader_formats() & FW_SHADER_FORMAT_DXIL) != 0;
}

FW_API void FW_CALL fw_effects_set(int32_t effect, float amount)
{
    FW_CHECK_INIT_VOID();
    if (valid(effect, __func__)) FX.base[effect] = amount < 0 ? 0 : amount;
}

FW_API void FW_CALL fw_effects_pulse(int32_t effect, float amount, float seconds)
{
    FW_CHECK_INIT_VOID();
    if (!valid(effect, __func__)) return;
    amount *= fw__access_flashes();                       /* accesibilidad: golpes de pantalla mas suaves */
    if (seconds <= 0 || amount <= 0) { FX.left[effect] = 0; return; }
    if (value(effect) > amount && FX.left[effect] > 0) return;   /* ya hay uno mas fuerte */
    FX.pulse[effect] = amount;
    FX.left[effect] = seconds;
    FX.total[effect] = seconds;
}

FW_API float FW_CALL fw_effects_get(int32_t effect)
{
    FW_CHECK_INIT(0);
    return valid(effect, __func__) ? value(effect) : 0;
}

FW_API FwBool FW_CALL fw_effects_active(void)
{
    FW_CHECK_INIT(FW_FALSE);
    for (int i = 0; i < FW_EFFECT_COUNT; i++)
        if (value(i) > 0.001f) return FW_TRUE;
    return FW_FALSE;
}

FW_API void FW_CALL fw_effects_clear(void)
{
    FW_CHECK_INIT_VOID();
    for (int i = 0; i < FW_EFFECT_COUNT; i++) FX.base[i] = FX.left[i] = 0;
}

static bool ensure_shader(void)
{
    if (FX.shader) return true;
    if (FX.failed || !fw_effects_supported()) return false;
    FX.shader = fw__shader_from_memory(fw_efectos_dxil, sizeof fw_efectos_dxil, FW_SHADER_FORMAT_DXIL);
    if (!FX.shader) {
        FX.failed = true;
        fw__logf(FW_LOG_WARN, "fw_effects: sin efectos (%s)", fw_last_error());
    }
    return FX.shader != FW_NONE;
}

FW_API void FW_CALL fw_effects_begin(void)
{
    FW_CHECK_INIT_VOID();
    if (FX.capturing || !fw_effects_active() || !ensure_shader()) return;
    fw_shader_screen_begin();
    FX.capturing = true;
}

FW_API void FW_CALL fw_effects_end(void)
{
    FW_CHECK_INIT_VOID();
    if (!FX.capturing) return;
    FX.capturing = false;
    for (int i = 0; i < FW_EFFECT_COUNT; i++) fw_shader_set(FX.shader, i, value(i));
    fw_shader_screen_end(FX.shader);
}
