/* Ondas: corre las coordenadas con un seno que avanza con el tiempo.
 * p[0].x = fuerza de la onda (0..1)
 * p[3].x = segundos (lo pone el motor) */
cbuffer Parametros : register(b0, space3) { float4 p[4]; };
Texture2D u_texture : register(t0, space2);
SamplerState u_sampler : register(s0, space2);
struct PSInput { float4 v_color : TEXCOORD0; float2 v_uv : TEXCOORD1; };

float4 main(PSInput input) : SV_Target {
    float fuerza = p[0].x;
    float t = p[3].x;
    float2 uv = input.v_uv;
    uv.x += sin(uv.y * 40.0 + t * 4.0) * 0.01 * fuerza;
    uv.y += cos(uv.x * 30.0 + t * 3.0) * 0.006 * fuerza;
    float4 color = u_texture.Sample(u_sampler, uv) * input.v_color;
    color.rgb *= 1.0 + sin(uv.y * 60.0 + t * 5.0) * 0.08 * fuerza;
    return color;
}
