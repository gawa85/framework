/* fw_acceso.hlsl - Filtro para daltonismo de fw_access (toda la pantalla).
 * Va incluido en la DLL (fw_acceso_dxil.h): py tools/shaders.py src/core/shaders --c
 *   p[0].x tipo: 1 protan (rojo), 2 deutan (verde), 3 tritan (azul)
 *   p[0].y 0 = corregir (daltonizar), 1 = simular (como lo ve esa persona)
 *   p[0].z fuerza 0..1
 *   p[3]   lo pone el motor: segundos, ancho y alto
 * Matrices LMS de Vienot, Brettel y Mollon; la correccion pasa el error a los
 * canales que si se distinguen (Fidaner, Lin y Ozguven). */
cbuffer Parametros : register(b0, space3) { float4 p[4]; };
Texture2D u_texture : register(t0, space2);
SamplerState u_sampler : register(s0, space2);
struct PSInput { float4 v_color : TEXCOORD0; float2 v_uv : TEXCOORD1; };

float3 simular(float3 rgb, int tipo) {
    float3 lms = float3(dot(rgb, float3(17.8824, 43.5161, 4.11935)),
                        dot(rgb, float3(3.45565, 27.1554, 3.86714)),
                        dot(rgb, float3(0.0299566, 0.184309, 1.46709)));
    if (tipo == 1) lms.x = 2.02344 * lms.y - 2.52581 * lms.z;
    else if (tipo == 2) lms.y = 0.494207 * lms.x + 1.24827 * lms.z;
    else lms.z = -0.395913 * lms.x + 0.801109 * lms.y;
    return float3(dot(lms, float3(0.0809444479, -0.130504409, 0.116721066)),
                  dot(lms, float3(-0.0102485335, 0.0540193266, -0.113614708)),
                  dot(lms, float3(-0.000365296938, -0.00412161469, 0.693511405)));
}

float4 main(PSInput input) : SV_Target {
    float4 c = u_texture.Sample(u_sampler, input.v_uv);
    int tipo = (int)(p[0].x + 0.5);
    if (tipo < 1 || tipo > 3) return c * input.v_color;
    float3 visto = simular(c.rgb, tipo);
    float3 nuevo;
    if (p[0].y > 0.5) {
        nuevo = visto;
    } else {
        float3 error = c.rgb - visto;
        float3 corrido = float3(0.0, 0.7 * error.r + error.g, 0.7 * error.r + error.b);
        nuevo = c.rgb + corrido;
    }
    c.rgb = lerp(c.rgb, saturate(nuevo), saturate(p[0].z));
    return c * input.v_color;
}
