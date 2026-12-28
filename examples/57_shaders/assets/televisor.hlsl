/* Televisor viejo para la pantalla entera: curva, lineas, vineta y blanco y negro.
 * p[0].x = cuanto blanco y negro (0..1)
 * p[3].y, p[3].z = tamano de la imagen (lo pone el motor) */
cbuffer Parametros : register(b0, space3) { float4 p[4]; };
Texture2D u_texture : register(t0, space2);
SamplerState u_sampler : register(s0, space2);
struct PSInput { float4 v_color : TEXCOORD0; float2 v_uv : TEXCOORD1; };

float4 main(PSInput input) : SV_Target {
    float2 uv = input.v_uv;
    float2 centro = uv - 0.5;
    uv += centro * dot(centro, centro) * 0.08;
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0)
        return float4(0, 0, 0, 1);
    float4 color = u_texture.Sample(u_sampler, uv) * input.v_color;
    float gris = dot(color.rgb, float3(0.2126, 0.7152, 0.0722));
    color.rgb = lerp(color.rgb, float3(gris, gris, gris), p[0].x);
    float linea = sin(uv.y * p[3].z * 3.14159) * 0.5 + 0.5;
    color.rgb *= lerp(1.0, linea, 0.3);
    float2 borde = uv * (1.0 - uv);
    color.rgb *= saturate(borde.x * borde.y * 40.0) * 1.15;
    return color;
}
