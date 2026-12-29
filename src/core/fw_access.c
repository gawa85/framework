/* fw_access.c - Accesibilidad (fw_access.h).
 * El filtro de daltonismo captura el frame entero: al empezar el frame pone
 * su lienzo como "la pantalla" (fw__set_screen_base, asi las capturas de los
 * shaders vuelven ahi) y al final lo pasa a la pantalla de verdad por su
 * shader (shaders/fw_acceso.hlsl, incluido en la DLL). Va ultimo entre los
 * subsistemas que dibujan, para que tambien tome la interfaz. */
#include "fw_internal.h"
#include "shaders/fw_acceso_dxil.h"
#include <stdio.h>
#include <string.h>

#define B (fw__ctx.backend)

static struct {
    int32_t  type;
    float    strength;
    bool     simulate;
    float    text, shake, flashes;
    FwShader shader;
    bool     failed;
    void    *canvas;
    int32_t  cw, ch, ck;
    bool     capturing;
} AC;

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

float fw__access_shake(void) { return AC.shake; }
float fw__access_flashes(void) { return AC.flashes; }

static void defaults(void)
{
    AC.type = FW_COLORBLIND_NONE;
    AC.strength = 1;
    AC.simulate = false;
    AC.text = 1;
    AC.shake = 1;
    AC.flashes = 1;
}

static bool ac_init(void) { memset(&AC, 0, sizeof AC); defaults(); return true; }

static void ac_shutdown(void)
{
    if (AC.capturing) { fw__set_screen_base(NULL); fw__set_screen_target(NULL); }
    if (AC.canvas) B->render->texture_free(B->self, AC.canvas);
    memset(&AC, 0, sizeof AC);                            /* el shader lo libera fw_shader */
}

static bool ensure_shader(void)
{
    if (AC.shader) return true;
    if (AC.failed || !(fw_shader_formats() & FW_SHADER_FORMAT_DXIL)) return false;
    AC.shader = fw__shader_from_memory(fw_acceso_dxil, sizeof fw_acceso_dxil, FW_SHADER_FORMAT_DXIL);
    if (!AC.shader) {
        AC.failed = true;
        fw__logf(FW_LOG_WARN, "fw_access: sin filtro de daltonismo (%s)", fw_last_error());
    }
    return AC.shader != FW_NONE;
}

static void ac_draw_start(void)
{
    if (AC.type == FW_COLORBLIND_NONE || AC.strength <= 0 || !ensure_shader()) return;
    int32_t w = fw_screen_width(), h = fw_screen_height();
    int32_t k = fw__screen_detail();
    if (AC.canvas && (AC.cw != w || AC.ch != h || AC.ck != k)) {
        B->render->texture_free(B->self, AC.canvas);
        AC.canvas = NULL;
    }
    if (!AC.canvas) {
        AC.canvas = fw__screen_texture(w, h);
        if (!AC.canvas) return;
        AC.ck = k;
        B->render->texture_blend(B->self, AC.canvas, FW_BLEND_NONE);
        AC.cw = w;
        AC.ch = h;
    }
    B->render->set_target(B->self, AC.canvas);
    B->render->clear(B->self, fw__ctx.clear_color);
    fw__set_screen_base(AC.canvas);
    fw__set_screen_target(AC.canvas);
    AC.capturing = true;
}

static void ac_end_frame(void)
{
    if (!AC.capturing) return;
    AC.capturing = false;
    fw__set_screen_base(NULL);
    fw__set_screen_target(NULL);
    B->render->set_target(B->self, NULL);
    fw_shader_set(AC.shader, 0, (float)AC.type);
    fw_shader_set(AC.shader, 1, AC.simulate ? 1.0f : 0.0f);
    fw_shader_set(AC.shader, 2, AC.strength);
    fw__shader_draw_native(AC.shader, AC.canvas, AC.cw, AC.ch, AC.ck);
}

static void ac_debug_text(char *out, size_t size)
{
    snprintf(out, size, "accesibilidad: daltonismo %d%s, letra x%.2f, temblor %.2f, destellos %.2f",
             (int)AC.type, AC.simulate ? " (simulado)" : "", (double)AC.text, (double)AC.shake, (double)AC.flashes);
}

const FwSubsystem fw__access_subsystem = {
    .name = "access",
    .init = ac_init,
    .shutdown = ac_shutdown,
    .draw_start = ac_draw_start,
    .end_frame = ac_end_frame,
    .debug_text = ac_debug_text,
};

static bool valid_type(int32_t type, const char *fn)
{
    if (type >= FW_COLORBLIND_NONE && type <= FW_COLORBLIND_TRITAN) return true;
    fw__set_error("%s: tipo de daltonismo %d (van de 0 a 3)", fn, (int)type);
    return false;
}

FW_API void FW_CALL fw_access_set_colorblind(int32_t type, float strength)
{
    FW_CHECK_INIT_VOID();
    if (!valid_type(type, __func__)) return;
    AC.type = type;
    AC.strength = clamp01(strength);
    AC.simulate = false;
}

FW_API void FW_CALL fw_access_simulate_colorblind(int32_t type)
{
    FW_CHECK_INIT_VOID();
    if (!valid_type(type, __func__)) return;
    AC.type = type;
    AC.strength = 1;
    AC.simulate = type != FW_COLORBLIND_NONE;
}

FW_API int32_t FW_CALL fw_access_colorblind(void) { FW_CHECK_INIT(0); return AC.type; }
FW_API FwBool  FW_CALL fw_access_simulating(void) { FW_CHECK_INIT(FW_FALSE); return AC.simulate; }

FW_API void FW_CALL fw_access_set_text_scale(float scale)
{
    FW_CHECK_INIT_VOID();
    AC.text = scale < 0.5f ? 0.5f : scale > 3 ? 3 : scale;
    fw__text_set_scale(AC.text);
}

FW_API float FW_CALL fw_access_text_scale(void) { FW_CHECK_INIT(1); return AC.text; }
FW_API void  FW_CALL fw_access_set_shake(float amount) { FW_CHECK_INIT_VOID(); AC.shake = clamp01(amount); }
FW_API float FW_CALL fw_access_shake(void) { FW_CHECK_INIT(1); return AC.shake; }
FW_API void  FW_CALL fw_access_set_flashes(float amount) { FW_CHECK_INIT_VOID(); AC.flashes = clamp01(amount); }
FW_API float FW_CALL fw_access_flashes(void) { FW_CHECK_INIT(1); return AC.flashes; }

FW_API void FW_CALL fw_access_reset(void)
{
    FW_CHECK_INIT_VOID();
    defaults();
    fw__text_set_scale(1);
}
