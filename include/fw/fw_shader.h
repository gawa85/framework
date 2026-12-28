/*
 * fw_shader.h - Shaders de pixeles propios (con la GPU de SDL).
 *
 * Un shader cambia el color de cada pixel que se dibuja: agua que ondula,
 * un golpe que pone blanco al enemigo, la pantalla entera en blanco y negro
 * o como un televisor viejo. Hay que pedirlo al arrancar:
 *
 *   fw_init("Juego", 640, 360, FW_INIT_SHADERS);
 *   FwShader ondas = fw_shader_load("assets/ondas");   // ondas.dxil / .spv / .msl
 *   fw_shader_set(ondas, 0, 0.5f);                     // parametro p[0].x
 *
 *   fw_shader_begin(ondas);            // solo lo que se dibuje entre medio
 *   fw_draw_texture(agua, x, y, FW_WHITE);
 *   fw_shader_end();
 *
 *   fw_shader_screen_begin();          // toda la escena de aca...
 *   ...dibujar el mundo...
 *   fw_shader_screen_end(viejo);       // ...pasa por el shader al terminar
 *
 * El shader se escribe en HLSL y se compila antes (tools/shaders.py lo hace
 * con dxc). Tiene siempre esta forma:
 *
 *   cbuffer Parametros : register(b0, space3) { float4 p[4]; };
 *   Texture2D u_texture : register(t0, space2);
 *   SamplerState u_sampler : register(s0, space2);
 *   struct PSInput { float4 v_color : TEXCOORD0; float2 v_uv : TEXCOORD1; };
 *   float4 main(PSInput input) : SV_Target { ... }
 *
 * p[0], p[1] y p[2] son los 12 parametros del juego (fw_shader_set 0..11);
 * p[3] lo llena el motor: x = segundos (fw_time), y = ancho, z = alto de lo
 * que se dibuja, w = 1 si es la pantalla entera (screen_end) y 0 si no.
 *
 * Sin FW_INIT_SHADERS, sin GPU o sin el archivo para esa GPU, fw_shader_load
 * devuelve FW_NONE y lo demas no hace nada: el juego se ve sin el efecto.
 */
#ifndef FW_SHADER_H
#define FW_SHADER_H
#include "fw_types.h"
FW_EXTERN_C_BEGIN

#define FW_SHADER_FORMAT_SPIRV 0x1   /* .spv  (Vulkan)   */
#define FW_SHADER_FORMAT_DXIL  0x2   /* .dxil (Direct3D 12) */
#define FW_SHADER_FORMAT_MSL   0x4   /* .msl  (Metal)    */
#define FW_SHADER_PARAMS       12

FW_API FwBool   FW_CALL fw_shader_supported(void);
FW_API int32_t  FW_CALL fw_shader_formats(void);                      /* FW_SHADER_FORMAT_* */
FW_API FwShader FW_CALL fw_shader_load(const char *path);             /* sin extension: la que sirva */
FW_API void     FW_CALL fw_shader_free(FwShader shader);
FW_API void     FW_CALL fw_shader_set(FwShader shader, int32_t index, float value);   /* 0..11 */
FW_API float    FW_CALL fw_shader_get(FwShader shader, int32_t index);
FW_API void     FW_CALL fw_shader_begin(FwShader shader);
FW_API void     FW_CALL fw_shader_end(void);
FW_API FwShader FW_CALL fw_shader_current(void);
FW_API void     FW_CALL fw_shader_screen_begin(void);
FW_API void     FW_CALL fw_shader_screen_end(FwShader shader);

FW_EXTERN_C_END
#endif /* FW_SHADER_H */
