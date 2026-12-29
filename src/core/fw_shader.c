/* fw_shader.c - Shaders de pixeles (fw_shader.h).
 * El nucleo elige el archivo segun lo que acepta la GPU, guarda los
 * parametros y le pasa al backend p[3] (tiempo y tamano). La captura de
 * pantalla entera es una textura destino del tamano de la pantalla. */
#include "fw_internal.h"
#include "fw_handles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define B (fw__ctx.backend)

typedef struct {
    void  *native;
    float  params[16];
} Shader;

static FwPool g_pool;
static struct {
    FwShader current;
    bool     capturing;
    void    *canvas;
    int32_t  canvas_w, canvas_h, canvas_k;
} SH;

static void destroy(void *item)
{
    Shader *s = item;
    if (s->native && B && B->render->shader_free) B->render->shader_free(B->self, s->native);
    free(s);
}

static bool sh_init(void)
{
    fw__pool_init(&g_pool);
    memset(&SH, 0, sizeof SH);
    return true;
}

static void sh_shutdown(void)
{
    if (SH.current && B->render->shader_use) B->render->shader_use(B->self, NULL, NULL);
    if (SH.canvas) B->render->texture_free(B->self, SH.canvas);
    fw__pool_clear(&g_pool, destroy);
    memset(&SH, 0, sizeof SH);
}

static void sh_end_frame(void)
{
    if (SH.capturing) fw_shader_screen_end(FW_NONE);     /* se olvido de cerrarla */
    if (SH.current) fw_shader_end();
}

static void sh_debug_text(char *out, size_t size)
{
    snprintf(out, size, "shaders: %u (formatos %d)", (unsigned)fw__pool_live_count(&g_pool),
             (int)fw_shader_formats());
}

const FwSubsystem fw__shader_subsystem = {
    .name = "shader",
    .init = sh_init,
    .shutdown = sh_shutdown,
    .end_frame = sh_end_frame,
    .debug_text = sh_debug_text,
};

static Shader *get(FwShader h, const char *fn)
{
    Shader *s = fw__pool_get(&g_pool, h);
    if (!s) fw__set_error("%s: shader invalido (%u)", fn, (unsigned)h);
    return s;
}

FW_API int32_t FW_CALL fw_shader_formats(void)
{
    FW_CHECK_INIT(0);
    return B->render->shader_formats ? B->render->shader_formats(B->self) : 0;
}

FW_API FwBool FW_CALL fw_shader_supported(void) { return fw_shader_formats() != 0; }

static const struct { int32_t format; const char *ext; } k_ext[] = {
    { FW_SHADER_FORMAT_DXIL, ".dxil" },
    { FW_SHADER_FORMAT_SPIRV, ".spv" },
    { FW_SHADER_FORMAT_MSL, ".msl" },
};

static bool ends_with(const char *s, const char *end)
{
    size_t a = strlen(s), b = strlen(end);
    return a >= b && strcmp(s + a - b, end) == 0;
}

FW_API FwShader FW_CALL fw_shader_load(const char *path)
{
    FW_CHECK_INIT(FW_NONE);
    if (!path || !*path) { fw__set_error("fw_shader_load: ruta vacia"); return FW_NONE; }
    int32_t formats = fw_shader_formats();
    if (!formats) {
        fw__set_error("fw_shader_load: sin shaders (fw_init con FW_INIT_SHADERS y una GPU que los acepte)");
        return FW_NONE;
    }
    char full[1024];
    void *code = NULL;
    size_t size = 0;
    int32_t format = 0;
    for (size_t i = 0; i < sizeof k_ext / sizeof k_ext[0] && !code; i++) {
        if (!(formats & k_ext[i].format)) continue;
        bool explicit_ext = ends_with(path, k_ext[i].ext);
        snprintf(full, sizeof full, "%s%s", path, explicit_ext ? "" : k_ext[i].ext);
        code = fw__file_load(full, &size);
        if (code) format = k_ext[i].format;
    }
    if (!code) {
        fw__set_error("fw_shader_load: no hay '%s' para esta GPU (%s%s%s)", path,
                      formats & FW_SHADER_FORMAT_DXIL ? ".dxil " : "",
                      formats & FW_SHADER_FORMAT_SPIRV ? ".spv " : "",
                      formats & FW_SHADER_FORMAT_MSL ? ".msl" : "");
        return FW_NONE;
    }
    FwShader h = fw__shader_from_memory(code, size, format);
    fw__file_free(code);
    return h;
}

/* Un shader ya compilado que esta en memoria (los que trae el motor, fw_effects) */
FwShader fw__shader_from_memory(const void *code, size_t size, int32_t format)
{
    if (!(fw_shader_formats() & format)) { fw__set_error("shader: esta GPU no acepta ese formato"); return FW_NONE; }
    void *native = B->render->shader_create(B->self, code, size, format);
    if (!native) return FW_NONE;                      /* el backend dejo el error */
    Shader *s = calloc(1, sizeof *s);
    if (!s) { B->render->shader_free(B->self, native); fw__set_error("fw_shader_load: sin memoria"); return FW_NONE; }
    s->native = native;
    FwShader h = fw__pool_add(&g_pool, s);
    if (!h) destroy(s);
    return h;
}

