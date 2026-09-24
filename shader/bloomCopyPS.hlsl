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
    float4 color = g_Texture.Sample(g_SamplerState, In.TexCoord);
    return float4(color.rgb * Intensity, 1.0);
}
