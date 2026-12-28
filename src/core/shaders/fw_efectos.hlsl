/* fw_efectos.hlsl - El shader de fw_effects (efectos de pantalla listos).
 * Va incluido en la DLL (fw_efectos_dxil.h): py tools/shaders.py src/core/shaders --c
 *   p[0].x desaturar 0..1     p[0].y aberracion (pixeles)
 *   p[0].z ondas 0..1         p[0].w sangre en los bordes 0..1
 *   p[1].x pixelar (pixeles)  p[1].y oscurecer 0..1
 *   p[3]   lo pone el motor: segundos, ancho y alto */
cbuffer Parametros : register(b0, space3) { float4 p[4]; };
Texture2D u_texture : register(t0, space2);
SamplerState u_sampler : register(s0, space2);
struct PSInput { float4 v_color : TEXCOORD0; float2 v_uv : TEXCOORD1; };

float4 main(PSInput input) : SV_Target {
    float t = p[3].x;
    float2 size = max(p[3].yz, float2(1.0, 1.0));
    float2 uv = input.v_uv;

    float pixel = p[1].x;                               /* pixelar: celdas de N pixeles */
    if (pixel > 1.0) {
        float2 cell = pixel / size;
        uv = (floor(uv / cell) + 0.5) * cell;
    }
    float wave = p[0].z;                                /* mareo / calor / veneno */
    uv.x += sin(uv.y * 23.0 + t * 3.1) * 0.006 * wave;
    uv.y += sin(uv.x * 17.0 + t * 2.3) * 0.004 * wave;

    float4 c = u_texture.Sample(u_sampler, uv);
    float shift = p[0].y;                               /* aberracion: rojo y azul corridos */
    if (shift > 0.0) {
        float2 off = float2(shift / size.x, 0.0);
        c.r = u_texture.Sample(u_sampler, uv + off).r;
        c.b = u_texture.Sample(u_sampler, uv - off).b;
    }
    float gray = dot(c.rgb, float3(0.299, 0.587, 0.114));
    c.rgb = lerp(c.rgb, float3(gray, gray, gray), saturate(p[0].x));

    float blood = p[0].w;                               /* poca vida: bordes rojos que laten */
    if (blood > 0.0) {
        float2 d = (input.v_uv - 0.5) * float2(size.x / size.y, 1.0);
        float edge = saturate((length(d) - 0.4) * 2.0);
        float pulse = 0.75 + 0.25 * sin(t * 6.0);
        c.rgb = lerp(c.rgb, float3(0.42, 0.0, 0.03), saturate(edge * blood * pulse));
    }
    c.rgb *= 1.0 - saturate(p[1].y);
    return c * input.v_color;
}
