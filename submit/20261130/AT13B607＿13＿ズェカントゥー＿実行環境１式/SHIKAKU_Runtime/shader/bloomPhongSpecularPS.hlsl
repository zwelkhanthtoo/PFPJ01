#include "common.hlsl"

struct BLOOM_LIT_PS_IN
{
    float4 Position : SV_POSITION;
    float4 Diffuse : COLOR0;
    float2 TexCoord : TEXCOORD0;
    float3 WorldPos : TEXCOORD1;
    float3 Normal : TEXCOORD2;
};

cbuffer CameraPosCB : register(b8)
{
    float4 CamPos;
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
    color.rgb *= diffuse * Light.Diffuse.rgb + Light.Ambient.rgb;

    float3 V = normalize(CamPos.xyz - pin.WorldPos);
    float3 R = normalize(reflect(-L, N));
    float specular = saturate(dot(V, R));
    color.rgb += pow(specular, 5.0f);
    color.a = 1.0f;
    return color;
}