FW_API void FW_CALL fw_shader_free(FwShader shader)
{
    FW_CHECK_INIT_VOID();
    if (!shader) return;
    if (SH.current == shader) fw_shader_end();
    Shader *s = fw__pool_remove(&g_pool, shader);
    if (s) destroy(s);
}

FW_API void FW_CALL fw_shader_set(FwShader shader, int32_t index, float value)
{
    FW_CHECK_INIT_VOID();
    if (!shader) return;                              /* sin shaders: se ignora */
    Shader *s = get(shader, __func__);
    if (!s) return;
    if (index < 0 || index >= FW_SHADER_PARAMS) {
        fw__set_error("fw_shader_set: parametro %d (van de 0 a %d)", (int)index, FW_SHADER_PARAMS - 1);
        return;
    }
    s->params[index] = value;
    if (SH.current == shader) fw_shader_begin(shader);   /* que cambie ya */
}

FW_API float FW_CALL fw_shader_get(FwShader shader, int32_t index)
{
    FW_CHECK_INIT(0);
    Shader *s = shader ? fw__pool_get(&g_pool, shader) : NULL;
    return s && index >= 0 && index < FW_SHADER_PARAMS ? s->params[index] : 0;
}

static void use(Shader *s, float w, float h, float whole)
{
    FW_BEFORE_DRAW();
    s->params[12] = (float)fw_time();
    s->params[13] = w;
    s->params[14] = h;
    s->params[15] = whole;
    if (!B->render->shader_use(B->self, s->native, s->params))
        fw__logf(FW_LOG_WARN, "%s", fw_last_error());
}

FW_API void FW_CALL fw_shader_begin(FwShader shader)
{
    FW_CHECK_INIT_VOID();
    if (!shader) { fw_shader_end(); return; }
    Shader *s = get(shader, __func__);
    if (!s) return;
    use(s, (float)fw_screen_width(), (float)fw_screen_height(), 0);
    SH.current = shader;
}

FW_API void FW_CALL fw_shader_end(void)
{
    FW_CHECK_INIT_VOID();
    if (!SH.current) return;
    FW_BEFORE_DRAW();
    B->render->shader_use(B->self, NULL, NULL);
    SH.current = FW_NONE;
}

FW_API FwShader FW_CALL fw_shader_current(void) { FW_CHECK_INIT(FW_NONE); return SH.current; }

/* Pantalla entera: se dibuja en una textura y al cerrar se pasa con el shader */
FW_API void FW_CALL fw_shader_screen_begin(void)
{
    FW_CHECK_INIT_VOID();
    if (SH.capturing || !fw_shader_supported()) return;
    int32_t w = fw_screen_width(), h = fw_screen_height();
    int32_t k = fw__screen_detail();
    if (SH.canvas && (SH.canvas_w != w || SH.canvas_h != h || SH.canvas_k != k)) {
        B->render->texture_free(B->self, SH.canvas);
        SH.canvas = NULL;
    }
    if (!SH.canvas) {
        SH.canvas = fw__screen_texture(w, h);
        if (!SH.canvas) return;
        SH.canvas_k = k;
        B->render->texture_blend(B->self, SH.canvas, FW_BLEND_NONE);
        SH.canvas_w = w;
        SH.canvas_h = h;
    }
    FW_BEFORE_DRAW();
    B->render->set_target(B->self, SH.canvas);
    B->render->clear(B->self, fw__ctx.clear_color);
    fw__set_screen_target(SH.canvas);
    SH.capturing = true;
}

void fw__shader_draw_native(FwShader shader, void *native, int32_t w, int32_t h, int32_t k)
{
    Shader *s = shader ? get(shader, __func__) : NULL;
    FwShader before = SH.current;
    if (s) use(s, (float)(w * k), (float)(h * k), 1);
    float src[4] = { 0, 0, (float)(w * k), (float)(h * k) };
    float dst[4] = { 0, 0, (float)w, (float)h };
    B->render->texture_draw(B->self, native, src, dst, 0, 0, 0, FW_FLIP_NONE, FW_WHITE);
    if (s) {
        B->render->shader_use(B->self, NULL, NULL);
        SH.current = FW_NONE;
        if (before && before != shader) fw_shader_begin(before);
    }
}

FW_API void FW_CALL fw_shader_screen_end(FwShader shader)
{
    FW_CHECK_INIT_VOID();
    if (!SH.capturing) return;
    FW_BEFORE_DRAW();
    SH.capturing = false;
    fw__set_screen_target(fw__screen_base());             /* vuelve a "la pantalla" */
    B->render->set_target(B->self, fw__screen_base());
    fw__shader_draw_native(shader, SH.canvas, SH.canvas_w, SH.canvas_h, SH.canvas_k);
}
