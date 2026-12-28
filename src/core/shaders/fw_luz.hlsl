/* fw_luz.hlsl - Una luz de fw_light sobre el mapa de normales (relieve).
 * Va incluido en la DLL (fw_luz_dxil.h): py tools/shaders.py src/core/shaders --c
 * Se dibuja el mapa de normales de la pantalla con el color de la luz.
 *   p[0]   x, y de la luz en pixeles de pantalla, radio, altura sobre el piso
 *   p[1].x fuerza del relieve 0..1
 *   p[3]   lo pone el motor: segundos, ancho y alto
 * Normales como en OpenGL: rojo = derecha, verde = arriba, azul = hacia la
 * camara. Un pixel plano (128, 128, 255) se ve igual que sin relieve. */
cbuffer Parametros : register(b0, space3) { float4 p[4]; };
Texture2D u_texture : register(t0, space2);
SamplerState u_sampler : register(s0, space2);
struct PSInput { float4 v_color : TEXCOORD0; float2 v_uv : TEXCOORD1; };

float4 main(PSInput input) : SV_Target {
    float2 pos = input.v_uv * p[3].yz;
    float2 hacia_luz = p[0].xy - pos;
    float t = saturate(length(hacia_luz) / max(p[0].z, 1.0));
    float caida = 1.0 - t * t * (3.0 - 2.0 * t);
    float3 n = u_texture.Sample(u_sampler, input.v_uv).rgb * 2.0 - 1.0;
    n.y = -n.y;
    n = normalize(n + float3(0.0, 0.0, 0.0001));
    float3 l = normalize(float3(hacia_luz, max(p[0].w, 1.0)));
    float relieve = min(saturate(dot(n, l)) / max(l.z, 0.05), 2.5);
    float k = caida * lerp(1.0, relieve, saturate(p[1].x));
    return float4(input.v_color.rgb * input.v_color.a * k, 1.0);
}
