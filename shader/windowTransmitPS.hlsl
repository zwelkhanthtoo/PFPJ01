#include "common.hlsl"

struct WINDOW_PS_IN
{
    float4 Position : SV_POSITION;
    float2 TexCoord : TEXCOORD0;
};

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

float4 main(in WINDOW_PS_IN In) : SV_Target
{
    float3 passed = Material.Diffuse.rgb;
    float alpha = Material.Diffuse.a;
    if (Material.TextureEnable)
    {
        float4 tex = g_Texture.Sample(g_SamplerState, In.TexCoord);
        passed = tex.rgb * Material.Diffuse.rgb;
        alpha = tex.a * Material.Diffuse.a;
    }
    if (alpha < 0.15f)
    {
        passed = float3(1.0f, 1.0f, 1.0f);
    }
    return float4(passed, 1.0f);
}
