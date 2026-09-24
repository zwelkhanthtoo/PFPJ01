#include "common.hlsl"

Texture2D SceneTex : register(t0);
Texture2D BloomTex : register(t1);
SamplerState g_SamplerState : register(s0);

cbuffer BloomCB : register(b7)
{
    float2 SrcSize;
    float PassIndex;
    float Threshold;
    float Intensity;
    float3 Padding;
};

float4 main(in PS_IN In) : SV_Target
{
    float3 scene = SceneTex.Sample(g_SamplerState, In.TexCoord).rgb;
    float3 bloom = BloomTex.Sample(g_SamplerState, In.TexCoord).rgb;
    return float4(scene + bloom * Intensity, 1.0);
}
