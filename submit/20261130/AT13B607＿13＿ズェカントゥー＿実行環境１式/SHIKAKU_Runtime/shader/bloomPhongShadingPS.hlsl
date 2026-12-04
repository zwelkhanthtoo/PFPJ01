#include "common.hlsl"

struct BLOOM_LIT_PS_IN
{
    float4 Position : SV_POSITION;
    float4 Diffuse : COLOR0;
    float2 TexCoord : TEXCOORD0;
    float3 WorldPos : TEXCOORD1;
    float3 Normal : TEXCOORD2;
};

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

float4 main(in BLOOM_LIT_PS_IN pin) : SV_Target
{
    float4 color = Material.Diffuse;
    if (Material.TextureEnable)
    {
        color = g_Texture.Sample(g_SamplerState, pin.TexCoord);
        color *= Material.Diffuse;
    }
    color.rgb *= pin.Diffuse.rgb;

    float3 N = normalize(pin.Normal);
    float3 L = normalize(-Light.Direction.xyz);
    float diffuse = saturate(dot(N, L));
    color.rgb *= diffuse * Light.Diffuse.rgb / 3.1415926f + Light.Ambient.rgb;
    color.a = 1.0f;
    return color;
}
