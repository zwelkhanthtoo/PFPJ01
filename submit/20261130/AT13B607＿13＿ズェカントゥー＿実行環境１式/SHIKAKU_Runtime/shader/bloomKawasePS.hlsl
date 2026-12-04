#include "common.hlsl"

Texture2D g_Texture : register(t0);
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
    float2 texel = 1.0 / max(SrcSize, float2(1.0, 1.0));
    float offset = PassIndex + 0.5;
    float4 color = 0.0;
    color += g_Texture.Sample(g_SamplerState, In.TexCoord + texel * float2( offset,  offset));
    color += g_Texture.Sample(g_SamplerState, In.TexCoord + texel * float2(-offset,  offset));
    color += g_Texture.Sample(g_SamplerState, In.TexCoord + texel * float2( offset, -offset));
    color += g_Texture.Sample(g_SamplerState, In.TexCoord + texel * float2(-offset, -offset));
    return color * 0.25;
}
