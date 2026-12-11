#include "common.hlsl"

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

float4 main(in PS_IN In) : SV_Target
{
    float3 baseRgb = float3(0.72, 0.74, 0.80);
    float alpha = 1.0;

    if (Material.TextureEnable)
    {
        float4 tex = g_Texture.Sample(g_SamplerState, In.TexCoord);
        if (tex.a > 0.02 || dot(tex.rgb, float3(1, 1, 1)) > 0.03)
        {
            baseRgb = tex.rgb;
            alpha = tex.a;
        }
    }

    float3 lit = baseRgb * In.Diffuse.rgb;
    lit += float3(0.14, 0.15, 0.17);
 	return float4(saturate(lit), alpha);
}