/* Golpe: mezcla el dibujo con un color plano, respetando su silueta.
 * p[0].x = cuanto (0..1)   p[1].xyz = color (0..1) */
cbuffer Parametros : register(b0, space3) { float4 p[4]; };
Texture2D u_texture : register(t0, space2);
SamplerState u_sampler : register(s0, space2);
struct PSInput { float4 v_color : TEXCOORD0; float2 v_uv : TEXCOORD1; };

float4 main(PSInput input) : SV_Target {
    float4 color = u_texture.Sample(u_sampler, input.v_uv) * input.v_color;
    color.rgb = lerp(color.rgb, p[1].xyz, p[0].x);
    return color;
}
